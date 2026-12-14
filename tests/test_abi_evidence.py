"""Offline checks for the ordered snapshot, external storage and fresh controls."""
from copy import deepcopy
from types import SimpleNamespace as Row
import unittest
from unittest.mock import patch

import report_controls
import abi_storage
import mesh_abi


class OrderedEvidenceTests(unittest.TestCase):
    def test_mesh_definition_order_is_a_permutation(self):
        lines = [i for a, b in mesh_abi.ORDER for i in range(a, b+1)]
        self.assertEqual(sorted(lines), list(range(1, 1388)))
        self.assertLess(lines.index(97), lines.index(78))    # setVersionToLoad before createMaterialMapping
        self.assertLess(lines.index(142), lines.index(138))  # const getValidLod before the mutable overload
        with self.assertRaises(ValueError):
            mesh_abi.ordered('changed source')

    def test_controls_require_disjoint_units_symbols_and_ranges(self):
        previous = {'one': dict(unit='u', address=10, size=5)}
        row = dict(unit='v', address=15, size=10)
        report_controls.check_split(previous, {'two': row})
        for bad in ({}, {'one': row}, {'two': dict(row, unit='u')}, {'two': dict(row, address=14)},
                    {'two': dict(row, size=0)}, {'two': dict(row, unit=None)}):
            with self.subTest(fresh=bad), self.assertRaises(ValueError):
                report_controls.check_split(previous, bad)

    def test_control_report_preserves_all_verdicts(self):
        probes = {'a': dict(size=11), 'b': dict(size=12)}
        checks = {'a': dict(state='unverified', percentage=100), 'b': dict(state='exact')}
        counts = report_controls.breakdown(probes, checks)
        self.assertEqual(counts['states'], dict(unverified=1, exact=1))
        self.assertEqual(counts['exact'], ['b'])
        self.assertEqual((counts['exact_bytes'], counts['code_bytes']), (12, 23))
        with self.assertRaises(ValueError):
            report_controls.breakdown(probes, {'a': checks['a']})


class StorageTests(unittest.TestCase):
    def setUp(self):
        fn = Row(table=2, index=1, name='caller', kind=2, section=1, binding=1, value=128, size=6)
        obj = Row(table=2, index=2, name='global', kind=1, section=2, binding=1, value=512, size=4)
        record = Row(table=2, index=3, name='unit.cpp', kind=4, binding=0)
        self.sections = [None, Row(address=128), Row(kind=8, name='.bss')]
        self.program = Row(symtab=[fn, obj, record], sections=self.sections, section=self.sections.__getitem__,
                           bytes=lambda *_: b'\x90\x00\x02\x00\x00\x90')
        self.field = dict(offset=1, kind='R_386_32', state='equal',
                          original_target='global', candidate_target='global')
        self.check = dict(state='unverified', data='unverified', name='caller', original_size=6,
                          original=dict(table=2, index=1, address=128),
                          data_ranges=[dict(section='undefined', size=0, uninitialised=True)],
                          relocation_fields=[self.field])
        self.checks = {'2:1': self.check}

    def test_storage_gap_supplies_candidates_only(self):
        owner = Row(certain={}, gaps=[dict(entries=[dict(table=2, index=2)], units=[(2, 3)])])
        original = deepcopy(self.checks)
        with patch.object(abi_storage, 'Ownership', return_value=owner):
            data = abi_storage.storage(self.program, self.checks)['2:2']
        self.assertIsNone(data['certain_owner'])
        self.assertEqual(data['gap_units'], {'2:3': 'unit.cpp'})
        self.assertEqual(data['caller_offsets'], {'2:1': [1]})
        self.assertEqual(original, self.checks)

    def test_changed_or_ambiguous_storage_is_omitted(self):
        for edits in (dict(offset=0), dict(offset=4), dict(kind='R_386_PC32'),
                      dict(candidate_target='other'), dict(state='unresolved')):
            self.check['relocation_fields'] = [dict(self.field, **edits)]
            self.assertEqual(abi_storage.storage(self.program, self.checks), {})
        self.check['relocation_fields'] = [self.field]
        self.program.symtab.append(Row(**(vars(self.program.symtab[1]) | dict(index=4))))
        self.assertEqual(abi_storage.storage(self.program, self.checks), {})

    def test_storage_requires_consistent_caller_and_field_count(self):
        self.check['data_ranges'] *= 2
        self.assertEqual(abi_storage.storage(self.program, self.checks), {})
        self.check['original']['address'] = 129
        with self.assertRaises(ValueError):
            abi_storage.storage(self.program, self.checks)
