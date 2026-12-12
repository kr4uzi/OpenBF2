"""Symbol reader limits, sharing, scope, overlap and machine-specific gap evidence."""
import csv
import io
import json
import struct
import tracemalloc
import unittest
from unittest.mock import patch

from recon import identify as ident, coffproof, kitproof, symbols as sy
from recon.config import ReconError
from recon.identify import ELFFile, Reader
from recon.stages import registered
from recon.toolchains import PADDING
from support import RootCase
from test_coff_owned import import_object, obj
import test_inventory_symbols as fixtures
from test_inventory_symbols import elf_image, pe_image, rule


def coff_symbols(name, count=1):
    strings = name.encode()+b'\0'
    raw = struct.pack('<8sIhHBB', struct.pack('<II', 0, 4), 0, 1, 0x20, 3, 0)
    symbols = raw*count+struct.pack('<8sIhHBB', b'@comp.id', (95 << 16) | 3077, -1, 0, 3, 0)
    header = struct.pack('<HHIIIHH', 0x14c, 1, 0, 61, count+1, 0, 0)
    section = struct.pack('<8sIIIIIIHHI', b'.text', 0, 0, 1, 60, 0, 0, 0, 0, 0x20)
    return header+section+b'A'+symbols+struct.pack('<I', len(strings)+4)+strings


def scoped_tables():
    data = bytearray(elf_image(records=[('unit.cpp', 0, 0, 4, 0, 0xfff1), ('local', 0x1000, 1, 2, 0, 5)]))
    image = ELFFile(data)
    table = list(image.sections[4])
    table[4] += 16; table[5] = 16
    struct.pack_into('<10I', data, image.header[5]+2*40, *table)
    table[4] += 16
    struct.pack_into('<10I', data, image.header[5]+4*40, *table)
    return bytes(data)


class SymbolReaderTests(unittest.TestCase):
    def test_reader_name_limit_accepts_boundary_and_rejects_longer(self):
        self.assertEqual(len(Reader(b'a'*ident.MAX_NAME_BYTES+b'\0').string(0)), ident.MAX_NAME_BYTES)
        with self.assertRaisesRegex(ReconError, 'name exceeds 65536 bytes'):
            Reader(b'a'*(ident.MAX_NAME_BYTES+1)+b'\0').string(0)

    def test_elf_and_coff_long_names_are_bounded(self):
        name = 'a'*(ident.MAX_NAME_BYTES+1)
        with self.assertRaisesRegex(ReconError, 'name exceeds'):
            ELFFile(elf_image(records=[(name, 0x1000, 1, 2, 1, 5)])).symbols()
        for reader in (lambda data: coffproof.object_pieces(data, 'fixture.obj'), kitproof.comp_id):
            with self.subTest(reader=reader), self.assertRaisesRegex(ReconError, 'name exceeds'):
                reader(coff_symbols(name))

    def test_import_symbol_names_are_bounded(self):
        with self.assertRaisesRegex(ReconError, 'name exceeds'):
            coffproof.import_member(import_object('f'*(ident.MAX_NAME_BYTES+1)), coffproof.Library())

    def test_coff_inline_names_are_shared(self):
        pieces = coffproof.object_pieces(obj(b'A', functions=[('short', 0)]*100), 'fixture.obj')
        self.assertTrue(all(p.name is pieces[0].name for p in pieces))

    def test_reader_interns_offsets_and_bounds_total_name_pool(self):
        reader = Reader(b'first\0second\0third\0')
        self.assertIs(reader.string(0), reader.string(0))
        with patch.object(ident, 'MAX_NAME_POOL_BYTES', 10):
            with self.assertRaisesRegex(ReconError, 'name pool exceeds'):
                reader.string(6)

    def test_symbol_counts_are_bounded_with_valid_file_ranges(self):
        data = elf_image(records=[('f', 0x1000, 1, 2, 1, 5)])
        with patch.object(ident, 'MAX_SYMBOLS', 1), self.assertRaisesRegex(ReconError, 'symbol count exceeds 1'):
            ELFFile(data).symbols()
        data = coff_symbols('f')
        for module, reader in [(coffproof, lambda data: coffproof.object_pieces(data, 'fixture.obj')), (kitproof, kitproof.comp_id)]:
            with self.subTest(reader=reader), patch.object(module, 'MAX_SYMBOLS', 1):
                with self.assertRaisesRegex(ReconError, 'symbol count exceeds 1'):
                    reader(data)

    def test_symbol_count_limit_is_across_tables(self):
        # Each table has one entry and individually fits this limit.
        with patch.object(ident, 'MAX_SYMBOLS', 1), self.assertRaisesRegex(ReconError, 'symbol count exceeds 1'):
            ELFFile(scoped_tables()).symbols()

    def test_elf_shared_long_name_stays_within_four_mib(self):
        name = 'f'*32768
        data = elf_image(records=[(name, 0x1000, 1, 2, 1, 5)]*3000)
        self.assertLess(len(data), 100000)
        tracemalloc.start()
        try:
            symbols = ELFFile(data).symbols()
            _, peak = tracemalloc.get_traced_memory()
        finally:
            tracemalloc.stop()
        self.assertTrue(all(s['name'] is symbols[1]['name'] for s in symbols[1:]))
        self.assertLess(peak, 4*1024*1024)

    def test_coff_shared_long_name_stays_within_four_mib(self):
        data = coff_symbols('f'*32768, count=3000)
        self.assertLess(len(data), 100000)
        tracemalloc.start()
        try:
            pieces = coffproof.object_pieces(data, 'fixture.obj')
            _, peak = tracemalloc.get_traced_memory()
        finally:
            tracemalloc.stop()
        self.assertTrue(all(p.name is pieces[0].name for p in pieces))
        self.assertLess(peak, 4*1024*1024)
        self.assertEqual(kitproof.comp_id(data), (95, 3077))

    def test_unit_scope_resets_at_each_symbol_table_in_both_readers(self):
        data = scoped_tables()
        functions, _, summary = sy.lists(data)
        row = next(csv.DictReader(io.StringIO(functions.decode())))
        self.assertEqual(row['name'], 'local')
        self.assertEqual(row['unit'], '')
        self.assertEqual(summary['functions_with_unit'], 0)
        evidence = ident.elf(data, units=True)['unit_evidence']
        self.assertEqual(evidence['file_order'][0]['local_functions'], [])
        self.assertEqual(evidence['unscoped_local_functions'][0]['symbol'], 'local')

    def test_touching_ranges_are_not_overlaps(self):
        data = elf_image(records=[('a', 0x1000, 2, 2, 1, 5), ('b', 0x1002, 2, 2, 1, 5)], code=b'ABCD')
        summary = sy.lists(data)[2]
        self.assertEqual(summary['overlaps'], [])
        self.assertEqual(summary['unique_code_bytes'], 4)
        self.assertEqual(summary['gap_totals']['unexplained']['count'], 0)

    def test_overlaps_retain_symbol_indices_and_known_units(self):
        data = elf_image(records=[('u.cpp', 0, 0, 4, 0, 0xfff1), ('a', 0x1000, 3, 2, 0, 5),
                                  ('v.cpp', 0, 0, 4, 0, 0xfff1), ('b', 0x1001, 2, 2, 0, 5)])
        functions, _, summary = sy.lists(data)
        rows = list(csv.DictReader(io.StringIO(functions.decode())))
        pair = summary['overlaps'][0]
        self.assertEqual((pair['first_row'], pair['second_row']), (0, 1))
        first, second = rows[pair['first_row']], rows[pair['second_row']]
        self.assertEqual((first['unit'], second['unit']), ('u.cpp', 'v.cpp'))
        self.assertEqual((first['unit_index'], second['unit_index']), ('1', '3'))
        self.assertEqual((first['unit_table'], second['unit_table']), ('4', '4'))

    def test_gap_summary_has_only_unexplained_ranges_and_padding_histogram(self):
        gaps = []
        data = elf_image(records=[('a', 0x1002, 2, 2, 1, 5), ('b', 0x1006, 2, 2, 1, 5)],
                         code=b'\x90\x90AB\x90\x90CD\x01')
        report = sy.lists(data, gaps)[2]
        self.assertNotIn('gaps', report)
        self.assertEqual(report['padding_gap_sizes'], {'2': 2})
        self.assertEqual(report['unexplained_gaps'], [dict(section='.text', start=0x1008, end=0x1009, size=1, **{'class': 'unexplained'})])
        self.assertEqual(report['gap_totals'], dict(padding=dict(count=2, bytes=4), unexplained=dict(count=1, bytes=1)))
        self.assertEqual(len(gaps), 3)


class PaddingTests(unittest.TestCase):
    NOPS = [b'\x0f\x1f\x00', b'\x0f\x1f\x40\0', b'\x0f\x1f\x44\x00\0',
            b'\x0f\x1f\x80\0\0\0\0', b'\x0f\x1f\x84\x00\0\0\0\0',
            b'\x0f\x1f\x05\0\0\0\0', b'\x0f\x1f\x04\x25\0\0\0\0']

    def test_ia32_keeps_every_existing_form(self):
        for form in list(PADDING)+self.NOPS+[b'\xeb\x02\x90\x90']:
            with self.subTest(form=form):
                self.assertTrue(sy.filler_only(form, 3))

    def test_amd64_accepts_nop_and_up_to_four_operand_prefixes(self):
        for count in range(5):
            with self.subTest(count=count):
                self.assertTrue(sy.filler_only(b'\x66'*count+b'\x90', 62))
        self.assertFalse(sy.filler_only(b'\x66'*5+b'\x90', 62))

    def test_multibyte_nop_forms_on_both_machines(self):
        for machine in (3, 62):
            for form in self.NOPS:
                for prefixes in range(5):
                    with self.subTest(machine=machine, form=form, prefixes=prefixes):
                        self.assertTrue(sy.filler_only(b'\x66'*prefixes+form, machine))

    def test_amd64_rejects_32bit_lea_mov_and_jump_forms(self):
        for form in [p for p in PADDING if p[:1] in (b'\x8d', b'\x89')]+[b'\xeb\x02\x90\x90']:
            with self.subTest(form=form):
                self.assertFalse(sy.filler_only(form, 62))
                # Exercise the actual ELF machine dispatch, not only the helper.
                report = sy.lists(elf_image(bits=64, records=[], code=form))[2]
                self.assertEqual(report['gap_totals']['unexplained']['count'], 1)

    def test_mixed_valid_filler_and_bad_byte_remains_unexplained(self):
        for bits in (32, 64):
            report = sy.lists(elf_image(bits=bits, records=[], code=b'\x90\x66\x90\x01\x0f\x1f\x00'))[2]
            self.assertEqual(report['gap_totals']['padding']['count'], 0)
            self.assertEqual(report['unexplained_gaps'][0]['size'], 7)

    def test_incomplete_or_invalid_modrm_is_not_padding(self):
        for form in (b'\x0f\x1f', b'\x0f\x1f\x04', b'\x0f\x1f\xc0', b'\x0f\x1f\x08', b'\x66'*13+b'\x0f\x1f\0'):
            for machine in (3, 62):
                with self.subTest(machine=machine, form=form):
                    self.assertFalse(sy.filler_only(form, machine))


class SymbolOutputTests(RootCase):
    config = fixtures.InventoryTests.config
    write = fixtures.InventoryTests.write

    def fixture(self):
        c = self.config([rule()], programs={'p': dict(root='linux_ia32', file='p')})
        self.write('linux_ia32', 'p', elf_image())
        sy.symbols(c)
        return c

    def test_gaps_csv_contains_every_gap_with_declared_columns(self):
        self.fixture()
        path = self.root/'targets/p/gaps.csv'
        with path.open(newline='') as stream:
            reader = csv.DictReader(stream); rows = list(reader)
        self.assertEqual(reader.fieldnames, ['section', 'start', 'end', 'size', 'class'])
        self.assertEqual([r['class'] for r in rows], ['padding', 'unexplained', 'padding'])
        summary = json.loads((self.root/'targets/p/symbols.json').read_text())
        self.assertNotIn('gaps', summary)
        self.assertEqual(summary['padding_gap_sizes'], {'2': 2})

    def test_orphan_program_outputs_fail_direct_command_and_stage_without_deletion(self):
        c = self.fixture()
        before = {p.name: p.read_bytes() for p in (self.root/'targets/p').iterdir()}
        c.data['programs'] = {}
        self.assertFalse(sy.outputs_exist(c))
        for action in (sy.symbols, next(s for s in registered(c) if s.name == 'symbols').action):
            with self.assertRaisesRegex(ReconError, 'targets/p/symbols.csv'):
                action(c)
        self.assertEqual(before, {p.name: p.read_bytes() for p in (self.root/'targets/p').iterdir()})

    def test_symbol_outputs_for_absent_table_or_pe_are_problems(self):
        c = self.fixture()
        data = bytearray(elf_image()); image = ELFFile(data)
        struct.pack_into('<I', data, image.header[5]+4*40+4, 1)
        for original in (data, pe_image()):
            self.write('linux_ia32', 'p', original)
            self.assertFalse(sy.outputs_exist(c))
            with self.assertRaisesRegex(ReconError, 'absent symbol tables'):
                sy.symbols(c)
            self.assertTrue((self.root/'targets/p/symbols.json').exists())
