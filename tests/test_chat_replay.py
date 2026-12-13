"""Engine replay with offline replies. No live service or compiler is exercised."""
import json
from unittest.mock import patch
from urllib.error import URLError

from recon import chat, http_chat, usage, workers as w
from recon.config import ReconError
from support import RootCase
from test_http_chat import Opener, Response, completion
import test_chat
import test_http_chat


class ChatReplay(RootCase):
    fixture = test_http_chat.HttpTests.fixture
    fixture_config = test_chat.ChatTests.fixture_config
    answer = '## F1\n```cpp\n{ return 3; }\n```\n'

    def job(self):
        c = self.fixture()
        c.data['spending']['daily_limits'] = {'fixture-key': 1}
        return c, w.create_job(c, 'small', ['f'], trial=True)

    def test_crash_before_parse_keeps_redacted_answer_and_cost(self):
        c, folder = self.job()
        sender = Opener(Response(completion(self.answer+self.secret)))
        with patch.object(http_chat, 'make_opener', return_value=sender), \
                patch.object(chat, 'parse', side_effect=SystemExit), self.assertRaises(SystemExit):
            w.run(c, 'small', 'direct', folder)
        self.assertFalse(usage.rows(c))
        self.assertAlmostEqual(usage.spending(c)['keys']['fixture-key']['cost'], .000275)
        pending = w.read_job(folder)['chat_pending']
        self.assertNotIn(self.secret, chat.receipt_path(c, pending).read_text())
        # A saved response needs no usable remote account or provider pause reset.
        (self.root/'keys.local.toml').unlink()
        w.pause(c, 'direct')
        with patch.object(http_chat, 'make_opener', side_effect=AssertionError('resent')):
            result = w.run(c, 'small', 'direct', folder, lambda *a: '100% exact\n')
        self.assertEqual(result['status'], 'completed')
        self.assertEqual(len(sender.calls), 1)
        self.assertEqual(len(usage.rows(c)), 1)
        self.assertEqual(usage.rows(c)[0]['tokens'], 120)
        self.assertEqual((folder/'try/f/1/candidate.cpp').read_text(), '{ return 3; }\n')

    def test_receipt_rename_precedes_manifest_update(self):
        c, folder = self.job()
        sender = Opener(Response(completion(self.answer)))
        save = w.atomic_json
        def stop(path, value):
            save(path, value)
            if path.parent.name == 'answers':
                raise SystemExit()
        with patch.object(http_chat, 'make_opener', return_value=sender), \
                patch.object(w, 'atomic_json', side_effect=stop), self.assertRaises(SystemExit):
            w.run(c, 'small', 'direct', folder)
        self.assertEqual(w.read_job(folder)['runs'][0]['status'], 'running')
        with patch.object(http_chat, 'make_opener', side_effect=AssertionError('resent')):
            result = w.run(c, 'small', 'direct', folder, lambda *a: '100% exact\n')
        self.assertEqual(result['status'], 'completed')
        self.assertEqual(len(usage.rows(c)), 1)
        self.assertAlmostEqual(usage.rows(c)[0]['cost'], .000275)

    def test_command_answer_survives_stop_before_private_directory_cleanup(self):
        c = test_chat.ChatTests.fixture(self)
        folder = w.create_job(c, 'small', ['f'], trial=True)
        with patch.object(chat, 'sweep_request', side_effect=SystemExit), self.assertRaises(SystemExit):
            w.run(c, 'small', 'first', folder)
        self.assertEqual(len(chat.request_leftovers(c)), 1)
        with patch.object(chat, 'command', side_effect=AssertionError('resent')):
            result = w.run(c, 'small', 'first', folder, lambda *a: '100% exact\n')
        self.assertEqual(result['status'], 'completed')
        self.assertFalse(chat.request_leftovers(c))
        self.assertEqual(len(usage.rows(c)), 1)
        self.assertEqual(usage.rows(c)[0]['tokens'], 1234)
        self.assertEqual((folder/'try/f/1/candidate.cpp').read_text(), 'void body() {}\n')

    def test_modified_receipt_cannot_replace_answer(self):
        c, folder = self.job()
        with patch.object(http_chat, 'make_opener', return_value=Opener(Response(completion(self.answer)))), \
                patch.object(chat, 'parse', side_effect=SystemExit), self.assertRaises(SystemExit):
            w.run(c, 'small', 'direct', folder)
        path = chat.receipt_path(c, w.read_job(folder)['chat_pending'])
        saved = json.loads(path.read_text())
        w.atomic_json(path, dict(saved, answer='changed'))
        with self.assertRaisesRegex(ReconError, 'changed answer receipt'):
            w.run(c, 'small', 'direct', folder, lambda *a: self.fail('compared changed answer'))

    def test_unreceived_request_records_uncertainty_and_stops_capped_key(self):
        c, folder = self.job()
        sender = Opener(SystemExit())
        with patch.object(http_chat, 'make_opener', return_value=sender), self.assertRaises(SystemExit):
            w.run(c, 'small', 'direct', folder)
        with patch.object(http_chat, 'make_opener', side_effect=AssertionError('resent')):
            result = w.run(c, 'small', 'direct', folder)
        self.assertEqual(result['status'], 'budget')
        self.assertTrue(usage.rows(c)[0]['delivery_uncertain'])
        self.assertIsNone(usage.rows(c)[0]['tokens'])
        spent = usage.spending(c)['keys']['fixture-key']
        self.assertIsNone(spent['cost'])
        self.assertEqual(spent['unknown_cost_requests'], 1)
        self.assertEqual(w.read_job(folder)['results'], {})

    def test_pilot_replay_cannot_renew_interrupted_request_allowance(self):
        c = self.fixture()
        c.data['spending']['daily_limits'] = {'fixture-key': 1}
        c.data['tiers']['small']['attempts'] = 1
        folder = w.create_job(c, 'small', ['f'], trial=True, task='fixture', packet_text='offline')
        sender = Opener(SystemExit())
        with patch.object(http_chat, 'make_opener', return_value=sender), self.assertRaises(SystemExit):
            chat.run_chat(c, 'small', 'direct', folder, None)
        with patch.object(http_chat, 'make_opener', side_effect=AssertionError('resent')):
            result = chat.run_chat(c, 'small', 'direct', folder, None)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['reason'], 'request budget exhausted')
        self.assertTrue(usage.rows(c)[0]['pilot'])
        self.assertEqual(len(usage.rows(c)), 1)

    def test_network_failure_does_not_create_source_mismatch_or_resend_capped_request(self):
        c, folder = self.job()
        sender = Opener(URLError('offline'))
        with patch.object(http_chat, 'make_opener', return_value=sender):
            result = w.run(c, 'small', 'direct', folder, lambda *a: self.fail('no answer'))
        self.assertEqual(result['error_class'], 'network')
        self.assertEqual(len(sender.calls), 1)
        self.assertEqual(w.read_job(folder)['results'], {})
        self.assertTrue(usage.rows(c)[0]['delivery_uncertain'])

    def test_header_request_never_enters_compile_loop(self):
        c = self.fixture()
        folder = w.create_job(c, 'small', ['f', 'g'], trial=True)
        answer = self.answer+'## F2\n```header\nstruct Y; needed for the parameter type\n```\n'
        sender = Opener(Response(completion(answer)))
        calls = []
        def judge(function, path):
            calls.append(function)
            return '100% exact\n'
        with patch.object(http_chat, 'make_opener', return_value=sender):
            result = w.run(c, 'small', 'direct', folder, judge)
        self.assertEqual(calls, ['f'])
        self.assertEqual(result['reason'], 'header change requested')
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(len(sender.calls), 1)
        data = w.read_job(folder)
        self.assertIn('struct Y;', data['runs'][0]['header_requests']['g'])
        self.assertEqual(usage.rows(c)[0]['exact_functions'], 1)
        self.assertFalse((folder/'try/g').exists())

    def test_retry_keeps_packet_and_best_measured_attempt(self):
        c = self.fixture()
        packet = 'int sum(int*, int)\nadd %edx,%eax\n'
        with patch('recon.packets.find', return_value=dict(text=packet)):
            folder = w.create_job(c, 'small', ['f'], trial=True, real_packets=True)
        metadata = w.read_job(folder)
        metadata['handoff'] = 'earlier tier diagnostics'
        for number, state, percentage in [(1, 'different', 80), (2, 'different', 25), (3, 'unverified', 100)]:
            key = 'f/'+str(number)
            path = folder/'try'/key
            path.mkdir(parents=True)
            (path/'candidate.cpp').write_text('candidate '+str(number))
            metadata['results'][key] = dict(evidence=dict(state=state, percentage=percentage),
                                            verdict='difference '+str(number))
        request = chat.compose(c, folder, metadata, ['f'])
        for text in (packet, 'candidate 1', 'difference 1', metadata['handoff']):
            self.assertIn(text, request)
        self.assertNotIn('candidate 2', request)
        self.assertNotIn('candidate 3', request)

    def test_pilot_configuration_requires_budget_and_resolved_values(self):
        c = self.fixture()
        for limit in (None, 0):
            if limit is not None:
                c.data['spending']['daily_limits'] = {'fixture-key': limit}
            with self.assertRaisesRegex(ReconError, 'daily spending limit'):
                usage.require_budget(c, 'direct')
        c.data['spending']['daily_limits'] = {'fixture-key': 1}
        usage.require_budget(c, 'direct')
        with patch.dict(c.data['models']['direct'], {'max_output_tokens': None}), \
                self.assertRaisesRegex(ReconError, 'max_output_tokens'):
            usage.require_budget(c, 'direct')
        with patch.dict(c.local['models']['direct'], {'model': 'replace-with-id'}), \
                self.assertRaisesRegex(ReconError, 'model id'):
            usage.require_budget(c, 'direct')
        with patch.dict(c.local['models']['direct'], dict(price_input=0, price_output=0, price_cached=0)), \
                self.assertRaisesRegex(ReconError, 'prices'):
            usage.require_budget(c, 'direct')
