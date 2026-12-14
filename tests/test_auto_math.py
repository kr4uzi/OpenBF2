"""Offline controls for the isolated matrix diagnostic."""
from copy import deepcopy
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_math as math
from recon.config import ReconError
from recon.util import atomic_json, digest


class MathTests(unittest.TestCase):
    def test_bounded_shared_flags_separate_sse_availability_from_arithmetic(self):
        flags = ['-fno-pic', '-march=i686', '-O2', '-DDEDICATED=1']
        settings = math.settings(flags)
        self.assertEqual(settings['baseline'], flags)
        self.assertEqual(len({tuple(v) for v in settings.values()}), 6)
        for options in settings.values():
            self.assertEqual(sum(f.startswith('-march=') for f in options), 1)
            self.assertTrue({'-fno-pic', '-O2', '-DDEDICATED=1'} <= set(options))
        self.assertIn('-mfpmath=387', settings['sse-387'])
        self.assertIn('-mfpmath=sse', settings['sse-arithmetic'])
        for changed in (flags+['-msse'], flags+['-mfpmath=sse'], flags[2:]):
            with self.assertRaises(ReconError):
                math.settings(changed)

    def test_every_exact_function_and_unit_fact_must_survive(self):
        prior = {s: dict(state='different' if s in math.CONSTRAINTS else 'exact',
                         unit_state='incomplete', facts=['runtime anchor', 'data order'])
                 for s in math.SYMBOLS}
        candidate = deepcopy(prior)
        candidate[math.INVERSE]['state'] = 'exact'
        self.assertTrue(math.compare(prior, candidate)['improvement'])
        candidate[math.PRODUCT]['state'] = 'exact'
        old = math.SYMBOLS[1]
        candidate[old]['state'] = 'different'
        result = math.compare(prior, candidate)
        self.assertEqual(result['lost'], [old])
        self.assertFalse(result['improvement'])
        candidate[old]['state'] = 'exact'
        candidate[old]['facts'].pop()
        result = math.compare(prior, candidate)
        self.assertEqual(result['regressions'], ['data order'])
        self.assertFalse(result['improvement'])
        del candidate[old]
        with self.assertRaisesRegex(ReconError, 'five'):
            math.compare(prior, candidate)

    def test_hints_only_for_original_plan_and_unresolved_methods(self):
        plan = dict(source='fixture')
        with patch.object(math, 'PLAN', digest(plan)):
            self.assertIn('negative-zero', math.hint(plan, math.INVERSE))
            self.assertIn('stack rows', math.hint(plan, math.PRODUCT))
            self.assertEqual(math.hint(plan, math.SYMBOLS[1]), '')
            self.assertEqual(math.hint({}, math.PRODUCT), '')

    def test_reject_changed_tree_before_compiler_or_original_access(self):
        with TemporaryDirectory() as temp:
            root = Path(temp).resolve()
            plan = dict(files={'src/Math/Mat3.cpp': 'missing'})
            atomic_json(root/'state/auto/plan.json', plan)
            with patch.object(math, 'PLAN', digest(plan)), self.assertRaisesRegex(ReconError, 'frozen'):
                math.diagnose(SimpleNamespace(root=root))

    def test_source_check_changes_only_inverse_stores_and_measures_all_five(self):
        source = 'm[5] = m[2] = 0.0f;\n    m[7] = ty;\n    m[5] = m[2] = 0.0f;'
        expected = source.replace('m[5] = m[2]', 'm[2] = m[5]', 1)
        before = sha256(source.encode()).hexdigest()
        after = sha256(expected.encode()).hexdigest()
        self.enterContext(patch.object(math, 'INPUT_SHA', before))
        self.enterContext(patch.object(math, 'OUTPUT_SHA', after))
        with self.assertRaisesRegex(ReconError, 'frozen'):
            math.candidate(source+' changed')
        self.assertEqual(math.candidate(source), expected)
        tree = Path(self.enterContext(TemporaryDirectory()))
        name = 'src/Mat3.cpp'
        math.atomic_bytes(tree/'tree'/name, source.encode())
        plan = dict(units={math.UNIT: name}, files={name: before})
        baseline = {s: dict(state='different', facts=[]) for s in math.SYMBOLS}
        improved = deepcopy(baseline)
        improved[math.INVERSE]['state'] = 'exact'
        with patch.object(math, '_measure', return_value=('obj', improved)) as measure:
            math._correction(None, tree, tree, plan, None, None, ['-msse'], baseline)
        self.assertEqual(measure.call_args.args[3]['files'][name], after)
        self.assertEqual(plan['files'][name], before)
        result = json.loads((tree/'corrected.json').read_bytes())
        self.assertEqual(set(result['results']), set(math.SYMBOLS))
        self.assertEqual(result['gained'], [math.INVERSE])
