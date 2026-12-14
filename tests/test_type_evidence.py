"""Synthetic linked ia32 tables, deliberately independent of the game and compiler."""
import struct
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.elf import Symbol
from recon.type_evidence import TypeEvidence
import report_types


class TableTests(unittest.TestCase):
    def setUp(self):
        self.image = bytearray(2048)
        symbols = []
        self.elf = SimpleNamespace(kind=2, symtab=symbols, sections=[None, 'data'],
                                   section=lambda i: SimpleNamespace(address=0, flags=2, kind=1),
                                   bytes=lambda sec, offset, size: self.image[offset:offset+size])

        def obj(name, offset, data, kind=1):
            self.image[offset:offset+len(data)] = data
            row = Symbol(name, offset, len(data), 1, kind, 1, 2, len(symbols)+1)
            symbols.append(row)
            return row

        obj('_ZTVN10__cxxabiv117__class_type_infoE@@VER', 16, bytes(16))
        obj('_ZTVN10__cxxabiv120__si_class_type_infoE', 32, bytes(16))
        obj('_ZTVN10__cxxabiv121__vmi_class_type_infoE', 48, bytes(16))
        obj('_ZTS1A', 80, b'1A\0')
        obj('_ZTS1B', 84, b'1B\0')
        obj('_ZTS1C', 88, b'1C\0')
        obj('_ZTI1A', 100, struct.pack('<II', 24, 80))
        obj('_ZTI1B', 120, struct.pack('<III', 40, 84, 100))
        obj('_ZTI1C', 140, struct.pack('<8I', 56, 88, 0, 2, 100, 2, 120, (16 << 8) | 2))
        obj('_ZTV1C', 200, struct.pack('<7I', 0, 140, 300, 400, 0xfffffff0, 140, 320))
        obj('_ZN1C1fEv', 300, b'\xc3', 2)
        obj('alias', 300, b'\xc3', 2)
        obj('_ZThn16_N1C1fEv', 320, b'\xc3', 2)

    def read(self):
        return TypeEvidence(self.elf).describe('_ZTV1C')

    def test_hierarchy_address_points_and_nonvirtual_thunk(self):
        data = self.read()
        left, right = data['groups']
        self.assertEqual([b['offset'] for b in data['hierarchy'][data['type']]['bases']], [0, 16])
        self.assertEqual(left['address_point'], 208)
        self.assertEqual(right['address_point'], 224)
        self.assertEqual([data['hierarchy'][i]['name'] for i in right['types']], ['_ZTI1B', '_ZTI1A'])
        thunk, = right['slots'][0]['targets']
        self.assertEqual(thunk['this_adjustment'], -16)
        self.assertEqual(thunk['target_name'], '_ZN1C1fEv')

    def test_preserves_ambiguity_and_unknown_slots(self):
        slots = self.read()['groups'][0]['slots']
        self.assertEqual([v['name'] for v in slots[0]['targets']], ['_ZN1C1fEv', 'alias'])
        self.assertEqual(slots[1], dict(index=1, byte_offset=4, address=400, targets=[]))

    def test_rejects_virtual_bases_invalid_headers_and_cycles(self):
        for offset, invalid in ((168, 0x1003), (152, 99), (128, 140), (216, 0xfffffff8),
                                (200, 4), (204, 0), (88, 0)):
            old = self.image[offset:offset+4]
            struct.pack_into('<I', self.image, offset, invalid)
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                self.read()
            self.image[offset:offset+4] = old

    def test_rejects_ambiguous_definition_and_other_image_kinds(self):
        self.elf.symtab.append(self.elf.symtab[9])
        with self.assertRaises(ValueError):
            self.read()
        self.elf.kind = 3
        with self.assertRaises(ValueError):
            TypeEvidence(self.elf)

    def test_type_rows_keep_both_unit_and_header_results(self):
        row = dict(check='types', name='_ZTV1C', state='different')
        report = dict(state='incomplete', object_sha256='object',
                      checks=[dict(row, state='unverified')], header_copies=[row])
        with patch.object(report_types, 'run_unit', return_value=(None, report, 1)):
            result = report_types.comparisons(None, None, '2:1', self.read())
        self.assertEqual([r['state'] for r in result['checks']['_ZTV1C']], ['unverified', 'different'])
        self.assertEqual(result['checks']['_ZTI1C'], [])
