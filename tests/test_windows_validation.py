"""Placement checks using invented linked PE code and COFF relocation records."""
import struct
import unittest
from unittest.mock import patch

from match.coff import COFF, Function, Relocation
from match.pe import PE
from recon import windows_validation as validation, windows_witness as witness
from test_match_coff import obj, symbol
from test_match_pe import image
from test_windows_pilot import object_data


def procedure(name, code):
    return Function(name, 1, 0, True, code, basis='isolated COMDAT')


def table(kind=6):
    labels = [f'f{i}' for i in range(6)]
    definitions = b''.join(symbol(n.encode(), section=0) for n in labels)
    data = obj(bytes(24), definitions, [(i*4, 3+i, kind) for i in range(6)],
               flags=0x40401040, selection=2, external=symbol(b'??_7T', kind=0))
    return COFF(data.replace(b'.text\0\0\0', b'.rdata\0\0')), labels


class Validation(unittest.TestCase):
    def test_ambiguous_overloads_and_wrong_const_are_not_labels(self):
        name = '?read@T@@QAEHXZ'
        self.assertTrue(validation._identity(name, '_ZN1T4readEv'))
        self.assertFalse(validation._identity(name, '_ZNK1T4readEv'))
        self.assertFalse(validation._identity('?read@T@@W3AEHXZ', '_ZN1T4readEv'))
        units = {'a': 'A.cpp', 'b': 'B.cpp'}
        for other in (name, '?read@T@@QAEHI@Z'):
            data = {'A.obj': object_data([name]), 'B.obj': object_data([other])}
            self.assertNotIn(name, validation._objects(units, data)[1])

    def test_slot_projection_withholds_self_and_detects_ties(self):
        obj, labels = table()
        self.assertEqual(list(witness._tables(obj)), [('??_7T', labels)])
        self.assertEqual(list(witness._tables(table(20)[0])), [])
        raw, functions, fields = image(), {}, {}
        for i, label in enumerate(labels):
            code = bytes([0x8b, 0x41, i+1, 0xc3])
            functions[label] = procedure(label, code)
            raw[0x200+i*16:0x204+i*16] = code
            fields[0x2300+i*4] = 0x1000+i*16
        pe = PE(raw)
        functions['f0'].code = b'\xcc'  # no self match needed
        first = dict(witness.projections(pe, obj, functions, fields))['f0']
        self.assertEqual((first[0]['rva'], first[0]['anchors']), (0x1000, 5))
        for i in (1, 2):
            functions[labels[i]].code = b'\xcc'
        self.assertNotIn('f0', dict(witness.projections(pe, obj, functions, fields)))
        functions['f1'].code = bytes.fromhex('8b 41 02 c3')
        fields.update({k+64: v for k, v in fields.items()})
        _, ambiguous = validation._predictions(pe, {'A': obj}, functions, fields, set())
        self.assertIn('f0', ambiguous)

    def test_independent_walk_rejects_bad_branches_fixups_and_interiors(self):
        for raw in ('eb ff', '74 01 33 c0 c3', 'e9 00 00 00 00', '74 01 c3 c2 04 00'):
            with self.subTest(raw=raw), self.assertRaises(ValueError):
                witness.flow(bytes.fromhex(raw))
        data = image()
        data[0x200:0x206] = bytes.fromhex('e8 0b 00 00 00 c3')
        pe = PE(data)
        self.assertEqual(validation._boundary(pe, 0x1000, set(), set())['size'], 6)
        for fixups, entries in [({0x1001}, set()), (set(), {0x1004})]:
            with self.assertRaises(ValueError):
                validation._boundary(pe, 0x1000, fixups, entries)

    def test_independent_callers_require_external_rel32_and_unique_entry(self):
        raw = image()
        before = bytes.fromhex('56 8b f1 8a 46 10 84 c0 74 05 e8 00 00 00 00 8b 46 18 5e c3')
        after = bytes.fromhex('56 8b f1 80 7e 10 00 74 05 e8 32 00 00 00 8b 46 18 5e c3')
        fn = procedure('caller', before)
        rel = Relocation(11, 20, 'target', 0, 2, True, True)
        fn.relocations = [rel]
        raw[0x200:0x200+len(after)] = after
        self.assertEqual(witness.caller(PE(raw), fn, set())['target_rva'], 0x1040)
        self.assertIsNone(witness.caller(PE(raw), fn, {0x100a}))
        for field, value in [('kind', 6), ('offset', 10), ('addend', 1), ('target_external', False),
                             ('target_procedure', False)]:
            with patch.object(rel, field, value):
                self.assertIsNone(witness.caller(PE(raw), fn, set()))
        raw[0x220:0x220+len(after)] = after
        self.assertIsNone(witness.caller(PE(raw), fn, set()))
        raw[0x220:0x220+len(before)] = before
        self.assertIsNone(witness.caller(PE(raw), fn, set()))

    def test_shared_spelling_bad_owner_and_swapped_locations(self):
        raw, claims, tasks, functions, predictions = image(), {}, {}, {}, {}
        for i, owner in enumerate(('Red', 'Sky')):
            fn = procedure('?get@'+owner+'@@QAEHXZ', bytes.fromhex('33 c0 c3'))
            rva = 0x1000+16*i
            raw[0x200+i*16:0x203+i*16] = fn.code
            symbol = '_ZN3'+owner+'3getEv'
            claims[i] = dict(name=fn.name, linux_name=symbol, rva=rva, size=3)
            tasks[i] = dict(unit='u', linux_name=symbol)
            functions[fn.name] = fn
            predictions[fn.name] = [dict(kind='test relocation', rva=rva)]
        obj = unittest.mock.Mock(functions=functions)
        self.enterContext(patch.object(validation, '_objects', return_value=({'u': obj}, functions)))
        self.enterContext(patch.object(validation, '_predictions', return_value=(predictions, set())))
        self.enterContext(patch.object(validation.retail_dispatch, 'highlow', return_value=set()))
        def review():
            return validation.check(PE(raw), claims, tasks, {}, {})['summary']
        self.assertEqual(review()['corroborated'], 2)
        self.assertEqual(review()['controls_rejected'], {'wrong_length': 2, 'same_spelling': 2})
        with patch.dict(tasks[0], linux_name=tasks[1]['linux_name']):
            self.assertEqual(review()['rejected'], 1)
        claims[0]['rva'], claims[1]['rva'] = claims[1]['rva'], claims[0]['rva']
        self.assertEqual(review()['rejected'], 2)
        predictions.clear()
        self.assertEqual(review()['boundary_only'], 2)
        claims[1]['size'] = 4
        self.assertEqual(review()['rejected'], 1)
