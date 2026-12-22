"""Direct requests use injected openers; only the explicit loopback test binds a socket."""
import copy
import io
import json
import os
import re
import socket
import ssl
import threading
import time
from contextlib import redirect_stdout
from datetime import datetime, timezone
from email.utils import format_datetime
from http.server import BaseHTTPRequestHandler, HTTPServer
from unittest.mock import patch
from urllib.error import HTTPError, URLError

from recon import chat, http_chat as h, usage, workers as w
from recon.config import Config, ReconError
from recon.lifetime import CommandInterrupted
from support import RootCase


class Response(io.BytesIO):
    def __init__(self, body, status=200, headers=None):
        super().__init__(body if isinstance(body, bytes) else json.dumps(body).encode())
        self.code, self.headers = status, headers or {}


class Opener:
    def __init__(self, *responses):
        self.responses, self.calls = list(responses), []

    def open(self, req, timeout):
        self.calls.append((req, timeout))
        item = self.responses.pop(0)
        if isinstance(item, BaseException):
            raise item
        return item(req) if callable(item) else item


def completion(answer='ready', stop='stop', counts=True):
    result = dict(choices=[dict(message=dict(content=answer), finish_reason=stop)])
    if counts:
        result['usage'] = dict(prompt_tokens=100, completion_tokens=20,
                               prompt_tokens_details=dict(cached_tokens=30))
    return result


def messages(answer='ready', stop='end_turn'):
    return dict(content=[dict(type='text', text=answer), dict(type='other'), dict(type='text', text='!')],
                stop_reason=stop, usage=dict(input_tokens=100, output_tokens=20,
                cache_read_input_tokens=30, cache_creation_input_tokens=10))


class HttpTests(RootCase):
    def fixture(self, protocol='chat-completions'):
        c = Config(self.root)
        settings = dict(kind='chat', transport='http', protocol=protocol,
                        endpoint='https://service.invalid', key='fixture-key', key_env='FIXTURE_KEY',
                        model='fixture-model', enabled=True, time_limit=20, max_output_tokens=1000,
                        price_input=2., price_output=6., price_cached=.5)
        if protocol == 'messages':
            settings.update(headers={h.PROTOCOLS[protocol]['version']: '2000-01-01'}, cache=True)
        c.data['models'] = {'direct': settings}
        c.local['models'] = {'direct': copy.deepcopy(settings)}
        c.data['tiers'] = {'small': dict(models=['direct'], attempts=3, batch=8)}
        self.secret = 'invented-credential-value'
        (self.root/'keys.local.toml').write_text('[keys]\nfixture-key='+json.dumps(self.secret)+'\n')
        c.validate()
        return c

    def send(self, c, opener):
        return h.send(c, 'direct', 'fixed rules\n', 'function packet', opener=opener)[0]

    def test_http_only_covers_fallback_and_design(self):
        c = self.fixture()
        c.data['run']['http_only'] = True
        c.data['models']['agent'] = dict(kind='command', enabled=True, time_limit=60,
                                        argv=['worker', '{job}', '{prompt}'], efforts=['deep'])
        c.data['tiers']['design'] = dict(models=['direct'], attempts=1, batch=1)
        c.validate()
        self.assertEqual(w.resolved(c, 'direct', self.root), [])
        for name in ('small', 'design'):
            with self.subTest(tier=name), patch.dict(c.data['tiers'][name], models=['direct', 'agent']):
                with self.assertRaisesRegex(ReconError, 'http_only'):
                    c.validate()

    def assert_no_secret_files(self):
        for base in ('state', 'cache', 'results'):
            for path in (self.root/base).rglob('*'):
                if path.is_file():
                    self.assertTrue(self.secret.encode() not in path.read_bytes(), 'credential leaked into generated file')

    def test_completion_exact_request_answer_and_accounting(self):
        c = self.fixture()
        c.data['models']['direct'].update(effort='low', temperature=.25)
        sender = Opener(Response(completion()))
        result = self.send(c, sender)
        req, timeout = sender.calls[0]
        self.assertEqual(req.full_url, 'https://service.invalid/v1/chat/completions')
        self.assertEqual(req.method, 'POST')
        self.assertTrue(req.get_header('Authorization') == 'Bearer '+self.secret, 'incorrect authentication header')
        self.assertEqual(req.get_header('Content-type'), 'application/json')
        self.assertEqual(json.loads(req.data), dict(model='fixture-model', messages=[
            dict(role='system', content='fixed rules\n'), dict(role='user', content='function packet')],
            max_completion_tokens=1000, reasoning_effort='low', temperature=.25))
        self.assertTrue(0 < timeout <= 20)
        self.assertEqual((result['status'], result['answer'], result['tokens']), ('completed', 'ready', 120))
        self.assertEqual((result['input_tokens'], result['output_tokens'], result['cached_tokens']), (100, 20, 30))
        self.assertAlmostEqual(result['cost'], (70*2+30*.5+20*6)/1e6)
        self.assertEqual(result['request_headers']['Authorization'], 'Bearer [REDACTED]')
        self.assertTrue(self.secret not in json.dumps(result), 'credential leaked into result')

    def test_messages_exact_request_cache_counts_and_optional_fields(self):
        c = self.fixture('messages')
        settings = c.data['models']['direct']
        settings['effort'] = 'low'
        sender = Opener(Response(messages()))
        result = self.send(c, sender)
        req = sender.calls[0][0]
        self.assertEqual(req.full_url, 'https://service.invalid/v1/messages')
        self.assertTrue(req.get_header('X-api-key') == self.secret, 'incorrect authentication header')
        self.assertEqual(req.get_header(h.PROTOCOLS['messages']['version'].capitalize()), '2000-01-01')
        self.assertEqual(json.loads(req.data), dict(model='fixture-model', max_tokens=1000,
            system=[dict(type='text', text='fixed rules\n', cache_control=dict(type='ephemeral'))],
            messages=[dict(role='user', content='function packet')], output_config=dict(effort='low')))
        self.assertEqual((result['answer'], result['input_tokens'], result['cached_tokens'], result['cache_write_tokens'], result['tokens']),
                         ('ready!', 140, 30, 10, 160))
        self.assertAlmostEqual(result['cost'], (110*2+30*.5+20*6)/1e6)
        settings.pop('effort'); settings['cache'] = False
        body = h.payload(settings, 'rules', 'packet')
        self.assertEqual(body['system'], 'rules')
        self.assertNotIn('output_config', body)
        self.assertNotIn('temperature', body)

    def test_https_url_validation_and_no_redirects_verified_tls(self):
        c = self.fixture()
        settings = c.data['models']['direct']
        for endpoint in ['http://service.invalid', 'ftp://localhost', 'https://user:pass@service.invalid',
                         'https://service.invalid/other', 'https://service.invalid?key=value',
                         'https://service.invalid/#fragment', 'https://service.invalid:0']:
            settings['endpoint'] = endpoint
            with self.subTest(endpoint=endpoint), self.assertRaisesRegex(ReconError, 'HTTPS'):
                c.validate()
        for endpoint in ['http://127.0.0.1:1234', 'http://[::1]:1234', 'http://localhost:1234',
                         'https://service.invalid/v1/chat/completions']:
            settings['endpoint'] = endpoint
            c.validate()
        opener = h.make_opener()
        self.assertIsNone(h.NoRedirect().redirect_request(None, None, 302, '', {}, 'https://other.invalid'))
        handlers = [x for x in opener.handlers if isinstance(x, h.request.HTTPSHandler)]
        self.assertEqual(handlers[0]._context.verify_mode, ssl.CERT_REQUIRED)
        self.assertTrue(handlers[0]._context.check_hostname)
        sender = Opener(Response(b'changed', 302, {'Location': 'https://other.invalid'}))
        self.assertEqual(self.send(c, sender)['http_status'], 302)
        self.assertEqual(len(sender.calls), 1)

    def test_key_file_precedence_environment_missing_and_malformed_redaction(self):
        c = self.fixture()
        with patch.dict(os.environ, {'FIXTURE_KEY': 'environment-value'}):
            self.assertTrue(h.credentials(c, c.data['models']['direct'])[0] == self.secret, 'file precedence failed')
            (self.root/'keys.local.toml').write_text('[keys]\n')
            self.assertTrue(h.credentials(c, c.data['models']['direct'])[0] == 'environment-value', 'environment fallback failed')
        with patch.dict(os.environ, {}, clear=True):
            with self.assertRaisesRegex(ReconError, 'fixture-key.*keys.local.toml'):
                w.resolved(c, 'direct', self.root)
        (self.root/'keys.local.toml').write_text('[keys]\nx="'+self.secret+'" bad')
        with self.assertRaises(ReconError) as caught:
            w.resolved(c, 'direct', self.root)
        self.assertTrue(self.secret not in str(caught.exception), 'parser leaked credential')
        self.assertTrue(caught.exception.__suppress_context__)

    def test_strict_http_configuration_and_local_prices(self):
        c = self.fixture()
        original = copy.deepcopy(c.data['models']['direct'])
        for field, value in [('protocol', 'other'), ('max_output_tokens', 0), ('max_output_tokens', True),
                             ('temperature', -1), ('temperature', float('nan')), ('headers', {'Authorization': 'bad'}),
                             ('headers', {'Other': 'bad\nvalue'}), ('cache', True), ('price_input', -1),
                             ('price_output', 5), ('effort', 1), ('key_env', '')]:
            c.data['models']['direct'] = dict(original, **{field: value})
            with self.subTest(field=field), self.assertRaises(ReconError):
                c.validate()
        c.data['models']['direct'] = original
        c.data['keys'] = {'bad': self.secret}
        with self.assertRaisesRegex(ReconError, 'keys.local.toml'):
            c.validate()
        del c.data['keys']
        for value in (-1, True, '1', float('inf')):
            c.data['spending']['daily_limits'] = {'fixture-key': value}
            with self.assertRaises(ReconError):
                c.validate()
        c = self.fixture('messages')
        for field in ('headers', 'max_output_tokens'):
            saved = c.data['models']['direct'].pop(field)
            with self.assertRaises(ReconError):
                c.validate()
            c.data['models']['direct'][field] = saved

    def test_limit_statuses_pause_retry_after_and_reset(self):
        for protocol, status in [('chat-completions', 429), ('messages', 429), ('messages', 529)]:
            c = self.fixture(protocol)
            (self.root/'state/workers.json').unlink(missing_ok=True)
            sender = Opener(Response({'error': {'message': 'busy'}}, status, {'Retry-After': '180'}))
            result = self.send(c, sender)
            self.assertEqual(result['status'], 'limited')
            self.assertEqual(len(sender.calls), 1)
            self.assertEqual(w.scheduling(c)['pauses']['direct']['seconds'], 180)
            with self.assertRaisesRegex(ReconError, 'paused'):
                self.send(c, Opener())
            data = w.scheduling(c); data['pauses']['direct']['until'] = 0
            w.atomic_json(w.schedule_path(c), data)
            self.send(c, Opener(Response(completion() if protocol == 'chat-completions' else messages())))
            self.assertNotIn('direct', w.scheduling(c)['pauses'])
        self.assertEqual(h.retry_after('9999999999'), 86400)
        self.assertIsNone(h.retry_after('invalid'))
        self.assertIsNone(h.retry_after('nan'))
        date = format_datetime(datetime.fromtimestamp(time.time()+300, timezone.utc))
        self.assertTrue(295 <= h.retry_after(date) <= 300)
        w.pause(c, 'direct'); w.pause(c, 'direct')
        self.assertEqual(w.scheduling(c)['pauses']['direct']['seconds'], 120)

    def test_transient_retries_growing_waits_and_time_limit(self):
        c = self.fixture()
        sender = Opener(Response(b'busy', 500), URLError(self.secret), Response(completion()))
        with patch.object(h.time, 'sleep') as sleep:
            result = self.send(c, sender)
        self.assertEqual(result['status'], 'completed')
        self.assertNotIn('error_class', result)
        self.assertEqual([call.args[0] for call in sleep.call_args_list], [1, 2])
        sender = Opener(*(Response(b'busy', 503) for _ in range(3)))
        with patch.object(h.time, 'sleep'):
            result = self.send(c, sender)
        self.assertEqual((result['status'], result['http_status'], len(sender.calls)), ('failed', 503, 3))
        c.data['models']['direct']['time_limit'] = 1
        sender = Opener(TimeoutError(self.secret))
        with patch.object(h.time, 'sleep') as sleep:
            result = self.send(c, sender)
        sleep.assert_not_called()
        self.assertEqual(result['error_class'], 'network')
        self.assertTrue(self.secret not in json.dumps(result), 'network diagnostic leaked credential')
        with self.assertRaises(TimeoutError):
            h.read_response(Response(b'x'), 100, time.monotonic()-1)

    def test_a_connection_which_never_opened_costs_nothing_and_is_retried(self):
        c = self.fixture()
        sender = Opener(*(URLError(h.NotSent('gaierror')) for _ in range(3)))
        with patch.object(h.time, 'sleep') as sleep:
            result = self.send(c, sender)
        self.assertEqual((result['status'], result['cost'], result['tokens'], result['sends']), ('failed', 0, 0, 3))
        self.assertNotIn('delivery_uncertain', result)
        self.assertEqual(sleep.call_count, 2)
        # An earlier attempt whose response was lost keeps the whole request uncertain.
        sender = Opener(URLError('reset'), URLError(h.NotSent('gaierror')), URLError(h.NotSent('gaierror')))
        with patch.object(h.time, 'sleep'):
            result = self.send(c, sender)
        self.assertIsNone(result['cost'])
        self.assertTrue(result['delivery_uncertain'])

    def test_the_real_opener_tells_a_refused_connection_from_a_lost_response(self):
        with patch.object(h.HTTPSConnection, 'connect', side_effect=ConnectionRefusedError()) as connect, \
                patch.object(h.time, 'sleep'):
            with self.assertRaises(URLError) as raised:
                h.make_opener().open('https://service.invalid/', timeout=60)
        self.assertEqual(connect.call_count, h.MAX_CONNECTS)
        self.assertIsInstance(raised.exception.reason, h.NotSent)
        self.assertEqual(str(raised.exception.reason), 'ConnectionRefusedError')

    def test_a_stalled_setup_is_repeated_and_leaves_the_whole_time_for_the_answer(self):
        limits, outcomes = [], [TimeoutError(), ConnectionResetError(), None]
        connection = h._Connection('service.invalid', timeout=300)

        def connect(self):
            limits.append(self.timeout)
            if error := outcomes.pop(0):
                raise error
            self.sock = socket.socket()
        self.addCleanup(connection.close)
        with patch.object(h.HTTPSConnection, 'connect', connect), patch.object(h.time, 'sleep'):
            connection.connect()
        self.assertEqual(limits, [h.CONNECT_SECONDS]*3)
        self.assertGreater(connection.sock.gettimeout(), 290)
        # A request never waits longer for its connection than its own time limit allows.
        connection = h._Connection('service.invalid', timeout=2)
        with patch.object(h.HTTPSConnection, 'connect', side_effect=TimeoutError()) as tried, self.assertRaises(h.NotSent):
            connection.connect()
        self.assertEqual(tried.call_count, 1)

    def test_the_answer_arrives_after_a_repeated_setup(self):
        received = []

        class Answering(BaseHTTPRequestHandler):
            def do_POST(self):
                received.append(self.rfile.read(int(self.headers['Content-Length'])))
                self.send_response(200)
                self.send_header('Content-Length', '6')
                self.end_headers()
                self.wfile.write(b'answer')

            def log_message(self, *_):
                pass
        server = HTTPServer(('127.0.0.1', 0), Answering)
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        self.addCleanup(server.server_close)
        self.addCleanup(server.shutdown)
        outcomes = [TimeoutError(), 'slow', None]
        clock = [0.0]

        def connect(self):
            outcome = outcomes.pop(0)
            if isinstance(outcome, OSError):
                raise outcome
            self.sock = socket.create_connection(('127.0.0.1', server.server_port), 5)
            clock[0] += h.SLOW_CONNECT_SECONDS+1 if outcome == 'slow' else 0
        with patch.object(h.HTTPSConnection, 'connect', connect), patch.object(h.time, 'sleep'), \
                patch.object(h.time, 'monotonic', lambda: clock[0]):
            with h.make_opener().open(h.request.Request('https://service.invalid/', b'question'), timeout=60) as reply:
                self.assertEqual(reply.read(), b'answer')
        self.assertEqual((received, outcomes), ([b'question'], []))

    def test_nothing_is_sent_over_a_connection_that_opened_slowly(self):
        clock, sockets = [0.0], []
        slow = [h.SLOW_CONNECT_SECONDS+1, .1]

        def connect(self):
            clock[0] += slow.pop(0) if slow else h.SLOW_CONNECT_SECONDS+1
            self.sock = socket.socket()
            sockets.append(self.sock)
        with patch.object(h.HTTPSConnection, 'connect', connect), patch.object(h.time, 'sleep') as wait, \
                patch.object(h.time, 'monotonic', lambda: clock[0]):
            connection = h._Connection('service.invalid', timeout=300)
            self.addCleanup(connection.close)
            connection.connect()
            self.assertEqual([s.fileno() == -1 for s in sockets], [True, False])
            wait.assert_called_once_with(h.CONNECT_WAIT_SECONDS)
            # A line that stays slow ends without a request.
            connection.close()
            sockets.clear()
            with self.assertRaises(h.NotSent):
                connection.connect()
            self.assertEqual([s.fileno() for s in sockets], [-1]*h.MAX_CONNECTS)

    def test_a_model_can_be_kept_on_one_network_interface(self):
        server = HTTPServer(('127.0.0.1', 0), BaseHTTPRequestHandler)
        self.addCleanup(server.server_close)
        loopback = next(n for _, n in socket.if_nameindex() if n in ('lo', 'lo0'))
        with h._through(loopback)(('127.0.0.1', server.server_port), 5) as sock:
            self.assertEqual(sock.getpeername()[1], server.server_port)
        # Without that interface nothing is sent. The default route is no substitute.
        with patch.object(h.time, 'sleep'), self.assertRaises(URLError) as raised:
            h.make_opener('absent0').open(f'https://127.0.0.1:{server.server_port}/', timeout=60)
        self.assertIsInstance(raised.exception.reason, h.NotSent)

        c = self.fixture()
        for value, local in (('en0', 'en0'), ('en 0', 'en 0'), ('', ''), (7, 7), ('en0', None)):
            c.data['models']['direct']['interface'] = value
            c.local['models']['direct']['interface'] = local
            if (value, local) == ('en0', 'en0'):
                c.validate()
                with patch.object(h, 'make_opener', return_value=Opener(Response(completion()))) as opener:
                    self.assertEqual(self.send(c, None)['status'], 'completed')
                opener.assert_called_once_with('en0')
            else:
                with self.assertRaisesRegex(ReconError, 'interface'):
                    c.validate()

    def test_a_waiting_connection_sends_keepalive_probes(self):
        class Waiting(BaseHTTPRequestHandler):
            pass
        server = HTTPServer(('127.0.0.1', 0), Waiting)
        self.addCleanup(server.server_close)
        connection = h._Connection('127.0.0.1', server.server_port)
        self.addCleanup(connection.close)
        with patch.object(h.HTTPSConnection, 'connect', lambda self: setattr(
                self, 'sock', socket.create_connection((self.host, self.port)))):
            connection.connect()
        self.assertTrue(connection.sock.getsockopt(socket.SOL_SOCKET, socket.SO_KEEPALIVE))
        self.assertEqual(connection.sock.getsockopt(socket.IPPROTO_TCP, socket.TCP_KEEPINTVL), h.KEEPALIVE_SECONDS)

    def test_a_lost_response_counts_at_its_maximum_only_for_a_listed_key(self):
        for listed in (False, True):
            c = self.fixture()
            c.data['spending'] = dict(daily_limits={'fixture-key': 5.}, lost_at_maximum=['fixture-key'] if listed else [])
            c.local['spending'] = copy.deepcopy(c.data['spending'])
            c.validate()
            slot = usage.Request(parallel=False)
            slot.reserved_cost = .25
            with patch.object(usage, 'budget_reason', return_value=None):
                result = h.send(c, 'direct', 'rules', 'packet', opener=Opener(URLError('reset')), slot=slot)[0]
            self.assertEqual(result['cost'], .25 if listed else None)
            self.assertEqual(bool(result.get('delivery_uncertain')), not listed)
            self.assertEqual(slot.outcome['cost'], result['cost'])
            self.assertEqual(result.get('cost_basis'), 'maximum, delivery unknown' if listed else None)

    def test_lost_cost_policy_is_local_and_needs_a_positive_cap(self):
        for data, local in ((['fixture-key'], []), (['other'], ['other'])):
            c = self.fixture()
            c.data['spending'] = dict(daily_limits={'fixture-key': 5.}, lost_at_maximum=data)
            c.local['spending'] = dict(lost_at_maximum=local)
            with self.assertRaisesRegex(ReconError, 'lost_at_maximum'):
                c.validate()

    def test_client_errors_are_not_retried_and_all_written_state_is_redacted(self):
        c = self.fixture()
        body = json.dumps({'error': {'type': 'bad_request', 'message': 'echo '+self.secret}}).encode()
        error = HTTPError('https://service.invalid', 400, self.secret, {}, io.BytesIO(body))
        sender = Opener(error)
        folder = w.create_job(c, 'small', ['f'], trial=True)
        with patch.object(h, 'make_opener', return_value=sender):
            result = w.run(c, 'small', 'direct', folder, lambda *a: self.fail('unusable response parsed'))
        self.assertEqual((result['error_class'], result['service_error'], result['http_status']), ('http', 'bad_request', 400))
        self.assertIn('[REDACTED]', result['reason'])
        self.assertEqual(len(sender.calls), 1)
        metadata = w.read_job(folder)
        self.assertEqual(len(metadata['results']), 1)
        self.assertEqual(len(usage.rows(c)), 1)
        self.assert_no_secret_files()
        sender = Opener(Response(b'x'*100000, 401))
        result = self.send(c, sender)
        self.assertEqual(result['http_status'], 401)
        self.assertLess(len(result['reason']), h.MAX_ERROR_BYTES+100)

    def test_truncation_records_usage_consumes_attempt_without_parse_and_resumes(self):
        for protocol, data in [('chat-completions', completion('## F1\n```cpp\nbody\n```\n', 'length')),
                               ('messages', messages('## F1\n```cpp\nbody\n```\n', 'max_tokens'))]:
            c = self.fixture(protocol)
            folder = w.create_job(c, 'small', ['f'], trial=True)
            with patch.object(h, 'make_opener', return_value=Opener(Response(data))), patch.object(chat, 'parse', side_effect=AssertionError('truncation parsed')):
                result = w.run(c, 'small', 'direct', folder)
            self.assertEqual(result['status'], 'truncated')
            self.assertNotIn('answer', result)
            self.assertIsNotNone(result['cost'])
            self.assertEqual(len(w.read_job(folder)['results']), 1)
            good = completion('## F1\n```cpp\nbody\n```\n')
            if protocol == 'messages':
                good = messages('## F1\n```cpp\nbody\n```\n')
            with patch.object(h, 'make_opener', return_value=Opener(Response(good))):
                result = w.run(c, 'small', 'direct', folder, lambda *a: '100% exact\n')
            self.assertEqual(result['status'], 'completed')
            self.assertEqual(len(w.read_job(folder)['results']), 2)

    def test_protocol_trial_feedback_prefix_counts_and_status(self):
        c = self.fixture()
        calls = []
        def reply(req):
            body = json.loads(req.data)
            calls.append(body)
            labels = re.findall(r'^## (F[0-9]+)$', body['messages'][1]['content'], re.M)
            answer = ''.join('## '+label+'\n```cpp\nvoid body() {}\n```\n' for label in labels)
            return Response(completion(answer))
        with patch.object(h, 'make_opener', return_value=Opener(reply, reply)):
            result = w.trial(c, 'small', 'direct', 2)
        self.assertEqual((result['status'], result['runs'], result['compare_calls'], result['tokens']), ('completed', 2, 4, 240))
        self.assertEqual(calls[0]['messages'][0], calls[1]['messages'][0])
        self.assertIn('Last candidate:', calls[1]['messages'][1]['content'])
        stats = w.worker_status(c)
        self.assertEqual(stats['usage']['direct']['input_tokens'], 200)
        self.assertAlmostEqual(stats['spending']['keys']['fixture-key']['cost'], 2*(70*2+30*.5+20*6)/1e6)
        self.assert_no_secret_files()

    def test_daily_limit_shared_by_key_stops_cleanly_and_next_day_resumes(self):
        c = self.fixture()
        c.data['spending']['daily_limits'] = {'fixture-key': .000001}
        folder = w.create_job(c, 'small', ['f'], trial=True)
        sender = Opener(Response(completion('## F1\n```cpp\nbody\n```\n')))
        with patch.object(h, 'make_opener', return_value=sender):
            result = w.run(c, 'small', 'direct', folder, lambda *a: '50% near\n')
        self.assertEqual(result['status'], 'budget')
        self.assertEqual(len(sender.calls), 1)
        self.assertEqual(len(w.read_job(folder)['results']), 1)
        c.data['models']['other'] = dict(c.data['models']['direct'])
        self.assertIsNotNone(usage.budget_reason(c, 'other'))
        with patch.object(h, 'make_opener', side_effect=AssertionError('budget bypassed')):
            self.assertEqual(h.check(c, 'direct')['status'], 'budget')
        # Day changes are UTC, independent of local time and of model entry name.
        with patch.object(usage.time, 'time', return_value=time.time()+86400):
            self.assertIsNone(usage.budget_reason(c, 'direct'))
            with patch.object(h, 'make_opener', return_value=Opener(Response(completion('## F1\n```cpp\nbody\n```\n')))):
                result = w.run(c, 'small', 'direct', folder, lambda *a: '100% exact\n')
        self.assertEqual(result['status'], 'completed')

    def test_pending_paid_answer_counts_for_other_jobs_before_usage_publication(self):
        c = self.fixture()
        c.data['spending']['daily_limits'] = {'fixture-key': .000001}
        folder = w.create_job(c, 'small', ['f'], trial=True)
        with patch.object(h, 'make_opener', return_value=Opener(Response(completion('## F1\n```cpp\nbody\n```\n')))):
            with self.assertRaises(CommandInterrupted):
                w.run(c, 'small', 'direct', folder, lambda *a: (_ for _ in ()).throw(CommandInterrupted()))
        self.assertEqual(usage.rows(c), [])
        self.assertIsNotNone(usage.budget_reason(c, 'direct'))
        with patch.object(h, 'make_opener', side_effect=AssertionError('paid answer bypassed budget')):
            self.assertEqual(h.check(c, 'direct')['status'], 'budget')
            # Finishing pending comparison is free and remains allowed at the limit.
            result = w.run(c, 'small', 'direct', folder, lambda *a: '100% exact\n')
        self.assertEqual(result['status'], 'completed')
        self.assertEqual(len(usage.rows(c)), 1)
        self.assertAlmostEqual(usage.spending(c)['keys']['fixture-key']['cost'], .000275)

    def test_no_usage_or_interrupted_probe_cannot_bypass_capped_key(self):
        c = self.fixture()
        c.data['spending']['daily_limits'] = {'fixture-key': 1}
        h.check(c, 'direct', opener=Opener(Response(completion(counts=False))))
        self.assertIn('unknown', usage.budget_reason(c, 'direct'))
        with patch.object(h, 'make_opener', side_effect=AssertionError('unknown cost bypassed budget')):
            self.assertEqual(h.check(c, 'direct')['status'], 'budget')

    def test_successful_answer_redaction_and_zero_budget_without_sending(self):
        c = self.fixture()
        folder = w.create_job(c, 'small', ['f'], trial=True)
        answer = '## F1\n```cpp\nvoid body() { /* '+self.secret+' */ }\n```\n'
        def compare(function, candidate):
            self.assertTrue(self.secret not in candidate.read_text(), 'credential leaked into candidate')
            return '100% exact\n'
        with patch.object(h, 'make_opener', return_value=Opener(Response(completion(answer)))):
            self.assertEqual(w.run(c, 'small', 'direct', folder, compare)['status'], 'completed')
        self.assert_no_secret_files()
        c.data['spending']['daily_limits'] = {'fixture-key': 0}
        with patch.object(h, 'make_opener', side_effect=AssertionError('zero budget sent request')):
            self.assertEqual(h.check(c, 'direct')['status'], 'budget')

    def test_length_stop_with_no_text_keeps_counts_and_read_failure_is_redacted(self):
        from http.client import BadStatusLine
        c = self.fixture()
        result = self.send(c, Opener(Response(completion(None, 'length'))))
        self.assertEqual((result['status'], result['tokens']), ('truncated', 120))
        sender = Opener(*(BadStatusLine(self.secret) for _ in range(3)))
        with patch.object(h.time, 'sleep'):
            result = self.send(c, sender)
        self.assertEqual(result['error_class'], 'network')
        self.assertTrue(self.secret not in json.dumps(result), 'HTTP parser leaked credential')
        sender = Opener(RuntimeError(self.secret))
        result = self.send(c, sender)
        self.assertEqual(result['error_class'], 'transport')
        self.assertTrue(self.secret not in json.dumps(result), 'transport exception leaked credential')

    def test_real_packet_trial_sends_indexed_functions_without_dummy_rules(self):
        from match_fixtures import Writer
        from recon import disasm
        c = self.fixture()
        writer = Writer(2)
        section = writer.section('.text', b'\xc3\xc3', flags=6, address=0x1000)
        writer.symbol('first', 0x1000, 1, section=section)
        writer.symbol('second', 0x1001, 1, section=section)
        (self.root/'original').write_bytes(writer.build())
        c.data['originals'] = {'fixture': str(self.root)}
        c.data['programs'] = {'a': dict(root='fixture', file='original', step=1)}
        def kit(config, name, work, command, original):
            if command[-1] == '/original/program':
                (work/'objdump.txt').write_text('Disassembly of section .text:\n1000: c3 ret\n1001: c3 ret\n')
            else:
                (work/'demangled').write_text((work/'names').read_text())
        with patch.object(disasm, 'container_call', kit):
            disasm.export(c, 'a', identity_fn=lambda *_: {'image': 'fixture', 'rootfs': 'fixture'})
        requests = []
        def reply(req):
            body = json.loads(req.data)
            requests.append(body)
            return Response(completion('## F1\n```cpp\nbody\n```\n## F2\n```cpp\nbody\n```\n'))
        with patch.object(h, 'make_opener', return_value=Opener(reply, reply)):
            result = w.trial(c, 'small', 'direct', 2, real_packets=True)
        self.assertEqual((result['status'], result['compare_calls']), ('completed', 4))
        self.assertNotIn('placeholder', requests[0]['messages'][0]['content'])
        self.assertIn('ret', requests[0]['messages'][1]['content'])
        self.assertFalse((self.root/'results').exists())

    def test_model_check_cli_bounded_answer_cost_and_usage(self):
        c = self.fixture()
        c.data['models']['direct']['enabled'] = False
        from recon.__main__ import main
        sender = Opener(Response(completion('ready '+self.secret+'x'*1000)))
        with patch('recon.__main__.Config', return_value=c), patch.object(h, 'make_opener', return_value=sender), redirect_stdout(io.StringIO()) as out:
            self.assertEqual(main(['model', 'check', 'direct']), 0)
        report = json.loads(out.getvalue())
        self.assertTrue(report['reached'])
        self.assertLessEqual(len(report['answer'].encode()), 512)
        self.assertEqual(report['tokens'], 120)
        self.assertIsNotNone(report['cost'])
        self.assertTrue(self.secret not in out.getvalue(), 'check output leaked credential')
        self.assertIn('answer with the word ready', json.loads(sender.calls[0][0].data)['messages'][1]['content'])
        before = (self.root/'state/usage.jsonl').read_bytes()
        path = next((self.root/'state/model-checks').glob('*/check.json'))
        usage.record_usage(c, path.parent, json.loads(path.read_text()))
        self.assertEqual((self.root/'state/usage.jsonl').read_bytes(), before)
        self.assert_no_secret_files()

    def test_unknown_tokens_invalid_response_oversize_and_interruption(self):
        c = self.fixture()
        result = self.send(c, Opener(Response(completion(counts=False))))
        self.assertIsNone(result['tokens']); self.assertIsNone(result['cost'])
        for data in [b'not json', {}, completion(answer=[]), dict(completion(), usage={'prompt_tokens': -1})]:
            self.assertEqual(self.send(c, Opener(Response(data)))['error_class'], 'response')
        c.data['chat']['answer_bytes'] = 1
        self.assertEqual(self.send(c, Opener(Response(completion())))['status'], 'failed')
        result, interrupted = h.send(c, 'direct', '', '', opener=Opener(CommandInterrupted()))
        self.assertEqual(result['status'], 'interrupted')
        self.assertIsInstance(interrupted, CommandInterrupted)

    def test_loopback_http_on_ephemeral_port_and_redirect_not_followed(self):
        c = self.fixture()
        seen = []
        class Handler(BaseHTTPRequestHandler):
            def do_POST(self):
                seen.append((self.path, json.loads(self.rfile.read(int(self.headers['Content-Length'])))))
                if getattr(self.server, 'redirect', False):
                    self.send_response(302)
                    self.send_header('Location', '/trap')
                    self.end_headers()
                    return
                body = json.dumps(completion()).encode()
                self.send_response(200)
                self.send_header('Content-Length', str(len(body)))
                self.end_headers()
                self.wfile.write(body)
            def log_message(self, *args):
                pass
        try:
            server = HTTPServer(('127.0.0.1', 0), Handler)
        except OSError:
            self.skipTest('loopback binding unavailable')
        self.addCleanup(server.server_close)
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            c.data['models']['direct']['endpoint'] = f'http://127.0.0.1:{server.server_port}'
            result = self.send(c, h.make_opener())
            self.assertEqual(result['answer'], 'ready')
            self.assertEqual(seen[0][0], '/v1/chat/completions')
            server.redirect = True
            self.assertEqual(self.send(c, h.make_opener())['http_status'], 302)
            self.assertEqual(len(seen), 2)
        finally:
            server.shutdown(); thread.join(timeout=5)
