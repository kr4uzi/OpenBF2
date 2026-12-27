"""An entry with a reduced-price service tier among the entries of a tier: the bound by which it takes a request,
a refusal for capacity, a response lost after sending, the bounds of a pass and the switch for parallel work."""
import copy
import json
import threading
import time
from types import SimpleNamespace
from unittest.mock import patch
from urllib.error import URLError

from recon import auto_supervise, bulk_work, chat, http_batch, http_chat, loop, usage, workers
from recon.config import Config, ReconError
from recon.util import atomic_json, digest
from support import RootCase
import test_bulk_batch
from test_http_chat import Response
from test_http_tier import busy, served
from test_loop import LoopFixture

FRACTION = .5
PRICES = ('price_input', 'price_output', 'price_cached')
KEYS = '[keys]\nfixture-key="invented-credential-value"\nkey-one="invented-one"\nkey-two="invented-two"\n'


def reply(body, tier='flex'):
    """An answer of the entry which names the tier which served it."""
    return Response(served(tier, '## F1\n```cpp\n'+body+'\n```\n'))


def smallest(settings, output):
    """The bound of the smallest request at the normal prices, written out: one input token per escaped byte of the
    empty text plus 1,024, the higher of the input and cached rates, the whole output allowance."""
    rate = max(settings['price_input'], settings['price_cached'])
    return ((len(json.dumps(''))+1024)*rate + output*settings['price_output'])/1e6


class FileQueue(LoopFixture):
    """The small tier: first asks the reduced tier on key one, second sends at the normal prices on key two. An agent
    is the large tier."""

    def setUp(self):
        super().setUp()
        c = self.config
        (self.root/'keys.local.toml').write_text(KEYS)
        for name, key in (('first', 'key-one'), ('second', 'key-two')):
            for settings in (c.data, c.local):
                settings['models'][name] = dict(settings['models']['direct'], key=key, model=name+'-model')
        for settings in (c.data, c.local):
            settings['models']['first'].update(service_tier='flex', service_tier_price=FRACTION)
        c.data['spending']['daily_limits'].update({'key-one': 1, 'key-two': 1})
        c.data['tiers'] = dict(small=dict(models=['first', 'second'], attempts=2, batch=1, max_code_bytes=128),
                               large=dict(models=['agent'], attempts=2, batch=1))
        c.validate()
        c.automatic_models = frozenset({'first', 'second', 'agent'})

    def sent(self):
        return [json.loads(req.data)['model'] for req, _ in self.sender.calls]

    def session(self):
        path, = (p for p in (self.root/'state/loops').glob('*.json') if p.name.count('.') == 1)
        return json.loads(path.read_bytes())

    def folder(self, tier, model):
        path, = (p for p in (self.root/'state/loops').glob('*.json') if p.name.count('.') == 1)
        return self.root/'state/jobs'/digest([path.stem, tier, model])

    def test_the_bound_of_the_entry_is_the_hold_of_its_request_at_the_normal_prices(self):
        settings = self.config.data['models']['first']
        least = loop._least(self.config, 'first')
        self.assertAlmostEqual(least, smallest(settings, min(chat.AUTO_OUTPUT_LIMIT, settings['max_output_tokens'])))
        holds = []

        def bound(priced, request):
            holds.append((priced, request))
            return usage.request_bound(priced, request)
        self.sender.responses = [reply('{ return first(7); }')]
        with patch.object(chat, 'request_bound', side_effect=bound):
            report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('exact', ['first-model']))
        # The reservation before sending prices the request as the bound does: the same settings, normal prices.
        (priced, request), = holds
        self.assertEqual({k: priced[k] for k in PRICES}, {k: settings[k] for k in PRICES})
        self.assertAlmostEqual(usage.request_bound(priced, ''), least)
        # The reply which the tier served costs its fraction.
        row, = usage.rows(self.config)
        self.assertEqual((row['model'], row['service_tier'], row['service_tier_served']), ('first', 'flex', 'flex'))
        self.assertAlmostEqual(row['cost'], (70*2+30*.5+20*6)/1e6*FRACTION)

    def test_a_key_which_funds_the_smallest_request_only_at_the_reduced_price_leaves_it_to_the_next_entry(self):
        settings = self.config.data['models']['first']
        least = smallest(settings, min(chat.AUTO_OUTPUT_LIMIT, settings['max_output_tokens']))
        # Between the bound at the fraction and the bound at the normal prices.
        self.config.data['spending']['daily_limits']['key-one'] = least*(1+FRACTION)/2
        self.assertIsNotNone(usage.budget_reason(self.config, 'first', reserve=least))
        self.assertFalse(workers.takes(self.config, 'first', loop._least(self.config, 'first')))
        self.assertEqual(loop._member(self.config, 'small', 'first'), 'second')
        self.sender.responses = [reply('{ return first(7); }', None)]
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('exact', ['second-model']))
        self.assertFalse(self.folder('small', 'first').exists())

    def test_a_refusal_for_capacity_pauses_the_entry_and_the_next_entry_takes_the_request(self):
        self.sender.responses = [busy({'x-should-retry': 'false'}), reply('{ return first(7); }', None)]
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('exact', ['first-model', 'second-model']))
        self.assertGreater(workers.scheduling(self.config)['pauses']['first']['until'], time.time())
        refused = workers.read_job(self.folder('small', 'first'))
        self.assertEqual((refused['status'], refused['runs']), ('budget', []))
        # The refusal cost nothing and left no row; the attempts of the job are those of its new entry.
        self.assertEqual([r['model'] for r in usage.rows(self.config)], ['second'])
        self.assertEqual(usage.spending(self.config)['keys']['key-one']['unknown_cost_requests'], 0)
        self.assertEqual(self.session()['route'][0], ['small', 'second'])

    def test_a_job_with_requests_keeps_the_entry_which_the_tier_refused_and_waits(self):
        self.agent.write_text(self.agent.read_text().replace('first(7)', 'first(9)'))
        self.sender.responses = [reply('{ return first(9); }'), busy({'x-should-retry': 'false'})]
        report = self.solve()
        self.assertEqual((report['status'], self.sent()), ('parked', ['first-model', 'first-model']))
        job = workers.read_job(self.folder('small', 'first'))
        self.assertEqual((job['status'], len(job['runs'])), ('budget', 1))
        self.assertFalse(self.folder('small', 'second').exists())
        # Once the pause has run out, a later visit sends the job's second request to the same entry.
        data = workers.scheduling(self.config)
        data['pauses'].clear()
        atomic_json(workers.schedule_path(self.config), data)
        self.sender.responses = [reply('{ return first(7); }')]
        self.assertEqual(self.solve()['status'], 'exact')
        self.assertEqual(self.sent(), ['first-model']*3)
        job = workers.read_job(self.folder('small', 'first'))
        self.assertEqual((job['status'], len(job['runs'])), ('completed', 2))

    def test_a_response_lost_after_sending_counts_at_the_hold_at_the_normal_prices(self):
        for settings in (self.config.data, self.config.local):
            settings['spending'] = dict(settings.get('spending', {}), lost_at_maximum=['key-one'])
        self.config.data['spending']['daily_limits'] = {'fixture-key': 1, 'key-one': 1, 'key-two': 1}
        self.config.validate()
        holds = []

        def bound(priced, request):
            holds.append(usage.request_bound(priced, request))
            return holds[-1]
        folder = workers.create_job(self.config, 'small', ['f'], trial=True, task='fixture', packet_text='offline')
        compare = lambda *a: dict(state='different', percentage=50, diagnostics='fixture')
        self.sender.responses = [URLError('reset')]
        with patch.object(chat, 'request_bound', side_effect=bound):
            chat.run_chat(self.config, 'small', 'first', folder, compare)
        row, = usage.rows(self.config)
        self.assertEqual((row['cost_basis'], row['service_tier'], row['service_tier_served']),
                         ('maximum, delivery unknown', 'flex', None))
        hold, = holds
        self.assertAlmostEqual(row['cost'], hold)
        settings = self.config.data['models']['first']
        self.assertGreater(hold, smallest(settings, min(chat.AUTO_OUTPUT_LIMIT, settings['max_output_tokens'])))


class Bulk(test_bulk_batch.BatchCase):
    """The small tier: the batch entry direct on the first key, then reduced on a second key over open connections."""

    def setUp(self):
        super().setUp()
        c = self.config
        reduced = dict(kind='chat', transport='http', protocol='chat-completions', endpoint='https://service.invalid',
                       key='other-key', key_env='OTHER_KEY', model='reduced-model', enabled=True, time_limit=20,
                       max_output_tokens=1000, price_input=2., price_output=6., price_cached=.5,
                       service_tier='flex', service_tier_price=FRACTION)
        for models in (c.data['models'], c.local['models']):
            models['reduced'] = dict(reduced)
        c.data['tiers']['small']['models'] = ['direct', 'reduced']
        c.data['spending']['daily_limits']['other-key'] = 5.
        (self.root/'keys.local.toml').write_text(
            '[keys]\nfixture-key='+json.dumps(self.secret)+'\nother-key="invented-other"\n')
        c.validate()
        c.automatic_models = {'direct', 'deep', 'reduced'}

    def bound(self, text, name='direct'):
        settings = self.config.data['models'][name]
        priced = http_batch.discounted(settings) if settings.get('batch') else settings
        return usage.request_bound(priced, http_chat.payload(settings, bulk_work.SYSTEM, text))

    def many(self, count):
        """A planner with count small jobs of as many files, and the large job."""
        names = tuple(f'f{n}' for n in range(count))
        planner = type('Many', (test_bulk_batch.Planner,), dict(names=names))
        self.enterContext(patch.object(bulk_work, 'Planner', planner))
        self.snapshot.units.update({'u'+n: dict(name='src/'+n) for n in names})
        self.snapshot.builds.update({'u'+n: dict(status='ok', errors='') for n in names})
        self.snapshot.scores.update({'u'+n: [[n, 1, 10, 'different', 90]] for n in names})

    def asked(self):
        """A stand-in of the request of the entry reduced which records each and how many ran at the same time.
        The other entries keep their own requests."""
        lock, state, real = threading.Lock(), dict(running=0, most=0, entries=[]), bulk_work._http

        def http(config, tier, name, text):
            if name != 'reduced':
                return real(config, tier, name, text)
            with lock:
                state['running'] += 1
                state['most'] = max(state['most'], state['running'])
                state['entries'].append(name)
            threading.Event().wait(.02)
            with lock:
                state['running'] -= 1
            return test_bulk_batch.EDIT, None, True, None
        return state, patch.object(bulk_work, '_http', side_effect=http)

    def test_the_bound_of_the_entry_is_the_hold_of_its_request_at_the_normal_prices(self):
        settings = self.config.data['models']['reduced']
        body = http_chat.payload(settings, bulk_work.SYSTEM, '')
        self.assertEqual(body['service_tier'], 'flex')
        self.assertAlmostEqual(bulk_work._bound(self.config, 'reduced'), ((len(json.dumps(body))+1024)*2+1000*6)/1e6)
        # The hold of a request which _http reserves is the bound of its text: a lost response counts at it.
        for models in (self.config.data, self.config.local):
            models['spending'] = dict(models.get('spending', {}), lost_at_maximum=['other-key'])
        self.config.data['spending']['daily_limits'] = {'fixture-key': 5., 'other-key': 5.}
        self.config.validate()
        with patch.object(http_chat, 'make_opener', return_value=test_bulk_batch.Opener(URLError('reset'))):
            self.assertEqual(bulk_work.ask(self.config, 'small', 'bulk packet', entry='reduced')[:2],
                             (None, 'response failed'))
        row, = usage.rows(self.config)
        self.assertEqual((row['model'], row['cost_basis']), ('reduced', 'maximum, delivery unknown'))
        self.assertAlmostEqual(row['cost'], bulk_work._bound(self.config, 'reduced', 'bulk packet'))
        self.assertAlmostEqual(row['cost'], self.bound('bulk packet', 'reduced'))

    def test_a_request_lost_with_its_process_counts_at_the_hold_at_the_normal_prices(self):
        for models in (self.config.data, self.config.local):
            models['spending'] = dict(models.get('spending', {}), lost_at_maximum=['other-key'])
        self.config.data['spending']['daily_limits'] = {'fixture-key': 5., 'other-key': 5.}
        self.config.validate()

        class Killed(BaseException):
            pass
        with patch.object(http_chat, 'send', side_effect=Killed), self.assertRaises(Killed):
            bulk_work.ask(self.config, 'small', 'bulk packet', entry='reduced')
        self.assertEqual(usage.rows(self.config), [])
        bulk_work.recover(self.config)
        row, = usage.rows(self.config)
        self.assertEqual((row['model'], row['cost_basis']), ('reduced', 'maximum, delivery unknown'))
        self.assertAlmostEqual(row['cost'], bulk_work._bound(self.config, 'reduced', 'bulk packet'))

    def test_a_key_which_funds_the_smallest_request_only_at_the_reduced_price_is_not_funded(self):
        least = self.bound('', 'reduced')
        self.config.data['tiers']['small']['models'] = ['reduced', 'direct']
        self.config.data['spending']['daily_limits']['other-key'] = least*(1+FRACTION)/2
        self.assertFalse(bulk_work._funds(self.config, 'reduced'))
        self.assertEqual(bulk_work.choosable(self.config, ['reduced', 'direct']), ['direct'])

    def test_a_refusal_for_capacity_pauses_the_entry_and_the_next_entry_of_the_tier_takes_the_next_request(self):
        self.config.data['tiers']['small']['models'] = ['reduced', 'direct']
        self.config.data['models']['direct'].pop('batch')
        sender = test_bulk_batch.Opener(busy({'x-should-retry': 'false'}))
        with patch.object(http_chat, 'make_opener', return_value=sender):
            self.assertEqual(bulk_work.ask(self.config, 'small', 'bulk packet', entry='reduced'),
                             (None, 'response limited', None))
        self.assertEqual((usage.rows(self.config), self.folders()), ([], []))
        self.assertGreater(workers.scheduling(self.config)['pauses']['reduced']['until'], time.time())
        self.assertFalse(bulk_work.available(self.config, 'reduced'))
        self.assertEqual(bulk_work.choosable(self.config, ['reduced', 'direct']), ['direct'])
        answered = dict(content=[dict(type='text', text=test_bulk_batch.EDIT)], stop_reason='end_turn',
                        usage=dict(input_tokens=100, output_tokens=20))
        with patch.object(http_chat, 'make_opener', return_value=test_bulk_batch.Opener(Response(answered))):
            answer, reason, identity = bulk_work.ask(self.config, 'small', 'bulk packet', entry='reduced')
        self.assertEqual((answer, reason), (test_bulk_batch.EDIT, None))
        row, = usage.rows(self.config)
        self.assertEqual(row['model'], 'direct')

    def test_a_pass_whose_batch_key_cannot_fund_a_request_asks_the_open_entries_within_their_bounds(self):
        # The first key funds no request at all: the planner chooses the entry on the second key.
        self.many(30)
        self.config.parallel_jobs, self.capacity = 8, 96
        self.config.data['spending']['daily_limits']['fixture-key'] = self.bound('')/2
        state, asking = self.asked()
        with asking:
            result = self.advance()
        self.assertEqual((result['jobs'], set(state['entries'])), (bulk_work.OPEN_JOBS, {'reduced'}))
        self.assertLessEqual(state['most'], min(bulk_work.OPEN_REQUESTS, self.config.parallel_jobs))
        self.assertEqual(self.service.posts(), [])
        self.assertEqual(len(self.claims), bulk_work.OPEN_JOBS)

    def test_a_batch_which_its_key_cannot_fund_goes_on_over_open_connections_within_their_bounds(self):
        # The first key funds the smallest request, not the first one of the batch.
        self.many(30)
        self.config.parallel_jobs, self.capacity = 8, 96
        self.config.data['spending']['daily_limits']['fixture-key'] = (self.bound('')+self.bound('packet match:uf0'))/2
        self.assertEqual(bulk_work.choosable(self.config, ['direct', 'reduced']), ['direct'])
        state, asking = self.asked()
        with asking:
            result = self.advance()
        self.assertEqual((result['jobs'], set(state['entries'])), (bulk_work.OPEN_JOBS, {'reduced'}))
        self.assertLessEqual(state['most'], min(bulk_work.OPEN_REQUESTS, self.config.parallel_jobs))
        self.assertEqual(self.service.posts(), [])

    def test_an_open_batch_is_collected_first_with_the_entry_which_sent_it(self):
        def pause():
            self.paused = True
        self.on_sleep = pause
        tiers = copy.deepcopy(self.config.data['tiers'])
        result = self.advance()
        self.assertEqual((result['status'], result['reason']), ('waiting', 'batch still open'))
        # Meanwhile the first key is spent: new requests would go to the second key, the open batch is received first.
        self.config.data['spending']['daily_limits']['fixture-key'] = self.bound('')/2
        self.paused, self.on_sleep = False, self.service_ends
        state, asking = self.asked()
        with asking:
            result = self.advance()
        self.assertEqual((result['jobs'], len(self.service.posts()), state['entries']), (4, 1, []))
        self.assertEqual({r['model'] for r in usage.rows(self.config)}, {'direct', 'deep'})
        # The order of the tiers is the operator's; the next requests of the small tier go to the second key.
        self.assertEqual(self.config.data['tiers'], tiers)
        self.assertEqual(bulk_work.choosable(self.config, ['direct', 'reduced']), ['reduced'])


class Planned(RootCase):
    """The shape of the planned local tiers: HTTP entries on a first key, whose first sends batches, entries of the
    reduced tier on a second key, a command text entry as the reserve."""

    def configure_planned(self, **run):
        def value(item):
            if isinstance(item, dict):
                return '{'+', '.join(f'{json.dumps(k)} = {value(v)}' for k, v in item.items())+'}'
            return json.dumps(item)

        def table(name, values):
            return f'[{name}]\n'+''.join(f'{k} = {value(v)}\n' for k, v in values.items())
        http = dict(kind='chat', transport='http', enabled=True, time_limit=1800, max_output_tokens=1000,
                    price_input=4., price_output=20., price_cached=.2)
        batch = dict(http, protocol='messages', endpoint='https://first.invalid', key='key-one', key_env='KEY_ONE',
                     headers={http_chat.PROTOCOLS['messages']['version']: '2000-01-01'}, batch=True, batch_price=.5)
        reduced = dict(http, protocol='chat-completions', endpoint='https://second.invalid', key='key-two',
                       key_env='KEY_TWO', service_tier='flex', service_tier_price=.5)
        command = dict(kind='chat', transport='command', enabled=True, time_limit=1800, argv=['client', '{model}'],
                       efforts=['medium'], stdin=True, answer='json', answer_key='result', limit_pattern='limit',
                       model='command-model', effort='medium', parallel=2, daily_requests=100)
        models, tiers, bounds = {}, {}, dict(small=dict(max_code_bytes=128), medium=dict(max_code_bytes=512))
        for tier in ('small', 'medium', 'large', 'design'):
            models.update({f'{tier}-one': dict(batch, model=f'{tier}-one-model'),
                           f'{tier}-two': dict(batch, model=f'{tier}-two-model'),
                           f'{tier}-reduced': dict(reduced, model=f'{tier}-reduced-model'),
                           f'{tier}-command': command})
            tiers[tier] = dict(models=[f'{tier}-one', f'{tier}-two', f'{tier}-reduced', f'{tier}-command'],
                               attempts=2, batch=1, **bounds.get(tier, {}))
        text = table('run', dict(dict(parallel_jobs=6, compile_workers=4, jobs_per_pass=96), **run))
        text += ''.join(table('models.'+name, model) for name, model in models.items())
        text += ''.join(table('tiers.'+name, tier) for name, tier in tiers.items())
        text += table('spending', dict(lost_at_maximum=['key-one', 'key-two']))
        text += table('spending.daily_limits', {'key-one': 150., 'key-two': 90.})
        (self.root/'recon.local.toml').write_text(text)
        (self.root/'keys.local.toml').write_text('[keys]\nkey-one="invented-one"\nkey-two="invented-two"\n')
        return Config(self.root)

    def test_the_planned_tiers_load_and_turn_parallel_work_on(self):
        config = self.configure_planned()
        auto_supervise._configure(config)
        names = {n for tier in config.data['tiers'].values() for n in tier['models']}
        self.assertEqual((config.parallel_jobs, config.automatic_models), (6, names))
        self.assertEqual(config.data['run']['jobs_per_pass'], 96)

    def test_wider_passes_follow_the_first_entry_of_a_tier(self):
        with self.assertRaisesRegex(ReconError, r'run.jobs_per_pass: expected 1..768'):
            self.configure_planned(jobs_per_pass=769)
        config = self.configure_planned()
        for tier in config.data['tiers'].values():
            tier['models'].append(tier['models'].pop(0))
            tier['models'].append(tier['models'].pop(0))
        with self.assertRaisesRegex(ReconError, r'run.jobs_per_pass: expected 1..24'):
            config.validate()

    def test_the_example_of_the_local_settings_loads_with_the_tier_and_several_build_hosts(self):
        from recon import remote
        from support import PACKAGE_ROOT
        (self.root/'recon.toml').write_bytes((PACKAGE_ROOT/'recon.toml').read_bytes())
        example = (PACKAGE_ROOT/'recon.local.example.toml').read_text()
        tier = '# service_tier = "flex"\n# service_tier_price = 0.5\n'
        host = ('# [build_host]\n# host = "user@host"\n# identity_file = "/absolute/path/to/ssh-identity"\n'
                '# root = "/absolute/path/to/checkout"\n')
        self.assertEqual((example.count(tier), example.count(host)), (1, 1))
        hosts = ''.join(f'[[build_host]]\nhost = "user@{name}"\nidentity_file = "/absolute/path/to/ssh-identity"\n'
                        f'root = "/absolute/path/to/checkout"\n' for name in ('first', 'second'))
        text = example.replace(tier, tier.replace('# ', '')).replace(host, hosts)
        # The tables of the hosts stand before the next table of the example.
        (self.root/'recon.local.toml').write_text(text)
        config = Config(self.root)
        self.assertEqual([h['host'] for h in remote.hosts(config)], ['user@first', 'user@second'])
        self.assertEqual(remote.connections(config, 4), 8)
        entry = config.data['models']['chat-direct-low']
        self.assertEqual((entry['service_tier'], entry['service_tier_price']), ('flex', .5))

    def test_an_entry_of_the_reduced_tier_without_a_limit_of_its_key_turns_parallel_work_off(self):
        config = self.configure_planned()
        view = SimpleNamespace(root=self.root, data=copy.deepcopy(config.data))
        del view.data['spending']['daily_limits']['key-two']
        auto_supervise._configure(view)
        self.assertEqual((view.parallel_jobs, view.automatic_models), (1, frozenset()))


# The expectations of this file are written for a round of 24 jobs over six open connections.
def setUpModule():
    from unittest import mock
    from recon import bulk_work as work
    global _ROUND
    _ROUND = [mock.patch.object(work, 'OPEN_JOBS', 24), mock.patch.object(work, 'OPEN_REQUESTS', 6)]
    for one in _ROUND:
        one.start()


def tearDownModule():
    for one in _ROUND:
        one.stop()
