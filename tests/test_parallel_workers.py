"""Concurrent request and comparison boundaries with offline, injected replies."""
from concurrent.futures import ThreadPoolExecutor
import csv
import threading
from unittest.mock import patch
from urllib.error import URLError

from recon import http_chat, usage, workers
from recon.config import ReconError
from support import RootCase
import test_http_chat
from test_http_chat import Opener, Response, completion


ANSWER = '## F1\n```cpp\n{ return 3; }\n```\n'


def exact(*args):
    return '100% exact\n'


class ParallelWorkers(RootCase):
    def setUp(self):
        super().setUp()
        self.config = config = test_http_chat.HttpTests.fixture(self)
        config.data['spending']['provider_managed'] = ['fixture-key']
        config.data['run']['http_only'] = True
        config.automatic_cancelled = threading.Event()
        config.automatic_models = {'direct'}
        self.jobs = [workers.create_job(config, 'small', [f'f{i}'], trial=True) for i in range(3)]

    def worker(self, index, compare=exact):
        return workers.run(self.config, 'small', 'direct', self.jobs[index], compare)

    def test_requests_overlap_and_comparisons_keep_private_area(self):
        arrival, compare = threading.Barrier(3, timeout=10), threading.Barrier(3, timeout=10)
        area = self.root/'state/compare/abandoned'
        area.mkdir(parents=True)

        def send(_):
            arrival.wait()
            return Response(completion(ANSWER))

        def judge(name, path):
            compare.wait()
            workers.clean_compare_temporaries(self.config)
            self.assertEqual(path.read_text(), '{ return 3; }\n')
            return exact()

        sender = Opener(send, send, send)
        with patch.object(http_chat, 'make_opener', return_value=sender), ThreadPoolExecutor(3) as executor:
            futures = [executor.submit(self.worker, i, judge) for i in range(3)]
            self.assertEqual([f.result()['status'] for f in futures], ['completed']*3)
            # A concurrent replay cannot append the same usage row twice.
            for future in [executor.submit(usage.record_usage, self.config, folder, workers.read_job(folder))
                           for folder in self.jobs*2]:
                future.result()
        self.assertFalse(list(area.parent.iterdir()))
        self.assertEqual(len(sender.calls), 3)
        self.assertEqual(len(usage.rows(self.config)), 3)
        self.assertEqual(usage.summary(self.config)['direct']['tokens'], 360)
        spent = usage.spending(self.config)['keys']['fixture-key']
        self.assertAlmostEqual(spent['cost'], 3*.000275)
        self.assertEqual(spent['unknown_cost_requests'], 0)
        with (self.root/'state/attempts.csv').open() as stream:
            self.assertEqual({r['function'] for r in csv.DictReader(stream)}, {'f0', 'f1', 'f2'})

    def test_unknown_result_blocks_even_during_receipt_write(self):
        arrived, release = threading.Event(), threading.Event()
        write = workers.atomic_json

        def delayed(path, value):
            if path.parent.name == 'answers':
                arrived.set()
                release.wait(10)
            write(path, value)

        sender = Opener(Response(completion(ANSWER, counts=False)))
        with (patch.object(workers, 'atomic_json', side_effect=delayed),
              patch.object(http_chat, 'make_opener', return_value=sender), ThreadPoolExecutor(1) as executor):
            first = executor.submit(self.worker, 0)
            try:
                self.assertTrue(arrived.wait(10))
                self.assertEqual(self.worker(1)['status'], 'budget')
            finally:
                release.set()
            self.assertEqual(first.result()['status'], 'completed')
        self.assertEqual(len(sender.calls), 1)
        self.assertIn('unknown', usage.budget_reason(self.config, 'direct'))

    def test_network_loss_blocks_an_already_waiting_retry(self):
        failed, resume = threading.Event(), threading.Event()

        def backoff(seconds):
            failed.set()
            resume.wait(10)

        sender = Opener(Response(b'unavailable', 503), URLError('offline'))
        with (patch.object(http_chat.time, 'sleep', side_effect=backoff),
              patch.object(http_chat, 'make_opener', return_value=sender), ThreadPoolExecutor(1) as executor):
            first = executor.submit(self.worker, 0)
            try:
                self.assertTrue(failed.wait(10))
                self.assertTrue(self.worker(1)['delivery_uncertain'])
            finally:
                resume.set()
            self.assertEqual(first.result()['status'], 'budget')
            self.assertEqual(self.worker(2)['status'], 'budget')
        self.assertEqual(len(sender.calls), 2)

    def test_abandoned_running_manifest_is_not_active(self):
        sender = Opener(SystemExit())
        with patch.object(http_chat, 'make_opener', return_value=sender):
            with self.assertRaises(SystemExit):
                self.worker(0)
            self.assertEqual(self.worker(1)['status'], 'budget')
            self.assertEqual(self.worker(0)['status'], 'budget')
        self.assertEqual(len(sender.calls), 1)
        self.assertTrue(usage.rows(self.config)[0]['delivery_uncertain'])

    def test_cancel_before_open_rolls_back_reservation_but_keeps_job(self):
        sender = Opener(Response(completion(ANSWER)))

        def cancel():
            self.config.automatic_cancelled.set()
            return sender

        with patch.object(http_chat, 'make_opener', side_effect=cancel):
            self.assertEqual(self.worker(0)['reason'], 'worker interrupted')
        self.assertFalse(sender.calls)
        self.assertEqual(usage.rows(self.config), [])
        job = workers.read_job(self.jobs[0])
        self.assertFalse(job['runs'])
        self.assertNotIn('chat_pending', job)
        self.config.automatic_cancelled.clear()
        with patch.object(http_chat, 'make_opener', return_value=sender):
            self.assertEqual(self.worker(0)['status'], 'completed')

    def test_cancel_does_not_discard_answer_or_send_next_attempt(self):
        def answer(_):
            self.config.automatic_cancelled.set()
            return Response(completion(ANSWER))

        sender = Opener(answer)
        with patch.object(http_chat, 'make_opener', return_value=sender):
            result = self.worker(0, lambda *a: '45% near\n')
        self.assertEqual((result['status'], result['reason']), ('budget', 'worker interrupted'))
        self.assertIn('f0/1', workers.read_job(self.jobs[0])['results'])
        self.assertEqual(len(sender.calls), 1)
        self.assertEqual(usage.rows(self.config)[0]['tokens'], 120)

    def test_active_comparison_reserves_usage_capacity(self):
        entered, release = threading.Event(), threading.Event()

        def wait(*args):
            entered.set()
            release.wait(10)
            return exact()

        first = self.jobs[0]
        reserve = usage.check_capacity(self.config, first, workers.read_job(first), 'direct', ['f0'])
        sender = Opener(Response(completion(ANSWER)))
        with (patch.object(usage, 'MAX_USAGE_BYTES', reserve+1),
              patch.object(http_chat, 'make_opener', return_value=sender), ThreadPoolExecutor(1) as executor):
            pending = executor.submit(self.worker, 0, wait)
            try:
                self.assertTrue(entered.wait(10))
                with self.assertRaisesRegex(ReconError, 'state cap'):
                    self.worker(1)
            finally:
                release.set()
            self.assertEqual(pending.result()['status'], 'completed')
        self.assertEqual(len(sender.calls), 1)

    def test_routing_updates_share_one_schedule(self):
        self.config.data['tiers']['small']['models'] = ['first', 'second', 'third']
        with ThreadPoolExecutor(3) as executor:
            choices = list(executor.map(lambda _: workers.choose(self.config, 'small'), range(9)))
            list(executor.map(lambda model: workers.pause(self.config, model), choices))
        self.assertEqual([choices.count(name) for name in ('first', 'second', 'third')], [3, 3, 3])
        schedule = workers.scheduling(self.config)
        self.assertEqual(schedule['cursors'], {'small': 0})
        self.assertEqual({k: v['count'] for k, v in schedule['pauses'].items()},
                         {'first': 3, 'second': 3, 'third': 3})

    def test_peer_success_cannot_erase_rate_limit_or_shorten_retry_after(self):
        entered, release = threading.Event(), threading.Event()

        def slow(_):
            entered.set()
            release.wait(10)
            return Response(completion(ANSWER))

        sender = Opener(slow, Response(b'', 429, {'Retry-After': '180'}))
        with patch.object(http_chat, 'make_opener', return_value=sender), ThreadPoolExecutor(1) as executor:
            first = executor.submit(self.worker, 0)
            try:
                self.assertTrue(entered.wait(10))
                self.assertEqual(self.worker(1)['status'], 'limited')
            finally:
                release.set()
            self.assertEqual(first.result()['status'], 'completed')
        pause = workers.scheduling(self.config)['pauses']['direct']
        self.assertEqual(pause['seconds'], 180)
        workers.pause(self.config, 'direct')
        later = workers.scheduling(self.config)['pauses']['direct']
        self.assertGreaterEqual(later['until'], pause['until'])
        self.assertEqual(later['count'], 2)

    def test_cap_does_not_ignore_running_request_and_saved_route_is_guarded(self):
        self.config.data['spending'] = {'daily_limits': {'fixture-key': 1}}
        del self.config.automatic_cancelled
        entered, release = threading.Event(), threading.Event()

        def wait(_):
            entered.set()
            release.wait(10)
            return Response(completion(ANSWER))

        sender = Opener(wait)
        with patch.object(http_chat, 'make_opener', return_value=sender), ThreadPoolExecutor(1) as executor:
            first = executor.submit(self.worker, 0)
            try:
                self.assertTrue(entered.wait(10))
                self.assertEqual(self.worker(1)['status'], 'budget')
                self.config.automatic_cancelled = threading.Event()
                self.config.automatic_models.clear()
                with self.assertRaisesRegex(ReconError, 'provider-managed'):
                    workers.validate_run(self.config, 'small', 'direct', self.jobs[0])
                with self.assertRaisesRegex(ReconError, 'provider-managed'):
                    self.worker(2)
            finally:
                release.set()
            self.assertEqual(first.result()['status'], 'completed')
        self.assertEqual(len(sender.calls), 1)
