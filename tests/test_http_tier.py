"""The reduced-price service tier of an HTTP entry: settings, request field, cost, refusals and records.

Requests use the injected openers of test_http_chat. Nothing connects, and no test waits.
"""
import copy
from datetime import datetime, timezone
from email.message import Message
from email.utils import format_datetime
import io
import json
import threading
import time
from unittest.mock import patch
from urllib.error import HTTPError, URLError

from recon import auto_class_work, auto_supervise, bulk_work, chat, http_chat as h, usage, workers as w
from recon.config import ReconError
from recon.lifetime import CommandInterrupted
from support import RootCase
import test_bulk_batch
import test_http_chat
from test_http_chat import Opener, Response, completion

# The normal price of completion(): 70 uncached and 30 cached input tokens, 20 output tokens.
COST = (70*2+30*.5+20*6)/1e6
BUSY = {'error': {'message': 'Flex is busy', 'type': 'rate_limit_error', 'code': 'flex_unavailable'}}
ANSWER = '## F1\n```cpp\nbody\n```\n'
# The request of the check of an entry without a tier and its usage row, as they were before the tier existed.
CHECK = (b'{"model": "fixture-model", "messages": [{"role": "system", "content": "Answer with the word ready."}, '
         b'{"role": "user", "content": "answer with the word ready"}], "max_completion_tokens": 1000}')
CHECK_ROW = dict(cache_write_tokens=None, cached_tokens=30, cost=COST, exact_functions=0, functions=[],
                 input_tokens=100, key_name='fixture-key', kind='chat', model='direct', model_value='fixture-model',
                 output_tokens=20, tier='check', tokens=120, trial=True)


def served(tier, answer='ready', **counts):
    reply = dict(completion(answer), service_tier=tier)
    reply['usage'].update(counts)
    return reply


def busy(headers=None, body=BUSY):
    return Response(body, 429, dict(headers or {}))


def unsent():
    return URLError(h.NotSent('gaierror'))


class Clock:
    """A monotonic clock which only a wait advances, by the delay and what the wait runs late."""
    def __init__(self, late=0.):
        self.now, self.late, self.waits = 1000., late, []

    def monotonic(self):
        return self.now

    def wait(self, config, seconds):
        self.waits.append(seconds)
        self.now += seconds+self.late


class Tier(RootCase):
    def fixture(self, protocol='chat-completions', tier=True):
        c = test_http_chat.HttpTests.fixture(self, protocol)
        if tier and protocol == 'chat-completions':
            for models in (c.data['models'], c.local['models']):
                models['direct'].update(service_tier='flex', service_tier_price=.5)
            c.validate()
        return c

    def capped(self, c, lost=False):
        c.data['spending'] = dict(daily_limits={'fixture-key': 5.}, lost_at_maximum=['fixture-key'] if lost else [])
        c.local['spending'] = copy.deepcopy(c.data['spending'])
        c.validate()
        return c

    def entry(self, c, name, **settings):
        """Another entry on the same key, without the tier unless given."""
        for models in (c.data['models'], c.local['models']):
            models[name] = dict({k: v for k, v in models['direct'].items() if not k.startswith('service_tier')},
                                **settings)
        c.validate()

    def unpause(self, c):
        data = w.scheduling(c)
        data['pauses'].clear()
        w.atomic_json(w.schedule_path(c), data)

    def send(self, c, *responses, **options):
        """(result, opener, waits) of one request, with the jitter fixed at its middle."""
        sender = Opener(*responses)
        with patch.object(h, 'wait_before') as waited, patch.object(h, 'jitter', return_value=.5):
            result = h.send(c, 'direct', 'fixed rules\n', 'function packet', opener=sender, **options)[0]
        return result, sender, [call.args[1] for call in waited.call_args_list]

    def assert_free(self, result, sends):
        self.assertEqual((result['status'], result['sends'], result['tokens'], result['cost'], result['http_status']),
                         ('limited', sends, 0, 0, 429))
        self.assertTrue(result['tier_unavailable'])
        self.assertNotIn('delivery_uncertain', result)
        self.assertEqual(result['reason'], 'HTTP 429: Flex is busy')


class Settings(Tier):
    def test_the_field_stands_at_the_top_of_the_request_of_each_protocol_which_knows_it(self):
        self.assertEqual({name for name, spec in h.PROTOCOLS.items() if 'tier' in spec}, {'chat-completions'})
        c = self.fixture()
        result, sender, _ = self.send(c, Response(served('flex')))
        self.assertEqual(sender.calls[0][0].data, json.dumps(dict(
            model='fixture-model', messages=[dict(role='system', content='fixed rules\n'),
                                             dict(role='user', content='function packet')],
            max_completion_tokens=1000, service_tier='flex')).encode())
        self.assertEqual(result['status'], 'completed')
        # The other protocol has no such field, also where its settings carry the key.
        m = self.fixture('messages')
        self.assertNotIn('service_tier', h.payload(dict(m.data['models']['direct'], service_tier='flex'), 'r', 'p'))
        self.assertNotIn('service_tier', h.payload(test_http_chat.HttpTests.fixture(self).data['models']['direct'],
                                                   'r', 'p'))

    def test_the_tier_is_flex_set_locally_and_priced_by_a_fraction(self):
        c = self.fixture()
        entry = c.data['models']['direct']
        for change, message in (
                (dict(service_tier='auto'), 'service_tier: expected local reduced-price tier of the protocol: flex'),
                (dict(service_tier='default'), 'service_tier: expected'),
                (dict(service_tier='priority'), 'service_tier: expected'),
                (dict(service_tier='scale'), 'service_tier: expected'),
                (dict(service_tier='Flex'), 'service_tier: expected'),
                (dict(service_tier=''), 'service_tier: expected'),
                (dict(service_tier=['flex']), 'service_tier: expected'),
                (dict(service_tier=True), 'service_tier: expected'),
                (dict(service_tier_price=None), 'service_tier_price: expected local fraction'),
                (dict(service_tier_price=0), 'service_tier_price: expected'),
                (dict(service_tier_price=-.5), 'service_tier_price: expected'),
                (dict(service_tier_price=1.5), 'service_tier_price: expected'),
                (dict(service_tier_price=True), 'service_tier_price: expected'),
                (dict(service_tier_price='0.5'), 'service_tier_price: expected'),
                (dict(service_tier_price=float('nan')), 'service_tier_price|finite'),
                (dict(service_tier_price=float('inf')), 'service_tier_price|finite')):
            with self.subTest(change=change):
                changed = {k: v for k, v in (entry | change).items() if v is not None}
                with patch.dict(c.data['models'], direct=changed), \
                        patch.dict(c.local['models'], direct=dict(changed)), self.assertRaisesRegex(ReconError, message):
                    c.validate()
        for price in (1, .25):
            changed = dict(entry, service_tier_price=price)
            with patch.dict(c.data['models'], direct=changed), patch.dict(c.local['models'], direct=dict(changed)):
                c.validate()
        for field in ('service_tier', 'service_tier_price'):
            local = {k: v for k, v in c.local['models']['direct'].items() if k != field}
            with self.subTest(committed=field), patch.dict(c.local['models'], direct=local), \
                    self.assertRaisesRegex(ReconError, 'models.direct.'+field+': expected local'):
                c.validate()
        # The price alone changes nothing.
        alone = {k: v for k, v in entry.items() if k != 'service_tier'}
        with patch.dict(c.data['models'], direct=alone), patch.dict(c.local['models'], direct=dict(alone)):
            c.validate()
        self.assertNotIn('service_tier', h.payload(alone, 'r', 'p'))
        self.assertAlmostEqual(h.decode(alone, served('flex'))['cost'], COST)
        self.assertNotIn('service_tier_served', h.decode(alone, served('flex')))

    def test_the_messages_protocol_and_batches_have_no_tier(self):
        m = self.fixture('messages')
        entry = dict(m.data['models']['direct'], service_tier='flex', service_tier_price=.5)
        for change, message in ((dict(), 'service_tier: expected local reduced-price tier of the protocol: none'),
                                (dict(batch=True, batch_price=.5), 'service_tier: not together with batch')):
            changed = entry | change
            with self.subTest(change=change), patch.dict(m.data['models'], direct=changed), \
                    patch.dict(m.local['models'], direct=dict(changed)), self.assertRaisesRegex(ReconError, message):
                m.validate()
        # A batch has its own reduced prices, so an entry takes one of the two.
        c = self.fixture()
        changed = dict(c.data['models']['direct'], service_tier='flex', service_tier_price=.5, batch=True, batch_price=.5)
        with patch.dict(c.data['models'], direct=changed), patch.dict(c.local['models'], direct=dict(changed)), \
                self.assertRaisesRegex(ReconError, 'service_tier: not together with batch'):
            c.validate()


    def test_the_example_of_the_local_settings_loads_with_the_tier(self):
        from recon.config import Config
        from support import PACKAGE_ROOT
        (self.root/'recon.toml').write_bytes((PACKAGE_ROOT/'recon.toml').read_bytes())
        example = (PACKAGE_ROOT/'recon.local.example.toml').read_text()
        lines = '# service_tier = "flex"\n# service_tier_price = 0.5\n'
        self.assertIn(lines, example)
        (self.root/'recon.local.toml').write_text(example.replace(lines, lines.replace('# ', '')))
        entry = Config(self.root).data['models']['chat-direct-low']
        self.assertEqual((entry['service_tier'], entry['service_tier_price']), ('flex', .5))
        self.assertEqual(h.payload(entry, 'r', 'p')['service_tier'], 'flex')


class Cost(Tier):
    def test_the_cost_follows_the_tier_which_the_reply_names(self):
        settings = self.fixture().data['models']['direct']
        for reply, tier, cost in ((served('flex'), 'flex', COST*.5), (served('default'), 'default', COST),
                                  (completion(), None, COST), (served('priority'), 'priority', COST),
                                  (served('a-tier-of-later'), 'a-tier-of-later', COST), (served(5), None, COST),
                                  (served(None), None, COST), (served(['flex']), None, COST),
                                  (served('x'*65), None, COST), (served('fle x'), None, COST)):
            with self.subTest(tier=reply.get('service_tier', 'missing')):
                decoded = h.decode(settings, reply)
                self.assertAlmostEqual(decoded['cost'], cost)
                self.assertEqual((decoded['service_tier'], decoded['service_tier_served']), ('flex', tier))
        # Cached input is reduced as well, and unknown counts stay unknown.
        cached = served('flex', prompt_tokens=100, completion_tokens=0, prompt_tokens_details=dict(cached_tokens=100))
        self.assertAlmostEqual(h.decode(settings, cached)['cost'], 100*.5/1e6*.5)
        self.assertIsNone(h.decode(settings, dict(completion(counts=False), service_tier='flex'))['cost'])

    def test_the_check_of_an_entry_asks_its_tier_and_shows_the_tier_which_served(self):
        c = self.fixture()
        sender = Opener(Response(served('flex')))
        result = h.check(c, 'direct', opener=sender)
        self.assertEqual(json.loads(sender.calls[0][0].data)['service_tier'], 'flex')
        self.assertEqual((result['status'], result['service_tier'], result['service_tier_served']),
                         ('completed', 'flex', 'flex'))
        self.assertAlmostEqual(result['cost'], COST*.5)

    def test_usage_rows_name_the_tier_asked_and_the_tier_served(self):
        c = self.fixture()
        for reply in (served('flex'), served('default'), completion()):
            h.check(c, 'direct', opener=Opener(Response(reply)))
        folder = w.create_job(c, 'small', ['f'], trial=True)
        with patch.object(h, 'make_opener', return_value=Opener(Response(served('flex', ANSWER)))):
            self.assertEqual(w.run(c, 'small', 'direct', folder, lambda *a: '100% exact\n')['status'], 'completed')
        with patch.object(h, 'make_opener', return_value=Opener(Response(served('flex', 'reply')))):
            self.assertEqual(bulk_work.ask(c, 'small', 'bulk packet')[:2], ('reply', None))
        rows = usage.rows(c)
        self.assertEqual([(r['service_tier'], r['service_tier_served']) for r in rows],
                         [('flex', 'flex'), ('flex', 'default'), ('flex', None), ('flex', 'flex'), ('flex', 'flex')])
        for row, cost in zip(rows, (COST*.5, COST, COST, COST*.5, COST*.5)):
            self.assertAlmostEqual(row['cost'], cost)
        self.assertAlmostEqual(usage.spending(c)['keys']['fixture-key']['cost'], COST*3.5)
        self.assertAlmostEqual(usage.summary(c)['direct']['cost'], COST*3.5)

    def test_an_entry_without_the_tier_sends_and_records_what_it_did_before(self):
        c = self.fixture(tier=False)
        # Even a reply which names the tier leaves the request at the normal prices.
        sender = Opener(Response(served('flex')))
        result = h.check(c, 'direct', opener=sender)
        self.assertEqual(sender.calls[0][0].data, CHECK)
        self.assertAlmostEqual(result['cost'], COST)
        self.assertFalse({'service_tier', 'service_tier_served', 'tier_unavailable'} & set(result))
        row, = usage.rows(c)
        self.assertEqual(set(row), set(CHECK_ROW) | {'id', 'day', 'seconds'})
        self.assertEqual({k: row[k] for k in CHECK_ROW if k != 'cost'}, {k: v for k, v in CHECK_ROW.items() if k != 'cost'})
        self.assertAlmostEqual(row['cost'], COST)
        # Its limit response is the one of before, also with the code of the tier in its body.
        for body in (BUSY, {'error': {'message': 'Flex is busy', 'code': 'rate_limit_exceeded'}}):
            w.schedule_path(c).unlink(missing_ok=True)
            result, sender, waits = self.send(c, busy({'Retry-After': '180', 'retry-after-ms': '5'}, body))
            self.assertEqual((result['status'], result['sends'], result['cost'], result['tokens'], waits),
                             ('limited', 1, None, None, []))
            self.assertFalse({'service_tier', 'service_tier_served', 'tier_unavailable'} & set(result))
            self.assertEqual(w.scheduling(c)['pauses']['direct']['seconds'], 180)

    def test_old_rows_and_rows_without_the_tier_stay_readable(self):
        c = self.fixture()
        h.check(c, 'direct', opener=Opener(Response(served('flex'))))
        new, = usage.rows(c)
        old = dict({k: v for k, v in new.items() if k not in usage.TIER_USAGE}, id='older/0', cost=COST)
        command = dict(id='command/0', model='direct', model_value='m', tier='small', kind='chat', functions=['f'],
                       exact_functions=0, tokens=None, seconds=1, trial=False, day=usage.day(), status='completed')
        with (self.root/'state/usage.jsonl').open('a') as stream:
            for row in (old, command):
                stream.write(json.dumps(row, sort_keys=True, separators=(',', ':'))+'\n')
        summary = usage.summary(c)['direct']
        self.assertEqual((summary['runs'], summary['functions'], summary['unknown_cost_runs']), (3, 1, 1))
        self.assertAlmostEqual(summary['cost'], COST*1.5)
        spent = usage.spending(c)['keys']['fixture-key']
        self.assertAlmostEqual(spent['cost'], COST*1.5)
        self.assertEqual(spent['unknown_cost_requests'], 0)
        self.assertIsNone(usage.budget_reason(c, 'direct'))
        self.assertEqual(usage.requests_today(c, 'direct'), 1)
        # A recorded run without the fields replays to the same row, and the new one to its own.
        run = dict(model='direct', model_value='fixture-model', kind='chat', functions=[], exact_functions=0,
                   tokens=0, seconds=1, started=time.time(), status='completed', key_name='fixture-key', cost=0)
        for record in (run, dict(run, service_tier='flex', service_tier_served='flex')):
            folder = self.root/('job-'+str(len(record)))
            for _ in range(2):
                usage.record_usage(c, folder, dict(tier='small', runs=[record]))
            row = next(r for r in usage.rows(c) if r['id'] == folder.name+'/0')
            self.assertEqual(set(usage.TIER_USAGE) <= set(row), 'service_tier' in record)


class Refusals(Tier):
    def test_a_refusal_for_capacity_is_repeated_at_no_cost(self):
        c = self.fixture()
        result, sender, waits = self.send(c, busy(), busy(), Response(served('flex')))
        self.assertEqual((result['status'], result['sends'], len(sender.calls)), ('completed', 3, 3))
        self.assertEqual(waits, [1.5, 3.0])
        self.assertAlmostEqual(result['cost'], COST*.5)
        self.assertFalse({'tier_unavailable', 'error_class', 'reason'} & set(result))
        self.assertEqual(len({req.data for req, _ in sender.calls}), 1)
        self.assertNotIn('direct', w.scheduling(c)['pauses'])
        # A cost hold admits the repetition: the refused sends were not charged.
        c = self.capped(self.fixture(), lost=True)
        slot = usage.Request(parallel=False)
        slot.reserved_cost = .25
        with patch.object(usage, 'budget_reason', return_value=None) as budget:
            result, sender, waits = self.send(c, busy(), Response(served('flex')), slot=slot)
        self.assertEqual((result['status'], result['sends'], budget.call_count), ('completed', 2, 2))
        self.assertAlmostEqual(slot.outcome['cost'], COST*.5)

    def test_the_delay_is_retry_after_ms_else_retry_after_else_a_growing_one_with_jitter(self):
        c = self.fixture()
        date = format_datetime(datetime.fromtimestamp(time.time()+9, timezone.utc), usegmt=True)
        for headers, low, high in (({'retry-after-ms': '2500', 'Retry-After': '9'}, 2.5, 2.5),
                                   ({'retry-after-ms': 'soon', 'Retry-After': '4'}, 4, 4),
                                   ({'retry-after-ms': '-1', 'Retry-After': date}, 6, 9),
                                   ({'retry-after-ms': 'nan', 'Retry-After': 'later'}, 1.5, 1.5),
                                   ({'retry-after-ms': 'inf'}, 1.5, 1.5), ({}, 1.5, 1.5)):
            with self.subTest(headers=headers):
                result, _, waits = self.send(c, busy(headers), Response(served('flex')))
                self.assertEqual((result['status'], len(waits)), ('completed', 1))
                self.assertTrue(low <= waits[0] <= high, waits)
        sender = Opener(busy(), busy(), Response(served('flex')))
        with patch.object(h, 'wait_before') as waited, patch.object(h, 'jitter', side_effect=[0, .999]):
            h.send(c, 'direct', 'r', 'p', opener=sender)
        self.assertEqual([round(call.args[1], 3) for call in waited.call_args_list], [1, 3.998])
        # The headers of a real refusal are read whatever their case.
        headers = Message()
        headers['Retry-After-Ms'] = '1200'
        refusal = HTTPError('https://service.invalid', 429, 'Too Many Requests', headers,
                            io.BytesIO(json.dumps(BUSY).encode()))
        result, _, waits = self.send(c, refusal, Response(served('flex')))
        self.assertEqual((result['status'], waits), ('completed', [1.2]))
        headers['X-Should-Retry'] = 'False'
        refusal = HTTPError('https://service.invalid', 429, 'Too Many Requests', headers,
                            io.BytesIO(json.dumps(BUSY).encode()))
        result, _, waits = self.send(c, refusal)
        self.assert_free(result, 1)

    def test_the_repetition_stops_at_its_bound_at_the_deadline_and_when_the_service_says_so(self):
        c = self.fixture()
        for models in (c.data['models'], c.local['models']):
            models['direct']['time_limit'] = 60
        c.validate()
        result, sender, waits = self.send(c, *(busy() for _ in range(h.MAX_TIER_SENDS)))
        self.assert_free(result, h.MAX_TIER_SENDS)
        self.assertEqual(waits, [1.5, 3.0, 6.0, 12.0])
        self.assertEqual(w.scheduling(c)['pauses']['direct']['seconds'], 60)
        # The bound holds by itself, also where the delays are short.
        self.unpause(c)
        result, sender, waits = self.send(c, *(busy({'retry-after-ms': '10'}) for _ in range(h.MAX_TIER_SENDS+3)))
        self.assert_free(result, h.MAX_TIER_SENDS)
        self.assertEqual((len(sender.calls), waits), (h.MAX_TIER_SENDS, [.01]*(h.MAX_TIER_SENDS-1)))
        c = self.fixture()
        for headers, sends, pause in (({'x-should-retry': 'false', 'retry-after-ms': '1000'}, 1, 60),
                                      ({'x-should-retry': ' FALSE '}, 1, 60),
                                      ({'retry-after-ms': '300000'}, 1, 300)):
            self.unpause(c)
            with self.subTest(headers=headers):
                result, sender, waits = self.send(c, busy(headers), Response(served('flex')))
                self.assert_free(result, sends)
                self.assertEqual((len(sender.calls), waits), (1, []))
                # Like a limit, the refusal pauses the entry, at least as long as the service said.
                self.assertEqual(w.scheduling(c)['pauses']['direct']['seconds'], pause)

    def test_a_further_send_keeps_half_of_the_time_limit_after_its_delay(self):
        c = self.fixture()
        self.assertEqual(c.data['models']['direct']['time_limit'], 20)
        for delays, sends, waits in ((('4000', '4000', '4000'), 3, [4, 4]), (('15000',), 1, []),
                                     (('10001',), 1, [])):
            self.unpause(c)
            clock = Clock()
            sender = Opener(*(busy({'retry-after-ms': delay}) for delay in delays), Response(served('flex')))
            with self.subTest(delays=delays), patch.object(h.time, 'monotonic', clock.monotonic), \
                    patch.object(h, 'wait_before', clock.wait):
                result = h.send(c, 'direct', 'r', 'p', opener=sender)[0]
                self.assert_free(result, sends)
                self.assertEqual((len(sender.calls), clock.waits), (sends, waits))
        # A send after the delay has at least that half of the time limit.
        self.unpause(c)
        clock = Clock()
        sender = Opener(busy({'retry-after-ms': '10000'}), Response(served('flex')))
        with patch.object(h.time, 'monotonic', clock.monotonic), patch.object(h, 'wait_before', clock.wait):
            result = h.send(c, 'direct', 'r', 'p', opener=sender)[0]
        self.assertEqual((result['status'], [timeout for _, timeout in sender.calls]), ('completed', [20, 10]))

    def test_a_wait_which_ends_late_opens_no_send_and_costs_nothing(self):
        c = self.capped(self.fixture(), lost=True)
        # The wait ends after the time limit of the request.
        clock = Clock(late=12)
        slot = usage.Request(parallel=False)
        slot.reserved_cost = .25
        sender = Opener(busy({'retry-after-ms': '9000'}), Response(served('flex')))
        with patch.object(h.time, 'monotonic', clock.monotonic), patch.object(h, 'wait_before', clock.wait), \
                patch.object(usage, 'budget_reason', return_value=None):
            result = h.send(c, 'direct', 'r', 'p', opener=sender, slot=slot)[0]
        self.assert_free(result, 1)
        self.assertEqual((len(sender.calls), clock.waits, slot.outcome['cost']), (1, [9], 0))
        self.assertNotIn('cost_basis', result)
        self.assertGreater(w.scheduling(c)['pauses']['direct']['until'], time.time())

    def test_a_burst_of_refusals_pauses_the_entry_once(self):
        c = self.fixture()
        c.automatic_cancelled, c.automatic_models = threading.Event(), {'direct'}
        barrier, results = threading.Barrier(6), []

        def refused(req):
            # Each request opens before any of them hears its refusal.
            barrier.wait(5)
            return busy({'x-should-retry': 'false'})

        def one():
            result = h.send(c, 'direct', 'r', 'p', opener=Opener(refused), slot=usage.Request(parallel=True))[0]
            results.append(result)
        threads = [threading.Thread(target=one) for _ in range(6)]
        for thread in threads:
            thread.start()
        for thread in threads:
            thread.join()
        self.assertEqual([r['status'] for r in results], ['limited']*6)
        pause = w.scheduling(c)['pauses']['direct']
        self.assertEqual((pause['count'], pause['seconds']), (1, 60))
        # A refusal after that pause lengthens it.
        self.unpause(c)
        data = w.scheduling(c)
        data['pauses']['direct'] = dict(pause, until=time.time()-1)
        w.atomic_json(w.schedule_path(c), data)
        self.send(c, busy({'x-should-retry': 'false'}))
        self.assertEqual(w.scheduling(c)['pauses']['direct']['count'], 2)

    def test_only_the_code_of_the_error_member_marks_a_refusal_for_capacity(self):
        c = self.fixture()
        for body in ({'code': 'flex_unavailable'}, {'code': 'flex_unavailable', 'error': {'message': 'busy'}},
                     {'error': {'message': 'busy', 'type': 'flex_unavailable'}},
                     {'error': {'message': 'flex_unavailable'}},
                     {'error': {'message': 'busy', 'code': 'FLEX_UNAVAILABLE'}},
                     {'error': {'message': 'busy', 'code': 'rate_limit_exceeded'}},
                     {'error': {'message': 'busy', 'param': {'code': 'flex_unavailable'}}},
                     {'error': 'flex_unavailable'}, ['flex_unavailable'], b'flex_unavailable', b'', {}):
            with self.subTest(body=body):
                w.schedule_path(c).unlink(missing_ok=True)
                result, sender, waits = self.send(c, busy({'Retry-After': '180'}, body))
                self.assertEqual((result['status'], len(sender.calls), waits, result['cost'], result['tokens']),
                                 ('limited', 1, [], None, None))
                self.assertNotIn('tier_unavailable', result)
                self.assertEqual(w.scheduling(c)['pauses']['direct']['seconds'], 180)
        # The code of another status is no refusal for capacity either.
        self.unpause(c)
        result, sender, waits = self.send(c, Response(BUSY, 400))
        self.assertEqual((result['status'], result['http_status'], len(sender.calls), result['cost']),
                         ('failed', 400, 1, None))

    def test_a_refusal_before_another_outcome_leaves_that_outcome_its_accounting(self):
        c = self.fixture()
        with patch.object(h.time, 'sleep') as sleep:
            result, sender, waits = self.send(c, busy(), *(Response(b'busy', 503) for _ in range(h.MAX_SENDS)))
        self.assertEqual((result['status'], result['http_status'], result['sends'], result['cost']), ('failed', 503, 4, None))
        self.assertEqual(([call.args[0] for call in sleep.call_args_list], waits), ([1, 2], [1.5]))
        self.assertNotIn('tier_unavailable', result)
        c = self.capped(self.fixture())
        result, sender, waits = self.send(c, busy(), URLError('reset'))
        self.assertEqual((result['status'], result['sends'], result['cost'], result['delivery_uncertain']),
                         ('failed', 2, None, True))
        self.assertNotIn('tier_unavailable', result)

    def test_connections_which_never_opened_cost_nothing_before_and_after_refusals(self):
        # After a refusal they cost nothing, as they do alone, and the request fails as theirs do.
        c = self.capped(self.fixture())
        for responses in ([unsent() for _ in range(h.MAX_SENDS)], [busy(), *(unsent() for _ in range(h.MAX_SENDS))]):
            with self.subTest(refused=len(responses)-h.MAX_SENDS), patch.object(h.time, 'sleep'), \
                    patch.object(h, 'wait_before'):
                result = h.check(c, 'direct', opener=Opener(*responses))
            self.assertEqual((result['status'], result['error_class'], result['sends'], result['tokens'], result['cost']),
                             ('failed', 'network', len(responses), 0, 0))
            self.assertNotIn('tier_unavailable', result)
            self.assertIsNone(usage.budget_reason(c, 'direct'))
        c = self.capped(self.fixture(), lost=True)
        slot = usage.Request(parallel=False)
        slot.reserved_cost = .25
        with patch.object(h.time, 'sleep'), patch.object(usage, 'budget_reason', return_value=None):
            result, _, _ = self.send(c, busy(), *(unsent() for _ in range(h.MAX_SENDS)), slot=slot)
        self.assertEqual((result['cost'], slot.outcome['cost']), (0, 0))
        self.assertNotIn('cost_basis', result)
        # Before the refusals they leave the request free of cost as well.
        for responses in ([unsent(), busy({'x-should-retry': 'false'})],
                          [unsent(), unsent(), *(busy({'retry-after-ms': '10'}) for _ in range(h.MAX_TIER_SENDS))]):
            self.unpause(c)
            with self.subTest(unsent=len(responses)-1), patch.object(h.time, 'sleep'):
                result, sender, _ = self.send(c, *responses)
            self.assert_free(result, len(responses))

    def test_an_interruption_between_refusals_costs_nothing_and_one_during_a_send_stays_unknown(self):
        c = self.fixture()
        sender = Opener(busy())
        with patch.object(h, 'wait_before', side_effect=CommandInterrupted()), patch.object(h, 'jitter', return_value=0):
            result, interrupted = h.send(c, 'direct', 'r', 'p', opener=sender)
        self.assertIsInstance(interrupted, CommandInterrupted)
        self.assertEqual((result['status'], result['cost'], result['tokens'], result['tier_unavailable']),
                         ('interrupted', 0, 0, True))
        self.assertNotIn('delivery_uncertain', result)
        sender = Opener(busy(), CommandInterrupted())
        with patch.object(h, 'wait_before'), patch.object(h, 'jitter', return_value=0):
            result, interrupted = h.send(c, 'direct', 'r', 'p', opener=sender)
        self.assertEqual((result['status'], result['cost'], result['delivery_uncertain']), ('interrupted', None, True))
        self.assertNotIn('tier_unavailable', result)

    def test_cancelled_parallel_work_ends_the_wait_and_costs_nothing(self):
        c = self.capped(self.fixture())
        c.automatic_cancelled, c.automatic_models = threading.Event(), {'direct'}
        slot = usage.Request(parallel=True)
        slot.reserved_cost = .25
        with patch.object(usage, 'budget_reason', return_value=None), \
                patch.object(h, 'wait_before', side_effect=lambda config, seconds: config.automatic_cancelled.set()):
            result, _ = h.send(c, 'direct', 'r', 'p', opener=Opener(busy()), slot=slot)
        self.assertEqual((result['status'], result['reason'], result['sends'], result['cost'], result['tokens']),
                         ('budget', 'worker interrupted', 1, 0, 0))
        self.assertTrue(result['tier_unavailable'])
        self.assertEqual(slot.outcome['cost'], 0)
        started = time.monotonic()
        h.wait_before(c, 30)
        self.assertLess(time.monotonic()-started, 5)

    def test_a_request_of_unknown_outcome_counts_at_the_normal_maximum(self):
        c = self.capped(self.fixture(), lost=True)
        settings = c.data['models']['direct']
        body = h.payload(settings, bulk_work.SYSTEM, 'bulk packet')
        self.assertEqual(body['service_tier'], 'flex')
        normal = ((len(json.dumps(body))+1024)*2+1000*6)/1e6
        self.assertAlmostEqual(usage.request_bound(settings, body), normal)
        for responses in ((URLError('reset'),), (busy(), URLError('reset'))):
            with self.subTest(sends=len(responses)), patch.object(h, 'make_opener', return_value=Opener(*responses)), \
                    patch.object(h, 'wait_before'):
                self.assertEqual(bulk_work.ask(c, 'small', 'bulk packet')[:2], (None, 'response failed'))
        rows = usage.rows(c)
        self.assertEqual([(r['cost_basis'], r['service_tier'], r['service_tier_served']) for r in rows],
                         [('maximum, delivery unknown', 'flex', None)]*2)
        for row in rows:
            self.assertAlmostEqual(row['cost'], normal)


class Callers(Tier):
    """A request which the tier refused at every send leaves no record and uses up nothing of its caller."""

    def test_a_bulk_request_leaves_no_record_and_the_next_entry_of_the_tier_answers(self):
        c = self.capped(self.fixture())
        self.entry(c, 'normal')
        c.data['tiers']['small']['models'] = ['direct', 'normal']
        sender = Opener(*(busy({'retry-after-ms': '10'}) for _ in range(h.MAX_TIER_SENDS)),
                        Response(completion('reply')))
        with patch.object(h, 'make_opener', return_value=sender), patch.object(h, 'wait_before'):
            refused = bulk_work.ask(c, 'small', 'bulk packet')
            # An ordinary limit leaves a row of unknown cost, which stops the key. This leaves none.
            self.assertEqual((list((self.root/bulk_work.JOBS).glob('bulk-*')), usage.rows(c)), ([], []))
            self.assertIsNone(usage.budget_reason(c, 'direct'))
            self.assertEqual(refused, (None, 'response limited', None))
            self.assertGreater(w.scheduling(c)['pauses']['direct']['until'], time.time())
            # The paused entry passes the next request to the other entry of its tier.
            answer, reason, identity = bulk_work.ask(c, 'small', 'bulk packet')
        self.assertEqual((answer, reason), ('reply', None))
        row, = usage.rows(c)
        self.assertEqual((row['id'], row['model']), (identity+'/0', 'normal'))
        self.assertNotIn('service_tier', row)

    def test_a_step_of_a_task_keeps_its_attempts_and_waits_like_a_paused_route(self):
        c = self.capped(self.fixture())
        folder = w.create_job(c, 'small', ['f'], trial=True, task='fixture', packet_text='offline')
        compare = lambda *a: dict(state='different', percentage=50, diagnostics='fixture')
        with patch.object(h, 'make_opener', return_value=Opener(busy({'x-should-retry': 'false'}))):
            result = chat.run_chat(c, 'small', 'direct', folder, compare)
        self.assertEqual((result['status'], result['reason'], result['cost']), ('budget', 'HTTP 429: Flex is busy', 0))
        metadata = w.read_job(folder)
        self.assertEqual((metadata['status'], metadata['runs'], metadata['results']), ('budget', [], {}))
        self.assertNotIn('chat_pending', metadata)
        self.assertEqual(usage.rows(c), [])
        self.assertIsNone(usage.budget_reason(c, 'direct'))
        # Once the pause has run out, the step has all its attempts.
        self.unpause(c)
        sender = Opener(*(Response(served('flex', ANSWER)) for _ in range(3)))
        with patch.object(h, 'make_opener', return_value=sender):
            result = chat.run_chat(c, 'small', 'direct', folder, compare)
        self.assertEqual(result['status'], 'failed')
        metadata = w.read_job(folder)
        self.assertEqual([r['status'] for r in metadata['runs']], ['completed']*3)
        self.assertEqual(sorted(metadata['results']), ['f/1', 'f/2', 'f/3'])
        self.assertEqual(len(usage.rows(c)), 3)

    def test_a_connection_which_never_opened_before_the_refusals_uses_up_nothing_either(self):
        c = self.capped(self.fixture())
        folder = w.create_job(c, 'small', ['f'], trial=True, task='fixture', packet_text='offline')
        compare = lambda *a: dict(state='different', percentage=50, diagnostics='fixture')
        sender = Opener(unsent(), busy({'x-should-retry': 'false'}))
        with patch.object(h, 'make_opener', return_value=sender), patch.object(h.time, 'sleep'):
            result = chat.run_chat(c, 'small', 'direct', folder, compare)
        self.assertEqual((result['status'], result['sends'], result['cost']), ('budget', 2, 0))
        metadata = w.read_job(folder)
        self.assertEqual((metadata['status'], metadata['runs'], usage.rows(c)), ('budget', [], []))
        self.unpause(c)
        c.data['run'].update(http_only=True, parallel_jobs=12, class_jobs=2, class_budget=1)
        c.data['tiers']['design'] = dict(models=['direct'], attempts=1, batch=1)
        c.validate()
        auto_supervise._configure(c)
        service = auto_class_work.Service(c, 2, 'direct')
        folder = auto_class_work._path(c, 'jobs/family-test')
        sender = Opener(unsent(), busy({'x-should-retry': 'false'}))
        with patch.object(h.time, 'sleep'):
            result, reason = auto_class_work._request(service.config, folder, 'direct', 'text', .1, opener=sender)
        self.assertEqual((reason, result['cost'], list(folder.iterdir()), usage.rows(c)),
                         ('design response limited', 0, [], []))

    def test_a_job_outside_a_task_passes_to_the_next_entry_of_its_tier(self):
        c = self.fixture()
        self.entry(c, 'normal')
        c.data['tiers']['small']['models'] = ['direct', 'normal']
        sender = Opener(busy({'x-should-retry': 'false'}), Response(completion(ANSWER)))
        with patch.object(h, 'make_opener', return_value=sender):
            folder, record = w.dispatch(c, 'small', ['f'], lambda *a: '100% exact\n', trial=True)
        self.assertEqual((record['status'], record['model']), ('completed', 'normal'))
        self.assertEqual([r['model'] for r in w.read_job(folder)['runs']], ['normal'])
        row, = usage.rows(c)
        self.assertEqual(row['model'], 'normal')

    def test_a_class_request_is_asked_again(self):
        c = self.capped(self.fixture())
        c.data['run'].update(http_only=True, parallel_jobs=12, class_jobs=2, class_budget=1)
        c.data['tiers']['design'] = dict(models=['direct'], attempts=1, batch=1)
        c.validate()
        auto_supervise._configure(c)
        service = auto_class_work.Service(c, 2, 'direct')
        folder = auto_class_work._path(c, 'jobs/family-test')
        sender = Opener(busy({'x-should-retry': 'false'}), Response(served('flex', 'answer')))
        result, reason = auto_class_work._request(service.config, folder, 'direct', 'text', .1, opener=sender)
        self.assertEqual((reason, result['cost']), ('design response limited', 0))
        self.assertEqual((list(folder.iterdir()), usage.rows(c)), ([], []))
        self.unpause(c)
        result, reason = auto_class_work._request(service.config, folder, 'direct', 'text', .1, opener=sender)
        self.assertEqual((reason, result['answer']), (None, 'answer'))
        row, = usage.rows(c)
        self.assertEqual((row['service_tier'], row['service_tier_served']), ('flex', 'flex'))
        self.assertAlmostEqual(row['cost'], COST*.5)


class Round(test_bulk_batch.BatchCase):
    """A bulk round over open connections of two entries with the tier."""

    def setUp(self):
        super().setUp()
        for models in (self.config.data['models'], self.config.local['models']):
            for entry in models.values():
                for key in ('batch', 'batch_price', 'cache', 'headers'):
                    entry.pop(key)
                entry.update(protocol='chat-completions', service_tier='flex', service_tier_price=.5)
        self.config.validate()

    def round(self, *responses):
        with patch.object(h, 'make_opener', return_value=Opener(*responses)), patch.object(h, 'wait_before'), \
                patch.object(h, 'jitter', return_value=.5):
            return self.advance()

    def test_a_round_which_the_tier_refuses_costs_nothing_uses_no_attempt_and_waits(self):
        result = self.round(*(busy() for _ in range(4*h.MAX_TIER_SENDS)))
        self.assertEqual((result['status'], result['jobs'], result['accepted'], result['reason']),
                         ('waiting', 0, 0, 'response limited'))
        self.assertEqual((self.history(), usage.rows(self.config), self.folders()), ({}, [], []))
        self.assertEqual((self.spending()['cost'], self.spending()['unknown_cost_requests']), (0, 0))
        self.assertIn('direct', w.scheduling(self.config)['pauses'])
        # When the pauses have run out, the same jobs are asked again, at the reduced price.
        data = w.scheduling(self.config)
        data['pauses'].clear()
        w.atomic_json(w.schedule_path(self.config), data)
        result = self.round(*(Response(served('flex', test_bulk_batch.EDIT)) for _ in range(4)))
        self.assertEqual((result['status'], result['jobs'], result['accepted']), ('progress', 4, 4))
        rows = usage.rows(self.config)
        self.assertEqual({(r['service_tier'], r['service_tier_served']) for r in rows}, {('flex', 'flex')})
        self.assertAlmostEqual(self.spending()['cost'], 4*COST*.5)
