"""Wall time and exact production coverage, independent of worker estimates."""
import json
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_efficiency as efficiency, auto_supervise, build
import test_auto_supervise


class Throughput(unittest.TestCase):
    def setUp(self):
        self.before = dict(timestamp=100.25, exact_bytes=500, exact_functions=20)

    def test_fractional_wall_time_and_real_zero(self):
        after = dict(self.before, timestamp=1900.75, exact_bytes=720, exact_functions=21)
        result = efficiency.throughput(self.before, after)
        self.assertEqual(result['elapsed_seconds'], 1800.5)
        self.assertEqual(result['verified_bytes_gained'], 220)
        self.assertAlmostEqual(result['verified_bytes_per_hour'], 220*3600/1800.5, places=6)
        self.assertAlmostEqual(result['verified_functions_per_hour'], 3600/1800.5, places=6)
        flat = efficiency.throughput(self.before, dict(self.before, timestamp=122))
        self.assertEqual(flat['verified_bytes_per_hour'], 0)

    def test_unrelated_missing_or_inconsistent_readings_have_no_rate(self):
        for changed in (dict(timestamp=100), dict(timestamp=100.25), dict(timestamp=float('nan')),
                        dict(timestamp=float('inf')), dict(timestamp=True), dict(exact_functions=19),
                        dict(exact_bytes=499), dict(exact_bytes=True), dict(exact_bytes=1.5),
                        dict(scope='private'), dict(run='other'), dict(program_sha256='different'),
                        dict(program='other'), dict(judge='other')):
            with self.subTest(changed=changed):
                after = dict(self.before, timestamp=105)
                after.update(changed)
                self.assertIsNone(efficiency.throughput(self.before, after)['verified_bytes_per_hour'])
        self.assertIsNone(efficiency.throughput(None, self.before)['verified_bytes_gained'])
        self.assertIsNone(efficiency.throughput(self.before, {})['elapsed_seconds'])


class ProductionWindow(unittest.TestCase):
    def setUp(self):
        fixture = self.fixture = test_auto_supervise.Supervisor()
        self.addCleanup(fixture.doCleanups)
        fixture.setUp()
        self.config = fixture.config
        self.row = dict(program='bf2-linux-ia32', judge=build.judge_hash(), program_sha256='a'*64,
                        exact_bytes=500, exact_functions=20)
        self.now = 15.75
        self.enterContext(patch.object(efficiency, 'time', SimpleNamespace(time=lambda: self.now)))
        self.dashboard = self.enterContext(patch.object(efficiency, '_production', side_effect=lambda _: self.row))

    def test_supervisor_restart_discards_downtime_and_private_matches(self):
        def step(*args, **kwargs):
            self.now += 1200
            self.row = dict(self.row, exact_bytes=700, exact_functions=23)
            return test_auto_supervise.measured(stopped='pause', console=dict(
                scope='private', measured=1, batches=1, failed=0, remaining=0,
                classes=32, exact_bytes=100000, exact_functions=300))

        self.fixture.step.side_effect = step
        auto_supervise.run(self.config, publish=True)
        result = efficiency.report(self.config)
        self.assertEqual(result['verified_bytes_per_hour'], 600)
        self.assertEqual(result['production_window']['verified_functions_gained'], 3)
        self.assertEqual(result['production_window']['ended'], 1215.75)
        self.now += 36000
        self.assertEqual(efficiency.report(self.config)['production_window'], result['production_window'])
        self.row = dict(self.row, exact_bytes=900)
        self.assertIsNone(efficiency.report(self.config)['verified_bytes_per_hour'])
        self.row = dict(self.row, exact_bytes=700)
        auto_supervise.run(self.config, publish=True, resume=True)
        resumed = efficiency.report(self.config)
        self.assertEqual(resumed['verified_bytes_per_hour'], 0)
        self.assertEqual(resumed['production_window']['elapsed_seconds'], 1200)
        self.assertEqual(resumed['production_window']['started'], 37215.75)

    def test_regression_and_lost_sample_cannot_be_bridged(self):
        state = dict(status='running', attribution=dict(run='a'*32), passes=0)
        for missing in (None, dict(self.row, exact_bytes=499)):
            window = []
            self.dashboard.side_effect = [self.row, missing, dict(self.row, exact_bytes=800)]
            for _ in range(3):
                efficiency.observe(self.config, state, window)
                self.now += 60
            result = efficiency._window(self.config, state, dict(self.row, exact_bytes=800))
            self.assertIsNone(result['verified_bytes_per_hour'])

    def test_missing_first_reading_starts_at_first_valid_checkpoint_and_detects_tampering(self):
        state = dict(status='running', attribution=dict(run='b'*32), passes=0)
        window = []
        end = dict(self.row, exact_bytes=505)
        self.dashboard.side_effect = [None, self.row, end]
        for _ in range(3):
            efficiency.observe(self.config, state, window)
            self.now += 60
        self.assertEqual(efficiency._window(self.config, state, end)['verified_bytes_per_hour'], 300)
        receipt, = (self.config.root/'state/auto-attribution/runs').glob('*/throughput.json')
        record = json.loads(receipt.read_text())
        record['first']['exact_bytes'] = 1
        receipt.write_text(json.dumps(record))
        self.assertIsNone(efficiency._window(self.config, state, end)['verified_bytes_per_hour'])

    def test_unavailable_telemetry_does_not_stop_production(self):
        self.fixture.step.return_value = test_auto_supervise.measured()
        with patch.object(efficiency, 'atomic_json', side_effect=OSError):
            result = auto_supervise.run(self.config, publish=True)
        self.assertEqual(result['status'], 'idle')
        self.assertIsNone(efficiency.report(self.config)['verified_bytes_per_hour'])
