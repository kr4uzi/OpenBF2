"""Synthetic event tables with an overwritten base constructor initializer."""
import struct
import unittest
from unittest.mock import patch

from match.pe import PE
from recon import retail_tables as tables
from recon.retail_dispatch import highlow
from test_retail_event import windows_fixture


def pair(*, shared=True, local='d0', mismatch=False):
    pe = windows_fixture(getter='c3')
    data, fixups = bytearray(pe.data), highlow(pe)

    def emit(rva, *parts):
        for part in parts:
            if isinstance(part, int):
                fixups.add(rva)
                part = struct.pack('<I', pe.base+part)
            offset, _ = pe._location(rva, len(part))
            data[offset:offset+len(part)] = part
            rva += len(part)

    # Both constructors write a base table. Only the shared constructor
    # is independently known to have its initial vptr overwritten.
    for ctor in (0x1190, 0x11a0):
        emit(ctor, b'\xc7\x01', 0x2280, b'\xc3')
    ctor = 0x1190 if shared else 0x11a0
    emit(0x21a0, b'Fixture\0')
    emit(0x11b0, b'\x68', 0x21a0, bytes.fromhex('8d 4d f0 ff 15'), 0x2050,
         bytes.fromhex('8d 4d d0 e8'), struct.pack('<i', ctor-0x11c6),
         bytes.fromhex('c7 45 '+local), 0x2140, b'\xc3')
    for table in (0x2140, 0x2280):
        targets = [0x1190]*12
        targets[5] = 0x1150
        if mismatch and table == 0x2140:
            targets[2] = 0x1060
        emit(table, *targets)
    return PE(bytes(data)), fixups


def shape():
    return dict(base='Base', windows_slots=12, getter_slot=5,
                slots=[dict(name='getType', windows_slot=5)],
                inherited=[dict(name=f'base{i}', windows_slot=i) for i in range(4)])


class TableTests(unittest.TestCase):
    def predict(self, *, missing=None, **kwargs):
        pe, fixups = pair(**kwargs)
        if missing is not None:
            fixups.remove(missing)
        with patch.object(tables.retail_interface, 'interface', return_value=shape()):
            sample = tables.predict(None, pe, fixups, 'VoteEvent')
            return sample, tables.predict(None, pe, fixups, 'Fixture', sample)

    def test_shared_constructor_does_not_compete_with_local_store(self):
        sample, row = self.predict()
        self.assertEqual(sample['table_rva'], 0x2100)
        self.assertEqual((row['state'], row['table_rva']), ('proposed', 0x2140))
        self.assertEqual(row['inherited_slots'], [0, 1, 2, 3])
        self.assertEqual(row['shared_initializers'], [dict(field_rva=0x1192, table_rva=0x2280)])
        self.assertEqual(row['methods'][0]['windows_rva'], 0x1150)
        self.assertIn('registration_gap', row)

    def test_common_anchors_require_same_name_index_and_base(self):
        sample, _ = self.predict()
        for change in ('base', 'name', 'windows_slot'):
            other = shape()
            if change == 'base':
                other['base'] = 'Unrelated'
            else:
                other['inherited'][0][change] = 8 if change == 'windows_slot' else 'unrelated'
            with self.subTest(change=change), self.assertRaises(ValueError):
                tables._anchors(sample, other)

    def test_missing_or_contradictory_evidence(self):
        for changes in (dict(local='cc'), dict(mismatch=True), dict(missing=0x11c9), dict(missing=0x216c)):
            with self.subTest(**changes):
                _, row = self.predict(**changes)
                self.assertEqual((row['state'], row['candidates']), ('unresolved', []))

    def test_distinct_constructor_remains_a_competing_store(self):
        _, row = self.predict(shared=False)
        self.assertEqual(row['state'], 'unresolved')
        self.assertEqual([c['table_rva'] for c in row['candidates']], [0x2140, 0x2280])

    def test_review_requires_intermediate_rtti_and_shared_inherited_targets(self):
        pe, fixups = pair()
        child = dict(shape(), base='_ZTIN4dice3hfe6MiddleE')
        sample, _ = self.predict()
        args = None, pe, fixups, 'Fixture', sample
        with patch.object(tables.retail_interface, 'interface',
                          side_effect=lambda _, name: child if name == 'Fixture' else shape()):
            with self.assertRaisesRegex(ValueError, 'different immediate base'):
                tables.predict(*args)
            with self.assertRaisesRegex(ValueError, 'differs from Linux'):
                tables.predict(*args, review_base='Other')
            result = tables.predict(*args, review_base='Middle')
            self.assertEqual(result['state'], 'proposed')
            self.assertEqual(result['intermediate'], shape())
        bad = shape()
        bad['inherited'].pop()
        with self.assertRaisesRegex(ValueError, 'insufficient shared'):
            tables._anchors(sample, child, bad)

    def test_helper_shape_requires_review_and_a_known_constructor(self):
        import test_retail_event
        c = test_retail_event.RegistrationTests().helper_cursor(getter='c3')
        base = dict(shape(), base='_ZTIN4dice3hfe4BaseE')
        sample = dict(interface=base, targets=[0x1190]*12, constructor_rva=0x1190)
        args = None, c.pe, c.fixups, 'Fixture', sample
        with patch.object(tables.retail_interface, 'interface', return_value=base):
            with self.assertRaisesRegex(ValueError, 'same local'):
                tables.predict(*args)
            result = tables.predict(*args, review_base='Base')
            self.assertEqual(result['registration']['helper_rva'], 0x11a0)
            sample['constructor_rva'] += 1
            with self.assertRaisesRegex(ValueError, 'helper constructor'):
                tables.predict(*args, review_base='Base')

    def test_collisions_reject_both_predictions_but_preserve_sample(self):
        sample, row = self.predict()
        other = dict(row, table_rva=0x2280)  # Same getter, disjoint tables.
        overlap = dict(row, table_rva=0x2104, targets=sample['targets'][:])
        overlap['targets'][5] = 0x1060
        tables.exclude_collisions(sample, dict(first=row, second=other, third=overlap))
        self.assertEqual(sample['state'], 'proposed')
        for result in (row, other, overlap):
            self.assertEqual(result['state'], 'conflict')
