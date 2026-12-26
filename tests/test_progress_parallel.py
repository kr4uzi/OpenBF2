"""The production measurement with its units judged elsewhere gives the result of the serial measurement.

The cases need the witness of a unit (a joint discard proof and a distant extent), a runtime provider, an
appended symbol of the last unit and references which the function judge establishes by name in every kind of
row. A judge host here is a local process which runs the same worker.
"""
from concurrent.futures import ThreadPoolExecutor
from contextlib import contextmanager
import hashlib
import io
import json
from pathlib import Path
import sys
import tempfile
import time
from types import SimpleNamespace
import unittest
from unittest.mock import patch
import zlib

import discard_fixtures
from match import ELF, all as judge, plain, unit
from match.measurement import Measurement
from recon import judge_hosts, judge_worker, progress_parallel, unit_results
from recon.config import Config, ReconError
import test_appended_symbols
import test_match_by_name
import test_match_runtime

RELAY = Path(__file__).with_name('judge_relay.py')


def cases():
    """name, program, {record: (kind, object)}."""
    program, provider, consumer = map(ELF, discard_fixtures.fixture())
    yield 'discard', program, {discard_fixtures.PROVIDER: ('source', provider),
                               discard_fixtures.CONSUMER: ('source', consumer)}
    program, provider, consumer = map(ELF, discard_fixtures.fixture(tail=True))
    yield 'extent', program, {discard_fixtures.TAIL_PROVIDER: ('source', provider),
                              discard_fixtures.TAIL_CONSUMER: ('source', consumer)}
    program, crt, obj, provider, _, record = test_match_runtime.fixture()
    yield 'runtime', program, {record: ('source', obj), provider: ('library', crt)}
    program, objects, _, _ = test_appended_symbols.fixture()
    yield 'appended', program, {r: ('source', o) for r, o in objects.items()}
    program, obj = test_match_by_name.fixture()
    yield 'by name', program, {test_match_by_name.RECORD: ('source', obj)}


def text(result):
    return json.dumps(result, sort_keys=True)


class Case:
    """The files of one case: the original and the objects, and the rows of a build manifest."""

    def __init__(self, root, program, units):
        self.root, self.program = root, program
        self.original = root/'original'
        self.original.write_bytes(program.data)
        self.rows = []
        for record, (kind, obj) in units.items():
            name = f'{record}.o'
            (root/name).write_bytes(obj.data)
            self.rows.append(dict(unit=judge.key(program.symtab[0].table, record), kind=kind, status='built',
                                  object=name, sha256=hashlib.sha256(obj.data).hexdigest()))

    def serial(self):
        return judge.measure(self.program, self.rows, manifest_directory=self.root)


@contextmanager
def counted():
    """Units which the measurement of this process judges itself once counting is on."""
    calls, real_run, real_other = [], unit.run_unit, unit.compare_other
    state = dict(on=False)

    def run_unit(*args, **kwargs):
        if state['on'] and kwargs.get('_measurement') is not None:
            calls.append(args[2])
        return real_run(*args, **kwargs)

    def compare_other(*args, **kwargs):
        if state['on'] and kwargs.get('_measurement') is not None:
            calls.append(kwargs.get('file_record'))
        return real_other(*args, **kwargs)
    with patch.object(unit, 'run_unit', run_unit), patch.object(unit, 'compare_other', compare_other):
        yield calls, state


def elsewhere(data, values=None):
    """A prepare hook which judges each unit with a measurement and objects of its own, as another process does,
    and passes the results through JSON."""
    program = ELF(data)
    measurement = Measurement(program)

    def prepare(client, units, context, runtime):
        provider = None if runtime is None else (runtime[0], ELF(runtime[1].data))
        for index, kind, obj in units:
            copy = ELF(obj.data)
            if kind == 'library':
                value = plain.other(measurement, copy, index, set(context))
            else:
                value = plain.source(measurement, copy, index, set(context), provider)
            value = json.loads(json.dumps(value))
            if values is not None:
                values.append(value)
            plain.check(client.program, value, hashlib.sha256(obj.data).hexdigest(), witness=kind != 'library')
            if kind == 'library':
                plain.bind_other(client, obj, index, context, value)
            else:
                plain.bind_source(client, obj, index, context, runtime, value)
    return prepare


class Plain(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()

    def test_results_from_elsewhere_give_the_serial_result_and_nothing_is_judged_again(self):
        for name, program, units in cases():
            with self.subTest(case=name):
                folder = self.root/name
                folder.mkdir()
                case = Case(folder, program, units)
                serial = case.serial()
                hook = elsewhere(program.data)
                with counted() as (calls, state):
                    def prepare(*args):
                        hook(*args)
                        state['on'] = True
                    parallel = judge.measure(program, case.rows, manifest_directory=folder, prepare=prepare)
                self.assertEqual(text(parallel), text(serial))
                self.assertEqual(calls, [])
                if name == 'discard':
                    # The joint proof reads the witnesses: the bound symbols are the client's own.
                    self.assertTrue(serial['joint']['discarded'])
                if name == 'extent':
                    self.assertTrue(serial['joint']['discarded'][0]['extents'])

    def test_a_witness_is_bound_to_the_symbols_and_object_of_the_client(self):
        program, provider, consumer = map(ELF, discard_fixtures.fixture())
        client = Measurement(program)
        value = json.loads(json.dumps(plain.source(Measurement(ELF(program.data)), ELF(consumer.data),
                                                   discard_fixtures.CONSUMER, set(), None)))
        plain.bind_source(client, consumer, discard_fixtures.CONSUMER, set(), None, value)
        report, witness = client.source(consumer, discard_fixtures.CONSUMER, set(), None)
        self.assertEqual(report, value['report'])
        self.assertIs(witness.obj, consumer)
        table = {(s.table, s.index): s for s in program.symtab}
        self.assertTrue(witness.pairs)
        self.assertTrue(all(table[s.table, s.index] is s for s in witness.pairs.values()))

    def test_what_json_cannot_carry_is_refused(self):
        shared = dict(a=1)
        for value, reason in ((dict(a=(1, 2)), 'tuple'), (dict(a=float('nan')), 'JSON cannot carry'),
                              ({1: 'a'}, 'key of type int'), (dict(a=shared, b=shared), 'occurs twice'),
                              (dict(a={1}), 'set')):
            with self.subTest(reason=reason), self.assertRaisesRegex(plain.NotPlain, reason):
                plain._plain(value, set())
        program, provider, _ = map(ELF, discard_fixtures.fixture())
        value = json.loads(json.dumps(plain.source(Measurement(program), provider, discard_fixtures.PROVIDER,
                                                   set(), None)))
        digest = hashlib.sha256(provider.data).hexdigest()
        plain.check(program, value, digest, witness=True)
        for change in (lambda v: v['report'].update(object_sha256='0'*64), lambda v: v['witness']['pairs'].append([9, 9, 9]),
                       lambda v: v.pop('witness'), lambda v: v['witness']['states'].append([1])):
            broken = json.loads(json.dumps(value))
            change(broken)
            with self.assertRaises(ValueError):
                plain.check(program, broken, digest, witness=True)

    def test_a_unit_which_plain_data_cannot_carry_is_judged_by_the_measurement(self):
        name, program, units = next(cases())
        case = Case(self.root, program, units)
        serial = case.serial()
        self.enterContext(patch.multiple(unit_results, _program=None, _measurement=None, _digest=None))
        self.addCleanup(unit_results._providers.clear)
        unit_results.use(ELF(program.data))
        real = plain._plain

        def refuse(value, seen):
            found = value.get('unit') if isinstance(value, dict) and 'checks' in value else None
            if isinstance(found, dict) and found.get('index') == discard_fixtures.PROVIDER:
                raise plain.NotPlain('value of type tuple')
            return real(value, seen)
        with patch.object(plain, '_plain', refuse), counted() as (calls, state):
            def prepare(measurement, units, context, runtime):
                items = progress_parallel.requests(measurement, units, context, runtime,
                                                   {i: self.root/f'{i}.o' for i, _, _ in units})
                values = [unit_results.judge_item(item) for item in items]
                self.assertEqual([v is None for v in values], [True, False])
                for (index, kind, obj), value in zip(units, values):
                    if value is not None:
                        plain.bind_source(measurement, obj, index, context, runtime, value)
                state['on'] = True
            parallel = judge.measure(program, case.rows, manifest_directory=self.root, prepare=prepare)
        self.assertEqual(text(parallel), text(serial))
        self.assertEqual(calls, [discard_fixtures.PROVIDER])


class Driver(unittest.TestCase):
    """progress_parallel with local judge processes."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()

    def test_local_processes_give_the_serial_result(self):
        config = SimpleNamespace(root=self.root, data=dict(run=dict(measure_workers=2)))
        for name, program, units in cases():
            with self.subTest(case=name):
                folder = self.root/name
                folder.mkdir()
                case = Case(folder, program, units)
                serial = case.serial()
                with counted() as (calls, state):
                    real = progress_parallel.prepare

                    def prepare(*args):
                        real(*args)
                        state['on'] = True
                    with patch.object(progress_parallel, 'prepare', prepare):
                        parallel = progress_parallel.measure(config, case.original, program, case.rows, folder)
                self.assertEqual(text(parallel), text(serial))
                self.assertEqual(calls, [])

    def test_a_result_of_a_local_process_which_fails_the_check_leaves_its_unit_to_the_measurement(self):
        config = SimpleNamespace(root=self.root, data=dict(run=dict(measure_workers=2)))
        name, program, units = next(cases())
        case = Case(self.root, program, units)
        serial = case.serial()
        refused = hashlib.sha256(units[discard_fixtures.PROVIDER][1].data).hexdigest()
        real_check, checked = plain.check, []

        def check(program, value, digest, *, witness):
            checked.append(digest)
            if digest == refused:
                raise ValueError('invalid plain unit result')
            return real_check(program, value, digest, witness=witness)
        with counted() as (calls, state):
            real = progress_parallel.prepare

            def prepare(*args):
                real(*args)
                state['on'] = True
            with patch.object(progress_parallel, 'prepare', prepare), patch.object(plain, 'check', check):
                parallel = progress_parallel.measure(config, case.original, program, case.rows, self.root)
        self.assertIn(refused, checked)
        self.assertEqual(text(parallel), text(serial))
        # The measurement judges the refused unit itself and no other.
        self.assertEqual(calls, [discard_fixtures.PROVIDER])

    def test_one_worker_measures_serially_as_before(self):
        name, program, units = next(cases())
        case = Case(self.root, program, units)
        for config in (SimpleNamespace(root=self.root, data=dict(run=dict(measure_workers=1))),
                       SimpleNamespace(root=self.root, original=None)):
            with patch.object(progress_parallel, 'ProcessPoolExecutor', side_effect=AssertionError('pool')), \
                    patch.object(judge_hosts.subprocess, 'Popen', side_effect=AssertionError('connected')), \
                    patch.object(judge, 'measure', wraps=judge.measure) as measured:
                result = progress_parallel.measure(config, case.original, program, case.rows, self.root)
            self.assertEqual(text(result), text(case.serial()))
            self.assertNotIn('prepare', measured.call_args.kwargs)

    def test_a_measurement_without_objects_starts_no_process(self):
        name, program, units = next(cases())
        config = SimpleNamespace(root=self.root, data=dict(run=dict(measure_workers=4)))
        with patch.object(progress_parallel, 'ProcessPoolExecutor', side_effect=AssertionError('pool')):
            result = progress_parallel.measure(config, self.root/'none', program, [], self.root)
        self.assertEqual(text(result), text(judge.measure(program, [])))

    def test_the_setting(self):
        (self.root/'recon.toml').write_text('')
        for text_, error in (('[run]\nmeasure_workers = 0\n', 'measure_workers: expected 1..16'),
                             ('[run]\nmeasure_workers = 17\n', 'measure_workers: expected 1..16'),
                             ('[run]\nmeasure_workers = "2"\n', 'run.measure_workers')):
            with self.subTest(error=error), self.assertRaisesRegex(ReconError, error):
                (self.root/'recon.local.toml').write_text(text_)
                Config(self.root)
        (self.root/'recon.local.toml').write_text('[run]\nmeasure_workers = 3\n')
        self.assertEqual(progress_parallel.workers(Config(self.root)), 3)
        (self.root/'recon.local.toml').write_text('')
        self.assertEqual(progress_parallel.workers(Config(self.root)), progress_parallel.default_workers())


def local(code):
    return [sys.executable, '-I', '-B', '-c', code]


def relay(mode, count):
    return lambda host, code: [sys.executable, '-I', '-B', str(RELAY), mode, str(count), code]


class Hosts(unittest.TestCase):
    """The units of a measurement on judge hosts, with the rules of the corpus."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.key = self.root/'key'
        self.key.write_text('')
        self.enterContext(patch.multiple(unit_results, _program=None, _measurement=None, _digest=None))
        self.addCleanup(unit_results._providers.clear)
        self.lines = io.StringIO()

    def config(self, workers=2, percent=100, store='host0'):
        hosts = [dict(host='judge@host0.example', identity_file=str(self.key), root=str(self.root/store),
                      workers=workers)]
        return SimpleNamespace(root=self.root, data=dict(run=dict(measure_workers=2),
                                                         judge_hosts=dict(hosts=hosts, audit_percent=percent)))

    def measure(self, config, command=None, slow=0.3):
        """Every case through the dispatcher. The local judge is a slow thread here, so that the host takes part."""
        dispatchers = []

        @contextmanager
        def judges(config, original, width, check):
            unit_results.load(original)

            def judged(item):
                time.sleep(slow)
                return unit_results.judge_item(item)
            with patch.object(judge_hosts, 'argv', command or (lambda host, code: local(code))), \
                    ThreadPoolExecutor(1) as pool, \
                    judge_hosts.Dispatcher(config, original, pool, 1, None, check, self.lines) as dispatcher:
                dispatchers.append(dispatcher)
                # Every worker has greeted or its host is dropped before the first unit.
                dispatcher.start()
                end = time.monotonic()+60
                while time.monotonic() < end and not all(h.dropped or h.greeted == h.settings['workers']
                                                         for h in dispatcher.hosts):
                    time.sleep(0.05)
                yield SimpleNamespace(map=lambda function, items: dispatcher.map(judged, items))
        results = []
        with patch.object(progress_parallel, 'judges', judges):
            for name, program, units in cases():
                folder = self.root/name
                folder.mkdir(exist_ok=True)
                case = Case(folder, program, units)
                results.append((name, case.serial(),
                                progress_parallel.measure(config, case.original, program, case.rows, folder)))
        return results, dispatchers

    def assertSame(self, results):
        for name, serial, parallel in results:
            with self.subTest(case=name):
                self.assertEqual(text(parallel), text(serial))

    def test_a_host_gives_the_result_of_this_computer(self):
        results, dispatchers = self.measure(self.config())
        self.assertSame(results)
        self.assertTrue(all(d.hosts[0].dropped is None for d in dispatchers))
        self.assertGreater(sum(d.hosts[0].count for d in dispatchers), 0)
        self.assertEqual(sum(d.audited for d in dispatchers), sum(d.hosts[0].count for d in dispatchers))
        # Nothing is saved beside the objects of a measurement.
        self.assertEqual(sorted(p.name for p in self.root.glob('*/score.json')), [])

    def test_a_host_which_changes_a_result_is_dropped_and_its_units_are_judged_again(self):
        results, dispatchers = self.measure(self.config(1, percent=0), relay('result', 0))
        self.assertSame(results)
        dropped = [d.hosts[0].dropped for d in dispatchers if d.hosts[0].dropped]
        self.assertTrue(dropped)
        self.assertTrue(all('differ from the rows of this computer' in reason for reason in dropped))
        self.assertIn('JUDGE HOST', self.lines.getvalue())

    def test_a_worker_which_dies_or_damages_a_frame_leaves_its_units_to_the_others(self):
        for mode, reason in (('die', 'connection ended'), ('damage', 'damaged')):
            with self.subTest(mode=mode):
                # A new store: the worker asks for the original, so that the fourth answer is the first result.
                results, dispatchers = self.measure(self.config(1, store=mode), relay(mode, 3))
                self.assertSame(results)
                self.assertTrue(any(reason in (d.hosts[0].dropped or '') for d in dispatchers))

    def test_the_local_processes_and_a_host_together_give_the_serial_result(self):
        # The pool of progress_parallel itself, beside one host; the dispatcher's lines go to the error stream.
        stream = io.StringIO()
        with patch.object(judge_hosts, 'argv', lambda host, code: local(code)), patch.object(sys, 'stderr', stream):
            for name, program, units in cases():
                with self.subTest(case=name):
                    folder = self.root/name
                    folder.mkdir()
                    case = Case(folder, program, units)
                    self.assertEqual(text(progress_parallel.measure(self.config(), case.original, program, case.rows,
                                                                    folder)), text(case.serial()))
        self.assertNotIn('dropped', stream.getvalue())

    def test_a_host_which_holds_a_unit_long_is_overtaken_here(self):
        with patch.multiple(judge_hosts, LATE_SECONDS=0.3, CLOSE_SECONDS=1):
            results, dispatchers = self.measure(self.config(1, store='silent'), relay('silent', 3))
        self.assertSame(results)
        self.assertGreaterEqual(sum(d.copies for d in dispatchers), 1)
        self.assertEqual(sum(d.hosts[0].count for d in dispatchers), 0)

    def test_a_host_which_runs_another_unit_module_is_never_used(self):
        real = judge_hosts.bundle

        def other(root, original):
            value = real(root, original)
            value['files']['unit_results.py'] += '\n# another version\n'
            return value
        with patch.object(judge_hosts, 'bundle', other):
            results, dispatchers = self.measure(self.config())
        self.assertSame(results)
        self.assertTrue(all(d.hosts[0].dropped == 'the host runs another units' and not d.hosts[0].count
                            for d in dispatchers))


class Stop(unittest.TestCase):
    def test_a_copy_which_still_runs_ends_with_the_pool(self):
        import multiprocessing
        from concurrent.futures import ProcessPoolExecutor
        pool = ProcessPoolExecutor(1, mp_context=multiprocessing.get_context('spawn'))
        pool.submit(time.sleep, 0).result()
        processes = list(pool._processes.values())
        pool.submit(time.sleep, 60)
        time.sleep(0.5)
        begin = time.monotonic()
        progress_parallel._stop(pool)
        for process in processes:
            process.join(10)
            self.assertFalse(process.is_alive())
        self.assertLess(time.monotonic()-begin, 10)


class Worker(unittest.TestCase):
    """The unit requests of the worker, frame by frame."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.program, self.crt, self.obj, self.provider, _, self.record = test_match_runtime.fixture()
        self.sha = hashlib.sha256(self.program.data).hexdigest()

    def start(self):
        import subprocess
        process = subprocess.Popen(local(judge_worker.LOADER), stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                   stderr=subprocess.DEVNULL)
        self.addCleanup(process.wait)
        self.addCleanup(process.stdout.close)
        self.addCleanup(lambda: process.stdin.close() if not process.stdin.closed else None)
        judge_worker.write(process.stdin, judge_worker.JSON, judge_hosts.bundle(
            str(self.root/'store'), dict(sha256=self.sha, size=len(self.program.data))))
        if self.answer(process) == dict(need='original'):
            judge_worker.write(process.stdin, judge_worker.RAW, self.program.data)
            self.assertEqual(self.answer(process), dict(have='original'))
        self.assertEqual(self.answer(process)['hello'], judge_worker.PROTOCOL)
        return process

    def answer(self, process, kinds=(judge_worker.JSON,)):
        kind, value = judge_worker.read(process.stdout, kinds)
        return judge_worker.parse(zlib.decompress(value)) if kind == judge_worker.ZLIB else value

    def request(self, process, item, provider):
        sha = hashlib.sha256(self.obj.data).hexdigest()
        crt = hashlib.sha256(self.crt.data).hexdigest()
        unit_request = dict(task='unit', program=self.sha, sha256=sha, record=self.record, kind='source', appended=[],
                            runtime=dict(record=self.provider, sha256=crt, size=len(self.crt.data)))
        judge_worker.write(process.stdin, judge_worker.JSON, dict(
            item=item, sha256=sha, size=len(self.obj.data), unit=unit_request,
            provider=dict(sha256=crt, size=len(self.crt.data)) if provider else None))
        judge_worker.write(process.stdin, judge_worker.RAW, self.obj.data)
        if provider:
            judge_worker.write(process.stdin, judge_worker.ZLIB, zlib.compress(self.crt.data))
        return self.answer(process, (judge_worker.JSON, judge_worker.ZLIB))

    def test_a_unit_is_answered_with_its_plain_result_and_a_provider_is_sent_once(self):
        process = self.start()
        first = self.request(process, 1, True)
        second = self.request(process, 2, False)
        expected = plain.source(Measurement(self.program), self.obj, self.record, set(), (self.provider, self.crt))
        self.assertEqual(first, dict(item=1, sha256=hashlib.sha256(self.obj.data).hexdigest(),
                                     result=json.loads(json.dumps(expected))))
        self.assertEqual(second['result'], first['result'])
        self.assertEqual(first['result']['report']['runtime']['unit']['index'], self.provider)
        process.stdin.close()
        self.assertEqual(process.wait(timeout=30), 0)

    def test_a_unit_without_its_provider_or_with_an_invalid_request_ends_the_worker(self):
        self.assertIn('unknown runtime provider', self.request(self.start(), 1, False)['error'])
        process = self.start()
        judge_worker.write(process.stdin, judge_worker.JSON, dict(item=1, sha256='0'*64, size=1, unit=dict(task='x'),
                                                                 provider=None))
        self.assertIn('invalid request', self.answer(process)['error'])


class Imports(unittest.TestCase):
    def test_the_unit_judge_needs_only_the_standard_library_and_the_match_package(self):
        import ast
        import match.plain
        for module, allowed in ((unit_results, {'match'}), (match.plain, {'.'})):
            names = set()
            for node in ast.walk(ast.parse(Path(module.__file__).read_text())):
                if isinstance(node, ast.Import):
                    names |= {a.name.split('.')[0] for a in node.names}
                elif isinstance(node, ast.ImportFrom):
                    names.add('.' if node.level else node.module.split('.')[0])
            self.assertEqual(names-set(sys.stdlib_module_names), allowed, module.__name__)


if __name__ == '__main__':
    unittest.main()
