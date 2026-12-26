"""Private compiler replays use the ordinary builder, unit judge and queue checkpoints."""
from pathlib import Path
import shutil
from unittest.mock import patch

from recon import auto, auto_data, auto_emission, auto_plan, auto_receipts, build, comparison
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, file_hash
from test_auto_emission import Case, HEADER, KEY, PATH


class ReceiptTest(Case):
    switches = dict(repair=True)

    def setUp(self):
        super().setUp()
        self.cache = self.view.root/'cache/comparison'/auto_plan.PROGRAM
        self.unit = self.cache/'objects'/KEY.replace(':', '-')
        self.original, = self.unit.iterdir()
        self.receipt = auto.read(self.original/'receipt.json')
        self.budget = self.policy.emission_budget = auto_emission.Budget()
        self.inventory = dict(predecessors=dict(missing_objects=[KEY]))

    def replay(self):
        return auto_emission._object(self.q, self.image, KEY, self.plan['remainder'], self.budget)

    def lookup(self):
        return auto_data._cached(self.view.root, KEY, next(iter(self.q.rows.values())))

    def snapshot(self):
        return {p: file_hash(p) for p in self.folder.rglob('*') if p.is_file()}

    def test_move_the_private_compiler_pair_without_changing_the_queue_or_header_variant(self):
        self.displace()
        with self.assertRaises(auto_data.MissingReceipt):
            self.lookup()
        before = self.snapshot()
        variant = {p: file_hash(p) for p in self.original.iterdir()}
        self.assertNotEqual(auto.read(self.original/'receipt.json'), self.receipt)
        fresh = self.replay()
        self.assertEqual(self.lookup().data, fresh.data)
        self.assertEqual(self.replay().data, fresh.data)
        restored, = self.unit.glob('replay-*')
        self.assertEqual(auto.read(restored/'receipt.json'), self.receipt)
        self.assertEqual(file_hash(restored/'unit.o'), self.receipt['sha256'])
        self.assertEqual(variant, {p: file_hash(p) for p in self.original.iterdir()})
        self.assertEqual(self.snapshot(), before)
        self.assertEqual((self.builds, self.budget.rebuilds), ([self.text], 1))

    def test_inventory_lead_checks_registered_partial_and_shares_remaining_allowance(self):
        shutil.rmtree(self.unit)
        self.policy.partial[KEY] = dict(source=PATH)
        self.budget.rebuilds = 0
        auto_receipts.backfill([self.q], self.image, self.inventory)
        self.assertEqual(self.builds, [])
        self.budget.rebuilds = 1
        auto_receipts.backfill([self.q], self.image, {})
        self.assertEqual(self.builds, [])
        auto_receipts.backfill([self.q], self.image, self.inventory)
        self.assertIsNotNone(self.lookup())
        self.assertEqual((self.builds, self.budget.rebuilds), ([self.text], 0))

    def test_broken_or_linked_cache_entries_never_trigger_compilation(self):
        self.displace()
        receipt, obj = self.original/'receipt.json', self.original/'unit.o'
        for path, replacement in ((receipt, b'{}'), (receipt, b'broken'), (obj, b'broken'),
                                  (receipt, None), (obj, None), (receipt, 'link'), (obj, 'link')):
            with self.subTest(path=path.name, replacement=replacement):
                prior = path.read_bytes()
                if replacement == 'link':
                    path.rename(self.view.root/'linked')
                    path.symlink_to(self.view.root/'linked')
                elif replacement is None:
                    path.unlink()
                else:
                    atomic_bytes(path, replacement)
                self.assertIsNone(self.replay())
                self.assertEqual((self.builds, self.budget.rebuilds), ([], 2))
                self.assertEqual(list(self.unit.iterdir()), [self.original])
                path.unlink(missing_ok=True)
                atomic_bytes(path, prior)

    def test_nonmissing_errors_do_not_start_a_rebuild(self):
        for error in (ReconError('changed cached object'), OSError('unavailable')):
            with patch.object(auto_data, '_cached', side_effect=error):
                self.assertIsNone(self.replay())
        self.assertEqual((self.builds, self.budget.rebuilds), ([], 2))

    def test_queue_and_source_pins_are_checked_before_spending_a_rebuild(self):
        self.displace()
        for name in ('baseline.json', 'baseline/'+HEADER, 'current/'+PATH, 'current/'+HEADER, 'run.json',
                     'current/targets/'+auto_plan.PROGRAM+'/build.json', 'checks/'+self.q.state['snapshot']+'.json'):
            with self.subTest(name=name):
                path = self.folder/name
                prior = path.read_bytes()
                atomic_json(path, {})
                with self.assertRaises(ReconError):
                    self.replay()
                atomic_bytes(path, prior)
        self.assertEqual((self.builds, self.budget.rebuilds), ([], 2))

    def test_a_wrong_compiler_or_changed_current_files_cannot_restore_an_object(self):
        self.displace()
        with patch.object(build, 'kit_identity', return_value=dict(kit='another')):
            with self.assertRaisesRegex(ReconError, 'queue build failed'):
                self.replay()
        measure = auto_plan.measure

        def changed(*args, **kwargs):
            rows = measure(*args, **kwargs)
            atomic_bytes(self.folder/'current'/HEADER, b'changed')
            return rows

        with patch.object(auto_plan, 'measure', side_effect=changed):
            with self.assertRaisesRegex(ReconError, 'worktree'):
                self.replay()
        self.assertEqual(list(self.unit.iterdir()), [self.original])
        self.assertEqual(self.budget.rebuilds, 0)

    def test_identical_bytes_with_changed_sibling_facts_are_rejected_across_restarts(self):
        self.displace()
        before = self.snapshot()
        measure = auto_plan.measure

        def changed(*args, **kwargs):
            rows = measure(*args, **kwargs)
            rows['3:4']['facts'].append('unsupported fact')
            return rows

        with patch.object(auto_plan, 'measure', side_effect=changed):
            self.assertIsNone(self.replay())
        failure, = (self.cache/'replay-failures').iterdir()
        self.assertIn('3:4 (facts)', auto.read(failure)['reason'])
        self.assertEqual(self.snapshot(), before)
        self.q = self.queue()
        auto_receipts.backfill([self.q], self.image, self.inventory)
        self.assertIsNone(self.replay())
        with self.assertRaises(auto_data.MissingReceipt):
            self.lookup()
        self.assertEqual((self.builds, self.budget.rebuilds), ([self.text], 1))

    def test_new_compiler_inputs_allow_replay_but_scheduler_history_does_not(self):
        self.displace()
        with patch.object(auto_plan, 'measure', side_effect=comparison.CompileError('failed')):
            self.assertIsNone(self.replay())
        self.q.state['type_trials'] = {'trial': dict(status='rejected')}
        atomic_json(self.folder/'run.json', self.q.state)
        self.q = self.queue()
        self.assertIsNone(self.replay())
        self.assertEqual(self.budget.rebuilds, 1)
        atomic_bytes(self.folder/'current'/HEADER, b'class Other;\n')
        self.q.state['files'] = comparison.source_inputs(self.folder/'current')
        auto.checkpoint(self.view, self.plan, self.image, self.q.state, self.q.rows)
        self.q = self.queue()
        self.displace()
        self.assertIsNotNone(self.replay())
        self.assertEqual(self.budget.rebuilds, 0)
        self.assertEqual(self.q.state['type_trials']['trial']['status'], 'rejected')

    def test_changed_private_output_after_comparison_is_not_published(self):
        self.displace()
        measure = auto_plan.measure

        def changed(*args, **kwargs):
            rows = measure(*args, **kwargs)
            obj, = Path(kwargs['cache']).rglob('unit.o')
            atomic_bytes(obj, b'changed')
            return rows

        with patch.object(auto_plan, 'measure', side_effect=changed):
            with self.assertRaisesRegex(ReconError, 'damaged compiler cache'):
                self.replay()
        self.assertEqual(list(self.unit.iterdir()), [self.original])

    def test_paused_or_interrupted_work_and_scope_limits_take_precedence(self):
        self.displace()
        for obj, change in ((self.view, dict(publication_pilot=True)), (self.view, dict(data={})),
                            (self.q, dict(interrupted=True)), (self.q, dict(replay=['3:2'])),
                            (self.q, dict(settling=True)), (self.policy, dict(scope={})),
                            (self.policy, dict(owners=set())), (self.policy, dict(mapped={KEY: {}}))):
            with patch.dict(vars(obj), change):
                auto_receipts.backfill([self.q], self.image, self.inventory)
                self.assertIsNone(self.replay())
        pause = self.folder/'pause'
        pause.touch()
        self.assertIsNone(self.replay())
        pause.unlink()
        self.assertEqual((self.builds, self.budget.rebuilds), ([], 2))
        with self.pause_after(1):
            self.assertIsNone(self.replay())
        self.assertEqual(list(self.unit.iterdir()), [self.original])
        self.assertFalse((self.cache/'replay-failures').exists())
        pause.unlink()
        self.assertIsNotNone(self.replay())
