"""An internal comparison may be reused only within its original measurement."""
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from match import ELF, Unusable, all as whole, measurement, unit
from match.linker import appended_context, linker_sections
from match.ownership import check_boundaries
from match_fixtures import Writer
from test_appended_symbols import fixture as appended
from test_build_ledger import images
from test_discard import pair
from test_match_runtime import fixture as runtime


class MeasurementTests(unittest.TestCase):
    def measure(self, program, objects, libraries=()):
        with tempfile.TemporaryDirectory() as tmp:
            manifest = []
            for index, obj in objects.items():
                path = Path(tmp)/str(index)
                path.write_bytes(obj.data)
                library = index in libraries
                manifest.append(dict(unit=whole.key(program.symtab[0].table, index),
                                     object=str(path), sha256=sha256(obj.data).hexdigest(),
                                     kind='library' if library else 'source',
                                     status='library' if library else 'built'))
            return whole.measure(program, manifest)

    def test_one_layout_and_ownership_for_ordinary_objects(self):
        p, raw, records = images(dynamic=True)
        objects = {index: ELF(data) for index, data in zip(records, raw.values())}
        with patch.object(measurement, 'derive', wraps=measurement.derive) as derive, \
                patch.object(measurement, 'derive_objects', wraps=measurement.derive_objects) as data, \
                patch.object(measurement, 'Ownership', wraps=measurement.Ownership) as owners, \
                patch.object(unit, 'run_unit', wraps=unit.run_unit) as run:
            first = self.measure(p, objects)
            self.assertEqual((derive.call_count, data.call_count, owners.call_count, run.call_count),
                             (1, 1, 1, 2))
            self.assertEqual(first, self.measure(p, objects))
            self.assertEqual((derive.call_count, data.call_count, owners.call_count, run.call_count),
                             (2, 2, 2, 4))

    def test_joint_witnesses_survive_without_trusting_external_reports(self):
        p, objects, reports = pair()
        expected, _ = check_boundaries(p, reports, objects=objects, all_units=True)
        self.assertTrue(expected['discarded'])
        with patch.object(unit, 'run_unit', wraps=unit.run_unit) as run:
            measured = self.measure(p, objects)
            self.assertEqual(run.call_count, len(objects))
            self.assertEqual(measured['joint']['discarded'], expected['discarded'])
            run.reset_mock()
            forged = deepcopy(reports)
            forged[-1]['state'] = 'complete'
            stale, code = check_boundaries(p, forged, objects=objects, all_units=True)
            self.assertNotEqual(code, 0)
            self.assertTrue(stale['reports'])
            self.assertFalse(stale['discarded'])
            self.assertGreaterEqual(run.call_count, len(objects))

    def test_candidate_sections_can_remove_linker_exemptions(self):
        p, raw, records = images(dynamic=True)
        m = measurement.Measurement(p)
        obj = ELF(raw['u0.cpp'])
        extra = Writer(1)
        extra.section('.got', bytes(4), flags=3)
        changed = ELF(extra.build())
        ordinary = m.linker_sections([obj])
        reduced = m.linker_sections([obj, changed])
        self.assertNotEqual(ordinary, reduced)
        self.assertEqual(reduced, linker_sections(p, [obj, changed]))
        self.assertIsNot(m.ownership(m.base, ordinary), m.ownership(m.base, reduced))
        baseline = unit.compare_unit(p, obj, file_record=records[0])[0]
        self.assertEqual(m.source(obj, records[0], (), None)[0], baseline)

    def test_appended_symbols_are_isolated_by_basis_and_candidate(self):
        p, objects, reports, records = appended()
        m = measurement.Measurement(p)
        last = records[-1]
        context = appended_context(p, objects)
        self.assertTrue(context)
        self.assertIsNot(m.layout(context), m.base)
        self.assertIs(m.layout(set(context)), m.layout(context))
        owned = m.ownership(m.base, m.linker_sections([objects[last]]))
        before = dict(owned.certain)
        self.assertTrue(set(before) & context)
        judge = unit.Unit(p, objects[last], last, _measurement=m)
        judge.run()
        self.assertFalse(set(judge.ownership.certain) & context)
        self.assertEqual(owned.certain, before)
        for excluded in (context, set(), context):
            result, _ = m.source(objects[last], last, excluded, None)
            original, _ = unit.compare_unit(p, objects[last], file_record=last, appended=excluded)
            self.assertEqual(result, original)
        result['claims'].clear()
        result['checks'].clear()
        self.assertEqual(m.source(objects[last], last, context, None)[0], original)
        with self.assertRaisesRegex(Unusable, 'another program'):
            unit.Unit(ELF(p.data), objects[last], last, _measurement=m)

    def test_library_and_consumer_remain_distinct(self):
        p, provider, consumer, index, _, owner = runtime()
        m = measurement.Measurement(p)
        alone, _ = m.source(consumer, owner, (), None)
        linked, _ = m.source(consumer, owner, (), (index, provider))
        self.assertNotIn('runtime', alone)
        self.assertIn('runtime', linked)
        self.assertEqual(alone, m.source(consumer, owner, (), None)[0])
        with patch.object(unit, 'compare_other', wraps=unit.compare_other) as compare:
            self.measure(p, {index: provider, owner: consumer}, [index])
            self.assertEqual(compare.call_count, 1)

    def test_object_identity_and_record_are_part_of_the_key(self):
        p, raw, records = images()
        m = measurement.Measurement(p)
        first = ELF(raw['u0.cpp'])
        m.source(first, records[0], (), None)
        with self.assertRaises(Unusable):
            m.source(first, records[1], (), None)
        with self.assertRaises(Unusable):
            m.source(ELF(raw['u1.cpp']), records[0], (), None)
