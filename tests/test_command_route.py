"""A text route through a command: parallel requests, bounds, limits, cancellation and restart."""
from concurrent.futures import ThreadPoolExecutor
from contextlib import nullcontext
import copy
import json
import os
from pathlib import Path
import re
import signal
import subprocess
import sys
import tempfile
import time
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_advance, auto_dashboard, auto_supervise as supervisor, bulk, bulk_work, chat, http_chat, usage
from recon import workers as w
from recon.config import Config, ReconError
from recon.util import atomic_json
from support import PACKAGE_ROOT, RootCase
from test_http_chat import Opener, Response, completion
import test_worker_config

CLIENT = Path(__file__).with_name('text_client.py')
RUNNER = Path(__file__).with_name('route_runner.py')
MEMBERS = ['usage.input_tokens', 'usage.cache_read_input_tokens', 'usage.output_tokens']
LIMIT = 'usage limit|"api_error_status": 429'
HTTP = dict(kind='chat', transport='http', protocol='chat-completions', endpoint='https://service.invalid',
            key='fixture-key', enabled=True, time_limit=20, max_output_tokens=1000)
PRICES = dict(model='fixture-model', price_input=2.0, price_output=6.0, price_cached=0.5)
BOUNDS = dict(model='fixture-model', effort='deep', parallel=8, daily_requests=100)
UNFUNDED = 'daily spending limit cannot cover reserved requests for key fixture-key'
HANGING = (dict(mode='hang'), dict(mode='stubborn', child=True), dict(mode='hang', child=True))


def table(name, values):
    return f'[{name}]\n'+''.join(f'{key} = {json.dumps(value)}\n' for key, value in values.items())


def tier(*models):
    return dict(models=list(models), attempts=3, batch=1)


def listed(*arguments):
    rows = subprocess.run(['ps', '-A', '-ww', '-o', 'pid=', '-o', 'command='], capture_output=True, text=True).stdout
    return [row.split() for row in rows.splitlines() if all(argument in row for argument in arguments)]


class RouteCase(RootCase):
    def setUp(self):
        super().setUp()
        self.audit = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.addCleanup(self.end_clients)

    def end_clients(self):
        for pid in self.processes():
            try:
                os.kill(pid, signal.SIGKILL)
            except ProcessLookupError:
                pass

    def processes(self):
        """Clients of this test and their children which are alive. Each carries the audit folder as an argument."""
        return [int(row[0]) for row in listed(str(self.audit))]

    def guards(self):
        """Guard processes of this test's clients which are alive. The last argument of a guard is its client."""
        clients = {str(mark['pid']) for mark in self.marks('start')}
        return [int(row[0]) for row in listed('os.killpg(int(sys.argv[1])') if row[-1] in clients]

    def marks(self, name):
        return [json.loads(path.read_text()) for path in sorted(self.audit.glob(name+'-*'))]

    def wait(self, condition, message, seconds=30):
        deadline = time.monotonic()+seconds
        while not condition():
            if time.monotonic() > deadline:
                self.fail('waited in vain for '+message)
            time.sleep(.02)

    def jobs(self):
        return sorted((self.root/bulk_work.JOBS).glob('bulk-*'))

    def requests(self):
        base = self.root/'state/requests'
        return sorted(path.name for path in base.iterdir()) if base.exists() else []

    def text(self, **changes):
        model = dict(kind='chat', transport='command', enabled=True, time_limit=20,
                     argv=[sys.executable, str(CLIENT), str(self.audit), '{model}', '{effort}'], efforts=['deep'],
                     stdin=True, answer='json', answer_key='result', error_key='is_error', tokens_keys=MEMBERS,
                     limit_pattern=LIMIT)
        model.update(changes)
        return {key: value for key, value in model.items() if value is not None}

    def fixture(self, models=None, local=None, tiers=None, run=None, limits=None, extra=''):
        """The configuration as files, so that a coordinator in another process reads the same."""
        models = dict(text=self.text()) if models is None else models
        tiers = dict(large=tier(*models)) if tiers is None else tiers
        local = local or {}
        self.configure(extra=extra+''.join(table('models.'+name, model) for name, model in models.items())
                       + ''.join(table('tiers.'+name, value) for name, value in tiers.items()))
        keys = sorted({model['key'] for model in models.values() if 'key' in model})
        text = table('run', {'parallel_jobs': 8, **(run or {})})
        text += ''.join(table('models.'+name, local.get(name, PRICES if 'key' in model else BOUNDS))
                        for name, model in models.items())
        if limits:
            text += table('spending.daily_limits', limits)
        elif keys:
            text += table('spending', dict(provider_managed=keys))
        (self.root/'recon.local.toml').write_text(text)
        if keys:
            (self.root/'keys.local.toml').write_text(table('keys', dict.fromkeys(keys, 'invented-credential-value')))
        config = Config(self.root)
        supervisor._configure(config)
        return config

    def ask(self, view, **spec):
        return bulk_work.ask(view, 'large', json.dumps(spec))[:2]

    def command(self, config, **spec):
        result, interrupted = chat.command(config, 'text', json.dumps(spec))
        self.assertIsNone(interrupted)
        return result

    def runner(self, action, *specs):
        process = subprocess.Popen([sys.executable, str(RUNNER), str(self.root), action, json.dumps(specs)],
                                   stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                                   env=dict(os.environ, PYTHONPATH=str(PACKAGE_ROOT)))

        def cleanup():
            if process.poll() is None:
                process.kill()
            process.communicate(timeout=10)
        self.addCleanup(cleanup)
        return process

    def statuses(self, config):
        return sorted(row['status'] for row in usage.rows(config))


class Requests(RouteCase):
    def test_sixteen_requests_eight_at_a_time_lose_no_folder_and_leave_none(self):
        config = self.fixture()
        view = bulk_work._views(config)
        # A client answers only when eight are open, in the first wave and in the second.
        specs = [dict(text=f'answer {n}', together=8 if n < 8 else 16, seconds=.05*(n % 4)) for n in range(16)]
        with ThreadPoolExecutor(8) as pool:
            answers = list(pool.map(lambda spec: self.ask(view, **spec), specs))
        self.assertEqual(answers, [(f'answer {n}', None) for n in range(16)])
        starts = self.marks('start')
        folders = {Path(mark['cwd']) for mark in starts}
        self.assertEqual(len(folders), 16)
        self.assertEqual({folder.parent for folder in folders}, {self.root/'state/requests'})
        self.assertTrue(all(folder.name.startswith('request-') for folder in folders))
        self.assertEqual({tuple(mark['argv']) for mark in starts}, {('fixture-model', 'deep')})
        self.assertEqual(self.marks('lost'), [])
        self.assertEqual(len(self.marks('end')), 16)
        self.assertEqual(self.requests(), [])
        jobs = self.jobs()
        self.assertEqual(len(jobs), 16)
        for job in jobs:
            data = json.loads((job/'request.json').read_text())
            run, = data['runs']
            self.assertNotIn('chat_pending', data)
            self.assertEqual((data['tier'], run['model'], run['model_value'], run['kind'], run['status'], run['tokens'],
                              run['day']), ('large', 'text', 'fixture-model', 'chat', 'completed', 12, usage.day()))
            self.assertFalse({'key_name', 'cost'} & set(run))
            self.assertTrue((job/'answer.json').is_file())
        rows = usage.rows(config)
        self.assertEqual(sorted(row['id'] for row in rows), [job.name+'/0' for job in jobs])
        for row in rows:
            self.assertEqual((row['model'], row['model_value'], row['tier'], row['kind'], row['status'], row['tokens'],
                              row['day'], row['trial']),
                             ('text', 'fixture-model', 'large', 'chat', 'completed', 12, usage.day(), False))
            self.assertGreater(row['seconds'], 0)
            self.assertFalse({'key_name', 'cost'} & set(row))
        self.assertEqual(self.processes(), [])
        self.assertEqual(self.guards(), [])

    def test_the_bound_of_a_model_limits_its_open_requests(self):
        config = self.fixture(local=dict(text=dict(BOUNDS, parallel=2)))
        view = bulk_work._views(config)
        with ThreadPoolExecutor(6) as pool:
            answers = list(pool.map(lambda n: self.ask(view, text=str(n), together=2, seconds=.2), range(6)))
        self.assertEqual(answers, [(str(n), None) for n in range(6)])
        ends = {mark['pid']: mark['time'] for mark in self.marks('end')}
        events = sorted(event for mark in self.marks('start') for event in ((mark['time'], 1), (ends[mark['pid']], -1)))
        open_now, most = 0, 0
        for _, change in events:
            open_now += change
            most = max(most, open_now)
        self.assertEqual(most, 2)

    def test_the_answer_is_stored_before_its_request_folder_is_removed(self):
        config = self.fixture()
        view = bulk_work._views(config)
        seen = []
        sweep = chat.sweep_request

        def record(config, path):
            stored, = [json.loads(saved.read_text()) for saved in (self.root/bulk_work.JOBS).glob('bulk-*/answer.json')]
            seen.append(((path/'request.txt').read_text(), stored['reply'], path.name))
            sweep(config, path)
        with patch.object(chat, 'sweep_request', side_effect=record):
            self.assertEqual(self.ask(view, text='kept'), ('kept', None))
        (text, reply, name), = seen
        # Instructions and text travel as one request text.
        self.assertEqual(text, bulk_work.SYSTEM+'\n\n'+json.dumps(dict(text='kept')))
        self.assertEqual((reply['answer'], reply['status'], reply['tokens'], reply['cleanup']),
                         ('kept', 'completed', 12, name))
        self.assertEqual(self.requests(), [])

    def test_the_identity_of_an_answer_names_its_record(self):
        config = self.fixture()
        answer = bulk_work.ask(bulk_work._views(config), 'large', json.dumps(dict(text='named')))
        job, = self.jobs()
        self.assertEqual(answer, ('named', None, job.name))

    def test_a_stored_answer_is_accounted_after_the_coordinator_was_killed(self):
        config = self.fixture()
        runner = self.runner('hold', dict(text='kept'))
        self.wait(lambda: any((job/'answer.json').is_file() for job in self.jobs()) and not self.requests(),
                  'the stored answer')
        runner.kill()
        runner.wait()
        self.assertEqual(usage.rows(config), [])
        job, = self.jobs()
        self.assertIn('chat_pending', json.loads((job/'request.json').read_text()))
        bulk_work.recover(config)
        row, = usage.rows(config)
        self.assertEqual((row['id'], row['status'], row['tokens'], row['day']),
                         (job.name+'/0', 'completed', 12, usage.day()))
        self.assertFalse({'key_name', 'cost'} & set(row))
        self.assertNotIn('chat_pending', json.loads((job/'request.json').read_text()))
        bulk_work.recover(config)
        self.assertEqual(len(usage.rows(config)), 1)
        self.assertEqual(usage.requests_today(config, 'text'), 1)

    def test_a_killed_coordinator_leaves_no_process_and_no_cost(self):
        config = self.fixture(dict(text=self.text(), direct=HTTP), tiers=dict(large=tier('text')),
                              limits={'fixture-key': 1})
        runner = self.runner('send', *HANGING)
        self.wait(lambda: len(self.marks('start')) == 3 and len(self.processes()) == 5 and len(self.guards()) == 3,
                  'three clients, two children and three guards')
        runner.kill()
        runner.wait()
        # Nobody ends the groups but their guards.
        self.wait(lambda: not self.processes() and not self.guards(), 'the end of the groups', seconds=10)
        leftovers = self.requests()
        self.assertEqual(len(leftovers), 3)
        self.assertEqual(sorted(chat.request_leftovers(config)), leftovers)
        self.assertEqual(usage.rows(config), [])
        key = {'fixture-key': dict(cost=0, unknown_cost_requests=0, limit=1)}
        self.assertEqual(usage.spending(config)['keys'], key)
        bulk_work.recover(config)
        rows = usage.rows(config)
        self.assertEqual([(row['status'], row['tokens'], row['day']) for row in rows],
                         [('interrupted', None, usage.day())]*3)
        self.assertFalse(any({'key_name', 'cost'} & set(row) for row in rows))
        self.assertEqual(usage.spending(config)['keys'], key)
        self.assertIsNone(usage.budget_reason(config, 'direct', reserve=.5))
        self.assertEqual(usage.requests_today(config, 'text'), 3)
        # The next request removes what the killed coordinator left.
        self.assertEqual(self.ask(bulk_work._views(config), text='after'), ('after', None))
        self.assertEqual(self.requests(), [])

    def test_a_stopped_coordinator_ends_its_commands_and_accounts_for_them(self):
        config = self.fixture()
        runner = self.runner('send', *HANGING)
        self.wait(lambda: len(self.marks('start')) == 3 and len(self.processes()) == 5, 'three clients and two children')
        runner.send_signal(signal.SIGTERM)
        output, errors = runner.communicate(timeout=30)
        self.assertEqual(runner.returncode, 0, errors)
        self.assertEqual(json.loads(output), [[None, 'response interrupted']]*3+['interrupted'])
        self.assertEqual(self.processes(), [])
        self.assertEqual(self.guards(), [])
        self.assertEqual(self.requests(), [])
        self.assertEqual(self.statuses(config), ['interrupted']*3)

    def test_another_process_keeps_off_the_folders_of_running_requests(self):
        config = self.fixture()
        runner = self.runner('send', *HANGING)
        self.wait(lambda: len(self.marks('start')) == 3, 'three clients')
        folders = self.requests()
        self.assertEqual(len(folders), 3)
        # A check and a request of this process find the folders of the other process in use.
        self.assertEqual(chat.request_leftovers(config), [])
        self.assertEqual(w.check(config, 'text')['text']['exists'], True)
        self.assertEqual(self.command(config, text='beside')['answer'], 'beside')
        self.assertEqual(self.requests(), folders)
        runner.send_signal(signal.SIGTERM)
        output, errors = runner.communicate(timeout=30)
        self.assertEqual(runner.returncode, 0, errors)
        self.assertEqual(json.loads(output), [[None, 'response interrupted']]*3+['interrupted'])
        self.assertEqual((self.requests(), self.processes(), self.guards()), ([], [], []))

    def test_a_cancelled_round_ends_its_commands_and_starts_no_other(self):
        config = self.fixture()
        view = bulk_work._views(config)
        with ThreadPoolExecutor(3) as pool:
            futures = [pool.submit(self.ask, view, **spec) for spec in HANGING]
            self.wait(lambda: len(self.marks('start')) == 3 and len(self.processes()) == 5,
                      'three clients and two children')
            began = time.monotonic()
            view.automatic_cancelled.set()
            answers = [future.result(timeout=30) for future in futures]
            seconds = time.monotonic()-began
        self.assertEqual(answers, [(None, 'response interrupted')]*3)
        self.assertLess(seconds, 10)
        self.assertEqual(self.processes(), [])
        self.assertEqual(self.guards(), [])
        self.assertEqual(self.requests(), [])
        self.assertEqual(self.statuses(config), ['interrupted']*3)
        jobs = self.jobs()
        self.assertEqual(self.ask(view), (None, 'worker interrupted'))
        self.assertEqual((len(self.marks('start')), self.jobs()), (3, jobs))

    def test_a_child_of_a_command_ends_with_it(self):
        config = self.fixture()
        self.assertEqual(self.ask(bulk_work._views(config), child=True), ('ready', None))
        self.assertEqual(self.processes(), [])
        self.assertEqual(self.requests(), [])

    def test_the_time_limit_ends_a_command_that_ignores_the_polite_signal(self):
        config = self.fixture(dict(text=self.text(time_limit=2)))
        self.assertEqual(self.ask(bulk_work._views(config), mode='stubborn', child=True), (None, 'response timeout'))
        self.assertEqual(self.statuses(config), ['timeout'])
        self.assertEqual(self.processes(), [])
        self.assertEqual(self.guards(), [])
        self.assertEqual(self.requests(), [])


class Limits(RouteCase):
    def pause(self, config):
        pause = w.scheduling(config)['pauses']['text']
        return pause['count'], pause['seconds']

    def test_a_limit_met_by_a_round_pauses_the_model_once(self):
        config = self.fixture()
        view = bulk_work._views(config)
        with ThreadPoolExecutor(4) as pool:
            answers = list(pool.map(lambda n: self.ask(view, mode='limit', together=4), range(4)))
        self.assertEqual(answers, [(None, 'response limited')]*4)
        self.assertEqual(self.pause(config), (1, 60))
        self.assertEqual(self.statuses(config), ['limited']*4)
        jobs = self.jobs()
        # While the pause runs, no command starts and no request is counted.
        self.assertEqual(self.ask(view), (None, 'model route paused'))
        self.assertEqual((len(self.marks('start')), self.jobs()), (4, jobs))
        data = w.scheduling(config)
        data['pauses']['text']['until'] = time.time()-1
        atomic_json(w.schedule_path(config), data)
        # The next round meets the limit again. A reported error counts whatever the exit status is.
        with ThreadPoolExecutor(8) as pool:
            answers = list(pool.map(lambda n: self.ask(view, mode='limit', exit=0, together=12), range(8)))
        self.assertEqual(answers, [(None, 'response limited')]*8)
        self.assertEqual(self.pause(config), (2, 120))
        self.assertEqual(self.requests(), [])

    def test_a_request_that_waited_for_its_turn_starts_no_command_for_a_paused_model(self):
        config = self.fixture(local=dict(text=dict(BOUNDS, parallel=1)))
        view = bulk_work._views(config)
        with ThreadPoolExecutor(2) as pool:
            answers = list(pool.map(lambda n: self.ask(view, mode='limit', seconds=.3), range(2)))
        self.assertEqual(sorted(answers, key=str), [(None, 'model route paused'), (None, 'response limited')])
        self.assertEqual((len(self.marks('start')), len(self.jobs()), self.statuses(config)), (1, 1, ['limited']))
        self.assertEqual(self.pause(config), (1, 60))

    def test_a_request_that_waited_for_its_turn_starts_no_command_in_a_cancelled_round(self):
        config = self.fixture(local=dict(text=dict(BOUNDS, parallel=1)))
        view = bulk_work._views(config)
        with ThreadPoolExecutor(2) as pool:
            futures = [pool.submit(self.ask, view, mode='hang') for _ in range(2)]
            self.wait(lambda: len(self.marks('start')) == 1 and usage.requests_today(config, 'text') == 2,
                      'one open and one waiting request')
            # Only the request whose command started is recorded.
            self.assertEqual(len(self.jobs()), 1)
            view.automatic_cancelled.set()
            answers = [future.result(timeout=30) for future in futures]
        self.assertEqual(sorted(answers, key=str), [(None, 'response interrupted'), (None, 'worker interrupted')])
        self.assertEqual((len(self.marks('start')), len(self.jobs()), self.statuses(config)), (1, 1, ['interrupted']))
        self.assertEqual((self.processes(), self.requests()), ([], []))

    def test_a_request_that_waited_for_its_turn_is_not_counted_after_a_kill(self):
        config = self.fixture(local=dict(text=dict(BOUNDS, parallel=1)))
        runner = self.runner('send', dict(mode='hang'), dict(mode='hang'))
        self.wait(lambda: len(self.marks('start')) == 1, 'one open request')
        # The other request waits for the place of the first one and has written nothing.
        time.sleep(.5)
        self.assertEqual((len(self.marks('start')), len(self.jobs())), (1, 1))
        runner.kill()
        runner.wait()
        self.wait(lambda: not self.processes() and not self.guards(), 'the end of the group', seconds=10)
        bulk_work.recover(config)
        self.assertEqual((self.statuses(config), usage.requests_today(config, 'text')), (['interrupted'], 1))

    def test_a_request_of_a_round_does_not_renew_its_pause_after_the_pause_ran_out(self):
        config = self.fixture()
        view = bulk_work._views(config)

        def expire():
            # The pause runs out, as after a minute. It keeps the time at which it was set.
            data = w.scheduling(config)
            pause = data['pauses']['text']
            now = time.time()
            pause.update(until=now-1, seconds=now-1-(pause['until']-pause['seconds']))
            atomic_json(w.schedule_path(config), data)
        with ThreadPoolExecutor(1) as pool:
            late = pool.submit(self.ask, view, mode='limit', together=2, seconds=1.5)
            self.assertEqual(self.ask(view, mode='limit', together=2), (None, 'response limited'))
            expire()
            self.assertEqual(late.result(timeout=30), (None, 'response limited'))
        pause = w.scheduling(config)['pauses']['text']
        self.assertEqual(pause['count'], 1)
        self.assertLess(pause['until'], time.time())
        # A request which started after the pause was set meets a limit of its own.
        self.assertEqual(self.ask(view, mode='limit'), (None, 'response limited'))
        self.assertEqual(self.pause(config), (2, 120))

    def test_the_last_pause_decides_by_the_start_of_a_request(self):
        config = self.fixture()
        now = time.time()
        atomic_json(w.schedule_path(config), dict(pauses=dict(text=dict(count=1, until=now-1, seconds=60)), cursors={}))
        for started in (now-61, now-200):
            w.pause(config, 'text', started=started)
            self.assertEqual(w.scheduling(config)['pauses']['text'], dict(count=1, until=now-1, seconds=60))
        w.pause(config, 'text', started=now-60)
        self.assertEqual(self.pause(config), (2, 120))

    def test_the_bound_of_a_day_counts_started_requests_across_a_restart(self):
        config = self.fixture(local=dict(text=dict(BOUNDS, daily_requests=3)))
        runner = self.runner('send', dict(text='one'), dict(mode='error'))
        output, errors = runner.communicate(timeout=60)
        self.assertEqual(runner.returncode, 0, errors)
        self.assertEqual(sorted(json.loads(output), key=str), [['one', None], [None, 'response failed']])
        self.assertEqual(usage.requests_today(config, 'text'), 2)
        view = bulk_work._views(config)
        self.assertEqual(self.ask(view, text='three'), ('three', None))
        jobs = self.jobs()
        self.assertEqual(self.ask(view), (None, 'model route paused'))
        self.assertEqual((len(self.marks('start')), self.jobs()), (3, jobs))
        self.assertEqual(usage.bound_reason(config, 'text'),
                         'daily request bound reached for model text; next day continues')
        with patch.object(usage, 'day', return_value='2999-01-01'):
            self.assertIsNone(usage.bound_reason(config, 'text'))
            self.assertEqual(self.ask(view, text='next day'), ('next day', None))
        self.assertEqual(self.statuses(config), ['completed']*3+['failed'])

    def test_open_requests_count_toward_the_bound_of_a_day(self):
        config = self.fixture(local=dict(text=dict(BOUNDS, daily_requests=2)))
        view = bulk_work._views(config)
        with ThreadPoolExecutor(3) as pool:
            answers = list(pool.map(lambda n: self.ask(view, together=2, seconds=.3), range(3)))
        self.assertEqual(sorted(answers, key=str), [('ready', None)]*2+[(None, 'model route paused')])
        self.assertEqual((len(self.marks('start')), len(self.jobs())), (2, 2))


class Order(RouteCase):
    def both(self, *order, **settings):
        config = self.fixture(dict(text=self.text(), direct=HTTP), tiers=dict(large=tier(*order)), **settings)
        return config, bulk_work._views(config)

    def test_the_first_model_of_a_tier_takes_the_request(self):
        config, view = self.both('text', 'direct')
        sender = Opener()
        with patch.object(http_chat, 'make_opener', return_value=sender):
            self.assertEqual(self.ask(view, text='from the command'), ('from the command', None))
        self.assertEqual(sender.calls, [])
        self.assertEqual([row['model'] for row in usage.rows(config)], ['text'])

    def test_a_paused_model_passes_the_request_on(self):
        config, view = self.both('text', 'direct')
        w.pause(config, 'text')
        sender = Opener(Response(completion('from the endpoint')))
        with patch.object(http_chat, 'make_opener', return_value=sender):
            self.assertEqual(self.ask(view), ('from the endpoint', None))
        self.assertEqual(self.marks('start'), [])
        row, = usage.rows(config)
        self.assertEqual((row['model'], row['key_name']), ('direct', 'fixture-key'))

    def test_a_model_at_the_bound_of_its_day_passes_the_request_on(self):
        config, view = self.both('text', 'direct', local=dict(text=dict(BOUNDS, daily_requests=1)))
        sender = Opener(Response(completion('from the endpoint')))
        with patch.object(http_chat, 'make_opener', return_value=sender):
            self.assertEqual(self.ask(view, text='from the command'), ('from the command', None))
            self.assertEqual(self.ask(view, text='from the command'), ('from the endpoint', None))
        self.assertEqual(len(self.marks('start')), 1)
        self.assertEqual([row['model'] for row in usage.rows(config)], ['text', 'direct'])

    def test_a_model_without_budget_passes_the_request_on(self):
        config, view = self.both('direct', 'text', limits={'fixture-key': .001})
        self.assertEqual(usage.budget_reason(config, 'direct', reserve=.01), UNFUNDED)
        with patch.object(http_chat, 'make_opener', side_effect=AssertionError('sent')):
            self.assertEqual(self.ask(view, text='from the command'), ('from the command', None))
        self.assertEqual([row['model'] for row in usage.rows(config)], ['text'])

    def test_the_round_waits_when_a_model_is_only_paused(self):
        for order in (('text', 'direct'), ('direct', 'text')):
            with self.subTest(order=order):
                config, view = self.both(*order, limits={'fixture-key': .001})
                w.pause(config, 'text')
                with patch.object(http_chat, 'make_opener', side_effect=AssertionError('sent')):
                    self.assertEqual(self.ask(view), (None, 'model route paused'))
                self.assertEqual((self.marks('start'), self.jobs(), usage.rows(config)), ([], [], []))

    def test_the_first_reason_stands_when_no_model_waits(self):
        models = dict(direct=HTTP, other=dict(HTTP, key='other-key'))
        config = self.fixture(models, limits={'fixture-key': .001, 'other-key': .001})
        with patch.object(http_chat, 'make_opener', side_effect=AssertionError('sent')):
            self.assertEqual(self.ask(bulk_work._views(config)), (None, UNFUNDED))


class Pass(RouteCase):
    class Plan:
        """The planner of a pass, reduced to given jobs."""
        def __init__(self, *specs):
            self.jobs = [dict(kind='build', tier='large', target=f'build:{n}', stamp='s', value=1, units=[],
                              text=json.dumps(spec)) for n, spec in enumerate(specs)]
            self.notes, self.snapshot, self.corpus = [], None, SimpleNamespace(text={}.get)

        def select(self, count, held=None):
            return list(self.jobs)

        def prune(self, job):
            return job

        def prompt(self, job):
            return job['text']

        def note(self, target, stamp, outcome, answer='', final=False, request=None, step=None):
            self.notes.append((target, outcome, answer))

    def advance(self, config, plan):
        """One pass of the bulk stage over the plan's jobs. Only its requests are real."""
        reserved, sleeps = [], []
        config.automatic_remaining = lambda: len(plan.jobs)
        config.reserve_automatic_job = lambda identity, target: reserved.append(target) or True
        with patch.object(bulk, 'measure', return_value=(object(), dict(functions_exact=0, code_bytes_exact=0))), \
                patch.object(bulk_work, 'Planner', return_value=plan), \
                patch.object(bulk_work.bulk_lines, 'align', return_value=False), \
                patch.object(bulk_work.bulk_counters, 'align', return_value=False), \
                patch.object(bulk_work.bulk_iostream, 'align', return_value=False), \
                patch.object(bulk_work.bulk_context, 'align', return_value=False), \
                patch.object(bulk_work.bulk_join, 'align', return_value=False), \
                patch.object(bulk_work.bulk_shared, 'align', return_value=False), \
                patch.object(bulk_work.bulk_place, 'align', return_value=False), \
                patch.object(auto_advance, '_paused', return_value=False), \
                patch.object(bulk, 'scoring', return_value=nullcontext()), \
                patch.object(bulk, 'accept', return_value=([], {})), patch.object(bulk_work, 'log'), \
                patch.object(bulk_work, 'time', SimpleNamespace(time=time.time, sleep=sleeps.append)):
            result = bulk_work.advance(config)
        return result, reserved, sleeps

    def test_a_limit_makes_this_pass_and_the_next_wait_without_a_command(self):
        config = self.fixture()
        plan = self.Plan(*[dict(mode='limit', together=4)]*4)
        result, reserved, sleeps = self.advance(config, plan)
        self.assertEqual((result['status'], result['reason'], result['jobs']), ('waiting', 'response limited', 0))
        self.assertIn(result['status'], bulk.ACTIVE)
        self.assertEqual((sleeps, len(reserved)), ([2]*30, 4))
        self.assertEqual(w.scheduling(config)['pauses']['text']['count'], 1)
        jobs = self.jobs()
        result, again, sleeps = self.advance(config, plan)
        self.assertEqual((result['status'], result['reason'], result['jobs']), ('waiting', 'model route paused', 0))
        self.assertEqual(sleeps, [2]*30)
        self.assertEqual((len(self.marks('start')), self.jobs()), (4, jobs))
        # The pass before claimed its jobs. A pass of a held tier claims nothing, and no attempt is used up.
        self.assertEqual((len(reserved), again), (4, []))
        self.assertEqual(plan.notes, [])
        self.assertEqual(w.scheduling(config)['pauses']['text']['count'], 1)

    def test_a_failed_request_uses_no_attempt_and_an_answer_uses_one(self):
        config = self.fixture()
        plan = self.Plan(dict(mode='error'))
        result, _, sleeps = self.advance(config, plan)
        self.assertEqual((result['status'], result['reason'], result['jobs']), ('waiting', 'response failed', 0))
        self.assertEqual((plan.notes, sleeps), ([], [2]*30))
        plan = self.Plan(dict(text='no change'))
        result, _, sleeps = self.advance(config, plan)
        self.assertEqual((result['status'], result['jobs'], sleeps), ('measured', 1, []))
        self.assertEqual(plan.notes, [('build:0', 'no replacement in the reply', 'no change')])

    def test_the_bound_of_a_day_makes_the_next_pass_wait(self):
        config = self.fixture(local=dict(text=dict(BOUNDS, daily_requests=1)))
        plan = self.Plan(dict(text='no change'))
        self.assertEqual(self.advance(config, plan)[0]['status'], 'measured')
        result, _, sleeps = self.advance(config, plan)
        self.assertEqual((result['status'], result['reason'], result['jobs']), ('waiting', 'model route paused', 0))
        self.assertEqual((len(self.marks('start')), len(self.jobs()), sleeps), (1, 1, [2]*30))

    class Tiers(Plan):
        def __init__(self, *specs):
            self.jobs = [dict(kind='build', tier=name, target=f'build:{n}', stamp='s', value=1, units=[],
                              text=json.dumps(spec)) for n, (name, spec) in enumerate(specs)]
            self.notes, self.snapshot, self.corpus = [], None, SimpleNamespace(text={}.get)

    def two(self, **run):
        """The entry of the medium tier has used up its bound of the day. The entry of the large tier is free."""
        config = self.fixture(dict(held=self.text(), free=self.text()),
                              tiers=dict(medium=dict(tier('held'), max_code_bytes=512), large=tier('free')),
                              local=dict(held=dict(BOUNDS, daily_requests=1), free=BOUNDS), run=run)
        self.assertEqual(bulk_work.ask(bulk_work._views(config), 'medium', json.dumps(dict(text='used')))[:2], ('used', None))
        return config

    def test_a_held_tier_leaves_the_requests_of_the_other_tier_alone(self):
        config = self.two()

        def plan():
            return self.Tiers(*[('large', dict(text=f'first {n}', seconds=.3)) for n in range(5)],
                              ('medium', dict(text='held')),
                              *[('large', dict(text=f'then {n}', seconds=.3)) for n in range(4)])
        first = plan()
        result, reserved, sleeps = self.advance(config, first)
        self.assertEqual((result['status'], result.get('reason'), result['jobs'], result['remaining'], sleeps),
                         ('measured', None, 9, 1, []))
        self.assertEqual(sorted(row['status'] for row in usage.rows(config) if row['model'] == 'free'), ['completed']*9)
        self.assertEqual((usage.requests_today(config, 'free'), usage.requests_today(config, 'held')), (9, 1))
        # The held job was not selected: it claimed nothing and used no attempt.
        self.assertNotIn('build:5', reserved)
        self.assertEqual(sorted(note[0] for note in first.notes), sorted(f'build:{n}' for n in range(10) if n != 5))
        # An entry which reaches its bound after the selection sends nothing either, and the round goes on.
        later = plan()
        with patch.object(bulk_work, '_held', return_value=False):
            result, reserved, sleeps = self.advance(config, later)
        self.assertEqual((result['status'], result['reason'], result['jobs'], sleeps),
                         ('measured', 'model route paused', 9, []))
        self.assertEqual((usage.requests_today(config, 'free'), usage.requests_today(config, 'held')), (18, 1))
        self.assertIn('build:5', reserved)
        self.assertEqual(sorted(note[0] for note in later.notes), sorted(f'build:{n}' for n in range(10) if n != 5))
        starts = len(self.marks('start'))
        result, _, sleeps = self.advance(config, self.Tiers(('medium', dict(text='held'))))
        self.assertEqual((result['status'], result['reason'], result['jobs'], sleeps),
                         ('waiting', 'model route paused', 0, [2]*30))
        self.assertEqual(len(self.marks('start')), starts)

    def test_every_other_reason_ends_the_round_and_names_the_pass(self):
        config = self.two(parallel_jobs=2)
        plan = self.Tiers(('large', dict(mode='hang')), ('large', dict(mode='error')), ('large', dict(text='never')))
        result, _, _ = self.advance(config, plan)
        self.assertEqual((result['status'], result['reason'], result['jobs']), ('waiting', 'response failed', 0))
        self.assertEqual((len(self.marks('start')), self.statuses(config)), (3, ['completed', 'failed', 'interrupted']))
        # A tier which reached its bound after the selection and answered first does not name the pass.
        with patch.object(bulk_work, '_held', return_value=False):
            result, _, _ = self.advance(config, self.Tiers(('medium', dict(text='held')), ('large', dict(mode='error'))))
        self.assertEqual((result['status'], result['reason'], result['jobs']), ('waiting', 'response failed', 0))
        self.assertEqual(plan.notes, [])

    def test_a_pass_without_an_approved_route_asks_nothing(self):
        config = self.fixture(local=dict(text=dict(model='fixture-model', effort='deep')))
        result, reserved, _ = self.advance(config, self.Plan(dict(text='never asked')))
        self.assertEqual((result['status'], result['reason'], reserved), ('idle', 'no accounted parallel route', []))
        # A paused entry does not make such a pass wait.
        w.pause(config, 'text')
        result, reserved, sleeps = self.advance(config, self.Plan(dict(text='never asked')))
        self.assertEqual((result['status'], result['reason'], reserved, sleeps),
                         ('idle', 'no accounted parallel route', [], []))
        self.assertEqual(self.marks('start'), [])


class Answers(RouteCase):
    def test_a_json_answer_is_read_from_its_members(self):
        config = self.fixture()
        result = self.command(config, text='plain')
        self.assertEqual((result['status'], result['answer'], result['tokens'], result['exit_status']),
                         ('completed', 'plain', 12, 0))
        reported = 'chat answer: the command reported an error: The selected model does not exist.'
        for spec, reason in ((dict(mode='garbage'), 'chat answer: expected one JSON object'),
                             (dict(mode='tokens'), 'chat answer: token member missing or not a count'),
                             (dict(mode='error'), reported), (dict(mode='error', exit=0), reported)):
            with self.subTest(spec=spec):
                result = self.command(config, **spec)
                self.assertEqual((result['status'], result['reason']), ('failed', reason))
                self.assertNotIn('answer', result)
                self.assertEqual(self.requests(), [])
        # A failure which names no limit pauses nothing.
        self.assertEqual(w.scheduling(config)['pauses'], {})
        result = self.command(config, mode='limit')
        self.assertEqual((result['status'], result['exit_status']), ('limited', 1))
        self.assertIn('usage limit', result['limit_message'])
        self.assertEqual(w.scheduling(config)['pauses']['text']['count'], 1)
        with self.assertRaisesRegex(ReconError, 'models.text: paused'):
            w.validate_run(config, 'large', 'text', w.create_job(config, 'large', ['f']))

    def test_a_member_that_is_missing_fails_the_request(self):
        absent = 'chat answer: token member missing or not a count'
        # The counts which the client reported stand, whatever else is missing.
        for changes, reason, tokens in ((dict(answer_key='absent'), 'chat answer: answer member missing or not text', 12),
                                        (dict(error_key='absent'), 'chat answer: error member missing or not a boolean',
                                         None),
                                        (dict(tokens_keys=['usage.absent']), absent, None),
                                        (dict(tokens_keys=['usage']), absent, None)):
            with self.subTest(changes=changes):
                result = self.command(self.fixture(dict(text=self.text(**changes))))
                self.assertEqual((result['status'], result['reason'], result['tokens']), ('failed', reason, tokens))
                self.assertNotIn('answer', result)
        result = self.command(self.fixture(dict(text=self.text(error_key=None, tokens_keys=None))), text='bare')
        self.assertEqual((result['status'], result['answer'], result['tokens']), ('completed', 'bare', None))

    def test_the_sizes_of_an_answer_are_bounded(self):
        config = self.fixture(extra='[chat]\nanswer_bytes = 1024\n')
        result = self.command(config, text='x'*1024)
        self.assertEqual((result['status'], len(result['answer'])), ('completed', 1024))
        result = self.command(config, text='x'*1025)
        self.assertEqual((result['status'], result['reason']), ('failed', 'chat answer: byte limit exceeded'))
        result = self.command(config, mode='flood', bytes=1024*6+chat.JSON_OVERHEAD+1)
        self.assertEqual((result['status'], result['reason']), ('failed', 'chat answer: stdout byte limit exceeded'))
        self.assertEqual(self.requests(), [])

    def test_a_listed_environment_is_all_a_command_gets(self):
        config = self.fixture(dict(text=self.text(environment=['PATH', 'RECON_FIXTURE_SHOWN', 'RECON_FIXTURE_ABSENT'])))
        with patch.dict(os.environ, RECON_FIXTURE_SHOWN='shown', RECON_FIXTURE_HIDDEN='hidden'):
            seen = json.loads(self.command(config, mode='environment')['answer'])
            folder, = [mark['cwd'] for mark in self.marks('start')]
            # The interpreter of the client may add variables of its own.
            self.assertLessEqual(set(seen), {'PATH', 'RECON_FIXTURE_SHOWN', 'TMPDIR', '__CF_USER_TEXT_ENCODING', 'LC_CTYPE'})
            self.assertEqual((seen['PATH'], seen['RECON_FIXTURE_SHOWN'], os.path.realpath(seen['TMPDIR'])),
                             (os.environ['PATH'], 'shown', folder))
            seen = json.loads(self.command(self.fixture(), mode='environment')['answer'])
            self.assertEqual((seen['RECON_FIXTURE_SHOWN'], seen['RECON_FIXTURE_HIDDEN']), ('shown', 'hidden'))
            self.assertLessEqual(set(os.environ)-{'TMPDIR'}, set(seen))
            self.assertIn('/state/requests/request-', seen['TMPDIR'])


class Routes(RouteCase):
    def test_http_only_refuses_the_command_route(self):
        with self.assertRaisesRegex(ReconError, 'models.text: command workers forbidden by run.http_only'):
            self.fixture(run=dict(http_only=True))
        self.assertEqual(self.marks('start'), [])

    def test_a_route_without_its_bounds_or_its_limit_gets_no_parallel_work(self):
        for models, local in ((dict(text=self.text()), dict(model='fixture-model', effort='deep')),
                              (dict(text=self.text()), dict(model='fixture-model', effort='deep', parallel=2)),
                              (dict(text=self.text()), dict(model='fixture-model', effort='deep', daily_requests=9)),
                              (dict(text=self.text(limit_pattern=None)), BOUNDS)):
            with self.subTest(local=local):
                config = self.fixture(models, local=dict(text=local))
                self.assertEqual((config.parallel_jobs, config.automatic_models), (1, frozenset()))
        config = self.fixture()
        self.assertEqual((config.parallel_jobs, config.automatic_models), (8, {'text'}))

    def test_parallel_work_refuses_a_model_that_no_tier_selects(self):
        config = self.fixture(dict(text=self.text(), other=self.text()), tiers=dict(large=tier('text')))
        view = bulk_work._views(config)
        w.require_transport(view, 'text')
        with self.assertRaisesRegex(ReconError, 'models.other: parallel workers require an approved HTTP route or a '
                                                'bounded command route'):
            w.require_transport(view, 'other')

    def test_every_selected_model_must_be_an_approved_route(self):
        text = dict(kind='chat', transport='command', limit_pattern='limit', parallel=2, daily_requests=5)
        data = dict(run=dict(parallel_jobs=3), spending=dict(provider_managed=['direct']),
                    tiers=dict(medium=dict(models=['a']), large=dict(models=['b', 'a'])),
                    models=dict(a=text, b=dict(kind='chat', key='direct')))
        config = SimpleNamespace(root=self.root, data=data)
        supervisor._configure(config)
        self.assertEqual((config.parallel_jobs, config.automatic_models), (3, {'a', 'b'}))
        for model in (dict(kind='command', limit_pattern='limit'), dict(text, kind='command'),
                      dict(text, limit_pattern=''), dict(kind='chat', key='unguarded')):
            data['models']['a'] = model
            supervisor._configure(config)
            self.assertEqual((config.parallel_jobs, config.automatic_models), (1, frozenset()))
        data['models']['a'] = text
        for run in (dict(parallel_jobs=3, http_only=True), dict(parallel_jobs=1), {}):
            data['run'] = run
            supervisor._configure(config)
            self.assertEqual((config.parallel_jobs, config.automatic_models), (1, frozenset()))

    def test_the_http_route_is_served_and_accounted_as_before(self):
        config = self.fixture(dict(direct=HTTP), run=dict(http_only=True))
        self.assertEqual((config.parallel_jobs, config.automatic_models), (8, {'direct'}))
        sender = Opener(Response(completion('from the endpoint')))
        with patch.object(http_chat, 'make_opener', return_value=sender):
            self.assertEqual(bulk_work.ask(bulk_work._views(config), 'large', 'text')[:2], ('from the endpoint', None))
        self.assertEqual(len(sender.calls), 1)
        job, = self.jobs()
        data = json.loads((job/'request.json').read_text())
        run, = data['runs']
        self.assertNotIn('chat_pending', data)
        self.assertEqual((run['model'], run['key_name'], run['status'], run['tokens']),
                         ('direct', 'fixture-key', 'completed', 120))
        self.assertNotIn('day', run)
        row, = usage.rows(config)
        self.assertEqual((row['id'], row['key_name'], row['day'], row['tokens']),
                         (job.name+'/0', 'fixture-key', usage.day(), 120))
        self.assertAlmostEqual(row['cost'], .000275)
        self.assertNotIn('status', row)
        self.assertEqual(usage.spending(config)['keys']['fixture-key']['cost'], row['cost'])
        self.assertEqual((self.requests(), self.marks('start')), ([], []))

    def test_requests_of_a_command_route_are_no_spending_of_a_key(self):
        config = self.fixture(dict(text=self.text(), direct=HTTP), tiers=dict(large=tier('text', 'direct')),
                              limits={'fixture-key': 1})
        view = bulk_work._views(config)
        self.assertEqual(self.ask(view), ('ready', None))
        self.assertEqual(self.ask(view, mode='error'), (None, 'response failed'))
        self.assertEqual(usage.spending(config)['keys'], {'fixture-key': dict(cost=0, unknown_cost_requests=0, limit=1)})
        self.assertEqual(self.statuses(config), ['completed', 'failed'])
        # The status lists them among the runs of the entry without a known cost, like every command run.
        summary = usage.summary(config)['text']
        self.assertEqual((summary['runs'], summary['cost'], summary['unknown_cost_runs']), (2, None, 2))

    def test_recorded_command_requests_are_no_records_of_the_spending_replay(self):
        config = self.fixture(dict(text=self.text(), direct=HTTP),
                              tiers=dict(medium=dict(tier('direct'), max_code_bytes=512), large=tier('text')),
                              limits={'fixture-key': 1})
        view = bulk_work._views(config)
        sender = Opener(*[Response(completion('from the endpoint')) for _ in range(3)])
        with patch.object(w, 'MAX_ENTRIES', 3), patch.object(http_chat, 'make_opener', return_value=sender):
            for n in range(4):
                self.assertEqual(self.ask(view, text=str(n)), (str(n), None))
            self.assertIsNone(usage.budget_reason(config, 'direct', reserve=.01))
            # The requests of a key stay records of its spending.
            for _ in range(3):
                self.assertEqual(bulk_work.ask(view, 'medium', 'text')[:2], ('from the endpoint', None))
            self.assertIsNone(usage.budget_reason(config, 'direct', reserve=.01))
        with patch.object(w, 'MAX_ENTRIES', 2), self.assertRaisesRegex(ReconError, 'worker spending: manifest cap reached'):
            usage.budget_reason(config, 'direct', reserve=.01)

    def test_a_model_check_is_refused_at_the_bound_of_a_day_and_not_counted(self):
        config = self.fixture(local=dict(text=dict(BOUNDS, daily_requests=2)))
        view = bulk_work._views(config)
        self.assertEqual(self.ask(view), ('ready', None))
        # The fixed request of the check is no instruction for the stand-in, so it fails before its start mark.
        self.assertEqual(http_chat.check(config, 'text')['status'], 'failed')
        self.assertEqual((usage.requests_today(config, 'text'), len(usage.rows(config))), (1, 2))
        self.assertEqual(self.ask(view), ('ready', None))
        result = http_chat.check(config, 'text')
        self.assertEqual((result['status'], result['reason']),
                         ('budget', 'daily request bound reached for model text; next day continues'))
        self.assertEqual((len(self.marks('start')), len(usage.rows(config))), (2, 3))


class Waiting(unittest.TestCase):
    """The supervisor while the bulk stage waits for a command text route."""
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        text = dict(kind='chat', transport='command', limit_pattern='limit', parallel=2, daily_requests=2)
        self.config = SimpleNamespace(root=self.root, data=dict(
            run=dict(parallel_jobs=3), spending={}, tiers=dict(large=dict(models=['text'])), models=dict(text=text)))
        waiting = dict(study=dict(status='validated'), production=dict(status='current'),
                       bulk=dict(status='waiting', jobs=0, reason='model route paused'))
        self.step = self.enterContext(patch.object(auto_advance, 'run', return_value=waiting))
        self.enterContext(patch.object(auto_dashboard, 'run', side_effect=lambda c, go: go()))
        self.enterContext(patch.object(supervisor.time, 'sleep'))
        self.enterContext(patch.object(supervisor, 'log'))

    def run_passes(self):
        result = supervisor.run(self.config, passes=30)
        return result['status'], result.get('reason'), result['passes'], self.step.call_count

    def test_a_route_that_answers_no_request_is_waited_for_a_bounded_time(self):
        self.assertEqual(self.run_passes(), ('idle', 'no progress', 21, 21))

    def test_a_paused_route_is_waited_out(self):
        atomic_json(w.schedule_path(self.config), dict(
            pauses=dict(text=dict(count=1, until=time.time()+600, seconds=60)), cursors={}))
        self.assertEqual(self.run_passes(), ('complete', 'pass limit', 30, 30))

    def test_a_failing_route_is_waited_for_a_bounded_time_while_another_is_paused(self):
        atomic_json(w.schedule_path(self.config), dict(
            pauses=dict(text=dict(count=1, until=time.time()+600, seconds=60)), cursors={}))
        self.step.return_value = dict(self.step.return_value,
                                      bulk=dict(status='waiting', jobs=0, reason='response failed'))
        self.assertEqual(self.run_passes(), ('idle', 'no progress', 21, 21))

    def test_a_route_at_the_bound_of_its_day_is_waited_out(self):
        rows = [dict(id=f'bulk-{n}/0', model='text', day=usage.day(), status='completed') for n in range(2)]
        path = self.root/'state/usage.jsonl'
        path.parent.mkdir(parents=True)
        path.write_text(''.join(json.dumps(row)+'\n' for row in rows))
        self.assertEqual(self.run_passes(), ('complete', 'pass limit', 30, 30))


class Settings(RootCase):
    fixture_config = test_worker_config.WorkerConfigTests.fixture

    def fixture(self):
        c = self.fixture_config()
        local = dict(model='fixture-model', effort='deep', parallel=4, daily_requests=800)
        c.data['models']['text'] = dict(
            kind='chat', transport='command', enabled=True, time_limit=60, argv=[sys.executable, '{model}', '{effort}'],
            efforts=['deep'], stdin=True, answer='json', answer_key='result', error_key='is_error',
            tokens_keys=['usage.output_tokens', 'tokens'], environment=['HOME', 'PATH'], limit_pattern='LIMIT', **local)
        c.local['models']['text'] = local
        c.data['models']['first']['environment'] = ['HOME']
        c.validate()
        return c

    def test_invalid_route_values_fail_at_their_own_rule(self):
        c = self.fixture()
        cases = [('text', 'answer_key', None, 'text.answer_key: expected a member name'),
                 ('text', 'answer_key', 'two words', 'answer_key: expected a member name'),
                 ('text', 'answer_key', 3, 'answer_key: expected a member name'),
                 ('text', 'error_key', '', 'error_key: expected a member name'),
                 ('text', 'error_key', 'result', 'error_key: expected a member other than the answer'),
                 ('text', 'tokens_keys', [], 'tokens_keys: expected unique member paths'),
                 ('text', 'tokens_keys', 'usage', 'tokens_keys: expected unique member paths'),
                 ('text', 'tokens_keys', ['a', 'a'], 'tokens_keys: expected unique member paths'),
                 ('text', 'tokens_keys', ['a..b'], 'tokens_keys: expected unique member paths'),
                 ('text', 'tokens_keys', ['a.b.c.d.e'], 'tokens_keys: expected unique member paths'),
                 ('text', 'tokens_keys', [f'm{n}' for n in range(17)], 'tokens_keys: expected unique member paths'),
                 ('text', 'tokens_pattern', '([0-9]+)', 'tokens_keys and tokens_pattern exclude each other'),
                 ('text', 'answer', 'stdout', 'answer_key, error_key and tokens_keys require answer json'),
                 ('text', 'answer', 'other', 'answer file, stdout or json'),
                 ('text', 'environment', 'HOME', 'text.environment: expected unique variable names'),
                 ('text', 'environment', ['HOME', 'HOME'], 'environment: expected unique variable names'),
                 ('text', 'environment', ['TMPDIR'], 'TMPDIR is always the run folder'),
                 ('text', 'environment', ['A=B'], 'environment: expected unique variable names'),
                 ('text', 'environment', [1], 'environment: expected unique variable names'),
                 ('text', 'environment', [f'V{n}' for n in range(65)], 'environment: expected unique variable names'),
                 ('text', 'parallel', 0, r'text.parallel: set an integer in 1\.\.12 in the local file only'),
                 ('text', 'parallel', 13, 'parallel: set an integer'), ('text', 'parallel', True, 'parallel: set an integer'),
                 ('text', 'parallel', 5, 'parallel: set an integer'),
                 ('text', 'daily_requests', 0, r'daily_requests: set an integer in 1\.\.100000 in the local file only'),
                 ('text', 'daily_requests', 100001, 'daily_requests: set an integer'),
                 ('text', 'batch', True, 'text: chat keys on command model'),
                 ('text', 'batch', False, 'text: chat keys on command model'),
                 ('text', 'batch_price', .5, 'text: chat keys on command model'),
                 ('first', 'answer_key', 'result', 'first: chat transport keys on command model'),
                 ('first', 'tokens_keys', ['a'], 'chat transport keys on command model'),
                 ('first', 'parallel', 2, r'first.parallel: set an integer in 1\.\.12 in the local file only'),
                 ('first', 'daily_requests', 2, r'first.daily_requests: set an integer in 1\.\.100000 in the local'),
                 ('first', 'environment', ['TMPDIR'], 'first.environment: expected unique variable names')]
        for name, field, value, message in cases:
            data = copy.deepcopy(c.data)
            data['models'][name][field] = value
            if value is None:
                del data['models'][name][field]
            with self.subTest(field=field, value=value), self.assertRaisesRegex(ReconError, message):
                w.validate(data['models'], data['tiers'], c.local)

    def test_an_agent_command_gets_its_listed_environment(self):
        c = self.fixture()
        script = self.root/'show_environment.py'
        script.write_text('import json, os\nprint("ENVIRONMENT "+json.dumps(dict(os.environ)))\n')
        c.data['models']['first'].update(argv=[sys.executable, str(script), '{job}', '{prompt}'],
                                         environment=['PATH', 'RECON_FIXTURE_SHOWN'])
        folder = w.create_job(c, 'small', ['function'])
        with patch.dict(os.environ, RECON_FIXTURE_SHOWN='shown', RECON_FIXTURE_HIDDEN='hidden'):
            w.run(c, 'small', 'first', folder, trial=True)
        line, = [line for line in (folder/'log.txt').read_text().splitlines() if line.startswith('ENVIRONMENT ')]
        seen = json.loads(line.removeprefix('ENVIRONMENT '))
        self.assertLessEqual(set(seen), {'PATH', 'RECON_FIXTURE_SHOWN', 'TMPDIR', '__CF_USER_TEXT_ENCODING', 'LC_CTYPE'})
        self.assertEqual((seen['RECON_FIXTURE_SHOWN'], seen['TMPDIR']), ('shown', str(folder/'work/tmp')))


class Prepared(RootCase):
    """The committed entries of a text client which prints one JSON object, with local values set."""
    def setUp(self):
        super().setUp()
        (self.root/'recon.toml').write_bytes((PACKAGE_ROOT/'recon.toml').read_bytes())
        local = table('run', dict(parallel_jobs=4))
        for name, effort in (('chat-json-medium', 'medium'), ('chat-json-high', 'high')):
            local += table('models.'+name, dict(model='fixture-model', effort=effort, parallel=4,
                                                daily_requests=800, enabled=True))
        for name, model in (('small', 'chat-json-medium'), ('medium', 'chat-json-medium'),
                            ('large', 'chat-json-high'), ('design', 'chat-json-high')):
            local += table('tiers.'+name, dict(models=[model]))
        (self.root/'recon.local.toml').write_text(local)
        self.config = Config(self.root)
        self.settings = self.config.data['models']['chat-json-high']

    def test_they_make_a_bounded_route_for_parallel_work(self):
        supervisor._configure(self.config)
        self.assertEqual((self.config.parallel_jobs, self.config.automatic_models),
                         (4, {'chat-json-medium', 'chat-json-high'}))
        argv = w.resolved(self.config, 'chat-json-high', self.root/'state/requests/request-fixture')
        self.assertEqual(argv[1:6], ['-p', '--model', 'fixture-model', '--effort', 'high'])
        # No tools: the argument after the option is empty.
        self.assertEqual(argv[argv.index('--tools')+1], '')
        self.assertEqual(self.settings['environment'], ['HOME', 'USER', 'LOGNAME', 'PATH', 'LANG'])
        self.assertEqual(self.config.data['models']['chat-low']['environment'], self.settings['environment'])

    def test_they_read_the_measured_output_of_the_client(self):
        answer = dict(type='result', subtype='success', is_error=False, result='ready 7', stop_reason='end_turn',
                      num_turns=1, total_cost_usd=0.005268, usage=dict(
                          input_tokens=2, cache_creation_input_tokens=640, cache_read_input_tokens=0, output_tokens=7))
        reply = chat.json_answer(self.settings, json.dumps(answer).encode(), 2**20, 2**20)
        self.assertEqual((reply['reason'], reply['answer'], reply['tokens']), (None, 'ready 7', 649))
        refused = dict(type='result', subtype='success', is_error=True, api_error_status=404, total_cost_usd=0,
                       terminal_reason='api_error', result="There's an issue with the selected model (fixture-model). "
                                                           'It may not exist or you may not have access to it.')
        reply = chat.json_answer(self.settings, json.dumps(refused, separators=(',', ':')).encode(), 2**20, 2**20)
        self.assertTrue(reply['reported'])
        self.assertIsNone(re.search(self.settings['limit_pattern'], json.dumps(refused, separators=(',', ':'))))
        for limited in (dict(refused, api_error_status=429, result="You've hit your limit"),
                        dict(refused, api_error_status=429, result='Request rejected')):
            with self.subTest(limited=limited):
                for separators in ((',', ':'), (', ', ': ')):
                    self.assertRegex(json.dumps(limited, separators=separators), self.settings['limit_pattern'])


class LocalValues(RouteCase):
    def test_the_bounds_of_a_route_are_local_values(self):
        for field in ('parallel', 'daily_requests'):
            with self.subTest(field=field), self.assertRaisesRegex(
                    ReconError, 'models: model, effort, parallel and daily_requests belong in the local file only'):
                self.fixture(dict(text=self.text(**{field: 2})))

    def test_an_http_model_takes_no_key_of_a_command_route(self):
        for changes, local in ((dict(environment=['HOME']), PRICES), (dict(answer_key='result'), PRICES),
                               (dict(error_key='failed'), PRICES), (dict(tokens_keys=['tokens']), PRICES),
                               ({}, dict(PRICES, parallel=2)), ({}, dict(PRICES, daily_requests=2))):
            with self.subTest(changes=changes, local=local), \
                    self.assertRaisesRegex(ReconError, 'models.direct: command keys on chat model'):
                self.fixture(dict(direct=dict(HTTP, **changes)), local=dict(direct=local))


if __name__ == '__main__':
    unittest.main()
