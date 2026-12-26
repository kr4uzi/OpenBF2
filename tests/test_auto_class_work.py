"""The class lane shares the normal receipts, cutoff and holds, without writing source."""
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime
import json
from threading import Event
from unittest.mock import patch

from recon import auto_class_work as work, auto_supervise, http_chat, usage
from recon.config import ReconError
from support import RootCase
import test_http_chat as http


def sample():
    return dict(name='example::Test', methods=[dict(symbols=['3:1'])], slots=[], linked=True, header='Test.h',
                fields=[], derived=[], bases=[], missing=[], extra=[])


class Design(RootCase):
    def setUp(self):
        super().setUp()
        config = self.config = http.HttpTests.fixture(self)
        config.data['run'].update(http_only=True, parallel_jobs=12, class_jobs=2, class_budget=1)
        config.data['tiers']['design'] = dict(models=['direct'], attempts=1, batch=1)
        config.data['spending'] = dict(daily_limits={'fixture-key': 1.0})
        config.validate()
        auto_supervise._configure(config)
        self.assertEqual(config.parallel_jobs, 12)
        self.folder = work._path(config, 'jobs/family-test')
        self.service = work.Service(config, 2, 'direct')
        self.opener = http.Opener(http.Response(http.completion()))
        self.text = 'design observations'

    def send(self, suffix='', hold=.7):
        folder = self.folder.with_name(self.folder.name+suffix)
        return work._request(self.service.config, folder, 'direct', self.text, hold, opener=self.opener)

    def test_dependency_share_stays_inside_the_key_limit_and_accounts_for_pending_holds(self):
        debit = dict(limit=150, cost=40, reserved_cost=5)
        self.assertEqual(work._allowance(15, 0, debit, 14), 15)
        self.assertAlmostEqual(work._allowance(15, 15, debit, 14), 30.6)
        self.assertEqual(work._allowance(15, 15, dict(debit, unknown_cost_requests=1), 14), 15)
        self.assertEqual(work._allowance(15, 15, dict(debit, cost=150), 14), 15)
        self.config.data['run']['dependency_share_percent'] = 15
        with self.assertRaisesRegex(ReconError, 'dependency_share_percent'):
            self.config.validate()
        self.config.local.setdefault('run', {})['dependency_share_percent'] = 15
        self.config.validate()

    def test_only_a_measured_uncovered_dependency_can_borrow(self):
        from recon.util import digest
        functions = [dict(symbol='3:'+str(i), state='different', covered=False, blocker=b)
                     for i, b in enumerate(('type', 'dispatch', 'dependency', 'body', 'type'), 1)]
        functions[1]['context'] = dict(position=0)
        functions[2]['covered'] = True
        functions[4]['state'] = 'exact'
        ledger = dict(program_sha256='p', units={'3:1':dict(measured=True, checkpoint='c', functions=functions)})
        ledger['checksum'] = digest(ledger)
        self.service.demand = work._demand(ledger, 'p')
        self.assertEqual(self.service.demand, {'3:1'})
        self.assertFalse(work._demand(ledger, 'q'))
        self.assertFalse(work._demand(dict(ledger, changed=True), 'p'))
        from hashlib import sha256
        self.service.consumers = {'3:1': {'Test.h': sha256(b'draft').hexdigest()}}
        self.assertTrue(self.service._targeted(sample(), dict(headers={'Test.h':'draft'})))
        self.assertFalse(self.service._targeted(sample(), dict(headers={'Test.h':'different'})))
        self.assertFalse(self.service._targeted(sample(), dict(headers={})))

    def test_midnight_preserves_class_reservation_and_review_budget_after_restart(self):
        config = self.config
        config.data['spending']['daily_limits']['fixture-key'] = 2
        for settings in (config.local, config.data):
            settings.setdefault('spending', {})['cumulative_since'] = {'fixture-key': '2000-01-01'}
        config.validate()
        midnight = datetime.fromisoformat('2000-01-02T00:00:00Z').timestamp()

        def reply(req):
            now.return_value = midnight
            held = usage.spending(config)['keys']['fixture-key']
            self.assertEqual(held['reserved_cost'], .7)
            self.assertIn('cannot cover', usage.budget_reason(config, 'direct', reserve=1.5))
            return http.Response(http.completion())

        self.opener = http.Opener(reply)
        with patch.object(usage.time, 'time', return_value=midnight-1) as now:
            result, reason = self.send()
            self.assertIsNone(reason)
            self.assertEqual(usage.rows(config)[0]['day'], '2000-01-01')
            self.assertEqual(usage.spending(config)['keys']['fixture-key']['cost'], result['cost'])
            # A new request fits the shared key cap, but exceeds the remaining class allowance.
            with work.service(config), ThreadPoolExecutor(1) as pool, \
                    patch.object(usage, 'request_bound', return_value=1), patch.object(work, '_request') as request:
                status = config.class_service._review(pool, iter([(sample(), {}, self.folder.with_name('family-new'))]))
                request.assert_not_called()
                self.assertIn('budget', status)

    def test_concurrent_class_reserve_prevents_overcommit(self):
        entered, finish = Event(), Event()

        def reply(req):
            entered.set()
            self.assertTrue(finish.wait(10))
            return http.Response(http.completion())

        self.opener = http.Opener(reply)
        with ThreadPoolExecutor(2) as pool:
            pending = pool.submit(self.send)
            try:
                self.assertTrue(entered.wait(10))
                self.assertIn('cannot cover', self.send('-next')[1])
                self.assertIn('cannot cover', usage.budget_reason(self.config, 'direct', reserve=.5))
            finally:
                finish.set()
            result, reason = pending.result()
        self.assertIsNone(reason)
        self.assertEqual(len(self.opener.calls), 1)
        row, = usage.rows(self.config)
        self.assertEqual((row['tier'], row['functions'], row['cost']), ('design', [], result['cost']))
        self.assertEqual(usage.spending(self.config)['keys']['fixture-key']['unknown_cost_requests'], 0)
        self.assertFalse((self.root/'src').exists() and any((self.root/'src').iterdir()))

    def test_paid_reply_survives_restart_without_resend_or_double_charge(self):
        with patch.object(work, '_record', side_effect=OSError):
            with self.assertRaises(OSError):
                self.send()
        self.assertIn('unknown', usage.budget_reason(self.config, 'direct'))
        with work.service(self.config):
            self.assertIsNone(usage.budget_reason(self.config, 'direct'))
        work._recover(self.config)
        self.assertEqual(len(usage.rows(self.config)), 1)
        self.assertIsNone(usage.budget_reason(self.config, 'direct'))
        with self.assertRaisesRegex(ReconError, 'repeated'):
            self.send()
        self.assertEqual(len(self.opener.calls), 1)

    def test_bad_route_creates_no_pending_debit(self):
        self.config.data['models']['direct']['enabled'] = False
        with self.assertRaisesRegex(ReconError, 'disabled'):
            self.send()
        self.assertFalse(self.folder.exists())
        self.assertFalse(self.opener.calls)

    def test_lost_delivery_blocks_new_design_and_function_charges(self):
        self.opener = http.Opener(TimeoutError())
        result, reason = self.send()
        self.assertTrue(result['delivery_uncertain'])
        self.assertIn('failed', reason)
        self.assertIn('unknown', self.send('-next')[1])
        self.assertIn('unknown', usage.budget_reason(self.config, 'direct'))
        self.assertEqual(len(self.opener.calls), 1)

    def test_cutoff_pause_and_design_budget_prevent_new_sends(self):
        self.config.data['spending']['stop_at'] = {'fixture-key':'2000-01-01T00:00:00+00:00'}
        self.assertIn('cutoff', self.send()[1])
        self.config.data['spending'].pop('stop_at')
        self.service.cancel.set()
        self.assertIn('interrupted', self.send()[1])
        self.service.cancel.clear()
        self.config.data['run']['class_budget'] = 0
        with ThreadPoolExecutor(2) as pool:
            self.assertIn('budget', self.service._review(pool, iter([(sample(), {}, self.folder)])))
        self.assertFalse(self.opener.calls)
        self.assertFalse(self.folder.exists())

    def test_no_advisory_job_before_enablement_or_after_shutdown(self):
        with work.service(self.config):
            self.assertIsNone(self.config.class_service.thread)
        self.assertTrue(self.config.class_service.cancel.is_set())
        self.config.automatic_models = frozenset()
        with self.assertRaisesRegex(ReconError, 'capped parallel'):
            with work.service(self.config):
                self.fail('no fallback to unguarded spending')

    def test_idle_service_only_waits_for_enabled_dependency_work(self):
        from unittest.mock import Mock
        service = self.service
        service.thread = Mock()
        service.thread.is_alive.return_value = True
        self.assertEqual(service.wait_for_offer(), {})
        service.thread.join.assert_not_called()
        service.config.data['run']['dependency_share_percent'] = 15
        self.assertEqual(service.wait_for_offer(seconds=0), {})
        service.thread.join.assert_not_called()
        def deliver(seconds):
            service.offers['3:1'] = ('Test.h', 'old', 'new')
        service.thread.join.side_effect = deliver
        self.assertIn('3:1', service.wait_for_offer())
        service.thread.join.assert_called_once()

    def test_advisory_result_is_scoped_to_the_declaring_class(self):
        packet = dict(target='example::Test', classes=[dict(name='example::Test')], headers={})
        note = dict(layout=[dict(**{'class':'example::Test'}, claim='word read', evidence='offset 4')],
                    returns=[], gaps=[], edits=[], declarations=[])
        reply = dict(answer=json.dumps(note))
        self.assertTrue(self.service._parse(sample(), packet, self.folder, reply))
        self.assertIn('word read', self.service.hints(dict(symbol='3:1')))
        self.assertEqual(self.service.hints(dict(symbol='3:2')), '')
        self.assertTrue((self.folder/'proposal.json').is_file())
        self.assertFalse(self.service._parse(sample(), packet, self.folder, dict(answer='invalid')))

    def test_relevant_classes_and_direct_relatives_first(self):
        other = dict(sample(), name='example::Other', methods=[dict(symbols=['3:2'])], missing=['test'])
        target = dict(sample(), bases=[dict(name='example::Other')])
        first, second = work._ranked([other, target], {'3:1'})
        self.assertEqual(first, [target, other])
        self.assertEqual(second, [other])
