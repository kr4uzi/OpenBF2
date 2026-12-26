"""The order of a tier's entries: the next entry takes over when the first one cannot take a request."""
import itertools
import json
import time
from datetime import datetime, timezone
from unittest.mock import patch

from recon import bulk_work, http_batch, http_chat, loop, usage, workers
from recon.config import ReconError
from recon.util import atomic_json, digest
from test_bulk_batch import EDIT, BatchCase
from test_http_chat import Response, completion
from test_loop import LoopFixture, answer

KEYS = ('[keys]\nfixture-key="invented-credential-value"\nkey-one="invented-one"\nkey-two="invented-two"\n'
        'key-three="invented-three"\n')


def header():
    """An answer which asks for a header change."""
    return Response(completion('## F1\n```header\nstruct A;\n```\n'))


def spend(root, key, cost):
    """A recorded request of this day on the key."""
    path = root/'state/usage.jsonl'
    path.parent.mkdir(parents=True, exist_ok=True)
    row = dict(id=f'spent-{key}/0', model='direct', model_value='fixture-model', tier='small', kind='chat',
               functions=[], exact_functions=0, tokens=1, seconds=1, trial=False, key_name=key, input_tokens=1,
               output_tokens=1, cached_tokens=0, cache_write_tokens=0, cost=cost, day=usage.day())
    with path.open('a') as stream:
        stream.write(json.dumps(row, sort_keys=True, separators=(',', ':'))+'\n')


def resume(config, name):
    """The pause of an entry ends now."""
    data = workers.scheduling(config)
    data['pauses'].pop(name)
    atomic_json(workers.schedule_path(config), data)


def operator_routes(config, size):
    """routes() without a choice: the first entry of each tier, as the operator ordered them."""
    tiers, result, seen = config.data['tiers'], [], set()
    first = workers.tier_for(config, size)
    for tier in list(tiers)[list(tiers).index(first):]:
        if tier != 'design' and tiers[tier]['models'][0] not in seen:
            result.append([tier, tiers[tier]['models'][0]])
            seen.add(tiers[tier]['models'][0])
    return result


def operator_available(config, name):
    """available() as it was before the rule was shared: neither paused nor at its daily bound."""
    if workers.scheduling(config)['pauses'].get(name, {}).get('until', 0) > time.time():
        return False
    return not usage.bound_reason(config, name)


def operator_choosable(config, names, session=False):
    """choosable() as it was before an entry needed the funds of one request."""
    models = config.data['models']
    free = [n for n in names if operator_available(config, n)]
    funded = free if session or len(free) < 2 else [n for n in free if not usage.budget_reason(config, n)]
    free = funded or free
    if not free:
        return list(names[:1])
    return [n for n in free if bulk_work.capacity(models[n]) == bulk_work.capacity(models[free[0]])]


class FileQueue(LoopFixture):
    """Two HTTP entries of the small tier on two keys, an agent command as the large tier."""

    def setUp(self):
        super().setUp()
        c = self.config
        (self.root/'keys.local.toml').write_text(KEYS)
        for name, key in (('first', 'key-one'), ('second', 'key-two'), ('third', 'key-two'), ('fourth', 'key-two')):
            for settings in (c.data, c.local):
                settings['models'][name] = dict(settings['models']['direct'], key=key, model=name+'-model')
        c.data['spending']['daily_limits'].update({'key-one': 1, 'key-two': 1})
        c.data['tiers'] = dict(small=dict(models=['first', 'second'], attempts=2, batch=1, max_code_bytes=128),
                               large=dict(models=['agent'], attempts=2, batch=1))
        c.validate()

    def sent(self):
        return [json.loads(req.data)['model'] for req, _ in self.sender.calls]

    def path(self):
        path, = (p for p in (self.root/'state/loops').glob('*.json') if p.name.count('.') == 1)
        return path

    def session(self):
        return json.loads(self.path().read_bytes())

    def handle(self, tier, model):
        return digest([self.path().stem, tier, model])

    def job(self, tier, model):
        return workers.read_job(self.root/'state/jobs'/self.handle(tier, model))

    def test_a_key_at_its_limit_leaves_the_request_to_the_next_entry(self):
        spend(self.root, 'key-one', 1)
        self.sender.responses = [answer('{ return first(7); }')]
        report = self.solve()
        self.assertEqual(report['status'], 'exact')
        self.assertEqual(self.sent(), ['second-model'])
        self.assertEqual([r['model'] for r in report['runs']], ['second'])
        self.assertEqual({r['model'] for r in usage.rows(self.config) if not r['id'].startswith('spent-')},
                         {'second'})

    def test_a_paused_entry_leaves_the_request_to_the_next_entry(self):
        workers.pause(self.config, 'first')
        self.sender.responses = [answer('{ return first(7); }')]
        report = self.solve()
        self.assertEqual(report['status'], 'exact')
        self.assertEqual(self.sent(), ['second-model'])

    def test_funded_first_entries_change_nothing(self):
        # The second entries take requests too; the first ones serve every request as without a second entry.
        self.sender.responses = [answer('{ return first(9); }'), answer('{ return first(7); }')]
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('exact', ['first-model', 'first-model']))
        self.assertEqual([(r['tier'], r['model'], r['attempts']) for r in report['runs']], [('small', 'first', 2)])
        self.assertEqual([r['model'] for r in usage.rows(self.config)], ['first', 'first'])
        self.assertEqual(sorted(p.name for p in (self.root/'state/jobs').iterdir()), [self.handle('small', 'first')])
        self.assertEqual(self.session()['route'], [['small', 'first'], ['large', 'agent']])
        self.assertEqual(self.session()['jobs'], dict(small=self.handle('small', 'first')))

    def test_funded_first_entries_change_nothing_in_the_automatic_view(self):
        self.config.automatic_models = frozenset({'first', 'second', 'agent'})
        self.test_funded_first_entries_change_nothing()

    def test_a_funded_design_entry_changes_nothing(self):
        tiers = self.config.data['tiers']
        tiers['small']['models'], tiers['small']['attempts'] = ['second'], 1
        tiers['design'] = dict(models=['first', 'third'], attempts=1, batch=1)
        self.config.validate()
        self.sender.responses = [header(), answer('{ return first(7); }')]
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('exact', ['second-model', 'first-model']))
        self.assertEqual(self.session()['design'], 'first')

    def test_funded_first_entries_keep_the_operators_routes(self):
        models, tiers = self.config.data['models'], self.config.data['tiers']
        models['third']['key'] = models['fourth']['key'] = 'key-one'
        tiers = self.config.data['tiers'] = dict(
            small=tiers['small'], medium=dict(models=['third', 'fourth'], attempts=2, batch=1, max_code_bytes=512),
            large=dict(models=['agent', 'second'], attempts=2, batch=1))
        self.config.validate()
        clean = {both: loop.routes(self.config, 1, both) for both in (False, True)}
        self.assertEqual(clean[False], operator_routes(self.config, 1))
        # Whatever the state of the entries behind the first ones, the routes stay those of the operator.
        for paused, spent in itertools.product(((), ('second',), ('second', 'fourth')), ((), ('key-two',))):
            with self.subTest(paused=paused, spent=spent):
                schedule = dict(pauses={n: dict(until=4e9) for n in paused}, cursors={})
                with patch.object(workers, 'scheduling', return_value=schedule), \
                        patch.object(usage, 'budget_reason', lambda config, name, **_: 'spent' if config.data[
                            'models'][name].get('key') in spent else None):
                    self.assertEqual({both: loop.routes(self.config, 1, both) for both in (False, True)}, clean)

    def test_a_job_which_has_sent_a_request_keeps_its_entry_and_what_it_has_left(self):
        # The first request of the job is answered; its key cannot fund another one. The agent misses.
        self.agent.write_text(self.agent.read_text().replace('first(7)', 'first(9)'))
        self.config.data['spending']['daily_limits']['key-one'] = 1e-9
        self.sender.responses = [answer('{ return first(9); }'), answer('{ return first(7); }')]
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('parked', ['first-model']))
        self.assertEqual([(r['model'], r['runs']) for r in report['runs']], [('first', 1), ('agent', 1)])
        self.assertEqual(report['runs'][0]['status'], 'budget')
        job = self.job('small', 'first')
        self.assertEqual((job['status'], len(job['runs'])), ('budget', 1))
        self.assertIn('spending limit reached for key key-one', job['reason'])
        self.assertFalse((self.root/'state/jobs'/self.handle('small', 'second')).exists())
        # A later visit while the key is spent sends nothing. Once it is funded, the job sends its second request.
        self.assertEqual(self.solve()['status'], 'parked')
        self.assertEqual(self.sent(), ['first-model'])
        self.config.data['spending']['daily_limits']['key-one'] = 1
        self.assertEqual(self.solve()['status'], 'exact')
        self.assertEqual(self.sent(), ['first-model', 'first-model'])
        job = self.job('small', 'first')
        self.assertEqual((job['status'], len(job['runs'])), ('completed', 2))
        self.assertEqual([r['model'] for r in usage.rows(self.config) if r['kind'] == 'chat'], ['first', 'first'])

    def test_an_entry_paused_between_two_requests_of_a_job_ends_the_job(self):
        original = loop.Comparison.evaluate

        def evaluate(compare, *args, **kwargs):
            workers.pause(self.config, 'first')
            return original(compare, *args, **kwargs)

        self.sender.responses = [answer('{ return first(9); }')]
        with patch.object(loop.Comparison, 'evaluate', evaluate):
            report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('exact', ['first-model']))
        self.assertEqual(self.job('small', 'first')['reason'], 'models.first: paused')

    def refuses_as_without_a_choice(self, **change):
        for settings in (self.config.data, self.config.local):
            settings['models']['second'].update(change)
        self.config.validate()
        spend(self.root, 'key-one', 1)
        self.sender.responses = [answer('{ return first(7); }')]
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('budget', []))
        self.assertIn('spending limit reached for key key-one', report['reason'])

    def test_an_entry_without_its_local_model_id_does_not_stand_in(self):
        self.refuses_as_without_a_choice(model='replace-with-a-model')

    def test_an_entry_on_a_key_without_a_spending_limit_does_not_stand_in(self):
        self.refuses_as_without_a_choice(key='key-three')

    def test_a_key_which_cannot_fund_the_smallest_request_gets_no_job(self):
        models = self.config.data['models']
        models['fourth']['key'] = 'key-three'
        self.config.data['tiers']['small']['models'] = ['first', 'second', 'fourth']
        self.config.data['spending']['daily_limits']['key-three'] = 1
        self.config.validate()
        self.config.automatic_models = {'first', 'second', 'fourth'}
        least = loop._least(self.config, 'first')
        self.config.data['spending']['daily_limits'].update({'key-one': least/2, 'key-two': least/2})
        self.sender.responses = [answer('{ return first(7); }')]
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('exact', ['fourth-model']))
        for name in ('first', 'second'):
            self.assertFalse((self.root/'state/jobs'/self.handle('small', name)).exists())

    def test_a_stand_in_which_refuses_leaves_the_stop_to_the_first_entry(self):
        # second funds the smallest request, not the one of the job; first is paused. Without a choice: an error.
        self.config.automatic_models = {'first', 'second'}
        self.config.data['spending']['daily_limits']['key-two'] = loop._least(self.config, 'second')*1.01
        workers.pause(self.config, 'first')
        with self.assertRaisesRegex(ReconError, 'models.first: paused'):
            self.solve()
        self.assertEqual(self.sent(), [])
        self.assertEqual(self.session()['route'][0], ['small', 'first'])
        self.assertEqual(self.job('small', 'second')['runs'], [])

    def test_a_pair_returns_to_its_first_entry_when_its_stand_in_has_sent_nothing(self):
        # The first visit: first is paused, second refuses the request at its hold, third serves the medium pair.
        models = self.config.data['models']
        models['third']['key'] = 'key-three'
        self.config.data['spending']['daily_limits']['key-three'] = 1
        self.config.data['tiers'] = dict(
            small=dict(models=['first', 'second', 'third'], attempts=1, batch=1, max_code_bytes=128),
            medium=dict(models=['third'], attempts=1, batch=1, max_code_bytes=512),
            large=dict(models=['agent'], attempts=1, batch=1))
        self.config.validate()
        self.config.automatic_models = {'first', 'second', 'third'}
        self.config.data['spending']['daily_limits']['key-two'] = loop._least(self.config, 'second')*1.01
        self.agent.write_text(self.agent.read_text().replace('first(7)', 'first(9)'))
        workers.pause(self.config, 'first')
        self.sender.responses = [answer('{ return first(9); }'), answer('{ return first(7); }')]
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('parked', ['third-model']))
        self.assertEqual(self.session()['route'][0], ['small', 'second'])
        self.assertEqual(self.job('small', 'second')['runs'], [])
        # The second visit: both take requests again. The pair, whose job has sent nothing, takes the first one.
        resume(self.config, 'first')
        self.config.data['spending']['daily_limits']['key-two'] = 1
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('exact', ['third-model', 'first-model']))
        self.assertEqual(self.session()['route'][0], ['small', 'first'])

    def test_a_pair_takes_the_first_entry_of_its_tier_which_takes_a_request_at_its_visit(self):
        # third is paused while the session is made and takes requests again when the medium pair is visited.
        self.config.data['models']['third']['key'] = 'key-one'
        self.config.data['tiers'] = dict(
            small=dict(models=['first'], attempts=1, batch=1, max_code_bytes=128),
            medium=dict(models=['third', 'second'], attempts=1, batch=1, max_code_bytes=512),
            large=self.config.data['tiers']['large'])
        self.config.validate()
        workers.pause(self.config, 'third')
        original = loop.Comparison.evaluate

        def evaluate(compare, *args, **kwargs):
            if 'third' in workers.scheduling(self.config)['pauses']:
                resume(self.config, 'third')
            return original(compare, *args, **kwargs)

        self.sender.responses = [answer('{ return first(9); }'), answer('{ return first(7); }')]
        with patch.object(loop.Comparison, 'evaluate', evaluate):
            report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('exact', ['first-model', 'third-model']))
        self.assertEqual(self.session()['route'][:2], [['small', 'first'], ['medium', 'third']])

    def test_an_entry_of_another_pair_does_not_stand_in_and_the_visit_goes_on(self):
        # second is the entry of the medium pair. The paused small pair waits, the later tiers take the function.
        self.config.data['tiers'] = dict(small=self.config.data['tiers']['small'], medium=dict(
            models=['second', 'third'], attempts=2, batch=1, max_code_bytes=512), large=self.config.data['tiers']['large'])
        self.config.validate()
        workers.pause(self.config, 'first')
        self.sender.responses = [answer('{ return first(7); }')]
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('exact', ['second-model']))
        self.assertEqual([(r['tier'], r['model'], r['runs']) for r in report['runs']],
                         [('small', 'first', 0), ('medium', 'second', 1)])
        self.assertEqual(self.job('small', 'first')['runs'], [])

    def test_an_entry_of_another_pair_does_not_stand_in_for_a_spent_key(self):
        # small and medium both have second behind an entry on the spent key. It serves small; medium waits.
        self.config.data['models']['third']['key'] = 'key-one'
        self.config.data['tiers'] = dict(small=self.config.data['tiers']['small'], medium=dict(
            models=['third', 'second'], attempts=1, batch=1, max_code_bytes=512), large=self.config.data['tiers']['large'])
        self.config.validate()
        spend(self.root, 'key-one', 1)
        self.sender.responses = [answer('{ return first(9); }'), answer('{ return first(9); }')]
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('exact', ['second-model', 'second-model']))
        self.assertEqual([(r['tier'], r['model'], r['runs']) for r in report['runs']],
                         [('small', 'second', 2), ('medium', 'third', 0), ('large', 'agent', 1)])
        self.assertEqual(self.job('medium', 'third')['status'], 'budget')

    def test_without_another_entry_a_stop_stays_as_it_was(self):
        self.config.data['spending']['daily_limits']['key-one'] = 1e-9
        workers.pause(self.config, 'second')
        self.sender.responses = [answer('{ return first(9); }')]
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('budget', ['first-model']))
        self.assertIn('spending limit reached for key key-one', report['reason'])
        self.assertEqual(self.job('small', 'first')['status'], 'budget')
        spend(self.root, 'key-one', 1)
        workers.pause(self.config, 'first')
        self.config.data['spending']['daily_limits']['key-one'] = 1
        (self.root/'state/loops').rename(self.root/'state/loops-before')
        with self.assertRaisesRegex(ReconError, 'models.first: paused'):
            self.solve()

    def test_a_request_refused_at_its_hold_goes_to_the_next_entry_without_a_send(self):
        # The key funds the smallest request of the entry, not the one of this job.
        self.config.automatic_models = {'first', 'second'}
        least = loop._least(self.config, 'first')
        self.assertGreater(least, 0)
        self.config.data['spending']['daily_limits']['key-one'] = least*1.01
        self.assertEqual(loop._member(self.config, 'small', 'first'), 'first')
        self.sender.responses = [answer('{ return first(7); }')]
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('exact', ['second-model']))
        self.assertEqual([r['model'] for r in report['runs']], ['second'])
        self.assertEqual([r['model'] for r in usage.rows(self.config)], ['second'])
        unsent = self.job('small', 'first')
        self.assertEqual((unsent['status'], unsent['runs']), ('budget', []))
        self.assertIn('cannot cover reserved requests', unsent['reason'])
        self.assertEqual(self.session()['route'][0], ['small', 'second'])
        self.assertEqual(self.session()['jobs']['small'], self.handle('small', 'second'))
        self.assertEqual(self.solve()['status'], 'exact')
        self.assertEqual(len(self.sender.calls), 1)

    def test_the_design_entry_is_the_first_which_takes_a_request_and_the_session_keeps_it(self):
        tiers = self.config.data['tiers']
        tiers['small']['models'], tiers['small']['attempts'] = ['second'], 1
        tiers['design'] = dict(models=['first', 'third'], attempts=1, batch=1)
        self.config.validate()
        workers.pause(self.config, 'first')
        self.sender.responses = [header(), answer('{ return first(7); }')]
        report = self.solve()
        self.assertEqual([r['tier'] for r in report['runs']], ['small', 'design'])
        self.assertEqual(self.sent(), ['second-model', 'third-model'])
        self.assertEqual(self.session()['design'], 'third')
        resume(self.config, 'first')
        self.assertEqual(loop._member(self.config, 'design', 'third'), 'third')
        self.assertEqual(loop._member(self.config, 'design', 'first'), 'first')

    def test_a_replacement_leaves_the_entries_of_the_other_pairs_to_them(self):
        tiers = self.config.data['tiers']
        tiers['small']['models'] = ['first', 'third', 'second']
        self.config.data['tiers'] = dict(small=tiers['small'], medium=dict(
            models=['third'], attempts=2, batch=1, max_code_bytes=512), large=tiers['large'])
        self.config.validate()
        workers.pause(self.config, 'first')
        # The route records the first entries; the visit of the small pair takes second.
        self.assertEqual(loop.routes(self.config, 1, False), [['small', 'first'], ['medium', 'third'],
                                                              ['large', 'agent']])
        self.sender.responses = [answer('{ return first(9); }'), answer('{ return first(9); }'),
                                 answer('{ return first(7); }')]
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('exact', ['second-model', 'second-model', 'third-model']))
        self.assertEqual(self.session()['route'], [['small', 'second'], ['medium', 'third'], ['large', 'agent']])

    def test_a_replacement_fits_the_place(self):
        tiers = self.config.data['tiers']
        tiers['small']['models'] = ['first', 'agent', 'second']
        self.config.validate()
        workers.pause(self.config, 'first')
        # A chat entry stands in for a chat entry only, and a place for HTTP chat takes HTTP chat only.
        self.assertEqual(loop._member(self.config, 'small', 'first'), 'second')
        self.assertEqual(loop._member(self.config, 'small', 'first', http=True), 'second')
        tiers['large']['models'] = ['agent', 'first']
        workers.pause(self.config, 'agent')
        self.assertIsNone(loop._member(self.config, 'large', 'agent'))
        # The pairing of kinds of a pilot of both kinds stays.
        self.assertEqual(loop.routes(self.config, 1, True), [['small', 'first'], ['large', 'agent']])
        # Every entry refuses: none stands in, and the pair keeps the first entry.
        workers.pause(self.config, 'second')
        self.assertIsNone(loop._member(self.config, 'small', 'first'))
        path = self.root/'session.json'
        session = dict(route=[['small', 'second'], ['large', 'agent']], jobs={})
        self.assertEqual(loop._settle(self.config, session, path, 'k', 'small', 'second', set()), 'first')
        self.assertEqual(json.loads(path.read_bytes())['route'][0], ['small', 'first'])
        # A cancelled round keeps the entry.
        resume(self.config, 'second')
        self.config.automatic_cancelled = type('Set', (), dict(is_set=lambda self: True))()
        self.assertEqual(loop._settle(self.config, session, path, 'k', 'small', 'first', set()), 'first')
        del self.config.automatic_cancelled
        self.assertEqual(loop._settle(self.config, session, path, 'k', 'small', 'first', set()), 'second')


class Bulk(BatchCase):
    """The small tier has a batch entry on the first key and one on a second key."""

    def setUp(self):
        super().setUp()
        models = self.config.data['models']
        models['other'] = dict(models['direct'], key='other-key', key_env='OTHER_KEY', model='other-model')
        self.config.local['models']['other'] = dict(models['other'])
        self.config.data['tiers']['small']['models'] = ['direct', 'other']
        self.config.data['spending']['daily_limits']['other-key'] = 5.
        (self.root/'keys.local.toml').write_text(
            '[keys]\nfixture-key='+json.dumps(self.secret)+'\nother-key="invented-other"\n')
        self.config.validate()
        self.config.automatic_models = {'direct', 'deep', 'other'}

    def bound(self, text):
        settings = self.config.data['models']['direct']
        return usage.request_bound(http_batch.discounted(settings), http_chat.payload(settings, bulk_work.SYSTEM, text))

    def test_a_key_which_cannot_fund_one_request_is_not_among_the_funded_entries(self):
        self.config.data['spending']['daily_limits']['fixture-key'] = self.bound('')/2
        self.assertIsNone(usage.budget_reason(self.config, 'direct'))
        self.assertEqual(bulk_work.choosable(self.config, ['direct', 'other']), ['other'])
        # Over an open connection a request costs the normal price.
        self.config.data['models']['direct'].pop('batch')
        self.config.data['spending']['daily_limits']['fixture-key'] = self.bound('')*1.5
        self.assertEqual(bulk_work.choosable(self.config, ['direct', 'other']), ['other'])

    def test_funded_keys_change_no_choice(self):
        self.config.data['models']['plain'] = dict(self.config.data['models']['direct'], model='plain-model')
        names = ['direct', 'plain', 'other']
        # A cutoff after the end of a batch changes nothing either.
        later = datetime.fromtimestamp(time.time()+3*86400, timezone.utc).isoformat()
        self.config.data['spending']['stop_at'] = {'fixture-key': later, 'other-key': later}
        for paused, spent in itertools.product(((), ('direct',), ('plain',), ('direct', 'other')), (False, True)):
            if spent:
                spend(self.root, 'fixture-key', 5.)
            with self.subTest(paused=paused, spent=spent), \
                    patch.object(workers, 'scheduling',
                                 return_value=dict(pauses={n: dict(until=4e9) for n in paused}, cursors={})):
                for order in itertools.permutations(names):
                    self.assertEqual(bulk_work.choosable(self.config, list(order)),
                                     operator_choosable(self.config, list(order)))
            (self.root/'state/usage.jsonl').unlink(missing_ok=True)

    def test_a_batch_which_its_key_cannot_fund_goes_out_on_the_next_key(self):
        self.config.data['spending']['daily_limits']['fixture-key'] = self.bound('')/2
        result = self.advance()
        self.assertEqual((result['status'], result['jobs']), ('progress', 3))
        requests, = self.service.posts()
        self.assertEqual({r['params']['model'] for r in requests}, {'other-model'})

    def test_a_batch_whose_first_request_its_key_cannot_fund_goes_on_with_the_next_key(self):
        # The key funds the smallest request, so the entry is chosen, but not the first request of the batch.
        self.config.data['spending']['daily_limits']['fixture-key'] = (self.bound('')+self.bound('packet match:uf0'))/2
        self.assertEqual(bulk_work.choosable(self.config, ['direct', 'other']), ['direct'])
        result = self.advance()
        self.assertEqual((result['status'], result['jobs']), ('progress', 3))
        requests, = self.service.posts()
        self.assertEqual([r['params']['model'] for r in requests], ['other-model']*3)
        self.assertEqual(self.claims, ['match:uf0', 'match:uf1', 'match:uf2'])
        self.assertEqual({r['model'] for r in usage.rows(self.config)}, {'other'})
        self.assertNotIn('reserved_cost', {k: v for k, v in self.spending().items() if v})
        # The large tier has no other key: its job waits, as without a choice.
        self.assertNotIn('build:b.h', self.claims)

    def test_a_key_whose_cutoff_comes_before_a_batch_could_end_is_not_funded(self):
        cutoff = datetime.fromtimestamp(time.time()+3600, timezone.utc).isoformat()
        self.config.data['spending']['stop_at'] = {'fixture-key': cutoff}
        self.assertEqual(bulk_work.choosable(self.config, ['direct', 'other']), ['other'])
        result = self.advance()
        self.assertEqual((result['status'], result['jobs']), ('progress', 3))
        requests, = self.service.posts()
        self.assertEqual({r['params']['model'] for r in requests}, {'other-model'})

    def test_a_batch_which_the_next_key_cannot_take_ends_with_the_first_reason(self):
        limits = self.config.data['spending']['daily_limits']
        limits['fixture-key'] = (self.bound('')+self.bound('packet match:uf0'))/2
        cutoff = datetime.fromtimestamp(time.time()+3600, timezone.utc).isoformat()
        self.config.data['spending']['stop_at'] = {'other-key': cutoff}
        with patch.object(bulk_work, '_send_batch', wraps=bulk_work._send_batch) as sent:
            result = self.advance()
        self.assertEqual((result['status'], result['jobs'], self.service.posts(), self.claims), ('unfunded', 0, [], []))
        self.assertIn('cannot cover reserved requests for key fixture-key', result['reason'])
        self.assertEqual(sent.call_count, 1)

    def test_a_batch_refused_again_on_the_next_key_ends_with_the_first_reason(self):
        # The choice saw both keys funded; the spending of each refuses its batch when it is sent.
        self.config.data['spending']['daily_limits'].update({'fixture-key': .0001, 'other-key': .0001})
        with patch.object(workers, 'takes', lambda config, name, reserve=None: True):
            result = self.advance()
        self.assertEqual((result['status'], result['jobs'], self.service.posts(), self.claims), ('unfunded', 0, [], []))
        self.assertIn('for key fixture-key', result['reason'])

    def test_a_batch_which_no_key_can_fund_stays_unfunded(self):
        self.config.data['spending']['daily_limits'].update({'fixture-key': .0001, 'other-key': .0001})
        result = self.advance()
        self.assertEqual((result['status'], result['jobs'], self.service.posts(), self.claims), ('unfunded', 0, [], []))

    def test_jobs_moved_to_an_open_connection_are_asked_there(self):
        models = self.config.data['models']
        models['other'].pop('batch')
        self.config.data['spending']['daily_limits']['fixture-key'] = (self.bound('')+self.bound('packet match:uf0'))/2
        with patch.object(bulk_work, 'ask', return_value=(EDIT, None, None)) as ask:
            result = self.advance()
        self.assertEqual((result['status'], result['jobs']), ('progress', 3))
        self.assertEqual({call.args[3] if len(call.args) > 3 else call.kwargs.get('entry')
                          for call in ask.call_args_list}, {'other'})
        self.assertEqual((self.service.posts(), self.claims), ([], ['match:uf0', 'match:uf1', 'match:uf2']))
