"""Bulk requests as an uploaded file of lines for one model, against an offline service which keeps its own state."""
import email
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import math
import threading
import time
from types import SimpleNamespace
from unittest.mock import patch
from urllib.error import URLError
from urllib.parse import parse_qs, urlsplit

from recon import bulk_batch, bulk_work, http_batch, http_chat, usage, workers
from recon.config import ReconError
from recon.lifetime import CommandInterrupted
import test_bulk_batch
import test_http_chat
from test_bulk_batch import EDIT, HOST, Planner
from test_http_chat import Opener, Response, completion

PATH = '/v1/chat/completions'
# One answer at the prices of the fixture and at the price of a batch.
COST = (70*2+30*.5+20*6)/1e6*.5


def answered(text=EDIT, stop='stop'):
    return dict(response=dict(status_code=200, request_id='req_1', body=completion(text, stop)), error=None)


def failed(kind, message='refused', status=400):
    body = dict(error=dict(message=message, type=kind, param=None, code=None))
    return dict(response=dict(status_code=status, request_id='req_1', body=body), error=None)


def unrun(code='batch_expired', message='This request could not be executed before the completion window expired.'):
    return dict(response=None, error=dict(code=code, message=message))


def refusal(code, message, headers=None):
    return Response(dict(error=dict(message=message)), code, headers)


class FileService:
    """The documented part of the endpoints of files and batches. Batches end when a test says so."""

    def __init__(self, host=HOST):
        self.host, self.files, self.batches, self.calls = host, {}, [], []
        # None, or functions called before an upload and before a creation. What one returns or raises takes the
        # place of the reply.
        self.refuse = self.lose = None
        self.outcomes = lambda number, request: answered()  # None: the request has no line
        self.failures = []  # exceptions or replies for the next calls which read
        self.cuts = []  # how many bytes the next downloads of results lose at their end
        self.status, self.page = 'completed', 100  # how batches end, and the most batches of one page
        self.reason = 'bad line'  # why a batch failed its check

    def add(self, ids, *, source=None, ended=False, created=None):
        batch = dict(id=f'batch_{len(self.batches)}', ids=list(ids), source=source,
                     status=self.status if ended else 'in_progress', created=time.time() if created is None else created)
        self.batches.insert(0, batch)
        return batch

    def end(self):
        for batch in self.batches:
            if batch['status'] == 'in_progress':
                batch['status'] = self.status

    def rows(self, batch):
        """The lines of the file of the answers and those of the file of the other results."""
        answers, others = [], []
        for number, name in enumerate(batch['ids']):
            outcome = self.outcomes(number, name)
            if outcome is not None:
                ran = (outcome['response'] or {}).get('status_code') == 200
                (answers if ran else others).append(json.dumps(dict(id=f'batch_req_{number}', custom_id=name, **outcome)))
        return answers, others

    def describe(self, batch):
        status = batch['status']
        answers, others = self.rows(batch) if status in ('completed', 'expired', 'cancelled') else ([], [])
        files = {key: f'file-{kind}-{batch["id"]}' if rows else None
                 for key, kind, rows in (('output_file_id', 'out', answers), ('error_file_id', 'err', others))}
        errors = dict(object='list', data=[dict(code='invalid_request', message=self.reason, line=1, param=None)])
        total = 0 if status in ('validating', 'failed') else len(batch['ids'])
        return dict(id=batch['id'], object='batch', endpoint=PATH, completion_window='24h', status=status,
                    errors=errors if status == 'failed' else None, input_file_id=batch['source'],
                    created_at=int(batch['created']), metadata=None, **files,
                    request_counts=dict(total=total, completed=len(answers), failed=len(others)))

    def content(self, name):
        kind, _, identity = name.removeprefix('file-').partition('-')
        batch, = (b for b in self.batches if b['id'] == identity)
        # The order is not that of the requests.
        text = ''.join(row+'\n' for row in reversed(self.rows(batch)[kind == 'err'])).encode()
        return text[:len(text)-self.cuts.pop(0)] if self.cuts else text

    def uploaded(self, req):
        """The lines of the file of an upload, which is a form of two fields."""
        form = email.message_from_bytes(b'Content-Type: '+req.get_header('Content-type').encode()+b'\r\n\r\n'+req.data)
        fields = {part.get_param('name', header='content-disposition'): part for part in form.get_payload()}
        if sorted(fields) != ['file', 'purpose'] or fields['purpose'].get_payload(decode=True) != b'batch':
            raise AssertionError('an upload which is not the file of a batch')
        if not fields['file'].get_filename():
            raise AssertionError('an upload without a file name')
        return [json.loads(line) for line in fields['file'].get_payload(decode=True).splitlines()]

    def open(self, req, timeout):
        self.calls.append(req)
        try:
            return self.reply(req, urlsplit(req.full_url))
        except (KeyError, IndexError, ValueError, TypeError, AttributeError) as error:
            # The client would read these as an answer which it cannot use.
            raise AssertionError(f'the service of the test cannot answer {req.method} {req.full_url}: {error!r}') from error

    def reply(self, req, url):
        path = url.path.strip('/').split('/')[1:]
        if req.method == 'POST' and path == ['files']:
            lines = self.uploaded(req)
            if self.refuse and (reply := self.refuse(lines)) is not None:
                return reply
            name = f'file-{len(self.files)}'
            self.files[name] = lines
            return Response(dict(id=name, object='file', bytes=len(req.data), created_at=int(time.time()),
                                 filename='requests.jsonl', purpose='batch'))
        if req.method == 'POST':
            body = json.loads(req.data)
            source, lines = body['input_file_id'], self.files[body['input_file_id']]
            if path != ['batches'] or (body['endpoint'], body['completion_window']) != (PATH, '24h'):
                raise AssertionError(f'not the creation of a batch: {path} {body}')
            ids = [line['custom_id'] for line in lines]
            if self.lose and (reply := self.lose(ids, source)) is not None:
                return reply
            batch = self.add(ids, source=source)
            if len({line['body']['model'] for line in lines}) > 1:
                batch['status'] = 'failed'  # A file holds the requests of one model.
            return Response(self.describe(dict(batch, status='validating')))
        if self.failures:
            failure = self.failures.pop(0)
            if isinstance(failure, Exception):
                raise failure
            return failure
        if path == ['batches']:
            query = parse_qs(url.query)
            start = [b['id'] for b in self.batches].index(query['after'][0])+1 if 'after' in query else 0
            page = self.batches[start:start+min(self.page, int(query['limit'][0]))]
            return Response(dict(object='list', data=[self.describe(b) for b in page],
                                 first_id=page[0]['id'] if page else None, last_id=page[-1]['id'] if page else None,
                                 has_more=start+len(page) < len(self.batches)))
        if path[0] == 'batches':
            batch, = (b for b in self.batches if [b['id']] == path[1:])
            return Response(self.describe(batch))
        if path[0] == 'files' and path[2:] == ['content']:
            return Response(self.content(path[1]))
        raise AssertionError(f'unknown call: {req.method} {req.full_url}')

    def posts(self, kind='batches'):
        return [c for c in self.calls if c.method == 'POST' and urlsplit(c.full_url).path == '/v1/'+kind]


class FileCase(test_bulk_batch.BatchCase):
    # Two entries of one model, which differ in their effort, share a file.
    protocol, extra, deep, service_type = 'chat-completions', {}, dict(effort='high'), FileService

    def uploads(self):
        return len(self.service.posts('files'))

    def creations(self):
        return [json.loads(call.data) for call in self.service.posts()]

    def unavailable(self):
        return [line.partition('not available, ')[2] for line in self.logged if 'not available' in line]


class Rounds(FileCase):
    def test_one_file_and_one_batch_for_all_jobs_of_a_model(self):
        result = self.advance()
        self.assertEqual((result['status'], result['jobs'], result['accepted'], result['gained_bytes']), ('progress', 4, 4, 40))
        (name, lines), = self.service.files.items()
        settings = self.config.data['models']
        bodies = [http_chat.payload(settings['direct'], bulk_work.SYSTEM, 'packet match:uf'+n) for n in '012']
        bodies.append(http_chat.payload(settings['deep'], bulk_work.SYSTEM, 'packet build:b.h'))
        self.assertEqual([{k: v for k, v in line.items() if k != 'custom_id'} for line in lines],
                         [dict(method='POST', url=PATH, body=body) for body in bodies])
        self.assertEqual([body.get('reasoning_effort') for body in bodies], [None, None, None, 'high'])
        self.assertEqual(self.creations(), [dict(input_file_id=name, endpoint=PATH, completion_window='24h')])
        self.assertEqual(self.claims, ['match:uf0', 'match:uf1', 'match:uf2', 'build:b.h'])
        rows = {r['id']: r for r in usage.rows(self.config)}
        self.assertEqual(sorted(rows), sorted(line['custom_id']+'/0' for line in lines))
        for row in rows.values():
            self.assertAlmostEqual(row['cost'], COST)
            self.assertEqual(row['tokens'], 120)
        for line in lines:
            self.assertRegex(line['custom_id'], r'\Abulk-[0-9a-f]{32}\Z')
            data = json.loads((self.root/bulk_work.JOBS/line['custom_id']/'request.json').read_bytes())
            self.assertEqual((data['batch'], data['runs'][0]['status']), ('batch_0', 'completed'))
            self.assertNotIn('chat_pending', data)
        self.assertIsNone(self.record())
        self.assertEqual({call.host for call in self.service.calls}, {'service.invalid'})
        self.assertEqual({call.get_header('Authorization') for call in self.service.calls}, {'Bearer '+self.secret})
        self.assertEqual([(call.method, urlsplit(call.full_url).path) for call in self.service.calls[:3]],
                         [('GET', '/v1/batches'), ('POST', '/v1/files'), ('POST', '/v1/batches')])
        test_http_chat.HttpTests.assert_no_secret_files(self)

    def test_the_record_names_the_file_before_its_batch_can_exist(self):
        seen = []
        self.service.lose = lambda ids, source: seen.append((source, self.record()['source'], self.record()['id']))
        self.assertEqual(self.advance()['jobs'], 4)
        self.assertEqual(seen, [('file-0', 'file-0', None)])

    def test_an_interruption_leaves_the_batch_open_and_the_next_pass_receives_it(self):
        self.on_sleep = self.interrupt
        with self.assertRaises(CommandInterrupted):
            self.advance()
        record = self.record()
        self.assertEqual((record['id'], record['source'], record['ended']), ('batch_0', 'file-0', False))
        self.on_sleep = self.service_ends
        self.assertEqual((self.advance()['jobs'], self.uploads(), len(self.creations())), (4, 1, 1))
        self.assertIsNone(self.record())


class Models(FileCase):
    deep = dict(model='deep-model')

    def test_a_file_holds_the_requests_of_one_model(self):
        self.assertEqual(self.advance()['jobs'], 3)
        for name in Planner.names:
            Planner(self.snapshot).note('match:'+name, 's', 'done', final=True)
        self.assertEqual(self.advance()['jobs'], 1)
        self.assertEqual([{line['body']['model'] for line in lines} for lines in self.service.files.values()],
                         [{'fixture-model'}, {'deep-model'}])
        self.assertEqual([batch['status'] for batch in self.service.batches], ['completed', 'completed'])

    def test_entries_share_a_batch_only_with_the_same_model(self):
        direct, deep = (self.config.data['models'][name] for name in ('direct', 'deep'))
        self.assertEqual(http_batch.route(direct), http_batch.route(dict(deep, model='fixture-model', effort='high')))
        self.assertNotEqual(http_batch.route(direct), http_batch.route(deep))
        self.assertEqual((http_batch.route(direct)[-1], http_batch.route(dict(direct, batch=False))), ('fixture-model', None))


class Outcomes(FileCase):
    def line(self):
        """The size of one line of the file of the answers."""
        return len(json.dumps(dict(id='batch_req_0', custom_id='bulk-'+'0'*32, **answered())))+1

    def test_failed_and_expired_requests_cost_nothing_and_only_an_invalid_one_is_an_attempt(self):
        results = [failed('invalid_request_error', 'prompt '+self.secret), failed('server_error', status=500), unrun(),
                   answered(stop='length')]
        self.service.outcomes = lambda number, name: results[number]
        result = self.advance()
        self.assertEqual((result['status'], result['jobs']), ('measured', 2))
        self.assertIn('response failed', result['reason'])
        self.assertEqual(sorted(r['cost'] for r in usage.rows(self.config))[:3], [0, 0, 0])
        self.assertAlmostEqual(self.spending()['cost'], COST)
        self.assertEqual(self.spending()['unknown_cost_requests'], 0)
        history = self.history()
        self.assertEqual(sorted(history), ['build:b.h', 'match:f0'])
        self.assertIn('rejected this request as invalid: prompt [REDACTED]', history['match:f0'][0]['outcome'])
        self.assertIn('exceeded the output limit', history['build:b.h'][0]['outcome'])
        test_http_chat.HttpTests.assert_no_secret_files(self)

    def test_an_error_common_to_all_requests_stops_the_loop(self):
        self.service.outcomes = lambda number, name: failed('invalid_request_error', 'unknown field')
        result = self.advance()
        self.assertEqual((result['status'], result['reason']), ('unfunded', 'the service rejects every request: unknown field'))
        self.assertEqual({len(v) for v in self.history().values()}, {1})

    def test_only_expired_requests_make_the_supervisor_wait(self):
        self.service.status, self.service.outcomes = 'expired', lambda number, name: unrun()
        result = self.advance()
        self.assertEqual(result['status'], 'waiting')
        self.assertIn('response failed: expired, This request could not be executed', result['reason'])
        self.assertEqual((self.history(), self.record(), self.spending()['cost']), ({}, None, 0))

    def early(self, status, kind, reason):
        """A batch which ended after one answer and which has no line for its other requests."""
        self.service.status = status
        self.service.outcomes = lambda number, name: answered() if number == 1 else None
        result = self.advance()
        self.assertEqual((result['jobs'], result['accepted']), (1, 1))
        self.assertIn(f'response failed: {kind}, {reason}', result['reason'])
        charged, = self.folders()
        self.assertEqual(sorted(r['cost'] for r in usage.rows(self.config))[:3], [0, 0, 0])
        self.assertAlmostEqual(self.spending()['cost'], COST)
        self.assertEqual((self.spending()['unknown_cost_requests'], self.record()), (0, None))
        self.assertLessEqual(set(self.history()), {'match:f1'})

    def test_an_expired_batch_charges_its_answers_and_runs_no_other_request(self):
        self.early('expired', 'expired', 'the batch expired before the request ran')

    def test_a_cancelled_batch_charges_its_answers_and_runs_no_other_request(self):
        self.early('cancelled', 'canceled', 'the batch was cancelled before the request ran')

    def test_a_batch_which_fails_its_check_runs_no_request_and_stops_the_loop(self):
        self.service.status, self.service.reason = 'failed', 'bad line '+self.secret
        result = self.advance()
        self.assertEqual((result['status'], result['reason']),
                         ('unfunded', 'the service refuses batches: invalid_request: bad line [REDACTED]'))
        self.assertEqual((self.folders(), usage.rows(self.config), self.history(), self.record()), ([], [], {}, None))
        self.assertIn('Bulk batch batch_0 refused, invalid_request: bad line [REDACTED]', self.logged)
        test_http_chat.HttpTests.assert_no_secret_files(self)
        self.assertNotIn('reserved_cost', self.spending())

    def test_an_unreadable_paid_answer_follows_the_policy_of_its_key(self):
        broken = answered()
        broken['response']['body'].pop('usage')
        broken['response']['body']['choices'] = None
        self.service.outcomes = lambda number, name: broken if not number else answered()
        self.config.data['spending']['lost_at_maximum'] = ['fixture-key']
        self.assertEqual(self.advance()['jobs'], 3)
        self.assertEqual([r['cost_basis'] for r in usage.rows(self.config) if 'cost_basis' in r], ['maximum, delivery unknown'])
        self.assertEqual(self.history()['match:f0'][0]['outcome'], 'invalid or oversized answer')

    def test_an_incomplete_download_is_repeated_and_keeps_what_arrived(self):
        size = self.line()
        self.service.cuts = [20, size, 3*size]
        self.assertEqual(self.advance()['jobs'], 4)
        self.assertEqual((len(usage.rows(self.config)), self.service.cuts), (4, []))
        self.assertEqual(self.unavailable(), ['invalid or oversized response', 'incomplete results'])

    def test_a_cut_file_of_answers_of_a_batch_which_ended_early_is_read_again(self):
        # Without its last line the file is whole lines, and the other file has a line for every other request.
        self.service.status = 'expired'
        self.service.outcomes = lambda number, name: answered() if number < 2 else unrun()
        self.service.cuts = [self.line()]
        result = self.advance()
        self.assertEqual((result['jobs'], result['accepted'], self.service.cuts), (2, 2, []))
        self.assertAlmostEqual(self.spending()['cost'], 2*COST)
        self.assertEqual(self.unavailable(), ['incomplete results'])


class Delivery(FileCase):
    def lost(self, created, failure=lambda: URLError(ConnectionResetError())):
        def lose(ids, source):
            if created:
                self.service.add(ids, source=source)
            raise failure()
        return lose

    def test_a_lost_creation_is_found_by_its_file(self):
        self.service.add(['x']*4, source='file-9', ended=True, created=time.time()-90000)
        self.service.add(['x']*4, source='file-8', ended=True)
        self.service.add(['x']*4, ended=True)  # of a program which names no file
        states = []

        def lose(ids, source):
            self.service.add(ids, source=source)
            self.service.add(['x']*4, source='file-7', ended=True)  # A newer batch of another program.
            raise URLError(ConnectionResetError())
        self.service.lose = lose

        def on_sleep():
            states.append(self.spending())
            if len(states) == 20:
                self.service.end()
        self.on_sleep = on_sleep
        result = self.advance()
        self.assertEqual((result['jobs'], self.uploads(), len(self.creations())), (4, 1, 1))
        self.assertEqual({(s['unknown_cost_requests'], s['reserved_cost'] > 0) for s in states}, {(0, True)})
        self.assertAlmostEqual(self.spending()['cost'], 4*COST)
        self.assertIn('Bulk batch found again as batch_3', self.logged)

    def test_absence_needs_a_complete_listing_after_the_settle_time(self):
        self.service.lose, seen = self.lost(False), []

        def on_sleep():
            seen.append(self.record())
            if len(seen) == 40:
                self.service.failures = [URLError('down')]
                self.enterContext(patch.object(bulk_batch, 'SETTLE_SECONDS', 0))
        self.on_sleep = on_sleep
        result = self.advance()
        self.assertGreater(sum(record is not None for record in seen), 40+bulk_batch.POLL_SECONDS//2)
        self.assertEqual((result['status'], result['jobs']), ('waiting', 0))
        self.assertIn('never received', result['reason'])
        self.assertEqual((self.folders(), usage.rows(self.config)), ([], []))
        self.assertEqual((self.record(), self.history()), (None, {}))
        self.service.lose, self.on_sleep = None, self.service_ends
        self.assertEqual((self.advance()['jobs'], self.uploads(), len(self.creations())), (4, 2, 2))

    def test_an_upload_which_fails_leaves_nothing_open(self):
        def unsent(lines):
            raise URLError(http_chat.NotSent('gaierror'))

        def reset(lines):
            raise URLError(ConnectionResetError())
        for refuse, uploads, status, reason in (
                (unsent, 3, 'waiting', 'response failed: network: gaierror'),
                (reset, 3, 'waiting', 'response failed: network: URLError'),
                (lambda lines: refusal(503, 'down'), 3, 'waiting', 'response failed: HTTP 503: down'),
                (lambda lines: refusal(408, 'late'), 1, 'waiting', 'response failed: HTTP 408: late'),
                (lambda lines: refusal(400, 'bad '+self.secret), 1, 'unfunded',
                 'the service refuses batches: HTTP 400: bad [REDACTED]'),
                (lambda lines: refusal(429, 'slow', {'Retry-After': '300'}), 1, 'waiting',
                 'response limited: HTTP 429: slow')):
            with self.subTest(reason=reason):
                self.service.refuse, self.service.calls = refuse, []
                result = self.advance()
                self.assertEqual((result['status'], result['reason']), (status, reason))
                self.assertEqual((self.uploads(), self.creations(), self.record()), (uploads, [], None))
                self.assertEqual((self.folders(), usage.rows(self.config)), ([], []))
        self.assertEqual(set(workers.scheduling(self.config)['pauses']), {'direct', 'deep'})
        self.assertEqual(self.advance()['reason'], 'model route paused')
        self.assertEqual((self.history(), self.service.files), ({}, {}))
        self.assertNotIn('reserved_cost', self.spending())

    def test_a_creation_which_was_not_sent_is_tried_again_with_the_same_file(self):
        def lose(ids, source):
            self.service.lose = None
            raise URLError(http_chat.NotSent('gaierror'))
        self.service.lose = lose
        self.assertEqual(self.advance()['jobs'], 4)
        self.assertEqual((self.uploads(), [c['input_file_id'] for c in self.creations()]), (1, ['file-0', 'file-0']))

    def test_a_creation_which_is_refused_costs_nothing(self):
        self.service.lose = lambda ids, source: refusal(400, 'bad')
        result = self.advance()
        self.assertEqual((result['status'], result['reason']), ('unfunded', 'the service refuses batches: HTTP 400: bad'))
        self.assertEqual((self.uploads(), len(self.creations()), self.record()), (1, 1, None))
        self.assertEqual((self.folders(), usage.rows(self.config), self.history()), ([], [], {}))

    def test_nothing_is_uploaded_while_the_service_is_out_of_reach(self):
        self.service.failures = [refusal(401, 'bad key '+self.secret)]
        result = self.advance()
        self.assertEqual((result['status'], result['reason']),
                         ('unfunded', 'the service refuses batches: HTTP 401: bad key [REDACTED]'))
        self.assertEqual((self.uploads(), self.claims, self.folders(), self.record()), (0, [], [], None))

    def test_an_interruption_while_the_file_is_uploaded_leaves_no_batch(self):
        def refuse(lines):
            raise CommandInterrupted()
        self.service.refuse = refuse
        with self.assertRaises(CommandInterrupted):
            self.advance()
        record = self.record()
        self.assertEqual((record['id'], record.get('source'), record['sent'] is None), (None, None, False))
        self.service.refuse, self.service.calls = None, []
        result = self.advance()
        self.assertEqual((result['status'], result['reason']),
                         ('waiting', 'response failed: the service never received the batch'))
        # The record named no file, so no batch can exist and the service is not asked.
        self.assertEqual((self.service.calls, self.record(), self.folders(), usage.rows(self.config)), ([], None, [], []))
        self.assertEqual(self.advance()['jobs'], 4)

    def interrupted(self, created):
        """Interrupt a pass in the creation of its batch. Return the result of the next pass."""
        self.service.lose = self.lost(created, CommandInterrupted)
        with self.assertRaises(CommandInterrupted):
            self.advance()
        self.assertEqual((self.record()['id'], self.record()['source']), (None, 'file-0'))
        self.service.lose = None
        with patch.object(bulk_batch, 'SETTLE_SECONDS', 0):
            return self.advance()

    def test_a_batch_created_before_an_interruption_is_found_by_its_file(self):
        result = self.interrupted(True)
        self.assertEqual((result['jobs'], self.uploads(), len(self.creations())), (4, 1, 1))
        self.assertAlmostEqual(self.spending()['cost'], 4*COST)

    def test_a_file_without_a_batch_after_an_interruption_is_given_up(self):
        result = self.interrupted(False)
        self.assertEqual((result['status'], result['reason']),
                         ('waiting', 'response failed: the service never received the batch'))
        self.assertEqual((self.record(), self.folders(), usage.rows(self.config), self.history()), (None, [], [], {}))


class Listing(FileCase):
    def client(self, *replies):
        return http_batch.FileClient(self.config, 'direct', Opener(*map(Response, replies)) if replies else self.service)

    def queries(self):
        return [urlsplit(call.full_url).query for call in self.service.calls]

    def test_pages_are_followed_in_any_order_of_time(self):
        now = time.time()
        for age in (5, 90000, 1, 3):
            self.service.add(['a'], source='file-0', created=now-age)
        self.service.page = 2
        self.assertEqual(sorted(batch['id'] for batch in self.client().since(now-10)), ['batch_0', 'batch_2', 'batch_3'])
        self.assertEqual(self.queries(), ['limit=100', 'limit=100&after=batch_2'])

    def test_a_listing_from_new_to_old_ends_at_the_first_older_batch(self):
        now = time.time()
        for age in (90000, 50, 40, 30, 20, 10):
            self.service.add(['a'], created=now-age)
        self.service.page = 2
        self.assertEqual([batch['id'] for batch in self.client().since(now-35)], ['batch_5', 'batch_4', 'batch_3'])
        self.assertEqual(self.queries(), ['limit=100', 'limit=100&after=batch_4'])

    def test_the_check_before_a_round_reads_one_page(self):
        now = time.time()
        for age in range(5):  # listed from old to new
            self.service.add(['a'], created=now-age)
        self.service.page = 2
        self.assertEqual((list(self.client().since(math.inf)), self.queries()), ([], ['limit=100']))

    def test_a_description_which_cannot_be_that_of_the_batch_is_no_answer(self):
        good = self.service.describe(self.service.add(['a'], source='file-0', ended=True))
        state = self.client(good).retrieve('batch_0')
        self.assertEqual((state['ended'], state['total'], state['files'], state['source'], state['refused'], state['rest']),
                         (True, 1, [('file-out-batch_0', 0)], 'file-0', None, None))
        for change in (dict(id='batch_9'), dict(status=None), dict(created_at='now'), dict(output_file_id='../x'),
                       dict(request_counts=dict(total=-1, completed=0, failed=0)),
                       dict(request_counts=dict(total=1, completed=True, failed=0))):
            with self.subTest(change=change), self.assertRaisesRegex(http_batch.Unanswered, 'invalid or oversized'):
                self.client(dict(good, **change)).retrieve('batch_0')

    def test_a_long_result_line_is_refused(self):
        client = self.client(b'{"custom_id": "'+b'x'*200000)
        client.answer_bytes = 100000
        with self.assertRaisesRegex(http_batch.Unanswered, 'oversized'):
            list(client.results(dict(files=[('file-out', 0)])))

    def test_more_lines_than_a_file_holds_are_refused(self):
        rows = b''.join(json.dumps(dict(custom_id=f'bulk-{n}', **answered())).encode()+b'\n' for n in range(3))
        with patch.object(http_batch, 'LINES', 2), self.assertRaisesRegex(http_batch.Unanswered, 'oversized'):
            list(self.client(rows).results(dict(files=[('file-out', 0)])))


class Settings(FileCase):
    def test_a_batch_entry_needs_a_bound_of_its_output(self):
        entry = {k: v for k, v in self.config.data['models']['direct'].items() if k != 'max_output_tokens'}
        with patch.dict(self.config.data['models'], direct=entry), \
                patch.dict(self.config.local['models'], direct=dict(entry)), \
                self.assertRaisesRegex(ReconError, 'max_output_tokens: required for batches'):
            self.config.validate()


class Loopback(FileCase):
    """The real opener and real sockets, including replies which are lost or cut."""

    def test_cut_connections_lose_neither_batch_nor_answer(self):
        service, cuts = self.service, ['files', 'batches', 'content']

        class Handler(BaseHTTPRequestHandler):
            protocol_version = 'HTTP/1.1'

            def log_message(self, *args):
                pass

            def respond(self):
                length = int(self.headers.get('Content-Length') or 0)
                body = self.rfile.read(length)
                reply = service.open(SimpleNamespace(full_url=self.path, method=self.command, data=body,
                                                     get_header=self.headers.get), None).read()
                kind = self.path.rpartition('/')[2]
                cut = kind in cuts and (self.command == 'POST' or kind == 'content')
                if cut:
                    cuts.remove(kind)
                    self.close_connection = True
                    if self.command == 'POST':
                        return
                self.send_response(200)
                self.send_header('Transfer-Encoding', 'chunked')
                self.end_headers()
                for part in (reply[:len(reply)//2], reply[len(reply)//2:]):
                    self.wfile.write(b'%x\r\n%s\r\n' % (len(part), part))
                    self.wfile.flush()
                    if cut:
                        return
                self.wfile.write(b'0\r\n\r\n')

            do_GET = do_POST = respond

        server = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
        self.addCleanup(server.server_close)
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        self.addCleanup(thread.join)
        self.addCleanup(server.shutdown)
        for entry in self.config.data['models'].values():
            entry['endpoint'] = f'http://127.0.0.1:{server.server_port}'
        with patch.object(http_chat, 'make_opener', lambda: http_chat.request.build_opener(
                http_chat.request.ProxyHandler({}), http_chat.NoRedirect())):
            result = self.advance()
        # The file whose reply was lost is uploaded again, and the batch whose reply was lost is found by its file.
        self.assertEqual((result['jobs'], self.uploads(), [c['input_file_id'] for c in self.creations()], cuts),
                         (4, 2, ['file-1'], []))
        self.assertAlmostEqual(self.spending()['cost'], 4*COST)


if __name__ == '__main__':
    import unittest
    unittest.main()
