"""Parallel comparison still has a single ordered owner admission path."""
from contextlib import nullcontext
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
import threading
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from discard_fixtures import CONSUMER, PROVIDER, fixture
from match import ELF
from recon import auto_owner_batch as batch, auto_owners as owners, auto_promote as promote
from recon.config import ReconError


class OwnerBatch(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.host = SimpleNamespace(compile_workers=2, root=self.root, original=lambda name: self.root/'image')
        program, a, b = fixture()
        (self.root/'image').write_bytes(program)
        self.image = ELF(program)
        self.rows = {}
        for i, data in [(PROVIDER, a), (CONSUMER, b)]:
            key = '4:'+str(i)
            path = self.root/(str(i)+'.o')
            path.write_bytes(data)
            self.rows[key] = dict(unit=key, object=str(path), sha256=sha256(data).hexdigest())
        self.first, self.next = (SimpleNamespace(key=key, path=key+'.cpp', plan={}, rows={}, items={},
                                                 exact=1, verify=Mock()) for key in self.rows)
        self.both = [self.first, self.next]

    def test_compilers_overlap_and_retention_only_occurs_in_parent_order(self):
        barrier = threading.Barrier(2)
        def attempt(view, image, owner, live, desc, profile, scope, limit, detail, **options):
            self.assertEqual(view.compile_workers, 1)
            self.assertTrue(options['retain'])
            barrier.wait(timeout=10)
            detail['checked'] = owner.key
            view.defer_retained_owner({owner.path: b'private'}, dict(exact=1))
            raise ReconError('no complete, regression-free owner')
        with patch.object(owners, 'attempt', side_effect=attempt), patch.object(owners, '_retain') as keep:
            results = batch.screen(self.host, self.image, self.both, {}, {}, {}, {}, 1, True)
            self.assertEqual(self.host.compile_workers, 2)
            keep.assert_not_called()
            self.assertEqual(list(results), list(self.rows))
            detail = {}
            with self.assertRaisesRegex(ReconError, 'no complete'):
                results[self.first.key].consume(self.host, self.first, detail)
            self.assertEqual(detail['checked'], self.first.key)
            keep.assert_called_once_with(self.host, self.first, {self.first.path: b'private'}, dict(exact=1))

    def test_separate_judges_return_identical_reports_and_check_fresh_objects(self):
        owner = self.next
        owner.items = {'4:4': dict(address=0x1010, size=6)}
        _, _, owner.rows, _ = owners.compare(self.image, self.rows, owner.key, owner.items)
        serial = owners._assess(self.image, owner, self.rows, self.rows, config=self.host)
        self.assertTrue(serial[2])
        def attempt(view, image, item, live, desc, profile, scope, limit, detail, **options):
            if item is owner:
                return view.evaluate_owner(item, self.rows, self.rows.keys())
            return view.evaluate_owner(item, {item.key: dict(self.rows[item.key], sha256='wrong')}, ())
        with patch.object(owners, 'attempt', side_effect=attempt):
            results = batch.screen(self.host, self.image, self.both, {}, {}, {}, {}, 1, False)
        self.assertEqual(serial, results[owner.key].consume(self.host, owner, {}))
        with self.assertRaisesRegex(ReconError, 'wrong compared owner'):
            results[self.first.key].consume(self.host, self.first, {})

    def test_only_identical_regressions_share_a_comparison_within_one_attempt(self):
        owner = self.next
        owner.items = {'4:4': dict(address=0x1010, size=6)}
        _, _, owner.rows, _ = owners.compare(self.image, self.rows, owner.key, owner.items)
        judges = Mock()

        def submit(fn, frozen, rows, scope):
            return Mock(result=lambda: owners._assess(self.image, frozen, rows, scope))

        judges.submit.side_effect = submit
        self.host.owner_judges = Mock()
        self.host.owner_judges.wave.return_value = nullcontext(judges)

        def screen(*objects):
            def attempt(view, *args, **kwargs):
                return [view.evaluate_owner(owner, rows, self.rows) for rows in objects]

            with patch.object(owners, 'attempt', side_effect=attempt):
                result = batch.screen(self.host, self.image, [owner], {}, {}, {}, {}, 4, True)
            return result[owner.key].consume(self.host, owner, {})

        def objects(name, fault):
            data = fixture(fault)[-1]
            path = self.root/name
            path.write_bytes(data)
            return self.rows | {owner.key: dict(unit=owner.key, object=str(path), sha256=sha256(data).hexdigest())}

        combined = objects('combined.o', 'caller')
        startup = objects('startup.o', 'caller')
        partial = objects('partial.o', 'extra')
        first, middle, repeated = screen(combined, partial, startup)
        self.assertFalse(first[2])
        self.assertTrue(first[0]['regressions'])
        self.assertIn('partial', middle[0])
        self.assertEqual(repeated, first)
        self.assertEqual(judges.submit.call_count, 2)
        repeated[0]['regressions'].clear()
        self.assertTrue(first[0]['regressions'])

        # A new attempt starts fresh. Partial and joint candidates always go to the judge.
        judges.submit.reset_mock()
        results = screen(startup, partial, partial, self.rows, self.rows)
        self.assertTrue(results[-1][2])
        self.assertEqual(judges.submit.call_count, 5)

        # Different scope, provider or baseline must not inherit the rejection.
        judges.submit.reset_mock()
        evaluate = batch._evaluator(judges)
        evaluate(owner, combined, self.rows)
        evaluate(owner, startup, {owner.key})
        provider = dict(partial[owner.key], unit=self.first.key)
        evaluate(owner, startup | {self.first.key: provider}, self.rows)
        with patch.dict(owner.rows['4:4'], facts=[]):
            evaluate(owner, startup, self.rows)
        self.assertEqual(judges.submit.call_count, 4)

        # A repeated manifest cannot conceal changed bytes at the new path.
        evaluate(owner, combined, self.rows)
        Path(startup[owner.key]['object']).write_bytes(fixture()[-1])
        with self.assertRaisesRegex(ReconError, 'changed trial object'):
            evaluate(owner, startup, self.rows)

    def test_reuse_requires_the_same_original_and_capacity_and_closes_after_failure(self):
        judges = batch.Judges()
        image = SimpleNamespace(data=bytearray(b'abc'))
        with patch.object(batch, 'ProcessPoolExecutor', side_effect=[Mock() for _ in range(4)]) as create:
            with judges.wave(image, 2) as first:
                pass
            with judges.wave(SimpleNamespace(data=b'abc'), 2) as same:
                self.assertIs(same, first)
            first.shutdown.assert_not_called()
            image.data[1] = 0
            with judges.wave(image, 2) as changed:
                first.shutdown.assert_called_once()
                self.assertIsNot(changed, first)
            with self.assertRaises(batch.BrokenProcessPool), judges.wave(image, 3) as resized:
                changed.shutdown.assert_called_once()
                raise batch.BrokenProcessPool()
            resized.shutdown.assert_called_once()
            with judges.wave(image, 3) as recovered:
                self.assertIsNot(resized, recovered)
            judges.close()
            judges.close()
            recovered.shutdown.assert_called_once()
            self.assertEqual(create.call_count, 4)

    def test_reused_workers_check_new_objects_in_smaller_waves(self):
        self.host.owner_judges = judges = batch.Judges()
        self.addCleanup(judges.close)
        owner = self.next
        owner.items = {'4:4': dict(address=0x1010, size=6)}
        _, _, owner.rows, _ = owners.compare(self.image, self.rows, owner.key, owner.items)
        def attempt(view, image, item, *args, **kwargs):
            if item is owner:
                return view.evaluate_owner(item, self.rows, self.rows.keys())
        with patch.object(owners, 'attempt', side_effect=attempt), \
                patch.object(batch, 'ProcessPoolExecutor', wraps=batch.ProcessPoolExecutor) as create:
            result = batch.screen(self.host, self.image, self.both, {}, {}, {}, {}, 1, False)
            self.assertTrue(result[owner.key].consume(self.host, owner, {})[2])
            self.rows[owner.key]['sha256'] = 'changed'
            result = batch.screen(self.host, self.image, [owner], {}, {}, {}, {}, 1, False)
            with self.assertRaisesRegex(ReconError, 'wrong compared owner'):
                result[owner.key].consume(self.host, owner, {})
            create.assert_called_once()

    def test_supervisor_closes_only_its_own_judges_on_interruption(self):
        from recon import auto_supervise
        def interrupted(view, *args):
            with view.owner_judges.wave(self.image, 2):
                pass
            raise KeyboardInterrupt
        with patch.object(batch, 'ProcessPoolExecutor') as create, \
                patch.object(auto_supervise, '_supervise', side_effect=interrupted):
            with self.assertRaises(KeyboardInterrupt):
                auto_supervise.run(self.host)
            create.return_value.shutdown.assert_called_once_with(wait=True, cancel_futures=True)
        self.assertFalse(hasattr(self.host, 'owner_judges'))

    def test_literal_rebuild_requires_the_parent_workspace(self):
        owner = self.first
        with patch.object(owners, 'compare', return_value=(None, {}, {}, True)), \
                patch.object(owners, '_lost', return_value=['checks rodata example']):
            self.assertIsNone(owners._assess(self.image, owner, self.rows, ()))

    def run_batch(self, attempt, *, changed=False):
        first = {owners.MAPPING: b'{"units":{}}'}
        later = first | {'unexpected.cpp': b'changed'} if changed else first
        settings = dict(status='validated', program=owners.PROGRAM, program_sha256=sha256(self.image.data).hexdigest())
        with patch.object(promote, 'pending', return_value=None), patch.object(promote, '_guard'), \
                patch.object(promote, '_live', side_effect=[first, later]), \
                patch.object(owners.build, 'validate_description', side_effect=lambda d: d), \
                patch.object(promote, '_registered', return_value={}), \
                patch.object(owners, 'candidates', return_value=self.both), \
                patch.object(promote, '_select', return_value=([(o, None) for o in self.both], {})), \
                patch.object(promote.ownership_profile, 'select', return_value=settings), \
                patch.object(owners, 'attempt', side_effect=attempt), \
                patch.object(promote, '_replay_batch', side_effect=ReconError('stop before replay')):
            return promote.run(self.host, units=2, study=dict(status='validated', winner='1'))

    def test_staged_changes_discard_later_previews(self):
        calls = []
        def attempt(view, image, item, live, desc, profile, scope, limit, detail, **options):
            if item is self.next:
                calls.append((set(live), set(desc['units'])))
            return {item.path: b'text'}, dict(units=desc['units'] | {item.key: {}})
        result = self.run_batch(attempt)
        self.assertEqual(result['reason'], 'stop before replay')
        self.assertEqual(calls, [(set(), set()), ({self.first.path}, {self.first.key})])
        self.assertEqual([o['status'] for o in result['owners'].values()], ['staged', 'staged'])

    def test_changed_production_or_queue_prevents_consumption(self):
        def attempt(*args, **kwargs):
            raise ReconError('no complete, regression-free owner')
        self.assertIn('changed production inputs', self.run_batch(attempt, changed=True)['reason'])
        self.first.verify.side_effect = [None, ReconError('pause file')]
        report = self.run_batch(attempt)
        self.assertEqual(report['owners'][self.first.key]['reason'], 'pause file')
        self.assertNotIn('local_rejections', report)
