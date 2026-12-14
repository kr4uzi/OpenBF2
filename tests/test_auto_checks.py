"""Guard source hypotheses and repeat comparisons within one worker session."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from recon import auto, auto_checks as checks, comparison, loop
from recon.config import ReconError
from recon.util import atomic_bytes


class AutoChecks(unittest.TestCase):
    def setUp(self):
        self.symbols = (checks.MUTABLE, checks.CONSTANT)
        slots = dict(zip(self.symbols, ('a', 'b')))
        self.name = 'src/Example.cpp'
        self.plan = dict(units={checks.UNIT: self.name},
                         description=dict(units={checks.UNIT: dict(bodies=slots)}),
                         pilot=[dict(symbol=s, unit=checks.UNIT) for s in self.symbols], remainder=[])
        self.original = {s: dict(state='different', facts=['kept']) for s in self.symbols}
        self.text = ('#include "../Core/Debug.h"\n/* recon:a */ '+checks.DIRECT+
                     ' /* end:a */\n/* recon:b */ '+checks.CLAMP+' /* end:b */\n')

    def test_distinct_access_patterns_and_existing_matches(self):
        revised, targets = checks.propose(self.plan, self.original, self.text)
        self.assertEqual(targets, list(self.symbols))
        self.assertEqual(revised.count(checks.BOUNDS), 2)
        self.assertEqual(revised.count('slot = count - 1;'), 1)
        self.assertEqual(checks.propose(self.plan, self.original, revised), (revised, []))
        self.original[checks.MUTABLE]['state'] = 'exact'
        unchanged, targets = checks.propose(self.plan, self.original, self.text)
        self.assertEqual(targets, [checks.CONSTANT])
        self.assertIn(checks.DIRECT, unchanged)
        self.assertEqual(checks.propose(self.plan, self.original, 'no header'), ('no header', []))
        with self.assertRaisesRegex(ReconError, 'markers'):
            checks.propose(self.plan, self.original, self.text.replace('/* recon:b */', ''))

    def test_only_two_identical_exact_replays_allow_replacement(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        config = SimpleNamespace(root=root)
        tree = root/'state/auto/current'
        source = tree/self.name
        atomic_bytes(source, self.text.encode())
        results = {s: dict(state='exact', facts=['kept']) for s in self.symbols}
        for mode in ('miss', 'regression', 'changed', 'success'):
            with self.subTest(mode=mode):
                state = dict(files=comparison.source_inputs(tree), finished={})
                lost = {s: dict(state='exact', facts=[]) for s in self.symbols}
                answers = {'miss': [self.original], 'regression': [lost], 'changed': [results, lost],
                           'success': [results, results]}[mode]
                with patch.object(auto.auto_plan, 'measure', side_effect=answers) as build, patch.object(auto, 'log'):
                    if mode in ('changed', 'regression'):
                        with self.assertRaises(ReconError):
                            auto.check_assertions(config, self.plan, None, state, self.original)
                    else:
                        auto.check_assertions(config, self.plan, None, state, self.original)
                    self.assertEqual(build.call_count, len(answers))
                if mode == 'success':
                    self.assertEqual(state['assertions'], list(self.symbols))
                    self.assertEqual(source.read_text().count(checks.BOUNDS), 2)
                else:
                    self.assertEqual(source.read_text(), self.text)

    def test_repeated_misses_reuse_only_in_this_session_and_exact_rebuilds(self):
        unit = object.__new__(auto.Candidate)
        unit.source = self.name
        unit.before = dict(source_sha256=sha256(b'original').hexdigest(), state='different', diagnostics='baseline')
        unit.check_inputs = Mock()
        unit.misses = {}
        first = dict(state='different', diagnostics='diagnostic')
        hit = dict(state='exact', diagnostics='ok')
        with patch.object(comparison.Unit, 'measure', side_effect=[first, hit, hit]) as measure:
            self.assertIn('Identical', unit.measure({self.name: b'original'})['worker_note'])
            self.assertEqual(unit.measure({self.name: b'bad'}), first)
            self.assertIn('Identical', unit.measure({self.name: b'bad'})['worker_note'])
            self.assertEqual(unit.measure({self.name: b'good'}), hit)
            self.assertEqual(unit.measure({self.name: b'good'}), hit)
            self.assertEqual(measure.call_count, 3)
            self.assertEqual(unit.check_inputs.call_count, 2)

    def test_duplicate_candidate_feedback_preserves_original_retention_evidence(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        unit = object.__new__(auto.Candidate)
        unit.source = self.name
        unit.config = SimpleNamespace(root=root)
        unit.inputs, unit.identity, unit.profile, unit.misses = {}, {}, {}, {}
        unit.body = lambda content=b'original': content
        unit.check_inputs = Mock()
        unit.before = dict(source_sha256=sha256(b'original').hexdigest(), state='different',
                           percentage=10, diagnostics='baseline', facts=[])
        miss = dict(unit.before, percentage=85, diagnostics='different bytes',
                    source_sha256=sha256(b'better').hexdigest())
        compare = loop.Comparison(unit, unit.before, 'function')
        with patch.object(comparison.Unit, 'measure', return_value=miss) as measure:
            first = compare.evaluate(b'better')
            again = compare.evaluate(b'better')
            measure.assert_called_once()
        self.assertIn('Identical', again['diagnostics'])
        self.assertNotIn('Identical', first['diagnostics'])
        self.assertEqual(first['report'], again['report'])
        path = compare.base/first['candidate']/'comparison.json'
        self.assertEqual(auto.read(path), miss)
        self.assertEqual(loop.retained(compare, [first, again]), ('worker', first))
        atomic_bytes(path, b'{}')
        with self.assertRaisesRegex(ReconError, 'changed candidate comparison'):
            loop.retained(compare, [first, again])
