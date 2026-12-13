"""Offline controls for the three independent reconstruction jobs."""
from copy import deepcopy
from unittest.mock import patch

from recon import comparison, journal, loop, usage
from test_loop import LoopFixture, answer
import stream_pair


class StreamPairTest(LoopFixture):
    def setUp(self):
        super().setUp()
        cfg = self.config
        cfg.data['models']['second'] = deepcopy(cfg.data['models']['direct'])
        cfg.local['models']['second'] = deepcopy(cfg.local['models']['direct'])
        tiers = cfg.data['tiers']
        large = tiers.pop('large')
        tiers['medium'] = dict(models=['second'], attempts=5, batch=1, max_code_bytes=512)
        tiers['large'] = large
        cfg.validate()
        unit = comparison.Unit(cfg, self.task, pilot=True)
        function, packet = unit.packet()
        (self.root/'control.json').write_text('{}')
        (self.root/'packet.md').write_text(packet)
        self.compare = loop.Comparison(unit, unit.measure(), function)
        self.enterContext(patch.object(stream_pair, 'prepare', return_value=(self.compare, packet)))

    def run_pair(self, send):
        with journal.run_lock(self.root):
            return stream_pair.run(self.config, send)

    def test_independent_budgets_control_and_replay(self):
        self.assertFalse(self.run_pair(False)['workers'])
        self.assertFalse(self.sender.calls)
        self.sender.responses = [answer('{ return first(7); }')]+[answer('{ return second(7); }') for _ in range(3)]
        result = self.run_pair(True)
        rows = list(result['workers'].values())
        self.assertEqual([r['attempts'] for r in rows], [1, 3, 1])
        self.assertEqual([r['exact'] for r in rows], [1, 0, 1])
        self.assertEqual(self.run_pair(True), result)
        self.assertEqual(len(self.sender.calls), 4)
        self.assertEqual(len(usage.rows(self.config)), 5)
        self.assertFalse((self.root/'results').exists())
        self.assertIn('first(0)', self.source.read_text())
        self.config.data['models']['direct']['time_limit'] += 1
        with self.assertRaisesRegex(ValueError, 'saved comparison'):
            self.run_pair(True)
        self.assertEqual(len(self.sender.calls), 4)

    def test_duplicate_route_refused_before_any_requests(self):
        self.config.data['tiers']['medium']['models'] = ['direct']
        with self.assertRaisesRegex(ValueError, 'three distinct'):
            self.run_pair(True)
        self.assertFalse(self.sender.calls)
