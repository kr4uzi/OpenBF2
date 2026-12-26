"""Discovery consumes an index as a locator and matches each admitted unit independently."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto, auto_discover as intake, auto_plan, comparison, type_inventory
from recon.config import ReconError
from recon.util import atomic_json


class Discovery(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root, original=lambda _: self.root/'binary')
        self.key = '3:1'
        self.view = intake.owner_view(self.config, self.key)
        self.folder = auto_plan.folder(self.view)
        self.raw = b'int f() { return 3; }\n'
        self.file = 'src/Test.cpp'
        self.item = dict(symbol='3:9', unit=self.key, address=10, prototype='f()', size=11)
        self.plan = dict(version=3, files={self.file: sha256(self.raw).hexdigest()},
                         parent='parent', units={self.key: self.file}, description={},
                         profile=dict(status='candidate', program_sha256='a'*64), seeds={},
                         pilot=[], remainder=[self.item])
        self.values = {self.file: self.raw}
        self.catalog = dict(revision='commit', parent='parent', units={self.key: dict(path='Test.cpp')},
                            order=[self.key], summary={'candidates': 1})
        self.enterContext(patch.object(intake, 'log'))

    def test_owner_and_name_ambiguity_exclude_both(self):
        def record(i, name):
            return SimpleNamespace(kind=4, name=name, table=3, index=i)
        program = SimpleNamespace(symtab=[record(1, 'First.cpp'), record(2, 'Second.cpp'),
                                          record(3, 'Second.cpp'), record(4, 'Third.cpp'),
                                          record(5, 'Fourth.cpp')])
        rows = {(1, 'f'): {'Code/BF2/First.cpp'}, (2, 'g'): {'Code/BF2/Second.cpp'},
                (3, 'h'): {'Code/BF2/a/Third.cpp', 'Code/BF2/b/Third.cpp'},
                (4, 'j'): {'Code/BF2/Fourth.cpp'}}
        self.assertEqual(intake.owners(program, {'3:5'}, rows), {'3:1': 'First.cpp'})

    def test_provider_demand_precedes_random_draw_without_replacing_recovery(self):
        from recon import auto_schedule, auto_weak
        from unittest.mock import Mock
        policy = SimpleNamespace(providers={self.key: ['src/Existing.cpp']})
        first = SimpleNamespace(plan=self.plan, interrupted=False, replay=[], refresh=Mock())
        saved = SimpleNamespace(plan=self.plan, interrupted=True, replay=[], refresh=Mock())
        request = {self.key: ['src/Waiting.cpp', 'src/Existing.cpp']}
        with patch.object(auto_weak, 'plan', return_value=request):
            intake._providers(self.config, [first, saved], policy, None)
        self.assertEqual(policy.providers[self.key], ['src/Existing.cpp', 'src/Waiting.cpp'])
        self.assertEqual(self.config.weak_providers, request)
        first.refresh.assert_called_once_with()
        saved.refresh.assert_not_called()
        lead = dict(self.item, needed_by=policy.providers[self.key], sample=dict(group=2, file=9, body=1))
        random = dict(self.item, sample=dict(group=2, file=0, body=0))
        leaf = dict(self.item, sample=dict(group=0, file=10, body=10))
        self.assertLess(auto_schedule.rank(leaf), auto_schedule.rank(lead))
        self.assertLess(auto_schedule.rank(lead), auto_schedule.rank(random))
        self.assertGreater(auto_schedule.rank(dict(lead, parked_siblings=['3:2'])), auto_schedule.rank(random))
        with patch.object(auto_weak, 'plan', return_value={}):
            intake._providers(self.config, [], SimpleNamespace(providers={}), None)
        self.assertEqual(self.config.weak_providers, {})

    def test_index_pairs_duplicate_file_records_by_address_and_signature_only(self):
        records = {str(i): 'Test.cpp' for i in range(9)}
        population = {k: {k: dict(address=int(k), prototype='f()')} for k in records}
        rows = {(i, 'f()'): {'Code/BF2/%s/Test.cpp' % target}
                for i, target in enumerate(['A', 'B', 'C', 'c', 'reserved', 'D', 'E', 'F'])}
        rows[1, 'f()'] = {'Code/BF2/B/test.cpp'}
        rows[6, 'f()'].add('Code/BF2/another/Test.cpp')
        rows[8, 'g()'] = {'Code/BF2/G/Test.cpp'}
        population['7']['other'] = dict(address=9, prototype='f()')
        rows[9, 'f()'] = {'Code/BF2/H/Test.cpp'}
        result = intake.indexed_paths(records, population, rows, {'old': 'd/Test.cpp'}, {'4'})
        self.assertEqual(result, {'0': 'A/Test.cpp', '1': 'B/test.cpp'})

    def test_adapt_only_changes_tokens_and_rejects_directives(self):
        code = 'const char* s = "nullptr"; // nullptr\nint* p = nullptr;\n'
        self.assertEqual(intake.adapt(code), code.replace('p = nullptr', 'p = 0'))
        with self.assertRaises(ReconError):
            intake.adapt('#if __GNUC__\nint i;\n#endif\n')
        with self.assertRaises(ReconError):
            auto_plan.folder(intake.owner_view(self.config, '../other'))

    def test_dependency_closure_rejects_include_escapes_and_source_includes(self):
        graph = type_inventory.graph({'A.cpp': b'#include "B.h"\n', 'B.h': b'#include "../C.h"\n'})
        with self.assertRaisesRegex(ValueError, 'unresolved'):
            intake.dependencies('A.cpp', graph)
        graph = type_inventory.graph({'A.cpp': b'#include "B.cpp"\n', 'B.cpp': b''})
        with self.assertRaisesRegex(ValueError, 'translation unit'):
            intake.dependencies('A.cpp', graph)

    def test_compile_failure_archived_and_host_failure_retryable(self):
        with patch.object(auto_plan, 'measure', side_effect=ReconError('offline')):
            with self.assertRaisesRegex(ReconError, 'offline'):
                intake.prepare(self.view, self.plan, self.values, None)
        self.assertFalse((self.folder/'blocked.json').exists())
        with patch.object(auto_plan, 'measure', side_effect=comparison.CompileError('bad declaration')) as build:
            first = intake.prepare(self.view, self.plan, self.values, None)
            self.assertEqual(intake.prepare(self.view, self.plan, self.values, None), first)
        self.assertEqual(first['status'], 'blocked')
        build.assert_called_once()
        with self.assertRaisesRegex(ReconError, 'changed automatic'):
            intake.prepare(self.view, dict(self.plan, version=4), self.values, None)

    def test_measure_replay_and_resume_without_repeating_completed_jobs(self):
        rows = {'3:9': dict(state='exact', unit_state='complete', facts=['existing'],
                            source_sha256=self.plan['files'][self.file])}
        with patch.object(intake, 'discover', return_value=(self.catalog, {self.key: (self.plan, self.values)}, None)), \
                patch.object(auto_plan, 'measure', return_value=rows) as build, patch.object(auto, 'dispatch') as job:
            first = intake.run(self.config, 1, 1)
            second = intake.run(self.config, 1, 1)
            self.assertEqual((first['selected'], first['functions'], first['exact']), ([self.key], 1, 1))
            self.assertEqual(second['selected'], [])
            self.assertEqual(build.call_count, 2)
            job.assert_not_called()
            self.assertFalse((self.root/'state/auto-next').exists())
            (self.folder/'current'/self.file).write_bytes(b'foreign')
            with self.assertRaises(ReconError):
                auto.initialize(self.view, self.plan)

    def test_measured_draft_can_enter_production_schedule_without_an_extra_pass(self):
        from recon import auto_promote
        self.plan['profile']['spec'] = dict(options=[])
        sha = self.plan['files'][self.file]
        deps = {'/checkout/'+self.file: dict(path='/checkout/'+self.file, sha256=sha)}
        row = dict(state='different', facts=[], source_sha256=sha, dependencies=deps, object_sha256='b'*64)
        drafts = {self.key: (self.plan, self.values)}
        with patch.object(intake, 'discover', return_value=(self.catalog, drafts, None)) as discover, \
                patch.object(auto_promote, '_registered', return_value={}) as registered, \
                patch.object(auto_plan, 'measure', return_value={'3:9': row}), \
                patch.object(auto, 'dispatch', return_value=dict(status='different', runs=[])) as job:
            result = intake.run(self.config, 1, 1, production=True)
            discover.assert_called_once_with(self.config)
            self.assertIs(registered.call_args.kwargs['scheduling_drafts'], drafts)
            self.assertEqual(result['dispatched'], 1)
            self.assertEqual(result['deferred'], {})
            self.assertEqual(job.call_args.args[3], self.item)

    def test_catalog_preserves_old_and_new_populations_on_change(self):
        atomic_json(intake.pool(self.config)/'catalog.json', self.catalog)
        replacement = dict(self.catalog, revision='other')
        with patch.object(intake, 'discover', return_value=(replacement, {}, None)):
            with self.assertRaisesRegex(ReconError, 'changed reference'):
                intake.run(self.config, 1)
        self.assertEqual(auto.read(intake.pool(self.config)/'catalog.json'), self.catalog)

    def test_recheck_replays_only_an_existing_owner(self):
        with self.assertRaisesRegex(ReconError, 'missing measured'):
            intake.recheck(self.config, self.key)
        rows = {'3:9': dict(state='exact', unit_state='complete', facts=['existing'],
                            source_sha256=self.plan['files'][self.file])}
        drafts = {self.key: (self.plan, self.values)}
        with patch.object(intake, 'discover', return_value=(self.catalog, drafts, None)), \
                patch.object(auto_plan, 'measure', return_value=rows) as build, patch.object(auto, 'dispatch') as job:
            intake.run(self.config, 1)
            result = intake.recheck(self.config, self.key)
            self.assertEqual(result['remainder']['exact'], 1)
            self.assertEqual(build.call_count, 3)
            job.assert_not_called()
            drafts.clear()
            with self.assertRaisesRegex(ReconError, 'no longer an eligible owner'):
                intake.recheck(self.config, self.key)

    def test_resume_checks_the_last_completed_dispatch_before_refill(self):
        rows = {'3:9': dict(state='different', unit_state='partial', facts=[],
                            source_sha256=self.plan['files'][self.file])}
        drafts = {self.key: (self.plan, self.values)}
        with patch.object(intake, 'discover', return_value=(self.catalog, drafts, None)), \
                patch.object(auto_plan, 'measure', return_value=rows) as build, \
                patch('recon.auto_repair.repair', return_value=(rows, [])), patch.object(auto, 'dispatch') as job:
            intake.run(self.config, 1)
            state = auto.read(self.folder/'run.json')
            state['batch'] = dict(phase='batch-2', symbols=['3:9'])
            state['finished'] = {'3:9': dict(status='parked', runs=[])}
            atomic_json(self.folder/'run.json', state)
            result = intake.run(self.config, 1, 1)
            self.assertEqual(result['dispatched'], 0)
            self.assertEqual(auto.status(self.view)['checked'], ['baseline', 'batch-2'])
            self.assertEqual(build.call_count, 3)
            job.assert_not_called()

    def test_totals_include_each_measured_population_only_once(self):
        record = dict(size=5, exact=3, exact_bytes=8, bytes=21, unverified=1, pending=1)
        continuation = dict(pilot=record, remainder=dict(record, pending=0), units=2)
        pool = dict(owners={'3:3': record}, catalog={'candidates': 44})
        self.assertEqual(intake.totals(continuation, pool),
                         dict(scope='isolated', units=3, functions=15, exact=9, exact_bytes=24,
                              bytes=63, unverified=3, pending=2, parked=1))
        atomic_json(intake.pool(self.config)/'catalog.json', dict(self.catalog, order=[self.key]*2))
        with self.assertRaisesRegex(ReconError, 'inconsistent automatic'):
            intake.status(self.config)

    def test_pool_honors_all_pause_locations(self):
        for base in ('state/auto', 'state/auto-next', 'state/auto-pool', self.folder):
            path = self.root/base/'pause'
            path.parent.mkdir(parents=True, exist_ok=True)
            path.touch()
            self.assertTrue(auto.paused(self.view))
            path.unlink()
        self.assertFalse(auto.paused(self.view))

    def test_refresh_replaces_catalog_without_enrolling_or_compiling(self):
        prior = dict(self.catalog, units=self.catalog['units'] | {'3:3': dict(path='Reserved.cpp')})
        atomic_json(intake.pool(self.config)/'catalog.json', prior)
        with patch.object(intake, 'discover', return_value=(self.catalog, {}, None)), \
                patch.object(auto_plan, 'measure') as build, patch.object(auto, 'dispatch') as job:
            intake.refresh(self.config)
            self.assertEqual(auto.read(intake.pool(self.config)/'catalog.json'), self.catalog)
            self.assertFalse(self.folder.exists())
            build.assert_not_called()
            job.assert_not_called()
