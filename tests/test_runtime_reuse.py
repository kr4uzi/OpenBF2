"""Provider evidence may be reused only for eligible consumers of the same inputs."""
import unittest
from unittest.mock import patch

from match import ELF, Unusable
from match.runtime import RuntimeProofCache, runtime_proof
from match.unit import run_unit
from test_match_runtime import fixture


class RuntimeReuseTests(unittest.TestCase):
    def test_consumers_share_work_but_no_mutable_evidence(self):
        image, obj, consumer, index, _, unit = fixture()
        runtime = (index, obj)
        expected = runtime_proof(image, consumer, unit, runtime)
        cache = RuntimeProofCache()
        with patch('match.unit.run_unit', wraps=run_unit) as compare:
            first = runtime_proof(image, consumer, unit, runtime, cache=cache)
            self.assertEqual(first, expected)
            first['symbol']['address'] = 0
            second = runtime_proof(image, ELF(consumer.data), unit, runtime, cache=cache)
            self.assertEqual(second, expected)
            second['unit'].clear()
            self.assertEqual(runtime_proof(image, consumer, unit, runtime, cache=cache), expected)
            compare.assert_called_once_with(image, obj, index)
            for other in (RuntimeProofCache(), None, None):
                self.assertEqual(runtime_proof(image, consumer, unit, runtime, cache=other), expected)
            self.assertEqual(compare.call_count, 4)

    def test_guard_runs_for_each_consumer(self):
        image, obj, consumer, index, _, unit = fixture()
        cache = RuntimeProofCache()
        runtime = (index, obj)
        self.assertIsNotNone(runtime_proof(image, consumer, unit, runtime, cache=cache))
        invalid = fixture(ref_kind=2)[2]
        with patch('match.unit.run_unit') as compare:
            self.assertIsNone(runtime_proof(image, invalid, unit, runtime, cache=cache))
            self.assertIsNone(runtime_proof(image, consumer, index, runtime, cache=cache))
            self.assertIsNone(runtime_proof(image, consumer, unit, None, cache=cache))
            compare.assert_not_called()

    def test_program_provider_and_record_all_matter(self):
        image, obj, consumer, index, end, unit = fixture()
        cache = RuntimeProofCache()
        with patch('match.unit.run_unit', wraps=run_unit) as compare:
            for program, provider in ((image, obj), (ELF(image.data), obj), (image, ELF(obj.data))):
                self.assertIsNotNone(runtime_proof(program, consumer, unit, (index, provider), cache=cache))
            self.assertEqual(compare.call_count, 3)
            self.assertIsNone(runtime_proof(image, consumer, unit, (end, obj), cache=cache))
            self.assertIsNotNone(runtime_proof(image, consumer, unit, (index, obj), cache=cache))
            self.assertEqual(compare.call_count, 3)

    def test_negative_proof_and_malformed_inputs(self):
        image, obj, consumer, index, _, unit = fixture(marker=1)
        cache = RuntimeProofCache()
        with patch('match.unit.run_unit', wraps=run_unit) as compare:
            for _ in range(2):
                self.assertIsNone(runtime_proof(image, consumer, unit, (index, obj), cache=cache))
            compare.assert_called_once_with(image, obj, index)
        for selected in (None, cache):
            for bad_record in (-1, []):
                with self.assertRaises(Unusable):
                    runtime_proof(image, consumer, unit, (bad_record, obj), cache=selected)
            with self.assertRaises(ValueError):
                runtime_proof(image, consumer, unit, (index,), cache=selected)
