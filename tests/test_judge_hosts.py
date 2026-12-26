"""Judge hosts. A host here is a local process which runs the same worker, without any network."""
from concurrent.futures import ThreadPoolExecutor
import contextlib
import hashlib
import io
import itertools
import json
import os
from pathlib import Path
import shlex
import stat
import subprocess
import sys
import tempfile
import threading
import time
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import bulk, bulk_rows, judge_hosts, judge_worker
from recon.config import Config, ReconError
from test_match_unit_data import data_pair

RELAY = Path(__file__).with_name('judge_relay.py')
KINDS = (dict(bss=True, named=True), dict(bss=True, named=True, wrong=True), dict(bss=True), dict(writable=True),
         dict(bss=True, named=True, common=True), dict(), dict(referenced=False), dict(writable=True, extra=4))


ARGV = judge_hosts.argv


def local(code):
    """The worker as judge_hosts.argv starts it on a host, without SSH and nice."""
    words = shlex.split(ARGV(dict(host='judge@local.example', identity_file='/keys/local'), code)[-1])
    return [sys.executable]+words[words.index('python3')+1:]


def changed(rows):
    """Rows as a host which judges otherwise gives them."""
    rows = json.loads(json.dumps(rows))
    rows[0][4] = 12.5
    return rows


def relay(mode, count):
    return lambda host, code: [sys.executable, '-I', '-B', str(RELAY), mode, str(count), code]


class Hosts(unittest.TestCase):
    """One original and objects of several kinds, also two which are no objects at all."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.program = self.root/'program'
        self.program.write_bytes(data_pair(bss=True, named=True)[0].build())
        objects = [data_pair(**kinds)[1].build() for kinds in KINDS]+[b'not an object', b'\x7fELF'+bytes(60)]
        self.items = []
        for number, data in enumerate(objects*2):
            folder = self.root/'objects'/str(number)
            folder.mkdir(parents=True)
            (folder/'unit.o').write_bytes(data)
            self.items.append((str(folder/'unit.o'), 1, hashlib.sha256(b'%d' % number).hexdigest()))
        self.enterContext(patch.multiple(bulk_rows, _original=None, _names=None, _measurement=None))
        bulk_rows.load(self.program)
        self.expected = [bulk_rows.rows(path, record) for path, record, _ in self.items]
        self.key = self.root/'key'
        self.key.write_text('')
        self.lines = self.enterContext(patch.object(judge_hosts, 'log'))

    def config(self, *workers, percent=None):
        hosts = [dict(host=f'judge@host{n}.example', identity_file=str(self.key), root=str(self.root/f'host{n}'),
                      workers=count) for n, count in enumerate(workers)]
        value = dict(hosts=hosts, **({} if percent is None else dict(audit_percent=percent)))
        return SimpleNamespace(root=self.root, data=dict(judge_hosts=value))

    def judge(self, config, command=None, slow=0.2):
        """Rows of every item. The local process is slowed down, so that the hosts take a part."""
        def score(item):
            import time
            time.sleep(slow)
            return bulk._score(item)
        with patch.object(judge_hosts, 'argv', command or (lambda host, code: local(code))), \
                ThreadPoolExecutor(1) as pool, \
                judge_hosts.Dispatcher(config, self.program, pool, 1, bulk._save, rows=bulk._rows) as d:
            self.ready(d)
            rows = d.map(score, self.items)
            self.dispatcher = d
        return rows

    def ready(self, dispatcher):
        """Wait until every worker of every host greeted or its host was dropped."""
        import time
        dispatcher.start()
        end = time.monotonic()+60
        while time.monotonic() < end and not all(h.dropped or h.greeted == h.settings['workers']
                                                 for h in dispatcher.hosts):
            time.sleep(0.05)

    def saved(self):
        return [json.loads(Path(path).with_name('score.json').read_bytes()) for path, _, _ in self.items]

    def said(self):
        return [' '.join(map(str, c.args)) for c in self.lines.call_args_list]

    def assertRows(self, rows):
        self.assertEqual(json.dumps(rows), json.dumps(self.expected))
        saved = self.saved()
        self.assertEqual([{k: v for k, v in s.items() if k != 'host'} for s in saved],
                         [dict(stamp=s, rows=r) for (_, _, s), r in zip(self.items, self.expected)])
        # A score of a host names the code which carried its rows.
        self.assertEqual({s['host'] for s in saved if 'host' in s} - {judge_hosts.transport()}, set())

    def test_a_host_gives_the_rows_of_this_computer(self):
        rows = self.judge(self.config(2))
        self.assertRows(rows)
        host = self.dispatcher.hosts[0]
        self.assertIsNone(host.dropped)
        self.assertGreater(host.count, 0)
        # One object of the host at least is judged again here.
        self.assertGreaterEqual(self.dispatcher.audited, 1)
        self.assertIn('of them judged again here', self.said()[-1])
        # The store of the host is private and holds the original under its hash.
        folder = self.root/'host0'
        self.assertEqual(stat.S_IMODE(folder.stat().st_mode), 0o700)
        stored = folder/'originals'/hashlib.sha256(self.program.read_bytes()).hexdigest()
        self.assertEqual(stored.read_bytes(), self.program.read_bytes())
        self.assertEqual([p.name for p in folder.iterdir()], ['originals'])

    def test_every_share_is_judged_again_and_a_pass_keeps_its_connections(self):
        config = self.config(1, percent=100)
        with patch.object(judge_hosts, 'argv', lambda host, code: local(code)), ThreadPoolExecutor(1) as pool, \
                judge_hosts.Dispatcher(config, self.program, pool, 1, bulk._save) as d:
            self.ready(d)

            def score(item):
                import time
                time.sleep(0.2)
                return bulk._score(item)
            first = d.map(score, self.items[:10])
            second = d.map(score, self.items[10:])
            channels = d.hosts[0].channels
        self.assertEqual(json.dumps(first+second), json.dumps(self.expected))
        self.assertEqual(len(channels), 1)
        self.assertEqual(d.audited, d.hosts[0].count)

    def test_a_worker_which_dies_leaves_its_objects_to_the_others(self):
        rows = self.judge(self.config(2), relay('die', 4))
        self.assertRows(rows)
        self.assertIn('connection ended', self.dispatcher.hosts[0].dropped)
        self.assertEqual(sum('dropped for this run' in line for line in self.said()), 1)

    def test_a_host_which_runs_another_judge_is_never_used(self):
        real = judge_hosts.bundle

        def other(root, original):
            value = real(root, original)
            value['files']['match/function.py'] += '\n# another version\n'
            return value
        with patch.object(judge_hosts, 'bundle', other):
            rows = self.judge(self.config(2))
        self.assertRows(rows)
        host = self.dispatcher.hosts[0]
        self.assertEqual((host.dropped, host.count), ('the host runs another judge', 0))

    def test_a_damaged_frame_drops_the_host(self):
        rows = self.judge(self.config(1), relay('damage', 3))
        self.assertRows(rows)
        self.assertIn('damaged frame', self.dispatcher.hosts[0].dropped)

    def test_a_host_which_never_answers_is_dropped_after_its_time(self):
        with patch.multiple(judge_hosts, ITEM_SECONDS=1, ITEM_SECONDS_PER_MB=0):
            rows = self.judge(self.config(1), relay('silent', 3))
        self.assertRows(rows)
        self.assertIn('no answer within 1 s', self.dispatcher.hosts[0].dropped)

    def test_an_idle_local_process_also_judges_an_object_which_a_host_holds_long(self):
        with patch.multiple(judge_hosts, LATE_SECONDS=0.3, CLOSE_SECONDS=1):
            rows = self.judge(self.config(1), relay('silent', 3))
        self.assertRows(rows)
        self.assertIsNone(self.dispatcher.hosts[0].dropped)
        self.assertEqual(self.dispatcher.hosts[0].count, 0)
        self.assertGreaterEqual(self.dispatcher.copies, 1)

    def test_a_host_which_cannot_be_reached_is_dropped(self):
        rows = self.judge(self.config(2), lambda host, code: [sys.executable, '-c', 'import sys; sys.exit(255)'])
        self.assertRows(rows)
        self.assertIn('connection ended with status 255', self.dispatcher.hosts[0].dropped)
        self.key.unlink()
        rows = self.judge(self.config(1))
        self.assertEqual(self.dispatcher.hosts[0].dropped, 'missing SSH identity file')

    def test_a_difference_in_an_audit_discards_everything_of_the_host(self):
        rows = self.judge(self.config(2, percent=0), relay('rows', 0))
        self.assertRows(rows)
        host = self.dispatcher.hosts[0]
        self.assertIn('differ from the rows of this computer', host.dropped)
        self.assertEqual(self.dispatcher.audited, 1)
        self.assertTrue(any(line.startswith('JUDGE HOST') for line in self.said()))

    def test_a_pass_which_judges_nothing_connects_to_no_host(self):
        with patch.object(judge_hosts.subprocess, 'Popen', side_effect=AssertionError('connected')), \
                ThreadPoolExecutor(1) as pool, judge_hosts.Dispatcher(self.config(2), self.program, pool, 1, bulk._save) as d:
            self.assertEqual(d.map(bulk._score, []), [])
        self.assertFalse(self.lines.called)

    def two_calls(self, percent, second=lambda rows: rows):
        """Two calls of map on one dispatcher, as two trials of a pass. second() gives the rows of the host in the
        second call. The rows of both calls, and (objects of the host, objects judged again here) of each."""
        phase, real, counts = [1], judge_hosts.Channel.judge, []

        def judge(channel, path, record):
            rows = real(channel, path, record)
            return second(rows) if phase[0] == 2 else rows

        def score(item):
            time.sleep(0.3)
            return bulk._score(item)
        with patch.object(judge_hosts, 'argv', lambda host, code: local(code)), \
                patch.object(judge_hosts.Channel, 'judge', judge), ThreadPoolExecutor(1) as pool, \
                judge_hosts.Dispatcher(self.config(1, percent=percent), self.program, pool, 1, bulk._save) as d:
            self.ready(d)
            result = []
            for part in (self.items[:10], self.items[10:]):
                before = d.hosts[0].count, d.audited
                result += d.map(score, part)
                counts.append((d.hosts[0].count-before[0], d.audited-before[1]))
                phase[0] = 2
            self.dispatcher = d
        return result, counts

    def test_each_call_of_a_pass_judges_an_object_of_each_host_again(self):
        rows, counts = self.two_calls(0)
        self.assertRows(rows)
        self.assertGreater(counts[1][0], 0, 'the host took no object in the second call')
        self.assertEqual([audits for judged, audits in counts if judged], [1]*sum(judged > 0 for judged, _ in counts))

    def test_a_host_which_differs_only_in_a_later_call_is_found(self):
        # Stamps which audit_percent 3 does not choose: only the audit of each call finds the host.
        free = (hashlib.sha256(b'free %d' % n).hexdigest() for n in itertools.count())
        free = [s for s in itertools.islice(free, 1000) if not judge_hosts.audited(s, 3)]
        self.items = [(path, record, free[n]) for n, (path, record, _) in enumerate(self.items)]
        rows, counts = self.two_calls(3, changed)
        self.assertEqual(json.dumps(rows), json.dumps(self.expected))
        # The scores which the host gave to the first call are removed; every other one holds the rows of here.
        for (path, _, stamp), expected in zip(self.items, self.expected):
            saved = Path(path).with_name('score.json')
            if saved.exists():
                self.assertEqual(json.loads(saved.read_bytes()), dict(stamp=stamp, rows=expected))
        self.assertGreater(counts[1][0], 0, 'the host took no object in the second call')
        self.assertIn('differ from the rows of this computer', self.dispatcher.hosts[0].dropped)
        self.assertTrue(any(line.startswith('JUDGE HOST') for line in self.said()))

    def test_a_late_copy_which_ends_after_its_call_is_still_compared(self):
        """Two local processes. The host judges the bigger object, which is judged again here, and holds the
        smaller one long, which a local process copies. The host answers it with other rows before the copy
        ends, so the call returns them. The copy compares them afterwards: the host is dropped and its saved
        scores go. The copy itself saves nothing."""
        usable = [n for n in range(8) if self.expected[n][0][3] != 'unusable']
        big = max(usable, key=lambda n: os.stat(self.items[n][0]).st_size)
        small = min(usable, key=lambda n: os.stat(self.items[n][0]).st_size)
        self.assertLess(os.stat(self.items[small][0]).st_size, os.stat(self.items[big][0]).st_size)
        stamps = (hashlib.sha256(b'late %d' % n).hexdigest() for n in itertools.count())
        chosen = next(s for s in stamps if judge_hosts.audited(s, 50))
        other = next(s for s in stamps if not judge_hosts.audited(s, 50))
        items = [self.items[big][:2]+(chosen,), self.items[small][:2]+(other,)]
        real, copies, gate, out = judge_hosts.Channel.judge, [], threading.Event(), {}

        def judge(channel, path, record):
            rows = real(channel, path, record)
            if path == items[1][0]:
                time.sleep(3)
                return changed(rows)
            return rows

        def copy(item):
            copies.append(item)
            time.sleep(6)
            return bulk._rows(item)
        with patch.multiple(judge_hosts, LATE_SECONDS=0.3, CLOSE_SECONDS=1), \
                patch.object(judge_hosts, 'argv', lambda host, code: local(code)), \
                patch.object(judge_hosts.Channel, 'judge', judge), ThreadPoolExecutor(2) as pool, \
                judge_hosts.Dispatcher(self.config(1, percent=50), self.program, pool, 2, bulk._save, rows=copy) as d:
            # The local processes start once the host holds the small object.
            d.threads[:2] = [threading.Thread(target=lambda: (gate.wait(), d._local()), daemon=True) for _ in range(2)]
            self.ready(d)
            caller = threading.Thread(target=lambda: out.update(rows=d.map(bulk._score, items)))
            caller.start()
            end = time.monotonic()+60
            while time.monotonic() < end and not any(1 in run.flight for run in d.active):
                time.sleep(0.05)
            time.sleep(0.5)
            gate.set()
            caller.join()
            returned = {Path(path).with_name('score.json').exists() for path, _, _ in items}
            while time.monotonic() < end and d.hosts[0].dropped is None:
                time.sleep(0.1)
        self.assertEqual(json.dumps(out['rows']), json.dumps([self.expected[big], changed(self.expected[small])]))
        self.assertEqual(returned, {True})
        self.assertEqual(copies, items[1:])
        self.assertIn('differ from the rows of this computer', d.hosts[0].dropped)
        self.assertTrue(any(line.startswith('JUDGE HOST') for line in self.said()))
        self.assertEqual([Path(path).with_name('score.json').exists() for path, _, _ in items], [False, False])

    def test_a_late_copy_which_differs_within_its_call_replaces_the_rows_and_the_score_of_the_host(self):
        """One local process copies the one object which the host holds long. The host answers first with other
        rows; the audit which the call owes the host waits for the local process, so the copy decides."""
        item, real, gate, out = self.items[1], judge_hosts.Channel.judge, threading.Event(), {}

        def judge(channel, path, record):
            rows = real(channel, path, record)
            time.sleep(3)
            return changed(rows)

        def copy(item):
            time.sleep(5)
            return bulk._rows(item)
        with patch.multiple(judge_hosts, LATE_SECONDS=0.3, CLOSE_SECONDS=1), \
                patch.object(judge_hosts, 'argv', lambda host, code: local(code)), \
                patch.object(judge_hosts.Channel, 'judge', judge), ThreadPoolExecutor(1) as pool, \
                judge_hosts.Dispatcher(self.config(1, percent=0), self.program, pool, 1, bulk._save, rows=copy) as d:
            d.threads[0] = threading.Thread(target=lambda: (gate.wait(), d._local()), daemon=True)
            self.ready(d)
            caller = threading.Thread(target=lambda: out.update(rows=d.map(bulk._score, [item])))
            caller.start()
            end = time.monotonic()+60
            while time.monotonic() < end and not any(run.flight for run in d.active):
                time.sleep(0.05)
            time.sleep(0.5)
            gate.set()
            caller.join()
        self.assertEqual(json.dumps(out['rows']), json.dumps(self.expected[1:2]))
        self.assertEqual(json.loads(Path(item[0]).with_name('score.json').read_bytes()),
                         dict(stamp=item[2], rows=self.expected[1]))
        self.assertEqual((d.copies, d.audited), (1, 1))
        self.assertIn('differ from the rows of this computer', d.hosts[0].dropped)

    def test_closing_does_not_wait_for_a_host_which_reads_no_more(self):
        """The worker stops reading after its greeting while the client sends a big object to it. A local
        process judges the object, and the end of the pass does not wait for the time of the object."""
        folder = self.root/'objects'/'big'
        folder.mkdir()
        (folder/'unit.o').write_bytes(os.urandom(3 << 20))
        item = (str(folder/'unit.o'), 1, 'f'*64)
        gate, out = threading.Event(), {}
        with patch.multiple(judge_hosts, LATE_SECONDS=0.3, CLOSE_SECONDS=1, ITEM_SECONDS=60, ITEM_SECONDS_PER_MB=0), \
                patch.object(judge_hosts, 'argv', relay('stall', 3)), ThreadPoolExecutor(1) as pool:
            d = judge_hosts.Dispatcher(self.config(1, percent=0), self.program, pool, 1, bulk._save, rows=bulk._rows)
            d.threads[0] = threading.Thread(target=lambda: (gate.wait(), d._local()), daemon=True)
            self.ready(d)
            caller = threading.Thread(target=lambda: out.update(rows=d.map(bulk._score, [item])))
            caller.start()
            end = time.monotonic()+30
            while time.monotonic() < end and not any(run.flight for run in d.active):
                time.sleep(0.05)
            time.sleep(1)
            gate.set()
            caller.join()
            began = time.monotonic()
            d.close()
            took = time.monotonic()-began
        self.assertEqual(out['rows'], [bulk_rows.rows(item[0], 1)])
        self.assertLess(took, 8)

    def test_text_of_a_host_reaches_the_terminal_without_control_characters(self):
        with ThreadPoolExecutor(1) as pool, judge_hosts.Dispatcher(self.config(1), self.program, pool, 1, bulk._save) as d:
            with d.ready:
                d._drop(d.hosts[0], 'worker error: \x1b]0;title\x07\x1b[2Jcleared')
        self.assertEqual(d.hosts[0].dropped, 'worker error: ?]0;title??[2Jcleared')
        self.assertNotIn('\x1b', ' '.join(self.said()))

    def test_audits_follow_the_stamps(self):
        stamps = [hashlib.sha256(b'%d' % n).hexdigest() for n in range(10000)]
        share = sum(judge_hosts.audited(s, 3) for s in stamps)
        self.assertTrue(250 < share < 350, share)
        self.assertEqual([judge_hosts.audited(s, 3) for s in stamps], [judge_hosts.audited(s, 3) for s in stamps])
        self.assertFalse(any(judge_hosts.audited(s, 0) for s in stamps))
        self.assertTrue(all(judge_hosts.audited(s, 100) for s in stamps))


class Imports(unittest.TestCase):
    def test_the_host_needs_only_the_standard_library_and_the_match_package(self):
        import ast
        for module, allowed in ((bulk_rows, {'match'}), (judge_worker, set())):
            names = set()
            for node in ast.walk(ast.parse(Path(module.__file__).read_text())):
                if isinstance(node, ast.Import):
                    names |= {a.name.split('.')[0] for a in node.names}
                elif isinstance(node, ast.ImportFrom):
                    names.add('.' if node.level else node.module.split('.')[0])
            self.assertEqual(names-set(sys.stdlib_module_names)-{'bulk_rows', 'unit_results'}, allowed, module.__name__)


class Without(unittest.TestCase):
    def test_without_hosts_the_local_pool_judges_and_no_connection_is_made(self):
        pool = object()
        config = SimpleNamespace(data={})
        with patch.object(bulk, '_processes', side_effect=lambda original=None: contextlib.nullcontext(pool)), \
                patch.object(judge_hosts.subprocess, 'Popen', side_effect=AssertionError('connected')), \
                patch.object(judge_hosts, 'Dispatcher', side_effect=AssertionError('dispatched')):
            with bulk._judges(config, 'program') as found:
                self.assertIs(found, pool)

    def test_with_hosts_a_late_copy_saves_nothing_and_the_pass_does_not_wait_for_it(self):
        pool = object()
        config = SimpleNamespace(data=dict(judge_hosts=dict(hosts=[dict(
            host='judge@first.example', identity_file='/keys/first', root='/home/judge/recon-judge', workers=1)])))
        with patch.object(bulk, '_processes', side_effect=lambda original=None: contextlib.nullcontext(pool)), \
                patch.object(judge_hosts, 'Dispatcher') as dispatcher, patch.object(judge_hosts, 'stop_pool') as stop:
            with bulk._judges(config, 'program') as found:
                self.assertIs(found, dispatcher.return_value.__enter__.return_value)
                stop.assert_not_called()
        self.assertIs(dispatcher.call_args.kwargs['rows'], bulk._rows)
        stop.assert_called_once_with(pool)

    def test_the_worker_runs_without_the_site_code_of_the_host(self):
        command = judge_hosts.argv(dict(host='judge@first.example', identity_file='/keys/first'), 'CODE')
        self.assertEqual(shlex.split(command[-1]), ['exec', 'nice', '-n', '10', 'python3', '-I', '-S', '-B', '-c', 'CODE'])


class Worker(unittest.TestCase):
    """The worker as a local process, spoken to frame by frame."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.program = data_pair(bss=True, named=True)[0].build()
        self.object = data_pair(bss=True, named=True)[1].build()
        self.sha = hashlib.sha256(self.program).hexdigest()

    def start(self, start=None):
        process = subprocess.Popen(local(judge_worker.LOADER), stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                   stderr=subprocess.DEVNULL)
        self.addCleanup(process.wait)
        self.addCleanup(process.stdout.close)
        self.addCleanup(lambda: process.stdin.close() if not process.stdin.closed else None)
        value = start or judge_hosts.bundle(str(self.root/'store'), dict(sha256=self.sha, size=len(self.program)))
        judge_worker.write(process.stdin, judge_worker.JSON, value)
        return process

    def answer(self, process):
        return judge_worker.read(process.stdout, (judge_worker.JSON,))[1]

    def greet(self, process, upload):
        if upload:
            self.assertEqual(self.answer(process), dict(need='original'))
            judge_worker.write(process.stdin, judge_worker.RAW, self.program)
        self.assertEqual(self.answer(process), dict(have='original'))
        return self.answer(process)

    def test_the_worker_says_what_it_runs_and_judges_until_its_input_ends(self):
        process = self.start()
        hello = self.greet(process, True)
        self.assertEqual({k: hello[k] for k in ('judge', 'rows', 'units', 'worker')},
                         {k: v for k, v in judge_hosts.expected(self.write()).items() if k != 'original'})
        self.assertEqual((hello['original'], hello['hello']), (self.sha, judge_worker.PROTOCOL))
        sha = hashlib.sha256(self.object).hexdigest()
        judge_worker.write(process.stdin, judge_worker.JSON, dict(item=7, record=1, sha256=sha, size=len(self.object)))
        judge_worker.write(process.stdin, judge_worker.ZLIB, __import__('zlib').compress(self.object))
        answer = self.answer(process)
        path = self.root/'unit.o'
        path.write_bytes(self.object)
        with patch.multiple(bulk_rows, _original=None, _names=None, _measurement=None):
            bulk_rows.load(self.root/'program')
            self.assertEqual(answer, dict(item=7, sha256=sha, rows=bulk_rows.rows(path, 1)))
        process.stdin.close()
        self.assertEqual(process.wait(timeout=30), 0)
        # A second worker finds the original in the store.
        process = self.start()
        self.assertEqual(self.greet(process, False)['original'], self.sha)

    def write(self):
        (self.root/'program').write_bytes(self.program)
        return self.root/'program'

    def test_a_changed_original_in_the_store_is_asked_for_again(self):
        store = self.root/'store'/'originals'
        store.mkdir(parents=True, mode=0o700)
        os.chmod(self.root/'store', 0o700)
        (store/self.sha).write_bytes(self.program[:-1]+bytes([self.program[-1] ^ 1]))
        self.assertEqual(self.greet(self.start(), True)['original'], self.sha)
        self.assertEqual((store/self.sha).read_bytes(), self.program)

    def test_a_folder_or_an_unreadable_file_in_place_of_the_stored_original_goes_aside(self):
        store = self.root/'store'/'originals'
        store.mkdir(parents=True, mode=0o700)
        os.chmod(self.root/'store', 0o700)
        (store/self.sha).mkdir()
        (store/self.sha/'inside').write_text('x')
        self.assertEqual(self.greet(self.start(), True)['original'], self.sha)
        self.assertEqual((store/self.sha).read_bytes(), self.program)
        aside = [p for p in store.iterdir() if p.name.startswith('.part-aside-')]
        self.assertEqual([(p/'inside').read_text() for p in aside], ['x'])
        os.chmod(store/self.sha, 0)
        self.assertEqual(self.greet(self.start(), True)['original'], self.sha)
        self.assertEqual((store/self.sha).read_bytes(), self.program)

    def test_a_worker_which_waits_too_long_for_bytes_ends(self):
        """One worker waits for the original, the other for the rest of an object."""
        def start(store):
            value = judge_hosts.bundle(str(self.root/store), dict(sha256=self.sha, size=len(self.program)))
            text = value['files']['judge_worker.py']
            self.assertIn('IDLE_SECONDS = 7200', text)
            value['files']['judge_worker.py'] = text.replace('IDLE_SECONDS = 7200', 'IDLE_SECONDS = 2')
            return self.start(value)
        upload = start('first')
        self.assertEqual(self.answer(upload), dict(need='original'))
        middle = start('second')
        self.greet(middle, True)
        sha = hashlib.sha256(self.object).hexdigest()
        judge_worker.write(middle.stdin, judge_worker.JSON, dict(item=1, record=1, sha256=sha, size=len(self.object)))
        middle.stdin.write(len(self.object).to_bytes(8, 'big')+judge_worker.RAW+hashlib.sha256(self.object).digest()
                           + self.object[:len(self.object)//2])
        middle.stdin.flush()
        for process in (upload, middle):
            try:
                self.assertEqual(process.wait(timeout=20), 3)
            finally:
                process.kill()

    def test_bytes_which_differ_from_their_hash_end_the_worker(self):
        process = self.start()
        self.greet(process, True)
        sha = hashlib.sha256(self.object).hexdigest()
        judge_worker.write(process.stdin, judge_worker.JSON, dict(item=1, record=1, sha256=sha, size=len(self.object)))
        judge_worker.write(process.stdin, judge_worker.RAW, self.object[:-1]+bytes([self.object[-1] ^ 1]))
        self.assertIn('differ from their hash', self.answer(process)['error'])
        self.assertEqual(process.wait(timeout=30), 1)

    def test_a_damaged_or_unexpected_frame_ends_the_worker(self):
        process = self.start()
        self.greet(process, True)
        payload = json.dumps(dict(item=1)).encode()
        process.stdin.write(len(payload).to_bytes(8, 'big')+b'J'+bytes(32)+payload)
        process.stdin.flush()
        self.assertIn('damaged frame', self.answer(process)['error'])
        process = self.start()
        self.greet(process, False)
        judge_worker.write(process.stdin, judge_worker.RAW, self.object)
        self.assertIn('unexpected frame', self.answer(process)['error'])

    def test_a_store_which_is_not_private_is_refused(self):
        (self.root/'store').mkdir(mode=0o755)
        os.chmod(self.root/'store', 0o755)
        self.assertIn('not a private folder', self.answer(self.start())['error'])

    def test_the_store_keeps_few_originals_and_removes_leftovers(self):
        store = self.root/'store'
        (store/'originals').mkdir(parents=True)
        names = [hashlib.sha256(b'%d' % n).hexdigest() for n in range(6)]
        for age, name in enumerate(names):
            (store/'originals'/name).write_bytes(b'x')
            os.utime(store/'originals'/name, (1e9+age, 1e9+age))
        (store/'originals'/'.part-old').write_bytes(b'x')
        os.utime(store/'originals'/'.part-old', (1e9, 1e9))
        (store/'originals'/'.part-new').write_bytes(b'x')
        (store/'work-999999999-abcd1234').mkdir()
        (store/'work-999999999-abcd1234'/'unit.o').write_bytes(b'x')
        os.utime(store/'work-999999999-abcd1234', (1e9, 1e9))
        (store/'other').mkdir()
        # Folders which no worker made stay, also when their names look alike.
        for name, inside in (('work-2024-notes', 'plan.txt'), ('work-999999998-abcd1234', 'notes.txt')):
            (store/name).mkdir()
            (store/name/inside).write_text('x')
            os.utime(store/name, (1e9, 1e9))
        judge_worker.clean(store, names[0])
        self.assertEqual(sorted(p.name for p in (store/'originals').iterdir()),
                         sorted(['.part-new', names[0], *names[-3:]]))
        self.assertEqual(sorted(p.name for p in store.iterdir()),
                         ['originals', 'other', 'work-2024-notes', 'work-999999998-abcd1234'])

    def test_frames_are_checked(self):
        stream = io.BytesIO()
        judge_worker.write(stream, judge_worker.JSON, dict(a=[1, 2.5, 'x']))
        stream.seek(0)
        self.assertEqual(judge_worker.read(stream, (judge_worker.JSON,)), (b'J', dict(a=[1, 2.5, 'x'])))
        data = bytearray(stream.getvalue())
        data[-2] ^= 1
        with self.assertRaisesRegex(judge_worker.Refused, 'damaged frame'):
            judge_worker.read(io.BytesIO(bytes(data)), (judge_worker.JSON,))
        with self.assertRaises(EOFError):
            judge_worker.read(io.BytesIO(bytes(data[:-1])), (judge_worker.JSON,))
        self.assertEqual(judge_worker.read(io.BytesIO(), (judge_worker.JSON,), end=True), (None, None))
        payload = b'NaN'
        frame = len(payload).to_bytes(8, 'big')+b'J'+hashlib.sha256(payload).digest()+payload
        with self.assertRaisesRegex(judge_worker.Refused, 'invalid JSON'):
            judge_worker.read(io.BytesIO(frame), (judge_worker.JSON,))
        bomb = __import__('zlib').compress(bytes(1000))
        with self.assertRaises(judge_worker.Refused):
            judge_worker.unpack(judge_worker.ZLIB, bomb, 10)


class Settings(unittest.TestCase):
    """judge_hosts belongs to recon.local.toml only."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        (self.root/'recon.toml').write_text('')

    def load(self, text, committed=''):
        (self.root/'recon.toml').write_text(committed)
        (self.root/'recon.local.toml').write_text(text)
        return Config(self.root)

    HOST = '[[judge_hosts.hosts]]\nhost = "judge@first.example"\nidentity_file = "/keys/first"\nroot = "/home/judge/recon-judge"\nworkers = 4\n'

    def test_a_valid_table(self):
        config = self.load('[judge_hosts]\naudit_percent = 5\n'+self.HOST)
        self.assertEqual(judge_hosts.settings(config)['hosts'][0]['workers'], 4)
        self.assertIsNone(judge_hosts.settings(self.load('')))

    def test_errors_name_the_setting(self):
        for text, error in (
                ('[judge_hosts]\n', 'expected hosts'),
                ('[judge_hosts]\nhosts = []\n', 'expected a list of host tables'),
                ('[judge_hosts]\naudit_percent = 101\n'+self.HOST, 'audit_percent: expected a number'),
                (self.HOST.replace('judge@first.example', 'first.example'), r'hosts\[0\].host: expected user@host'),
                (self.HOST.replace('/keys/first', 'keys/first'), r'identity_file: expected a canonical absolute'),
                (self.HOST.replace('/home/judge/recon-judge', '/home/../recon-judge'), r'root: expected a canonical'),
                (self.HOST.replace('workers = 4', 'workers = 0'), r'workers: expected an integer'),
                (self.HOST.replace('workers = 4', 'workers = 4\nport = 22'), 'expected exactly host'),
                (self.HOST+self.HOST, 'the same host and root twice')):
            with self.subTest(error=error), self.assertRaisesRegex(ReconError, error):
                self.load(text)
        with self.assertRaisesRegex(ReconError, 'judge_hosts: set only in recon.local.toml'):
            self.load('', committed=self.HOST)

    def test_the_example_loads(self):
        from support import PACKAGE_ROOT
        example = (PACKAGE_ROOT/'recon.local.example.toml').read_text()
        block = example[example.index('# [judge_hosts]'):]
        block = block[:block.index('\n\n')+1]
        config = self.load(''.join(line[2:]+'\n' for line in block.splitlines() if line.startswith('# ')))
        self.assertEqual(judge_hosts.settings(config), dict(audit_percent=3, hosts=[dict(
            host='judge@first.example', identity_file='/absolute/path/to/ssh-identity', root='/home/judge/recon-judge',
            workers=4)]))


if __name__ == '__main__':
    unittest.main()
