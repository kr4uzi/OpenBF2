"""Replay and activation guards for a checker change."""
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_migrate as migration, auto_plan
from recon.config import ReconError
from recon.util import atomic_json, file_hash


class ReplayTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.live = self.root/'state'
        self.work = self.root/'cache/replay'
        self.ready = self.work/'ready'
        self.original = self.root/'image'
        self.original.write_bytes(b'original')
        self.config = SimpleNamespace(root=self.root, original=lambda _: self.original)
        self.old = dict(judge_sha256='prior', fingerprint='old', program_sha256=file_hash(self.original),
                        spec=dict(kit='fixed'))
        self.new = dict(self.old, judge_sha256='current', fingerprint='new')
        for path, profile in ((self.live, self.old), (self.ready, self.new), (self.work/'staged', self.new)):
            for name in migration.ROOTS:
                atomic_json(path/name/'plan.json', dict(profile=profile))
        self.before = migration.inventory(self.live)
        self.after = migration.inventory(self.ready)
        atomic_json(self.work/'receipt.json', dict(inputs=dict(live=self.before, judge='current'),
                                                   ready=self.after, history={}))
        self.enterContext(patch.object(migration.build, 'judge_hash', return_value='current'))

    def test_only_calibration_and_judge_change(self):
        old = dict(profile=self.old)
        migration.checked_inputs(old, self.new)
        for profile in (self.old, dict(self.new, spec={}), dict(self.new, program_sha256='different'),
                        dict(self.new, fingerprint='old'), dict(self.new, extra=True)):
            with self.assertRaises(ReconError):
                migration.checked_inputs(old, profile)

    def test_no_lost_or_changed_measurements(self):
        row = dict(state='exact', facts=['a', 'a'], percentage=100, object_sha256='a',
                   dependencies={'source': 'pinned'}, diagnostics='old')
        before = {'id': row}
        after = dict(row, diagnostics='new', object_sha256='b')
        self.assertEqual(migration.checked_results(before, {'id': after}, {}), [('a', 'b')])
        for changed in (dict(facts=['a']), dict(state='different'), dict(percentage=99),
                        dict(facts=['a', 'a', 'b']), dict(dependencies={})):
            with self.assertRaises(ReconError):
                migration.checked_results(before, {'id': dict(after, **changed)}, {})
        with self.assertRaises(ReconError):
            migration.checked_results(before, {}, {})

    def test_private_folder_and_pending_checks(self):
        self.config.queue_root = self.ready
        self.assertEqual(auto_plan.folder(self.config), self.ready/'auto')
        self.config.extended_queue = True
        self.assertEqual(auto_plan.folder(self.config), self.ready/'auto-next')
        (self.live/'journal.json').touch()
        with self.assertRaisesRegex(ReconError, 'unfinished source'):
            migration._idle(self.config)
        (self.live/'journal.json').unlink()
        for state in (dict(status='running'), dict(status='paused', before='a'), dict(status='idle', before='a'),
                      dict(status='blocked')):
            with patch.object(migration.auto_supervise, '_read', return_value=state):
                with self.assertRaisesRegex(ReconError, 'must be idle'):
                    migration._idle(self.config)
        with patch.object(migration.auto_advance, '_resume', return_value=False), \
                patch.object(migration.journal, 'refuse_dirty'):
            for status in ('idle', 'paused'):
                with patch.object(migration.auto_supervise, '_read', return_value=dict(status=status)):
                    migration._idle(self.config)

    def test_pool_snapshot_keeps_its_own_startup_provider(self):
        self.config.pool_unit = '2:3'
        path = self.live/'auto-pool/units/2:3'
        self.assertFalse(migration._assisted(self.config, path, 'baseline', {'a': {}}))
        self.assertTrue(migration._assisted(self.config, path, 'current', {'a': {'runtime': {}}}))
        del self.config.pool_unit
        self.assertFalse(migration._assisted(self.config, self.live/'auto', 'baseline', {}))
        self.assertTrue(migration._assisted(self.config, self.live/'auto-next', 'baseline', {}))

    def test_inventory_rejects_links(self):
        (self.ready/'auto/link').symlink_to(self.original)
        with self.assertRaisesRegex(ReconError, 'unsafe input'):
            migration.inventory(self.ready)

    def test_reuse_requires_identical_intermediate(self):
        first = dict(plan=1)
        args = (self.config, self.live, self.ready, Path('auto'), first, None, None)
        with patch.object(migration, '_remeasure', return_value=dict(symbols=2)) as measure:
            migration._convert(*args)
            self.assertEqual(migration._convert(*args), dict(symbols=2))
            with self.assertRaisesRegex(ReconError, 'changed intermediate'):
                migration._convert(*args[:4], dict(plan=2), None, None)
            (self.ready/'auto/changed').touch()
            with self.assertRaisesRegex(ReconError, 'changed intermediate'):
                migration._convert(*args)
            measure.assert_called_once()

    def activate(self):
        with patch.object(migration, '_idle'), patch.object(migration, '_account', return_value={}):
            migration.install(self.config, self.work)

    def test_activation_preserves_previous_queues(self):
        self.activate()
        self.assertEqual(migration.inventory(self.live), self.after)
        self.assertEqual(migration.inventory(self.work/'archive'), self.before)

    def test_drift_blocks_activation(self):
        for path in (self.ready/'auto/changed', self.live/'auto-next/changed'):
            path.touch()
            with self.assertRaisesRegex(ReconError, 'changed'):
                self.activate()
            path.unlink()
        self.original.write_bytes(b'other')
        with self.assertRaisesRegex(ReconError, 'changed original'):
            self.activate()
        self.assertEqual(migration.inventory(self.live), self.before)
        self.assertFalse((self.work/'archive').exists())

    def test_interrupted_swap_rolls_back(self):
        rename = Path.rename

        def fail_second(source, target):
            if source == self.ready/'auto-next':
                raise OSError('unavailable')
            return rename(source, target)

        with patch.object(Path, 'rename', fail_second), self.assertRaisesRegex(OSError, 'unavailable'):
            self.activate()
        self.assertEqual(migration.inventory(self.live), self.before)
        self.assertEqual(migration.inventory(self.ready), self.after)
