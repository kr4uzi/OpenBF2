"""A bounded compiler trial cannot create a publication receipt or spend a job."""
from hashlib import sha256
from pathlib import Path
from types import SimpleNamespace
import tempfile
import unittest
from unittest.mock import patch

from recon import auto_advance, auto_console as console, auto_console_queue as queue, auto_schedule
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


def owner(key, count, unsupported=False):
    rows = {n: dict(number=n, name='test', arguments=['int'], result='int', min_args=0, max_args=1,
                    size=168, kind=1, hooks={'getObjectRange': key+'-'+str(n)}, sizes=dict(console._RANGE))
            for n in range(1, count+1)}
    if unsupported:
        rows[1]['kind'] = None
    return dict(unit=key, namespace='dice::hfe::world', anchor=console._PORTAL, deterministic=True,
                file='Test.cpp', classes=rows)


class Batch(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.cfg = SimpleNamespace(root=self.root, data=dict(reference=dict(commit='local')), original=lambda _: None)
        self.owners = {'3:1': owner('3:1', 35, True), '3:2': owner('3:2', 2)}
        self.enterContext(patch.object(queue.ELF, 'read'))
        self.enterContext(patch.object(queue, 'log'))
        self.enterContext(patch.object(console, 'compiler_profile', return_value=dict(kit='test')))
        self.enterContext(patch.object(queue.auto_console_inventory, 'inventory', return_value=self.owners))
        self.pause = self.enterContext(patch.object(auto_advance, '_paused', return_value=False))
        self.build = self.enterContext(patch.object(console, 'compile_batch', side_effect=self.measure))

    def measure(self, cfg, image, target, profile, rows, offset):
        data = b'// test\n'
        matches = {r['hooks']['getObjectRange']: 23 for r in rows}
        report = dict(unit=target['unit'], offset=offset, scope='private', status='measured',
                      matches=matches, exact_functions=len(rows), exact_bytes=sum(matches.values()),
                      classes=len(rows), coverage={}, admission={}, source_sha256=sha256(data).hexdigest())
        folder = self.root/'state/auto-console'/digest(report)
        atomic_bytes(folder/target['file'], data)
        atomic_json(folder/'measurement.json', report)
        return report

    def test_prefers_complete_owner_then_disjoint_slices_and_stops(self):
        first, second, third, done = [queue.run(self.cfg) for _ in range(4)]
        self.assertEqual((first['unit'], first['count'], first['remaining']), ('3:2', 2, 2))
        self.assertEqual((second['unit'], second['count'], second['offset']), ('3:1', 32, 0))
        self.assertEqual((third['unit'], third['count'], third['offset']), ('3:1', 2, 32))
        self.assertEqual((done['status'], done['exact_functions'], done['exact_bytes']), ('idle', 36, 828))
        self.assertEqual(self.build.call_count, 3)
        self.assertEqual([x.name for x in (self.root/'state').iterdir()], ['auto-console'])
        self.assertFalse((self.root/'src').exists())
        self.cfg.data['reference']['commit'] = 'updated'
        self.assertEqual(queue.run(self.cfg)['unit'], '3:2')

    def test_resuming_the_same_pass_cannot_consume_a_second_batch(self):
        self.cfg.attribution_run = 'run'
        self.cfg.attribution_pass = 4
        self.assertEqual(queue.run(self.cfg)['status'], 'measured')
        self.assertEqual(queue.run(self.cfg)['status'], 'recovered')
        self.build.assert_called_once()
        self.cfg.attribution_pass += 1
        self.assertEqual(queue.run(self.cfg)['offset'], 0)
        self.assertEqual(self.build.call_count, 2)

    def test_interruption_and_transport_errors_never_consume_work(self):
        self.pause.return_value = True
        self.assertEqual(queue.run(self.cfg)['status'], 'paused')
        self.build.assert_not_called()
        self.pause.return_value = False
        self.build.side_effect = ReconError('build_host: SSH operation timed out')
        with self.assertRaisesRegex(ReconError, 'timed out'):
            queue.run(self.cfg)
        self.build.side_effect = self.measure
        self.assertEqual(queue.run(self.cfg)['unit'], '3:2')

    def test_compiler_rejection_parked_for_identical_inputs(self):
        self.build.side_effect = queue.comparison.CompileError('syntax')
        self.assertEqual(queue.run(self.cfg)['status'], 'compile_failed')
        self.build.side_effect = self.measure
        second = queue.run(self.cfg)
        self.assertEqual((second['unit'], second['failed'], second['measured']), ('3:1', 1, 1))

    def test_receipt_replay_detects_changed_sources_or_index(self):
        result = queue.run(self.cfg)
        root = self.root/'state/auto-console'
        source = root/result['receipt']/'Test.cpp'
        source.write_bytes(b'changed')
        with self.assertRaisesRegex(ReconError, 'changed console'):
            queue.run(self.cfg)
        next((root/'queue').glob('*.json')).write_text('{}')
        with self.assertRaisesRegex(ReconError, 'invalid console'):
            queue.run(self.cfg)
        self.build.assert_called_once()

    def test_summary_rejects_repeated_symbols(self):
        row = dict(status='measured', classes=1, matches={'3:1': 40})
        with self.assertRaisesRegex(ReconError, 'repeated'):
            queue.summary([row, row], 2)

    def test_generated_queues_are_not_worker_targets(self):
        self.assertTrue(auto_schedule.compiler_only(dict(console_family='3:1')))
        self.assertFalse(auto_schedule.compiler_only({}))
