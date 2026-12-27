"""Bulk requests through the batch endpoint, against an offline service which keeps its own state."""
from contextlib import nullcontext
from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import threading
import time
from types import SimpleNamespace
from unittest.mock import patch
from urllib.error import URLError
from urllib.parse import urlsplit

from recon import (auto_advance, bulk, bulk_batch, bulk_context, bulk_counters, bulk_iostream, bulk_lines, bulk_place,
                   bulk_work, http_batch, http_chat, remote, usage, workers)
from recon.config import ReconError
from recon.lifetime import CommandInterrupted
from recon.util import atomic_json
from support import RootCase
import test_http_chat
from test_http_chat import Opener, Response

HOST = 'https://service.invalid'
EDIT = 'FILE: a.cpp\n<<<<<<< SEARCH\nold\n=======\nnew\n>>>>>>> REPLACE\n'
# The cases replace the opener of the transport. This is the real one.
OPENER = http_chat.make_opener


def succeeded(text=EDIT, stop='end_turn'):
    return dict(type='succeeded', message=dict(content=[dict(type='text', text=text)], stop_reason=stop,
                                               usage=dict(input_tokens=1000, output_tokens=100)))


def errored(kind, message='refused'):
    return dict(type='errored', error=dict(type='error', error=dict(type=kind, message=message)))


COST = (1000*2+100*6)/1e6*.5


class Service:
    """The documented part of the endpoint. Batches end when a test says so."""

    def __init__(self, host=HOST):
        self.host, self.batches, self.calls = host, [], []
        self.lose = None  # None, or a function called in place of the reply to a creation
        self.outcomes = lambda number, request: succeeded()
        self.failures = []  # exceptions or replies for the next calls which read
        self.cuts = []  # how many bytes the next result downloads lose at their end
        self.results_host = host

    def add(self, ids, *, ended=False, created=None):
        batch = dict(id=f'msgbatch_{len(self.batches)}', ended=ended, ids=list(ids), archived=None,
                     created=time.time() if created is None else created)
        self.batches.insert(0, batch)
        return batch

    def end(self):
        for batch in self.batches:
            batch['ended'] = True

    def describe(self, batch):
        return dict(id=batch['id'], processing_status='ended' if batch['ended'] else 'in_progress',
                    request_counts=dict(processing=0 if batch['ended'] else len(batch['ids']),
                                        succeeded=len(batch['ids']) if batch['ended'] else 0, errored=0),
                    created_at=datetime.fromtimestamp(batch['created'], timezone.utc).isoformat(),
                    archived_at=batch['archived'],
                    results_url=f'{self.results_host}/v1/messages/batches/{batch["id"]}/results'
                    if batch['ended'] and not batch['archived'] else None)

    def lines(self, batch):
        rows = [json.dumps(dict(custom_id=name, result=self.outcomes(n, name))) for n, name in enumerate(batch['ids'])]
        text = '\n'.join(reversed(rows)).encode()  # The order is not that of the requests.
        return text[:len(text)-self.cuts.pop(0)] if self.cuts else text

    def open(self, req, timeout):
        self.calls.append(req)
        url = urlsplit(req.full_url)
        path = url.path.removeprefix('/v1/messages/batches').strip('/').split('/')
        if req.method == 'POST':
            ids = [r['custom_id'] for r in json.loads(req.data)['requests']]
            if self.lose:
                return self.lose(ids)
            return Response(self.describe(self.add(ids)))
        if self.failures:
            failure = self.failures.pop(0)
            if isinstance(failure, Exception):
                raise failure
            return failure
        if path == ['']:
            return Response(dict(data=[self.describe(b) for b in self.batches], has_more=False))
        batch, = (b for b in self.batches if b['id'] == path[0])
        return Response(self.lines(batch) if path[1:] == ['results'] else self.describe(batch))

    def posts(self):
        return [json.loads(c.data)['requests'] for c in self.calls if c.method == 'POST']


class Planner(bulk_work.Planner):
    """Three functions of three files and one file which does not compile. Attempts work as in the real one."""
    names = ('f0', 'f1', 'f2')

    def __init__(self, snapshot):
        self.snapshot, self.corpus = snapshot, snapshot.corpus
        self.path = bulk.folder(self.corpus.config)/'attempts.json'
        self.history = bulk.read(self.path, {})

    def select(self, count, held=None):
        jobs = [dict(kind='match', target='match:u'+n, unit='u'+n, tier='small', value=10.,
                     functions=[(1., n, 1, 10, 90., 's')]) for n in self.names if self.allowed('match:'+n, 's')]
        if self.allowed('build:b.h', 's'):
            jobs.append(dict(kind='build', target='build:b.h', name='b.h', stamp='s', tier='large', units=['ub'], value=1.))
        return jobs

    def prune(self, job):
        return job

    def prompt(self, job):
        return 'packet '+job['target']


class BatchCase(RootCase):
    # The protocol of the two entries, what it needs beside the settings of a batch, what the second entry
    # changes, and the service.
    protocol, extra, deep, service_type = 'messages', dict(cache=False), dict(model='deep-model'), Service

    def setUp(self):
        super().setUp()
        self.config = config = test_http_chat.HttpTests.fixture(self, self.protocol)
        entry = config.data['models']['direct']
        entry.update(batch=True, batch_price=.5, **self.extra)
        config.data['models']['deep'] = dict(entry, **self.deep)
        config.local['models'] = {k: dict(v) for k, v in config.data['models'].items()}
        config.data['tiers'] = dict(small=dict(models=['direct'], attempts=3, batch=8, max_code_bytes=99),
                                    large=dict(models=['deep'], attempts=3, batch=8))
        config.data['spending'] = dict(daily_limits={'fixture-key': 5.})
        config.validate()
        config.automatic_models, config.parallel_jobs = {'direct', 'deep'}, 2
        self.claims, self.capacity, self.paused, self.sleeps = [], 100, False, 0
        config.reserve_automatic_job = lambda plan, target: self.claims.append(target) or True
        config.automatic_remaining = lambda: self.capacity
        self.service, self.on_sleep, self.edits = self.service_type(), self.service_ends, []
        units = {'u'+n: dict(name='src/'+n) for n in Planner.names} | dict(ub=dict(name='src/b.cpp'))
        self.snapshot = SimpleNamespace(
            corpus=SimpleNamespace(config=config, text={}.get, closure=lambda name: {name}), units=units, exact={},
            builds={k: dict(status='failed' if k == 'ub' else 'ok', errors='') for k in units},
            scores={'u'+n: [[n, 1, 10, 'different', 90]] for n in Planner.names})
        self.judge = lambda planner, job, changes, area: (True, 'better')
        for module, name, value in (
                (bulk, 'measure', self.measure), (bulk, 'accept', self.accept), (bulk, 'log', self.log),
                (bulk, 'scoring', lambda config: nullcontext()), (bulk_work, 'Planner', Planner),
                (bulk_work, 'judge', lambda *args: self.judge(*args)), (bulk_work, 'log', self.log),
                (bulk_batch, 'log', self.log), (bulk_lines, 'align', lambda *a: False),
                (bulk_counters, 'align', lambda *a: False), (bulk_context, 'align', lambda *a: False),
                (bulk_work.bulk_join, 'align', lambda *a: False), (bulk_work.bulk_shared, 'align', lambda *a: False),
                (bulk_iostream, 'align', lambda *a: False), (bulk_place, 'align', lambda *a: False),
                (auto_advance, '_paused', lambda config: self.paused),
                (http_chat, 'make_opener', lambda: self.service), (time, 'sleep', self.sleep)):
            self.enterContext(patch.object(module, name, value))
        self.logged, self.measured = [], 0

    def log(self, *args, **kwargs):
        self.logged.append(' '.join(map(str, args)))

    def measure(self, config):
        self.measured += 1
        return self.snapshot, dict(functions_exact=len(self.edits), code_bytes_exact=10*len(self.edits))

    def accept(self, snapshot, proposals):
        self.edits += [p['changes'] for p in proposals]
        return [p['id'] for p in proposals], {}

    def service_ends(self):
        self.service.end()

    def sleep(self, seconds):
        self.sleeps += 1
        self.assertLess(self.sleeps, 5000, 'endless wait')
        self.on_sleep()

    def record(self):
        return bulk_batch.read(self.config)

    def spending(self):
        return usage.spending(self.config)['keys']['fixture-key']

    def folders(self):
        return list((self.root/bulk_work.JOBS).glob('bulk-*'))

    def history(self):
        return bulk.read(bulk.folder(self.config)/'attempts.json', {})

    def advance(self):
        return bulk_work.advance(self.config)

    def interrupt(self):
        raise CommandInterrupted()


class Rounds(BatchCase):
    def test_one_batch_for_all_jobs_with_a_folder_and_a_usage_row_for_each(self):
        result = self.advance()
        self.assertEqual((result['status'], result['jobs'], result['accepted'], result['gained_bytes']), ('progress', 4, 4, 40))
        requests, = self.service.posts()
        settings = self.config.data['models']
        self.assertEqual([r['params'] for r in requests],
                         [http_chat.payload(settings['direct'], bulk_work.SYSTEM, 'packet match:uf'+n) for n in '012']
                         + [http_chat.payload(settings['deep'], bulk_work.SYSTEM, 'packet build:b.h')])
        self.assertEqual(self.claims, ['match:uf0', 'match:uf1', 'match:uf2', 'build:b.h'])
        rows = {r['id']: r for r in usage.rows(self.config)}
        self.assertEqual(sorted(rows), sorted(r['custom_id']+'/0' for r in requests))
        for row in rows.values():
            self.assertAlmostEqual(row['cost'], COST)
            self.assertEqual(row['tokens'], 1100)
        for request in requests:
            self.assertRegex(request['custom_id'], r'\Abulk-[0-9a-f]{32}\Z')
            data = json.loads((self.root/bulk_work.JOBS/request['custom_id']/'request.json').read_bytes())
            self.assertEqual((data['batch'], data['runs'][0]['status']), ('msgbatch_0', 'completed'))
            self.assertNotIn('chat_pending', data)
        self.assertIsNone(self.record())
        self.assertEqual({r.host for r in self.service.calls}, {'service.invalid'})
        version = http_chat.PROTOCOLS['messages']['version'].capitalize()
        for call in self.service.calls:
            self.assertEqual((call.get_header('X-api-key'), call.get_header(version)), (self.secret, '2000-01-01'))
        test_http_chat.HttpTests.assert_no_secret_files(self)

    def test_only_the_part_under_the_limit_is_sent(self):
        settings = http_batch.discounted(self.config.data['models']['direct'])
        hold = usage.request_bound(settings, http_chat.payload(settings, bulk_work.SYSTEM, 'packet match:uf0'))
        self.assertAlmostEqual(hold*2, usage.request_bound(
            self.config.data['models']['direct'], http_chat.payload(settings, bulk_work.SYSTEM, 'packet match:uf0')))
        self.config.data['spending']['daily_limits']['fixture-key'] = 2.5*hold
        self.on_sleep = self.interrupt
        with self.assertRaises(CommandInterrupted):
            self.advance()
        self.assertEqual((len(self.service.posts()[0]), len(self.claims)), (2, 2))
        self.assertAlmostEqual(self.spending()['reserved_cost'], 2*hold)
        self.assertIn('reserved requests', usage.budget_reason(self.config, 'deep', reserve=hold))
        self.service.end()
        self.assertEqual(self.advance()['jobs'], 2)

    def test_no_request_fits_under_the_limit(self):
        self.config.data['spending']['daily_limits']['fixture-key'] = .0001
        result = self.advance()
        self.assertEqual((result['status'], result['jobs'], self.service.posts(), self.claims), ('unfunded', 0, [], []))
        self.assertEqual((self.record(), self.folders()), (None, []))

    def test_no_batch_is_sent_which_could_end_after_the_spending_cutoff(self):
        stops = self.config.data['spending']['stop_at'] = {}
        stops['fixture-key'] = datetime.fromtimestamp(time.time()+300, timezone.utc).isoformat()
        result = self.advance()
        self.assertEqual((result['status'], result['reason']),
                         ('unfunded', 'spending cutoff for key fixture-key comes before a batch could end'))
        self.assertEqual((self.service.posts(), self.claims, self.folders(), self.record()), ([], [], [], None))
        stops['fixture-key'] = datetime.fromtimestamp(time.time()+bulk_batch.WAIT_SECONDS+60, timezone.utc).isoformat()
        self.assertEqual((self.advance()['jobs'], len(self.service.posts())), (4, 1))

    def test_a_batch_writes_no_job_folder_past_the_cap(self):
        with patch.object(workers, 'MAX_ENTRIES', 3):
            self.assertEqual((self.advance()['jobs'], len(self.service.posts()[0]), len(self.claims)), (3, 3, 3))
            self.assertEqual(len(usage.entries(self.config)), 3)
            with self.assertRaisesRegex(ReconError, 'manifest cap reached'):
                self.advance()
        self.assertEqual((len(self.service.posts()), len(self.claims), self.record()), (1, 3, None))

    def test_open_connections_keep_the_bound_of_a_pass_without_batches(self):
        for entry in self.config.data['models'].values():
            entry.pop('batch')
        with patch.object(bulk_work, 'OPEN_JOBS', 2), patch.object(bulk_work, 'ask', return_value=(EDIT, None, None)) as ask:
            self.assertEqual((self.advance()['jobs'], ask.call_count), (2, 2))

    def test_the_usage_log_needs_room_for_every_row(self):
        row = usage.check_capacity(self.config, self.root/'job', dict(tier='small', runs=[]), 'direct', [])
        with patch.object(usage, 'MAX_USAGE_BYTES', 2*row), self.assertRaisesRegex(ReconError, 'state cap'):
            self.advance()
        self.assertEqual((self.service.posts(), self.record()), ([], None))

    def test_a_round_is_bounded_by_the_constant_and_the_job_limit(self):
        with patch.object(bulk_work, 'BATCH_JOBS', 3):
            self.assertEqual((self.advance()['jobs'], self.claims[-1]), (3, 'match:uf2'))
        self.capacity = 1
        self.assertEqual(self.advance()['jobs'], 1)
        self.capacity = 0
        self.assertEqual(self.advance()['jobs'], 0)
        self.config.reserve_automatic_job = lambda plan, target: False
        self.capacity = 9
        self.assertEqual((self.advance()['status'], len(self.service.posts())), ('idle', 2))
        self.assertIsNone(self.record())

    def test_one_round_keeps_to_one_route(self):
        self.config.data['models']['deep'].pop('batch')
        with patch.object(bulk_work, 'ask', side_effect=AssertionError('open connection in a batch round')):
            self.assertEqual((self.advance()['jobs'], len(self.service.posts()[0])), (3, 3))
        for name in Planner.names:
            Planner(self.snapshot).note('match:'+name, 's', 'done', final=True)
        with patch.object(bulk_work, 'ask', return_value=(EDIT, None, None)) as ask:
            self.assertEqual(self.advance()['jobs'], 1)
        self.assertEqual((ask.call_args.args[1:], len(self.service.posts())), (('large', 'packet build:b.h'), 1))

    def test_the_first_entry_of_a_tier_decides_the_route_of_its_jobs(self):
        models, tiers, job = self.config.data['models'], self.config.data['tiers'], dict(tier='small')
        models['plain'] = {k: v for k, v in models['direct'].items() if k not in ('batch', 'batch_price')}
        tiers['small']['models'] = ['direct', 'plain']
        self.assertEqual(bulk_work._route(self.config, job), http_batch.route(models['direct']))
        self.assertIsNotNone(bulk_work._route(self.config, job))
        # A command entry carries no batch settings, so a tier which prefers one never opens a batch.
        models['text'] = dict(kind='chat', transport='command')
        for first in ('plain', 'text'):
            tiers['small']['models'] = [first, 'direct']
            self.assertIsNone(bulk_work._route(self.config, job))
        tiers['large']['models'] = ['text', 'deep']
        with patch.object(bulk_work, 'ask', return_value=(EDIT, None, None)) as ask:
            self.assertEqual(self.advance()['jobs'], 4)
        self.assertEqual((ask.call_count, self.service.posts(), self.record()), (4, [], None))

    def test_a_batch_goes_out_under_the_first_entry_of_each_tier(self):
        models = self.config.data['models']
        models['other'] = dict(models['direct'], key='other-key', key_env='OTHER_KEY', model='other-model')
        self.config.data['tiers']['small']['models'] = ['direct', 'other']
        self.assertEqual(self.advance()['jobs'], 4)
        requests, = self.service.posts()
        self.assertEqual([r['params']['model'] for r in requests], ['fixture-model']*3+['deep-model'])
        self.assertEqual({call.get_header('X-api-key') for call in self.service.calls}, {self.secret})

    def test_a_held_tier_leaves_the_round_to_a_batch_of_another_tier(self):
        # The jobs of the small tier come first. Its command entry is paused.
        self.config.data['models']['text'] = dict(kind='chat', transport='command')
        self.config.data['tiers']['small']['models'] = ['text']
        workers.pause(self.config, 'text')
        with patch.object(bulk_work, 'ask', side_effect=AssertionError('a request of a held tier')):
            result = self.advance()
        self.assertEqual((result['status'], result['jobs'], result['remaining']), ('progress', 1, 3))
        requests, = self.service.posts()
        self.assertEqual([r['params']['model'] for r in requests], ['deep-model'])
        self.assertEqual(self.claims, ['build:b.h'])
        # While every tier with work is held, a pass claims nothing and waits.
        workers.pause(self.config, 'deep')
        with patch.object(bulk_work, 'ask', side_effect=AssertionError('a request of a held tier')):
            result = self.advance()
        self.assertEqual((result['status'], result['reason'], result['jobs']), ('waiting', bulk_work.PAUSED, 0))
        self.assertEqual((len(self.service.posts()), self.claims, self.record()), (1, ['build:b.h'], None))

    def test_a_batch_tier_goes_on_with_its_next_entry_and_is_held_while_every_entry_is_paused(self):
        models, tiers = self.config.data['models'], self.config.data['tiers']
        models['text'] = dict(kind='chat', transport='command')
        tiers['small']['models'], tiers['large']['models'] = ['direct', 'deep'], ['text']
        workers.pause(self.config, 'direct')
        with patch.object(bulk_work, 'ask', return_value=(EDIT, None, None)) as ask:
            self.assertEqual(self.advance()['jobs'], 3)
        ask.assert_not_called()
        # The next entry of the tier, on the same key, sends the batch.
        self.assertEqual({r['params']['model'] for r in self.service.posts()[0]}, {'deep-model'})
        workers.pause(self.config, 'deep')
        with patch.object(bulk_work, 'ask', return_value=(EDIT, None, None)) as ask:
            self.assertEqual(self.advance()['jobs'], 1)
        self.assertEqual((ask.call_args.args[1:], len(self.service.posts())), (('large', 'packet build:b.h'), 1))

    def test_recorded_command_requests_leave_room_for_a_batch(self):
        for number in range(2):
            folder = self.root/bulk_work.JOBS/f'bulk-command{number}'
            data = dict(tier='large', trial=False, runs=[dict(
                model='text', model_value='text-model', kind='chat', started=time.time(), day=usage.day(),
                status='completed', functions=[], exact_functions=0, seconds=1, tokens=None)])
            atomic_json(folder/'request.json', data)
            usage.record_usage(self.config, folder, data)
        with patch.object(workers, 'MAX_ENTRIES', 3):
            self.assertEqual((self.advance()['jobs'], len(self.service.posts()[0])), (3, 3))

    def test_open_connections_of_a_batch_model_keep_the_normal_price(self):
        reply = dict(succeeded()['message'])
        result = http_chat.send(self.config, 'direct', 'rules', 'packet', opener=Opener(Response(reply)))[0]
        self.assertAlmostEqual(result['cost'], 2*COST)

    def test_a_rejected_reply_is_one_attempt_and_its_target_returns(self):
        self.judge = lambda planner, job, changes, area: (job['kind'] == 'build', 'no better')
        for number in (1, 2):
            self.assertEqual(self.advance()['accepted'], 1)
            self.assertEqual([len(self.history()['match:'+n]) for n in Planner.names], [number]*3)
        self.advance()
        self.assertEqual(self.advance()['jobs'], 1)
        self.assertEqual(self.history()['match:f0'][0]['answer'], EDIT)


class Carried(BatchCase):
    def test_an_answer_which_the_gate_could_not_try_alone_waits_for_the_next_pass(self):
        with patch.object(bulk, 'accept', side_effect=lambda snapshot, proposals: (
                [], {p['id']: bulk_work.CONFLICTS[1] for p in proposals})):
            result = self.advance()
        kept = json.loads((self.root/bulk_work.KEPT).read_bytes())
        self.assertEqual((result['accepted'], result['carried'], [item['carried'] for item in kept]), (0, 4, [1]*4))
        self.assertEqual(sorted(item['job']['target'] for item in kept),
                         ['build:b.h', 'match:uf0', 'match:uf1', 'match:uf2'])
        for item in kept:
            self.assertRegex(item['request'], r'\Abulk-[0-9a-f]{32}\Z')
        # Their rows wait with them, and the record of the batch is closed.
        self.assertEqual((self.history(), self.record()), ({}, None))


class Outcomes(BatchCase):
    def test_refused_and_expired_requests_cost_nothing_and_only_an_invalid_one_is_an_attempt(self):
        results = [errored('invalid_request_error', 'prompt '+self.secret), errored('api_error'), dict(type='expired'),
                   succeeded(stop='max_tokens')]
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
        self.service.outcomes = lambda number, name: errored('invalid_request_error', 'unknown field')
        result = self.advance()
        self.assertEqual((result['status'], result['reason']), ('unfunded', 'the service rejects every request: unknown field'))
        self.assertEqual({len(v) for v in self.history().values()}, {1})

    def test_a_single_invalid_request_uses_the_attempts_of_its_target_only(self):
        self.capacity = 1
        self.service.outcomes = lambda number, name: errored('invalid_request_error', 'prompt is too long')
        for number in (1, 2, 3):
            result = self.advance()
            self.assertEqual((result['status'], result['jobs'], 'reason' in result), ('measured', 1, False))
            self.assertEqual({k: len(v) for k, v in self.history().items()}, {'match:f0': number})
        self.advance()
        self.assertEqual(len(self.history()['match:f1']), 1)
        self.assertEqual(self.spending()['cost'], 0)
        self.capacity = 2
        self.assertEqual(self.advance()['status'], 'unfunded')

    def test_requests_which_the_service_does_not_charge_leave_no_job_folder(self):
        results = [errored('invalid_request_error'), errored('api_error'), dict(type='canceled'), succeeded()]
        self.service.outcomes = lambda number, name: results[number]
        self.assertEqual(self.advance()['accepted'], 1)
        charged, = self.folders()
        self.service.outcomes = lambda number, name: errored('api_error', 'overloaded')
        for number in (1, 2, 3):
            self.assertEqual(self.advance()['status'], 'waiting')
            self.assertEqual((self.folders(), len(usage.rows(self.config))), ([charged], 4+4*number))
        self.assertAlmostEqual(self.spending()['cost'], COST)
        self.assertEqual((self.spending()['unknown_cost_requests'], self.record()), (0, None))

    def test_only_expired_requests_make_the_supervisor_wait(self):
        self.service.outcomes = lambda number, name: dict(type='expired')
        self.assertEqual(self.advance()['status'], 'waiting')
        self.assertEqual((self.history(), self.record()), ({}, None))

    def test_an_unreadable_paid_answer_follows_the_policy_of_its_key(self):
        broken = succeeded()
        broken['message'].pop('usage')
        broken['message']['content'] = None
        self.service.outcomes = lambda number, name: broken if not number else succeeded()
        self.config.data['spending']['lost_at_maximum'] = ['fixture-key']
        self.assertEqual(self.advance()['jobs'], 3)
        self.assertEqual([r['cost_basis'] for r in usage.rows(self.config) if 'cost_basis' in r], ['maximum, delivery unknown'])
        self.assertEqual(self.history()['match:f0'][0]['outcome'], 'invalid or oversized answer')

    def test_results_on_another_host_never_see_the_key(self):
        for host in ('https://other.invalid', 'http://service.invalid', 'https://service.invalid:444',
                     'https://user@service.invalid', 'https://service.invalid:x'):
            with self.subTest(host=host):
                self.service.results_host = host
                with self.assertRaisesRegex(ReconError, 'another host'):
                    self.advance()
        self.assertEqual({r.host for r in self.service.calls}, {'service.invalid'})
        self.assertEqual((len(self.service.posts()), usage.rows(self.config)), (1, []))
        self.service.results_host = HOST
        self.assertEqual(self.advance()['jobs'], 4)

    def test_an_incomplete_download_is_repeated_and_keeps_what_arrived(self):
        line = len(json.dumps(dict(custom_id='bulk-'+'0'*32, result=succeeded())))+1
        self.service.cuts = [20, line, 3*line]
        self.assertEqual(self.advance()['jobs'], 4)
        self.assertEqual(len(usage.rows(self.config)), 4)
        self.assertEqual([line for line in self.logged if 'not available' in line],
                         ['Bulk batch service not available, '+reason for reason in
                          ('invalid or oversized response', 'incomplete results')])

    def test_results_which_are_no_longer_kept_are_lost_requests(self):
        for policy in ([], ['fixture-key']):
            with self.subTest(policy=policy):
                self.config.data['spending']['lost_at_maximum'] = policy

                def archive():
                    self.service.end()
                    self.service.batches[0]['archived'] = '2030-01-01T00:00:00Z'
                self.on_sleep = archive
                result = self.advance()
                self.assertEqual((result['status'], self.record()), ('waiting', None))
                if not policy:
                    self.assertEqual(self.spending()['unknown_cost_requests'], 4)
                    self.assertEqual(self.advance()['status'], 'unfunded')
                    self.config.data['spending']['lost_at_maximum'] = ['fixture-key']
                    bulk_work.recover(self.config)
                self.assertEqual(self.spending()['unknown_cost_requests'], 0)


class Delivery(BatchCase):
    def lost(self, created):
        def lose(ids):
            if created:
                self.service.add(ids)
            raise URLError(ConnectionResetError())
        return lose

    def test_a_lost_creation_is_found_by_the_ids_of_its_results(self):
        self.service.lose = self.lost(True)
        old = self.service.add(['x']*4, ended=True, created=time.time()-90000)
        foreign = [self.service.add([f'{n}-{i}' for i in range(4)], ended=n == 0) for n in range(2)]
        other_size = self.service.add(['y'], ended=True)
        states = []

        def step():
            states.append(self.spending())
            if len(states) == 20:
                self.service.end()
        self.on_sleep = step
        with patch.object(bulk_batch, 'SETTLE_SECONDS', 0):
            result = self.advance()
        self.assertEqual((result['jobs'], len(self.service.posts())), (4, 1))
        self.assertEqual({(s['unknown_cost_requests'], s['reserved_cost'] > 0) for s in states}, {(0, True)})
        downloads = [c.full_url.split('/')[-2] for c in self.service.calls if c.full_url.endswith('/results')]
        self.assertEqual(downloads.count(foreign[0]['id']), 1)
        self.assertNotIn(old['id'], downloads)
        self.assertNotIn(other_size['id'], downloads)
        self.assertAlmostEqual(self.spending()['cost'], 4*COST)

    def test_absence_needs_a_complete_listing_after_the_settle_time(self):
        self.service.lose = self.lost(False)
        seen = []

        def step():
            seen.append(self.record())
            if len(seen) == 40:
                self.service.failures = [URLError('down')]
                self.enterContext(patch.object(bulk_batch, 'SETTLE_SECONDS', 0))
        self.on_sleep = step
        result = self.advance()
        # The listing failed once after the settle time. Only the next complete one ended the wait.
        self.assertGreater(sum(record is not None for record in seen), 40+bulk_batch.POLL_SECONDS//2)
        self.assertEqual((result['status'], result['jobs']), ('waiting', 0))
        self.assertIn('never received', result['reason'])
        self.assertEqual((self.folders(), usage.rows(self.config)), ([], []))
        self.assertEqual((self.record(), self.history()), (None, {}))
        self.service.lose, self.on_sleep = None, self.service_ends
        self.assertEqual((self.advance()['jobs'], len(self.service.posts())), (4, 2))

    def test_a_connection_which_never_opened_and_a_refusal_cost_nothing(self):
        def unsent(ids):
            raise URLError(http_chat.NotSent('gaierror'))
        for lose, posts, status, reason in (
                (unsent, 3, 'waiting', 'response failed: network: gaierror'),
                (lambda ids: Response(dict(error=dict(message='late')), 408), 1, 'waiting', 'response failed: HTTP 408: late'),
                (lambda ids: Response(dict(error=dict(type='invalid_request_error', message='bad')), 400), 1, 'unfunded',
                 'the service refuses batches: HTTP 400: bad'),
                (lambda ids: Response(b'', 302, {'Location': 'https://other.invalid'}), 1, 'unfunded',
                 'the service refuses batches: HTTP 302: '),
                (lambda ids: Response(dict(error=dict(message='slow')), 429, {'Retry-After': '300'}), 1, 'waiting',
                 'response limited: HTTP 429: slow')):
            with self.subTest(reason=reason):
                self.service.lose, self.service.calls = lose, []
                result = self.advance()
                self.assertEqual((result['status'], result['reason']), (status, reason))
                self.assertEqual((len(self.service.posts()), self.record()), (posts, None))
                self.assertEqual((self.folders(), usage.rows(self.config)), ([], []))
        self.assertEqual(set(workers.scheduling(self.config)['pauses']), {'direct', 'deep'})
        self.assertEqual(self.advance()['reason'], 'model route paused')
        self.assertEqual(self.history(), {})

    def test_batches_which_were_not_created_use_no_entry_of_the_cap(self):
        def unsent(ids):
            raise URLError(http_chat.NotSent('gaierror'))
        self.service.lose = unsent
        with patch.object(workers, 'MAX_ENTRIES', 4):
            for _ in range(3):
                self.assertEqual((self.advance()['status'], self.record()), ('waiting', None))
            self.service.lose = None
            self.assertEqual((self.advance()['jobs'], len(usage.rows(self.config))), (4, 4))

    def test_nothing_is_reserved_while_the_service_is_out_of_reach(self):
        def refusal(code, message, headers=None):
            return Response(dict(error=dict(message=message)), code, headers)
        for failure, status, reason in (
                (URLError(http_chat.NotSent('gaierror')), 'waiting', 'response failed: network: gaierror'),
                (URLError(ConnectionResetError()), 'waiting', 'response failed: network: URLError'),
                (Response(b'{}'), 'waiting', 'response failed: invalid or oversized response'),
                (refusal(503, 'down'), 'waiting', 'response failed: HTTP 503: down'),
                (refusal(401, 'bad key '+self.secret), 'unfunded', 'the service refuses batches: HTTP 401: bad key [REDACTED]'),
                (refusal(429, 'slow', {'Retry-After': '300'}), 'waiting', 'response limited: HTTP 429: slow')):
            with self.subTest(reason=reason):
                self.service.failures = [failure]
                result = self.advance()
                self.assertEqual((result['status'], result['reason']), (status, reason))
        self.assertEqual(self.advance()['reason'], 'model route paused')
        self.assertEqual((self.service.posts(), self.claims, self.folders(), usage.rows(self.config), self.record()),
                         ([], [], [], [], None))

    def test_every_2xx_reply_can_mean_a_batch(self):
        for code, body in ((201, True), (202, True), (204, False)):
            with self.subTest(code=code):
                self.service = Service()

                def lose(ids):
                    batch = self.service.add(ids)
                    return Response(self.service.describe(batch) if body else b'', code)
                self.service.lose = lose
                before = self.spending()['cost']
                self.assertEqual((self.advance()['jobs'], len(self.service.posts())), (4, 1))
                self.assertAlmostEqual(self.spending()['cost']-before, 4*COST)
        self.assertEqual(sum('delivery unknown' in line for line in self.logged), 1)

    def test_a_server_error_or_unusable_reply_leaves_the_outcome_open(self):
        for reply in (Response(b'gateway', 502), Response(b'{}'), Response(b'x')):
            def lose(ids):
                self.service.add(ids)
                return reply
            self.service.lose = lose
            self.on_sleep = self.service_ends
            self.assertEqual(self.advance()['jobs'], 4)
        self.assertEqual(len(usage.rows(self.config)), 12)

    def test_network_errors_while_polling_are_harmless_and_logged_once(self):
        def lose(ids):
            self.service.failures = [URLError('down')]*5+[TimeoutError()]
            return Response(self.service.describe(self.service.add(ids)))
        self.service.lose = lose
        self.assertEqual(self.advance()['jobs'], 4)
        self.assertEqual(sum('not available' in line for line in self.logged), 2)

    def test_the_wait_is_bounded_and_leaves_the_batch_open(self):
        self.on_sleep = lambda: None
        with patch.object(bulk_batch, 'WAIT_SECONDS', 0):
            result = self.advance()
        self.assertEqual((result['status'], len(self.record()['requests'])), ('waiting', 4))
        self.on_sleep = self.service_ends
        self.assertEqual((self.advance()['jobs'], len(self.service.posts())), (4, 1))


class Interruptions(BatchCase):
    def test_a_killed_pass_resumes_its_batch_on_the_current_corpus(self):
        self.on_sleep = self.interrupt
        self.config.data['spending']['lost_at_maximum'] = ['fixture-key']
        with self.assertRaises(CommandInterrupted):
            self.advance()
        bulk_work.recover(self.config)
        view = self.spending()
        self.assertEqual((view['cost'], view['unknown_cost_requests'], usage.rows(self.config)), (0, 0, []))
        self.assertAlmostEqual(view['reserved_cost'], sum(r['hold'] for r in self.record()['requests']))
        self.service.end()
        # Meanwhile one file was removed and the failing file was corrected.
        self.snapshot.scores.pop('uf0')
        self.snapshot.builds['ub']['status'] = 'ok'
        self.capacity, self.measured = 0, 0
        result = self.advance()
        self.assertEqual((result['jobs'], result['accepted'], len(self.service.posts()), len(self.claims)), (4, 2, 1, 4))
        self.assertEqual(self.measured, 2)
        self.assertEqual({k: [r['outcome'] for r in v] for k, v in self.history().items()},
                         {k: ['the source changed before this reply arrived'] for k in ('match:f0', 'build:b.h')})
        self.assertAlmostEqual(self.spending()['cost'], 4*COST)
        self.assertNotIn('reserved_cost', self.spending())

    def test_a_pause_leaves_the_batch_open(self):
        def pause():
            self.paused = True
        self.on_sleep = pause
        with patch.object(remote, 'release') as release:
            result = self.advance()
        release.assert_called_once_with(self.config)
        self.assertEqual((result['status'], result['reason'], self.sleeps), ('waiting', 'batch still open', 1))
        self.assertEqual(self.record()['id'], 'msgbatch_0')
        self.paused, self.on_sleep = False, self.service_ends
        self.assertEqual((self.advance()['jobs'], len(self.service.posts())), (4, 1))

    def test_the_event_of_the_caller_ends_the_pass(self):
        event = self.config.automatic_cancelled = threading.Event()
        self.on_sleep = event.set
        result = self.advance()
        self.assertEqual((result['status'], result['reason'], self.sleeps), ('waiting', 'batch still open', 1))
        event.clear()
        self.on_sleep = self.service_ends
        self.assertEqual((self.advance()['jobs'], len(self.service.posts())), (4, 1))
        event.set()
        self.assertEqual((self.advance()['status'], len(self.service.posts())), ('idle', 1))

    def test_a_kill_while_sending_looks_for_the_batch(self):
        def lose(ids):
            self.service.add(ids)
            raise CommandInterrupted()
        self.service.lose = lose
        with self.assertRaises(CommandInterrupted):
            self.advance()
        self.assertEqual((self.record()['id'], 'lost' in self.record()), (None, False))
        self.assertEqual((self.advance()['jobs'], len(self.service.posts())), (4, 1))

    def test_a_kill_before_sending_releases_the_reservation(self):
        write = bulk_batch.atomic_json

        def stop(path, value):
            write(path, value)
            if path.name == 'request.json':
                raise CommandInterrupted()
        with patch.object(bulk_batch, 'atomic_json', side_effect=stop), self.assertRaises(CommandInterrupted):
            self.advance()
        self.assertEqual(self.advance()['status'], 'waiting')
        self.assertEqual((self.folders(), usage.rows(self.config), self.record(), self.service.posts()), ([], [], None, []))

    def test_a_kill_while_a_batch_is_released_leaves_no_lost_request(self):
        def unsent(ids):
            raise URLError(http_chat.NotSent('gaierror'))
        remove = bulk_batch.shutil.rmtree

        def stop(path):
            remove(path)
            raise CommandInterrupted()
        self.service.lose = unsent
        with patch.object(bulk_batch.shutil, 'rmtree', side_effect=stop), self.assertRaises(CommandInterrupted):
            self.advance()
        view = self.spending()
        self.assertEqual((len(self.folders()), view['unknown_cost_requests'], view['reserved_cost'] > 0), (3, 0, True))
        with patch.object(bulk_batch, 'SETTLE_SECONDS', 0):
            self.assertIn('never received', self.advance()['reason'])
        self.assertEqual((self.folders(), usage.rows(self.config), self.record()), ([], [], None))
        self.assertNotIn('reserved_cost', self.spending())

    def test_a_kill_before_uncharged_requests_give_up_their_folders_loses_no_usage_row(self):
        self.service.outcomes = lambda number, name: errored('api_error', 'overloaded')
        remove = bulk_batch.shutil.rmtree

        def removed(path):
            remove(path)
            raise CommandInterrupted()
        for module, name, stop in ((bulk_batch.shutil, 'rmtree', removed), (usage, 'record_usage', CommandInterrupted())):
            with self.subTest(name=name):
                posts = len(self.service.posts())
                with patch.object(module, name, side_effect=stop), self.assertRaises(CommandInterrupted):
                    self.advance()
                view = self.spending()
                self.assertEqual((view['cost'], view['unknown_cost_requests']), (0, 0))
                self.assertEqual(self.advance()['status'], 'waiting')
                self.assertEqual((self.folders(), self.record(), len(self.service.posts())), ([], None, posts+1))
        self.assertEqual(sorted(r['id'] for r in usage.rows(self.config)),
                         sorted(r['custom_id']+'/0' for post in self.service.posts() for r in post))
        self.assertEqual((self.spending()['cost'], self.spending()['unknown_cost_requests'], self.history()), (0, 0, {}))

    def test_an_uncharged_answer_of_a_pending_folder_is_left_to_recovery(self):
        self.service.outcomes = lambda number, name: errored('api_error', 'overloaded')
        write = bulk_work.atomic_json

        def settle(path, value):
            # The pass stops where it settles the first answer in its folder; its other writes go on.
            if Path(path).name == 'request.json':
                raise CommandInterrupted()
            write(path, value)
        with patch.object(bulk_work, 'atomic_json', side_effect=settle), self.assertRaises(CommandInterrupted):
            self.advance()
        self.service.batches[0]['archived'] = '2030-01-01T00:00:00Z'
        self.config.data['spending']['lost_at_maximum'] = ['fixture-key']
        self.assertEqual(self.advance()['status'], 'waiting')
        first = self.service.posts()[0][-1]['custom_id']
        rows = {r['id']: r for r in usage.rows(self.config)}
        self.assertEqual((len(rows), rows[first+'/0']['cost'], self.record()), (4, 0, None))
        self.assertIn(first, [p.name for p in self.folders()])

    def test_a_kill_between_answers_repeats_no_charge(self):
        settle, calls = bulk_batch._settle, []

        def stop(*args):
            if len(calls) == 2:
                raise CommandInterrupted()
            calls.append(1)
            settle(*args)
        with patch.object(bulk_batch, '_settle', side_effect=stop), self.assertRaises(CommandInterrupted):
            self.advance()
        view = self.spending()
        self.assertAlmostEqual(view['cost'], 2*COST)
        self.assertEqual((view['unknown_cost_requests'], view['reserved_cost'] > 0), (0, True))
        self.assertEqual(self.advance()['jobs'], 4)
        self.assertEqual(len(usage.rows(self.config)), 4)
        self.assertAlmostEqual(self.spending()['cost'], 4*COST)

    def test_an_interrupted_evaluation_counts_no_attempt_twice(self):
        self.config.parallel_jobs = 1

        def judge(planner, job, changes, area):
            self.paused = job['target'] == 'match:uf1'
            return False, 'worse'
        self.judge = judge
        result = self.advance()
        self.assertEqual((result['status'], result['jobs'], result['accepted']), ('waiting', 2, 0))
        self.paused, calls = False, len(self.service.calls)
        self.judge = lambda *args: (False, 'worse')
        self.assertEqual((self.advance()['jobs'], len(self.service.calls)), (2, calls))
        self.assertEqual({k: len(v) for k, v in self.history().items()},
                         {'match:f0': 1, 'match:f1': 1, 'match:f2': 1, 'build:b.h': 1})
        self.assertIsNone(self.record())

    def test_an_open_batch_needs_its_model_entries(self):
        self.on_sleep = self.interrupt
        with self.assertRaises(CommandInterrupted):
            self.advance()
        entry = self.config.data['models'].pop('deep')
        with self.assertRaisesRegex(ReconError, 'models.deep: keep'):
            self.advance()
        # Without the setting no new batch is sent, but the open one is received.
        self.config.data['models'].update(deep=dict(entry, batch=False))
        self.service.end()
        self.assertEqual(self.advance()['jobs'], 4)


class Settings(BatchCase):
    def test_batch_settings_are_local_and_complete(self):
        for change, message in ((dict(batch=1), 'batch: expected'), (dict(batch_price=None), 'batch_price'),
                                (dict(batch_price=0), 'batch_price'), (dict(batch_price=1.1), 'batch_price'),
                                (dict(batch_price=True), 'batch_price'), (dict(batch_price=float('nan')), 'finite')):
            with self.subTest(change=change):
                entry = {k: v for k, v in (self.config.data['models']['direct'] | change).items() if v is not None}
                with patch.dict(self.config.data['models'], direct=entry), \
                        patch.dict(self.config.local['models'], direct=dict(entry)), \
                        self.assertRaisesRegex(ReconError, message):
                    self.config.validate()
        for field in ('batch', 'batch_price'):
            entry = {k: v for k, v in self.config.local['models']['direct'].items() if k != field}
            with self.subTest(committed=field), patch.dict(self.config.local['models'], direct=entry), \
                    self.assertRaisesRegex(ReconError, field+': expected local'):
                self.config.validate()
        spec = {k: v for k, v in http_chat.PROTOCOLS['messages'].items() if k != 'batches'}
        with patch.dict(http_chat.PROTOCOLS, messages=spec), \
                self.assertRaisesRegex(ReconError, 'batch: expected local boolean for a protocol with batches'):
            self.config.validate()

    def test_only_a_batch_model_of_a_tier_admits_wide_passes(self):
        run = self.config.data['run']

        def check(*cases):
            for width, upper in cases:
                with self.subTest(width=width), patch.dict(run, jobs_per_pass=width):
                    if upper:
                        with self.assertRaisesRegex(ReconError, rf'\Arun\.jobs_per_pass: expected 1\.\.{upper}\Z'):
                            self.config.validate()
                    else:
                        self.config.validate()
        check((768, None), (769, 768), (0, 768))
        # A batch entry which no tier sends with does not count.
        for models in (self.config.data['models'], self.config.local['models']):
            models['spare'] = dict(models['direct'], enabled=False)
            for name in ('direct', 'deep'):
                del models[name]['batch'], models[name]['batch_price']
        check((24, None), (25, 24), (96, 24), (97, 24), (0, 24))
        # Nor does one behind the first entry of a tier, which decides about batches.
        for models in (self.config.data['models'], self.config.local['models']):
            models['spare']['enabled'] = True
        self.config.data['tiers']['small']['models'] = ['direct', 'spare']
        check((24, None), (96, 24))
        self.config.data['tiers']['small']['models'] = ['spare', 'direct']
        check((768, None), (769, 768))


class Interfaces(BatchCase):
    def bind(self, name, interface):
        for models in (self.config.data['models'], self.config.local['models']):
            models[name]['interface'] = interface
        self.config.validate()

    def test_every_call_of_a_batch_uses_the_interface_of_its_entry(self):
        self.bind('direct', 'en7')
        self.bind('deep', 'en7')
        with patch.object(http_chat, 'make_opener', return_value=self.service) as opener:
            self.on_sleep = self.interrupt
            with self.assertRaises(CommandInterrupted):
                self.advance()
            sending = opener.call_count
            # The pass which receives the batch after a restart opens its own connections.
            self.service.end()
            self.assertEqual((self.advance()['jobs'], len(self.service.posts()[0])), (4, 4))
        self.assertGreater(opener.call_count, sending)
        self.assertEqual({used.args for used in opener.call_args_list}, {('en7',)})

    def test_entries_on_different_interfaces_share_no_batch(self):
        self.bind('deep', 'en7')
        with patch.object(http_chat, 'make_opener', return_value=self.service) as opener:
            self.assertEqual((self.advance()['jobs'], len(self.service.posts()[0])), (3, 3))
            self.assertEqual({used.args for used in opener.call_args_list}, {()})
            for name in Planner.names:
                Planner(self.snapshot).note('match:'+name, 's', 'done', final=True)
            opener.reset_mock()
            self.assertEqual((self.advance()['jobs'], len(self.service.posts()[1])), (1, 1))
            self.assertEqual({used.args for used in opener.call_args_list}, {('en7',)})


class Listing(BatchCase):
    def test_pages_are_followed_until_the_start_time(self):
        now = time.time()
        rows = [self.service.describe(self.service.add(['a'], created=now-n)) for n in range(4)]
        sender = Opener(Response(dict(data=rows[:2], has_more=True)), Response(dict(data=rows[2:], has_more=True)))
        client = http_batch.Client(self.config, 'direct', sender)
        self.assertEqual([b['id'] for b in client.since(now-2.5)], [r['id'] for r in rows[:3]])
        self.assertEqual([c[0].full_url.partition('?')[2] for c in sender.calls],
                         ['limit=100', 'limit=100&after_id='+rows[1]['id']])

    def test_a_long_result_line_is_refused(self):
        batch = dict(id='b', results=HOST+'/r', total=1)
        client = http_batch.Client(self.config, 'direct', Opener(Response(b'"'+b'x'*200000)))
        client.answer_bytes = 100000
        with self.assertRaisesRegex(http_batch.Unanswered, 'oversized'):
            list(client.results(batch))

    def test_the_real_opener_proves_that_a_creation_was_not_sent(self):
        client = http_batch.Client(self.config, 'direct', OPENER())
        with patch.object(http_chat.HTTPSConnection, 'connect', side_effect=ConnectionRefusedError()) as connect, \
                self.assertRaises(http_batch.Unanswered) as raised:
            client.create({'bulk-0': {}})
        self.assertEqual((raised.exception.uncertain, raised.exception.reason, connect.call_count),
                         (False, 'network: ConnectionRefusedError', http_chat.MAX_CONNECTS))


class Loopback(BatchCase):
    """The real opener and real sockets, including replies which are cut."""

    def test_cut_connections_lose_neither_batch_nor_answer(self):
        service, cuts = self.service, ['POST', 'results']

        class Handler(BaseHTTPRequestHandler):
            protocol_version = 'HTTP/1.1'

            def log_message(self, *args):
                pass

            def respond(self):
                length = int(self.headers.get('Content-Length') or 0)
                body = self.rfile.read(length)
                reply = service.open(SimpleNamespace(full_url=self.path, method=self.command, data=body), None).read()
                kind = 'results' if self.path.endswith('/results') else self.command
                cut = kind in cuts
                if cut:
                    cuts.remove(kind)
                    self.close_connection = True
                    if kind == 'POST':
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
        service.results_host = f'http://127.0.0.1:{server.server_port}'
        for entry in self.config.data['models'].values():
            entry['endpoint'] = service.results_host
        with patch.object(http_chat, 'make_opener', lambda: http_chat.request.build_opener(
                http_chat.request.ProxyHandler({}), http_chat.NoRedirect())):
            result = self.advance()
        self.assertEqual((result['jobs'], len(service.posts()), cuts), (4, 1, []))
        self.assertAlmostEqual(self.spending()['cost'], 4*COST)


if __name__ == '__main__':
    import unittest
    unittest.main()
