import contextlib
import csv
import io
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

from match import ELF, Unusable, compare
from match.__main__ import main
from match_fixtures import Writer, pair, u32, identity_pair


class MatchTests(unittest.TestCase):
    def judge(self, **kwargs):
        p, o = pair(**kwargs)
        rows, code = compare(ELF(p), ELF(o), all_functions=True)
        self.assertEqual(len(rows), 1)
        return rows[0], code

    def test_call_and_named_data_reference_exact(self):
        r, code = self.judge(named_data=True)
        self.assertEqual((r['state'], code, r['percentage']), ('exact', 0, 100))
        self.assertEqual(len(r['relocation_fields']), 2)

    def test_anonymous_text_exact_and_equal_length_change(self):
        self.assertEqual(self.judge()[1], 0)
        r, code = self.judge(text=b'jello\0')
        self.assertEqual(code, 1)
        self.assertEqual(r['differing_plain_bytes'], 0)
        self.assertEqual(r['differing_relocations'][0]['reason'], 'data content differs')

    def test_changed_immediate(self):
        r, code = self.judge(immediate=8)
        self.assertEqual((code, r['differing_plain_bytes'], r['first_differing_offset']), (1, 1, 1))
        self.assertEqual(r['percentage'], 93.75)

    def test_same_size_swapped_callee(self):
        r, code = self.judge(callee='other')
        self.assertEqual((code, r['differing_plain_bytes']), (1, 0))
        self.assertEqual(r['differing_relocations'][0]['original_target'], 'callee')
        self.assertEqual(r['percentage'], 75)

    def test_instructions_exchanged(self):
        p, o = Writer(2), Writer(1)
        p.section('.text', b'\x40\x48\xc3', flags=6, address=4096)
        o.section('.text', b'\x48\x40\xc3', flags=6)
        p.symbol('f', 4096, 3); o.symbol('f', 0, 3)
        r, code = compare(ELF(p.build()), ELF(o.build()), name='f')
        self.assertEqual((code, r[0]['differing_plain_bytes']), (1, 2))

    def test_size_must_equal(self):
        p, o = Writer(2), Writer(1)
        p.section('.text', b'abc', flags=6, address=4096); p.symbol('f', 4096, 3)
        o.section('.text', b'ab', flags=6); o.symbol('f', 0, 2)
        r, code = compare(ELF(p.build()), ELF(o.build()), name='f')
        self.assertEqual((code, r[0]['original_size'], r[0]['candidate_size']), (1, 3, 2))

    def test_jump_table_nested_relocations(self):
        p, o = pair(jump=True)
        self.assertEqual(compare(ELF(p), ELF(o), name='f')[1], 0)
        image = ELF(o)
        rel = next(s for s in image.sections if s.name == '.rel.rodata')
        altered = bytearray(o)
        # Exchange entries' symbol indices while preserving all plain bytes.
        a = altered[rel.offset+4:rel.offset+8]; b = altered[rel.offset+12:rel.offset+16]
        altered[rel.offset+4:rel.offset+8] = b; altered[rel.offset+12:rel.offset+16] = a
        r, code = compare(ELF(p), ELF(bytes(altered)), name='f')
        self.assertEqual(code, 1)
        self.assertIn('data relocation target differs', r[0]['differing_relocations'][0]['reason'])
        self.assertTrue(r[0]['data_ranges'][0]['inferred'])
        fields = r[0]['data_ranges'][0]['relocation_fields']
        self.assertEqual([(f['offset'], f['candidate_target'], f['original_target']) for f in fields],
                         [(0, 'other', 'callee'), (4, 'callee', 'other')])

    def test_plt_name_from_dynamic_relocations(self):
        self.assertEqual(self.judge(plt=True)[1], 0)
        p, o = pair(plt=True)
        modified = bytearray(p); s = next(s for s in ELF(p).sections if s.name == '.dynstr')
        modified[s.offset+1:s.offset+9] = b'changed!'
        self.assertEqual(compare(ELF(bytes(modified)), ELF(o), name='f')[1], 1)

    def test_duplicate_locals_resolved_only_through_unique_file(self):
        self.assertEqual(self.judge(duplicate='resolved')[1], 0)
        r, code = self.judge(duplicate='unresolved')
        self.assertEqual((r['state'], code), ('unusable', 2))
        self.assertEqual(r['reason'], 'file record name occurs 2 times; pass --file-record')

    def test_linkonce_and_comdat_functions_are_found(self):
        self.assertEqual(self.judge(section_name='.gnu.linkonce.t.f')[1], 0)
        self.assertEqual(self.judge(section_name='.text.f', comdat=True)[1], 0)

    def test_every_pic_kind_is_refused(self):
        for kind in (3, 4, 9, 10):
            with self.subTest(kind=kind):
                r, code = self.judge(pic=kind)
                self.assertEqual((code, r['state'], r['reason']), (2, 'unsupported', 'unsupported: position-independent'))

    def test_uninitialised_data_never_exact_named_or_anonymous(self):
        for named in (False, True):
            r, code = self.judge(bss=True, named_data=named)
            self.assertEqual((code, r['data']), (1, 'unverified'))
            self.assertIn('requires unit verification', r['reason'])
            self.assertEqual(r['data_ranges'][0]['alignment'], 4)

    def test_zero_size_noncode_and_duplicate_functions_unusable(self):
        for mode in ('zero', 'noncode', 'duplicate'):
            p, o = pair(); image = ELF(o); data = bytearray(o)
            f = next(s for s in image.symtab if s.name == 'f')
            table = image.sections[f.table]
            if mode == 'zero': data[table.offset+f.index*16+8:table.offset+f.index*16+12] = u32(0)
            elif mode == 'noncode':
                shoff = struct.unpack_from('<I', data, 32)[0]
                struct.pack_into('<I', data, shoff+f.section*40+8, 2)
            else:
                # Change the callee symbol into another defined f at a different offset.
                sym = image.symtab[1]; name = struct.unpack_from('<I', data, table.offset+f.index*16)[0]
                struct.pack_into('<I', data, table.offset+sym.index*16, name)
                struct.pack_into('<I', data, table.offset+sym.index*16+4, 1)
                struct.pack_into('<H', data, table.offset+sym.index*16+14, f.section)
            r, code = compare(ELF(p), ELF(bytes(data)), name='f')
            self.assertEqual((code, r[0]['state']), (2, 'unusable'))

    def test_truncation_and_overflowing_tables(self):
        p, o = pair(); image = ELF(o); shoff = struct.unpack_from('<I', o, 32)[0]
        broken = [o[:n] for n in (0, 15, 30, 51, len(o)-1)]
        for section in ('.symtab', '.rel.text', '.shstrtab'):
            idx = next(i for i, s in enumerate(image.sections) if s.name == section)
            for member, value in ((16, 0xfffffff0), (20, 0xfffffff0), (36, 3)):
                if section == '.shstrtab' and member == 36: continue
                b = bytearray(o); struct.pack_into('<I', b, shoff+idx*40+member, value); broken.append(bytes(b))
        for b in broken:
            with self.subTest(length=len(b)), self.assertRaises(Unusable): ELF(b)

    def test_cli_json_and_one_line_hostile_error(self):
        with tempfile.TemporaryDirectory() as directory:
            p, o = pair(); a = Path(directory)/'program'; b = Path(directory)/'object'
            a.write_bytes(p); b.write_bytes(o)
            with contextlib.redirect_stdout(io.StringIO()) as out:
                self.assertEqual(main(['function', '--program', str(a), '--object', str(b), '--all', '--json']), 0)
            self.assertEqual(json.loads(out.getvalue())[0]['state'], 'exact')
            b.write_bytes(b'invalid')
            with contextlib.redirect_stderr(io.StringIO()) as err:
                self.assertEqual(main(['function', '--program', str(a), '--object', str(b), '--all']), 2)
            self.assertEqual(len(err.getvalue().splitlines()), 1)
            self.assertNotIn('Traceback', err.getvalue())

    def test_standalone_imports_no_engine(self):
        result = subprocess.run([sys.executable, '-c', "import sys, match; assert not any(n == 'recon' or n.startswith('recon.') for n in sys.modules)"], capture_output=True)
        self.assertEqual(result.returncode, 0, result.stderr)

    def data_pair(self, *, boundary=None, merge=False, cycle=False, depth=0):
        p, o = Writer(2), Writer(1)
        p.section('.text', b'\xa1'+u32(0x4000)+b'\xc3', flags=6, address=0x1000)
        o.section('.text', b'\xa1'+u32(0)+b'\xc3', flags=6)
        p.symbol('f', 0x1000, 6); o.symbol('f', 0, 6)
        od = o.section('.rodata', b'abcdWXYZ' if not cycle and not depth else u32(0),
                       flags=2|16 if merge else 2, entry=4 if merge else 0, align=4)
        p.section('.rodata', b'abcd1234' if not cycle and not depth else u32(0x4000 if cycle else 0x5000), address=0x4000, align=4)
        target = o.symbol('', binding=0, kind=3, section=od)
        o.relocation(1, [(1, target, 1)])
        if boundary == 'symbol':
            o.symbol('next_data', 4, 4, kind=1, section=od)
        if boundary == 'relocation':
            ref = o.section('.data', u32(4))
            o.relocation(ref, [(0, target, 1)])
        if cycle:
            o.relocation(od, [(0, target, 1)])
        previous = od
        for n in range(depth):
            section = o.section('.chain'+str(n), u32(0))
            symbol = o.symbol('', binding=0, kind=3, section=section)
            o.relocation(previous, [(0, symbol, 1)])
            p.section('.chain'+str(n), u32(0x5000+(n+1)*0x1000), address=0x5000+n*0x1000)
            previous = section
        return p.build(), o.build()

    def test_regular_data_extent_ends_at_next_symbol(self):
        for boundary in ('symbol',):
            with self.subTest(boundary=boundary):
                p, o = self.data_pair(boundary=boundary)
                r, code = compare(ELF(p), ELF(o), name='f')
                self.assertEqual(code, 0)
                self.assertEqual(r[0]['data_ranges'][0]['size'], 4)
                self.assertTrue(r[0]['data_ranges'][0]['inferred'])
        p, o = self.data_pair(boundary='relocation')
        r, code = compare(ELF(p), ELF(o), name='f')
        self.assertEqual((code, r[0]['data_ranges'][0]['size']), (1, 8))

    def test_mergeable_constants_compare_one_entry(self):
        p, o = self.data_pair(merge=True)
        r, code = compare(ELF(p), ELF(o), name='f')
        self.assertEqual((code, r[0]['data_ranges'][0]['size']), (0, 4))
        self.assertFalse(r[0]['data_ranges'][0]['inferred'])
        b = bytearray(o); s = next(s for s in ELF(o).sections if s.name == '.rodata')
        b[s.offset] ^= 1
        self.assertEqual(compare(ELF(p), ELF(bytes(b)), name='f')[1], 1)

    def test_cycles_and_depth_are_unresolved(self):
        for settings in ({'cycle': True}, {'depth': 10}):
            p, o = self.data_pair(**settings)
            r, code = compare(ELF(p), ELF(o), name='f')
            self.assertEqual(code, 1)
            self.assertEqual(r[0]['differing_relocations'][0]['state'], 'unresolved')

    def test_section_relative_pc32_keeps_negative_addend(self):
        p, o = Writer(2), Writer(1)
        p.section('.text', b'\xe8'+u32(0x2000-0x1001-4)+b'\xc3', flags=6, address=0x1000)
        o.section('.text', b'\xe8'+u32(-4)+b'\xc3', flags=6)
        p.symbol('f', 0x1000, 6); o.symbol('f', 0, 6)
        p.section('.text.other', b'\x40\xc3', flags=6, address=0x2000)
        section = o.section('.text.other', b'\x40\xc3', flags=6)
        target = o.symbol('', kind=3, binding=0, section=section)
        o.relocation(1, [(1, target, 2)])
        rows, code = compare(ELF(p.build()), ELF(o.build()), name='f')
        self.assertEqual((code, rows[0]['state']), (1, 'unverified'))
        p.symbol('target', 0x2000, 2, section=2)
        o.symbol('target', 0, 2, section=section)
        self.assertEqual(compare(ELF(p.build()), ELF(o.build()), name='f')[1], 0)

    def test_relocation_straddling_function_is_unusable(self):
        p, o = pair(); e = ELF(o); b = bytearray(o)
        f = next(s for s in e.symtab if s.name == 'f'); t = e.section(f.table)
        struct.pack_into('<I', b, t.offset+f.index*16+8, 13)
        r, code = compare(ELF(p), ELF(bytes(b)), name='f')
        self.assertEqual((code, r[0]['state']), (2, 'unusable'))
        self.assertIn('straddles', r[0]['reason'])

    def test_bad_symbol_relocation_indices_and_counts_are_refused(self):
        p, o = pair(); e = ELF(o); shoff = struct.unpack_from('<I', o, 32)[0]
        table = next(s for s in e.sections if s.name == '.symtab')
        rel = next(s for s in e.sections if s.name == '.rel.text')
        corruptions = [(table.offset+16+14, '<H', 60000), (table.offset+32+8, '<I', 0xffffffff),
                       (rel.offset+4, '<I', 0xffffff01), (rel.offset, '<I', 0xfffffffc),
                       (32, '<I', 0xfffffffc), (48, '<H', 65534)]
        for at, fmt, value in corruptions:
            with self.subTest(at=at, value=value):
                b = bytearray(o); struct.pack_into(fmt, b, at, value)
                with self.assertRaises(Unusable): ELF(bytes(b))

    def test_missing_requested_symbol_and_unknown_relocation_are_refused(self):
        p, o = pair(); e = ELF(o); b = bytearray(o)
        r, code = compare(ELF(p), e, name='absent')
        self.assertEqual((code, r[0]['state']), (2, 'unusable'))
        rel = next(s for s in e.sections if s.name == '.rel.text')
        b[rel.offset+4] = 250
        r, code = compare(ELF(p), ELF(bytes(b)), name='f')
        self.assertEqual((code, r[0]['state']), (2, 'unsupported'))

    def test_data_byte_and_field_work_bounds(self):
        from unittest.mock import patch
        from match import function
        p, o = self.data_pair(boundary='symbol')
        for key, value in (('MAX_DATA_BYTES', 3), ('MAX_FIELDS', 0)):
            with self.subTest(key=key), patch.object(function, key, value):
                r, code = compare(ELF(p), ELF(o), name='f')
                self.assertEqual((code, r[0]['state']), (2, 'unusable'))
                self.assertIn('bound', r[0]['reason'])

    def test_undefined_named_reference_to_program_bss_is_established_by_name(self):
        p, o = pair(bss=True, named_data=True); e = ELF(o); b = bytearray(o)
        sym = next(s for s in e.symtab if s.name == 'data'); table = e.section(sym.table)
        struct.pack_into('<H', b, table.offset+sym.index*16+14, 0)
        r, code = compare(ELF(p), ELF(bytes(b)), name='f')
        self.assertEqual((code, r[0]['state'], r[0]['data'], r[0]['data_ranges']), (0, 'exact', 'verified', []))
        self.assertEqual([n['name'] for n in r[0]['by_name']], ['data'])

    def storage_pair(self, *, binding=1, operand=0x4000, addend=0, kind=1, original=(('game', 0x4000, 8, 1),),
                     candidate=None, image=2, bss_flags=3, written=None, extra=None):
        """f reads an object which another file defines. The program keeps it in .bss.

        original holds (name, address, size, binding[, kind, visibility, section]) of program symbols in
        .bss unless a section index is given; candidate updates the attributes of the undefined reference;
        written lists the places of 4-byte dynamic relocations; extra(program, object, bss) adds symbols."""
        p, o = Writer(image), Writer(1)
        if kind == 2:
            p.section('.text', b'\xe8'+u32(operand-0x1001)+b'\xc3', flags=6, address=0x1000)
            o.section('.text', b'\xe8'+u32(addend)+b'\xc3', flags=6)
        else:
            p.section('.text', b'\xa1'+u32(operand)+b'\xc3', flags=6, address=0x1000)
            o.section('.text', b'\xa1'+u32(addend)+b'\xc3', flags=6)
        p.symbol('f', 0x1000, 6); o.symbol('f', 0, 6)
        bss = p.section('.bss', kind=8, size=0x20, flags=bss_flags, address=0x4000, align=4)
        for row in original:
            name, address, size, scope = row[:4]
            skind, visibility, section = (tuple(row[4:])+(1, 0, bss)[len(row)-4:])
            p.symbol(name, address, size, binding=scope, kind=skind, section=section, visibility=visibility)
        if extra:
            extra(p, o, bss)
        attributes = dict(dict(name='game', binding=binding, kind=0, section=0), **(candidate or {}))
        visibility = attributes.pop('visibility', 0)
        target = o.symbol(**attributes, visibility=visibility)
        o.relocation(1, [(1, target, kind)])
        if written:
            p.relocation(bss, [(address, 0, 1) for address in written], name='.rel.dyn')
        rows, code = compare(ELF(p.build()), ELF(o.build()), name='f')
        return rows[0], code

    def assertNotByName(self, r):
        self.assertEqual((r['state'], r['data']), ('unverified', 'unverified'))
        self.assertNotIn('by_name', r)

    def test_undefined_global_or_weak_name_of_program_bss_is_exact_by_name(self):
        for binding in (1, 2):
            with self.subTest(binding=binding):
                r, code = self.storage_pair(binding=binding)
                self.assertEqual((r['state'], code, r['data'], r['data_ranges'], r['percentage']),
                                 ('exact', 0, 'verified', [], 100))
                self.assertEqual(r['by_name'], [dict(name='game', kind='R_386_32', place=0x1001, address=0x4000,
                                                     addend=0, size=8, section='.bss')])

    def test_name_of_two_program_addresses_stays_unresolved(self):
        r, code = self.storage_pair(original=(('game', 0x4000, 8, 1), ('game', 0x4008, 8, 2)))
        self.assertEqual((r['state'], code, r['differing_relocations'][0]['state']), ('unverified', 1, 'unresolved'))
        self.assertNotIn('by_name', r)

    def test_operand_elsewhere_differs(self):
        r, code = self.storage_pair(operand=0x4010)
        self.assertEqual((r['state'], code, r['differing_relocations'][0]['state']), ('different', 1, 'different'))
        self.assertNotIn('by_name', r)

    def test_undefined_reference_is_compared_with_the_global_name_only(self):
        original = (('game', 0x4010, 4, 0), ('game', 0x4000, 8, 1))
        r, code = self.storage_pair(original=original)
        self.assertEqual((r['state'], code, r['by_name'][0]['address']), ('exact', 0, 0x4000))
        r, code = self.storage_pair(original=original, operand=0x4010)
        self.assertEqual((r['state'], code), ('different', 1))
        self.assertNotIn('by_name', r)
        # A local name alone never resolves an undefined reference.
        r, code = self.storage_pair(original=(('game', 0x4000, 8, 0),))
        self.assertEqual((r['state'], code), ('different', 1))

    def test_operand_must_lie_in_the_named_object_or_one_past_its_end(self):
        for addend, inside in ((4, True), (8, True), (12, False), (-4, False)):
            with self.subTest(addend=addend):
                r, code = self.storage_pair(operand=0x4000+addend, addend=addend)
                self.assertEqual((r['state'], code), ('exact', 0) if inside else ('unverified', 1))
                self.assertEqual(r['data'], 'verified' if inside else 'unverified')
                if not inside:
                    self.assertNotIn('by_name', r)
                    self.assertEqual(r['data_ranges'], [dict(section='undefined', offset=0, size=0, alignment=None,
                                                             uninitialised=True)])
        # A relative operand counts from the end of its field: the usual addend -4 is the object's start.
        for operand, addend, inside in ((0x3ffc, -4, True), (0x4004, 4, True), (0x3ff8, -8, False), (0x4008, 8, False)):
            with self.subTest(kind='R_386_PC32', addend=addend):
                r, code = self.storage_pair(kind=2, operand=operand, addend=addend)
                self.assertEqual((r['state'], code), ('exact', 0) if inside else ('unverified', 1))
                if inside:
                    self.assertEqual((r['by_name'][0]['kind'], r['by_name'][0]['addend']), ('R_386_PC32', addend))

    def test_the_candidate_reference_must_be_a_plain_default_visible_undefined_name(self):
        r, code = self.storage_pair(candidate=dict(size=8))
        self.assertEqual((r['state'], r['by_name'][0]['size']), ('exact', 8))
        for attributes in (dict(binding=0), dict(visibility=1), dict(visibility=2), dict(visibility=3),
                           dict(kind=2), dict(kind=6), dict(value=0x10), dict(size=4), dict(size=64)):
            with self.subTest(candidate=attributes):
                self.assertNotByName(self.storage_pair(candidate=attributes)[0])
        r, code = self.storage_pair(candidate=dict(name='game@@V1'), original=(('game@@V1', 0x4000, 8, 1),))
        self.assertNotByName(r)

    def test_the_reference_must_be_the_only_nonlocal_candidate_symbol_of_its_name(self):
        def defined(binding):
            def add(p, o, bss):
                o.symbol('game', 0, 8, binding=binding, kind=1, section=o.section('.data', bytes(8), flags=3, align=4))
            return add
        for binding in (1, 2):
            with self.subTest(binding=binding):
                self.assertNotByName(self.storage_pair(extra=defined(binding))[0])
        # A local undefined reference never binds by name, also beside a global definition of the name.
        self.assertNotByName(self.storage_pair(candidate=dict(binding=0), extra=defined(1))[0])
        # A local object of that name is other storage; the undefined global still binds by name.
        r, code = self.storage_pair(extra=defined(0))
        self.assertEqual((r['state'], [n['name'] for n in r['by_name']]), ('exact', ['game']))
        # A name which the candidate defines itself is its own storage and needs the unit check.
        def own(p, o, bss):
            self.assertEqual(o.section('.bss', kind=8, size=8, flags=3, align=4), 2)
        r, code = self.storage_pair(candidate=dict(kind=1, size=8, section=2), extra=own)
        self.assertNotByName(r)
        self.assertEqual(r['data_ranges'][0]['section'], '.bss')

    def test_the_program_must_hold_one_plain_definition_in_uninitialised_storage(self):
        r, code = self.storage_pair(original=(('game', 0x4000, 8, 1, 0),))
        self.assertEqual(r['state'], 'exact')
        for original in ((('game', 0x4000, 8, 2), ('game', 0x4000, 8, 1)),
                         (('game', 0x4000, 8, 1, 2),), (('game', 0x4000, 8, 1, 6),), (('game', 0x4000, 8, 1, 1, 3),),
                         (('game', 0x4000, 8, 0), ('game', 0x4000, 8, 1, 1, 0, 0xfff1))):
            with self.subTest(original=original):
                self.assertNotByName(self.storage_pair(original=original)[0])
        # Thread-local storage is never ordinary uninitialised data.
        self.assertNotByName(self.storage_pair(bss_flags=0x403)[0])
        # Only an executable binds the reference to its own definition.
        self.assertNotByName(self.storage_pair(image=3)[0])

    def test_the_name_establishes_only_the_address_of_its_uninitialised_definition(self):
        # A subclass may resolve a reference otherwise; the rule itself checks the definition's address and section.
        from match.function import Judge
        for section_kind, address, expected in ((8, 0x4000, True), (8, 0x4004, False), (1, 0x4000, False)):
            with self.subTest(section_kind=section_kind, address=address):
                p, o = Writer(2), Writer(1)
                p.section('.text', b'\xa1'+u32(0x4000)+b'\xc3', flags=6, address=0x1000)
                o.section('.text', b'\xa1'+u32(0)+b'\xc3', flags=6)
                p.symbol('f', 0x1000, 6); o.symbol('f', 0, 6)
                storage = p.section('.bss' if section_kind == 8 else '.data', bytes(8), kind=section_kind, size=8,
                                    flags=3, address=0x4000, align=4)
                p.symbol('game', 0x4000, 8, kind=1, section=storage)
                o.relocation(1, [(1, o.symbol('game', kind=0, section=0), 1)])
                judge = Judge(ELF(p.build()), candidate := ELF(o.build()))
                rel, = candidate.relocations[1]
                proof = judge.storage_by_name(rel, 0, address, 0x1001)
                self.assertEqual(proof is not None, expected)
                if expected:
                    self.assertEqual(proof, dict(name='game', kind='R_386_32', place=0x1001, address=0x4000, addend=0,
                                                 size=8, section='.bss'))

    def test_storage_which_the_dynamic_linker_writes_is_not_established_by_name(self):
        for written in ([0x4000], [0x4004], [0x3ffe], [0x1001]):
            with self.subTest(written=written):
                self.assertNotByName(self.storage_pair(written=written)[0])
        r, code = self.storage_pair(written=[0x4008, 0x3ffc])
        self.assertEqual((r['state'], [n['name'] for n in r['by_name']]), ('exact', ['game']))

    def test_invalid_mergeable_string_and_alignment_refusals(self):
        p, o = pair(text=b'abcdef'); r, code = compare(ELF(p), ELF(o), name='f')
        self.assertEqual((code, r[0]['state']), (2, 'unusable'))
        self.assertIn('unterminated', r[0]['reason'])
        p, o = self.data_pair(merge=True); b = bytearray(o); e = ELF(o)
        rel = next(s for s in e.sections if s.name == '.rel.text')
        code_section = e.section(1)
        struct.pack_into('<I', b, code_section.offset+1, 1)
        r, code = compare(ELF(p), ELF(bytes(b)), name='f')
        self.assertEqual((code, r[0]['state']), (1, 'different'))
        self.assertIn('entry offset', r[0]['differing_relocations'][0]['reason'])

    def test_elf_and_symbol_count_and_name_bounds(self):
        from unittest.mock import patch
        from match import elf
        p, o = pair()
        for key, limit in (('MAX_FILE', len(o)-1), ('MAX_SYMBOLS', 1), ('MAX_RELOCATIONS', 1)):
            with self.subTest(key=key), patch.object(elf, key, limit), self.assertRaises(Unusable): ELF(o)
        w = Writer(1); w.section('.text', b'\xc3', flags=6); w.symbol('a'*65537, 0, 1)
        with self.assertRaisesRegex(Unusable, 'oversized name'): ELF(w.build())


    def test_original_uninitialised_anonymous_target_is_unverified(self):
        p, o = self.data_pair(boundary='symbol'); e = ELF(p); b = bytearray(p)
        shoff = struct.unpack_from('<I', p, 32)[0]
        idx = next(i for i, s in enumerate(e.sections) if s.name == '.rodata')
        struct.pack_into('<I', b, shoff+idx*40+4, 8)
        r, code = compare(ELF(bytes(b)), ELF(o), name='f')
        self.assertEqual((code, r[0]['data']), (1, 'unverified'))

    def test_plt_requires_dynamic_symbol_table(self):
        p, o = pair(plt=True); e = ELF(p); b = bytearray(p)
        shoff = struct.unpack_from('<I', p, 32)[0]
        idx = next(i for i, s in enumerate(e.sections) if s.name == '.rel.plt')
        table = next(i for i, s in enumerate(e.sections) if s.name == '.symtab')
        struct.pack_into('<I', b, shoff+idx*40+24, table)
        with self.assertRaisesRegex(Unusable, 'PLT'): ELF(bytes(b))


    def test_common_symbol_records_size_and_alignment_without_exactness(self):
        p, o = pair(bss=True, named_data=True); e = ELF(o); b = bytearray(o)
        sym = next(s for s in e.symtab if s.name == 'data'); table = e.section(sym.table)
        struct.pack_into('<H', b, table.offset+sym.index*16+14, 0xfff2)
        struct.pack_into('<I', b, table.offset+sym.index*16+4, 4)
        r, code = compare(ELF(p), ELF(bytes(b)), name='f')
        self.assertEqual((code, r[0]['data']), (1, 'unverified'))
        self.assertEqual((r[0]['data_ranges'][0]['section'], r[0]['data_ranges'][0]['alignment']), ('COMMON', 4))


    def test_anonymous_targets_require_identity(self):
        for mode in ('object', 'self', 'static_code', 'code', 'jump', 'jump_self'):
            for wrong in (False, True):
                with self.subTest(mode=mode, wrong=wrong):
                    p, o = identity_pair(mode=mode, wrong=wrong)
                    rows, code = compare(ELF(p), ELF(o), name='f')
                    if mode in ('code', 'jump'):
                        self.assertEqual((rows[0]['state'], code), ('unverified', 1))
                    else:
                        self.assertEqual((rows[0]['state'], code), ('different', 1) if wrong else ('exact', 0))

    def test_sized_object_extent_ignores_interior_symbols_and_references(self):
        for changed in (False, True):
            p, o = Writer(2), Writer(1)
            p.section('.text', b'\xa1'+u32(0x4000)+b'\xc3', flags=6, address=0x1000)
            o.section('.text', b'\xa1'+u32(0)+b'\xc3', flags=6)
            p.symbol('f', 0x1000, 6); o.symbol('f', 0, 6)
            pd = p.section('.rodata', b'abcd1234' if changed else b'abcdWXYZ', address=0x4000)
            od = o.section('.rodata', b'abcdWXYZ')
            p.symbol('table', 0x4000, 8, kind=1, section=pd)
            o.symbol('table', 0, 8, kind=1, section=od)
            o.symbol('interior', 4, kind=0, section=od)
            target = o.symbol('', kind=3, binding=0, section=od)
            o.relocation(1, [(1, target, 1)])
            g = o.section('.text.g', b'\xa1'+u32(4)+b'\xc3', flags=6)
            o.symbol('g', 0, 6, section=g); o.relocation(g, [(1, target, 1)])
            rows, code = compare(ELF(p.build()), ELF(o.build()), name='f')
            self.assertEqual(code, 1 if changed else 0)
            self.assertEqual(rows[0]['data_ranges'][0]['size'], 8)

    def test_one_past_last_object_has_identity(self):
        for wrong in (False, True):
            p, o = Writer(2), Writer(1)
            p.section('.text', b'\xa1'+u32(0x4004 if not wrong else 0x4000)+b'\xc3', flags=6, address=0x1000)
            o.section('.text', b'\xa1'+u32(4)+b'\xc3', flags=6)
            p.symbol('f', 0x1000, 6); o.symbol('f', 0, 6)
            pd = p.section('.data', u32(1), address=0x4000)
            od = o.section('.data', u32(1))
            p.symbol('last', 0x4000, 4, kind=1, section=pd)
            o.symbol('last', 0, 4, kind=1, section=od)
            target = o.symbol('', kind=3, binding=0, section=od)
            o.relocation(1, [(1, target, 1)])
            rows, code = compare(ELF(p.build()), ELF(o.build()), name='f')
            self.assertEqual((rows[0]['state'], code), ('different', 1) if wrong else ('exact', 0))

    def trailing_data_pair(self, *, flags=2, data=b'hello\0', original=None, relocated=False, named=True):
        p, o = Writer(2), Writer(1)
        p.section('.text', b'\xa1'+u32(0x4004)+b'\xc3', flags=6, address=0x1000)
        o.section('.text', b'\xa1'+u32(4)+b'\xc3', flags=6)
        p.symbol('f', 0x1000, 6); o.symbol('f', 0, 6)
        name = '.data' if flags & 1 else '.rodata'
        pd = p.section(name, u32(1)+(data if original is None else original), flags=flags, address=0x4000)
        od = o.section(name, u32(1)+data, flags=flags)
        if named:
            p.symbol('last', 0x4000, 4, kind=1, section=pd)
            o.symbol('last', 0, 4, kind=1, section=od)
        target = o.symbol('', kind=3, binding=0, section=od)
        o.relocation(1, [(1, target, 1)])
        if relocated:
            p.symbol('callee', 0x1000, 6)
            callee = o.symbol('callee', section=0)
            o.relocation(od, [(4, callee, 1)])
        return p.build(), o.build()

    def test_data_after_sized_object_is_read(self):
        for data, original in ((b'hello\0', b'jello\0'), (u32(7)+u32(8), u32(99)+u32(98))):
            for changed in (False, True):
                with self.subTest(data=data, changed=changed):
                    p, o = self.trailing_data_pair(data=data, original=original if changed else data)
                    rows, code = compare(ELF(p), ELF(o), name='f')
                    self.assertEqual((rows[0]['state'], code), ('different', 1) if changed else ('exact', 0))
                    self.assertEqual(rows[0]['data_ranges'][0]['size'], len(data))

    def test_data_after_sized_object_checks_relocated_fields(self):
        for wrong in (False, True):
            p, o = self.trailing_data_pair(data=u32(0), original=u32(0x1001 if wrong else 0x1000), relocated=True)
            rows, code = compare(ELF(p), ELF(o), name='f')
            self.assertEqual((rows[0]['state'], code), ('different', 1) if wrong else ('exact', 0))
            self.assertEqual(len(rows[0]['data_ranges'][0]['relocation_fields']), 1)

    def test_uncovered_object_end_and_padding_require_identity(self):
        for offset in (5, 6, 7):
            for wrong in (False, True):
                for changed in (False, True):
                    with self.subTest(offset=offset, wrong=wrong, changed=changed):
                        p, o = Writer(2), Writer(1)
                        address = 0x4000+(16 if wrong else 0)+offset
                        p.section('.text', b'\xa1'+u32(address)+b'\xc3', flags=6, address=0x1000)
                        o.section('.text', b'\xa1'+u32(offset)+b'\xc3', flags=6)
                        p.symbol('f', 0x1000, 6); o.symbol('f', 0, 6)
                        data = b'abcd\0\0\0\0next'
                        original = bytearray(data+b'\0'*4+data)
                        if changed:
                            original[(16 if wrong else 0)+offset] = 1
                        pd = p.section('.rodata', bytes(original), address=0x4000, align=4)
                        od = o.section('.rodata', data, align=4)
                        for w, section, base in ((p, pd, 0x4000), (o, od, 0)):
                            w.symbol('a', base, 5, kind=1, section=section)
                            w.symbol('b', base+8, 4, kind=1, section=section)
                        p.symbol('c', 0x4010, 5, kind=1, section=pd)
                        target = o.symbol('', kind=3, binding=0, section=od)
                        o.relocation(1, [(1, target, 1)])
                        rows, code = compare(ELF(p.build()), ELF(o.build()), name='f')
                        expected = ('unverified', 1) if wrong else ('different', 1) if changed else ('exact', 0)
                        self.assertEqual((rows[0]['state'], code), expected)
                        if not wrong:
                            self.assertEqual(rows[0]['data_ranges'][0]['size'], 8-offset)

    def test_real_anonymous_data_after_object_keeps_content_identity(self):
        for gap, alignment in ((b'\0'*4, 4), (b'\0x\0', 4)):
            with self.subTest(gap=gap):
                p, o = Writer(2), Writer(1)
                p.section('.text', b'\xa1'+u32(0x4016)+b'\xc3', flags=6, address=0x1000)
                o.section('.text', b'\xa1'+u32(6)+b'\xc3', flags=6)
                p.symbol('f', 0x1000, 6); o.symbol('f', 0, 6)
                data = b'abcd\0'+gap+b'next'
                pd = p.section('.rodata', data+b'\0'*(16-len(data))+data, address=0x4000)
                od = o.section('.rodata', data, align=alignment)
                for w, section, base in ((p, pd, 0x4000), (o, od, 0)):
                    w.symbol('a', base, 5, kind=1, section=section)
                    w.symbol('b', base+5+len(gap), 4, kind=1, section=section)
                target = o.symbol('', kind=3, binding=0, section=od)
                o.relocation(1, [(1, target, 1)])
                rows, code = compare(ELF(p.build()), ELF(o.build()), name='f')
                self.assertEqual((rows[0]['state'], code), ('exact', 0))

    def test_uncovered_writable_data_has_no_content_identity(self):
        for after_object in (False, True):
            for changed in (False, True):
                p, o = self.trailing_data_pair(flags=3, original=b'jello\0' if changed else b'hello\0', named=after_object)
                rows, code = compare(ELF(p), ELF(o), name='f')
                self.assertEqual((rows[0]['state'], code), ('unverified', 1))
                self.assertIn('writable', rows[0]['differing_relocations'][0]['reason'])

    def test_original_uncovered_writable_data_has_no_content_identity(self):
        p, o = self.trailing_data_pair()
        e = ELF(p); b = bytearray(p)
        shoff = struct.unpack_from('<I', p, 32)[0]
        idx = next(i for i, s in enumerate(e.sections) if s.name == '.rodata')
        struct.pack_into('<I', b, shoff+idx*40+8, 3)
        rows, code = compare(ELF(bytes(b)), ELF(o), name='f')
        self.assertEqual((rows[0]['state'], code), ('unverified', 1))
        self.assertIn('writable', rows[0]['differing_relocations'][0]['reason'])

    def test_interior_constant_reference_compares_whole_entry(self):
        for offset in (4, 12):
            for changed in (False, True):
                p, o = Writer(2), Writer(1)
                p.section('.text', b'\xa1'+u32(0x4000+offset)+b'\xc3', flags=6, address=0x1000)
                o.section('.text', b'\xa1'+u32(offset)+b'\xc3', flags=6)
                p.symbol('f', 0x1000, 6); o.symbol('f', 0, 6)
                data = u32(1)+u32(2)+u32(3)+u32(4)
                original = bytearray(data)
                if changed: original[offset-4] ^= 1
                p.section('.rodata', bytes(original), address=0x4000, align=8)
                od = o.section('.rodata.cst8', data, flags=18, entry=8, align=8)
                target = o.symbol('', kind=3, binding=0, section=od)
                o.relocation(1, [(1, target, 1)])
                rows, code = compare(ELF(p.build()), ELF(o.build()), name='f')
                self.assertEqual((rows[0]['state'], code), ('different', 1) if changed else ('exact', 0))
                self.assertEqual((rows[0]['data_ranges'][0]['offset'], rows[0]['data_ranges'][0]['size']), (offset-4, 8))

    def test_global_function_needs_no_scope_for_repeated_file_record(self):
        p, o = Writer(2), Writer(1)
        p.section('.text', b'\xc3', flags=6, address=0x1000)
        o.section('.text', b'\xc3', flags=6)
        for _ in range(2):
            p.symbol('unit.cpp', kind=4, binding=0, section=0xfff1)
        o.symbol('unit.cpp', kind=4, binding=0, section=0xfff1)
        p.symbol('f', 0x1000, 1)
        o.symbol('f', 0, 1)
        rows, code = compare(ELF(p.build()), ELF(o.build()), name='f')
        self.assertEqual((rows[0]['state'], code), ('exact', 0))

    def test_repeated_file_scope_requires_caller_selection(self):
        for selected in (0, 1):
            for mode in ('unique', 'function', 'ambiguous', 'missing', 'missing_function', 'wrong_type', 'wrong_target'):
                with self.subTest(selected=selected, mode=mode):
                    p, o = Writer(2), Writer(1)
                    address = 0x4000+4*(1-selected if mode == 'wrong_target' else selected)
                    p.section('.text', b'\xa1'+u32(address)+b'\xc3'+b'\xc3'*2, flags=6, address=0x1000)
                    o.section('.text', b'\xa1'+u32(0)+b'\xc3\xc3', flags=6)
                    pd = p.section('.data', u32(1)*2, flags=3, address=0x4000)
                    od = o.section('.data', u32(1), flags=3)
                    for i in range(2):
                        p.symbol('unit.cpp', kind=4, binding=0, section=0xfff1)
                        p.symbol('f', 0x1000, 6, binding=0)
                        if not (mode == 'function' and i != selected or mode == 'missing_function' and i == selected):
                            p.symbol('helper', 0x1006+i, 1, binding=0)
                        p.symbol('x', 0x4000+4*i, 4, binding=0, kind=1, section=pd)
                        if mode != 'missing' and (i == selected or mode in ('ambiguous', 'function')):
                            p.symbol('marker', 0x1006+i if mode == 'wrong_type' else 0x4000+4*i,
                                     1 if mode == 'wrong_type' else 4, binding=0,
                                     kind=2 if mode == 'wrong_type' else 1, section=1 if mode == 'wrong_type' else pd)
                    o.symbol('unit.cpp', kind=4, binding=0, section=0xfff1)
                    o.symbol('f', 0, 6, binding=0)
                    o.symbol('helper', 6, 1, binding=0)
                    x = o.symbol('x', 0, 4, binding=0, kind=1, section=od)
                    o.symbol('marker', 0, 4, binding=0, kind=1, section=od)
                    o.relocation(1, [(1, x, 1)])
                    program, candidate = ELF(p.build()), ELF(o.build())
                    rows, code = compare(program, candidate, name='f')
                    self.assertEqual((rows[0]['state'], code), ('unusable', 2))
                    self.assertEqual(rows[0]['reason'], 'file record name occurs 2 times; pass --file-record')
                    records = [s.index for s in program.symtab if s.kind == 4]
                    rows, code = compare(program, candidate, name='f', file_record=records[selected])
                    self.assertEqual((rows[0]['state'], code), ('different', 1) if mode == 'wrong_target' else ('exact', 0))

    def test_file_record_selects_function_and_local_targets_without_borrowing(self):
        for selected in (0, 1):
            for missing in ('', 'function', 'object'):
                with self.subTest(selected=selected, missing=missing):
                    p, o = Writer(2), Writer(1)
                    p.section('.text', b'\xa1'+u32(0x4000)+b'\xc3'+b'\xa1'+u32(0x4004)+b'\xc3',
                              flags=6, address=0x1000)
                    o.section('.text', b'\xa1'+u32(0)+b'\xc3', flags=6)
                    pd = p.section('.data', u32(1)*2, address=0x4000)
                    od = o.section('.data', u32(1))
                    records = []
                    for index in range(2):
                        records.append(p.symbol('unit.cpp', kind=4, binding=0, section=0xfff1))
                        if not (index == selected and missing == 'function'):
                            p.symbol('f', 0x1000+6*index, 6, binding=0)
                        if not (index == selected and missing == 'object'):
                            p.symbol('x', 0x4000+4*index, 4, kind=1, binding=0, section=pd)
                    o.symbol('unit.cpp', kind=4, binding=0, section=0xfff1)
                    target = o.symbol('x', 0, 4, kind=1, binding=0, section=od)
                    o.symbol('f', 0, 6, binding=0)
                    o.relocation(1, [(1, target, 1)])
                    rows, code = compare(ELF(p.build()), ELF(o.build()), name='f', file_record=records[selected])
                    expected = ('unusable', 2) if missing == 'function' else ('different', 1) if missing else ('exact', 0)
                    self.assertEqual((rows[0]['state'], code), expected)

    def test_file_record_cli_uses_symbol_stage_index_and_checks_name(self):
        from recon.symbols import lists
        p, o = pair(duplicate='resolved')
        _, unit_csv, _ = lists(p)
        units = list(csv.DictReader(io.StringIO(unit_csv.decode())))
        record = int(next(unit['index'] for unit in units if unit['file'] == 'a.cpp'))
        self.assertNotEqual(record, 0)  # Not the ordinal among file records.
        with tempfile.TemporaryDirectory() as directory:
            program, candidate = Path(directory)/'program', Path(directory)/'object'
            program.write_bytes(p); candidate.write_bytes(o)
            for number, reason in ((record, ''), (-1, 'file record index'),
                                   (9999, 'file record index'), (record+1, 'file record index'),
                                   (int(next(unit['index'] for unit in units if unit['file'] != 'a.cpp')), 'file record name')):
                with self.subTest(number=number), contextlib.redirect_stdout(io.StringIO()) as out:
                    code = main(['function', '--program', str(program), '--object', str(candidate),
                                 '--name', 'f', '--file-record', str(number), '--json'])
                row = json.loads(out.getvalue())[0]
                self.assertEqual((row['state'], code), ('unusable', 2) if reason else ('exact', 0))
                if reason:
                    self.assertIn(reason, row['reason'])

    def test_symbol_binding_and_file_scope_must_fit(self):
        for candidate_binding in (0, 1, 2):
            for program_binding in (0, 1, 2):
                for defined in (False, True):
                    if candidate_binding == 0 and not defined:
                        continue
                    with self.subTest(candidate=candidate_binding, program=program_binding, defined=defined):
                        p, o = Writer(2), Writer(1)
                        for w in (p, o): w.symbol('unit.cpp', kind=4, binding=0, section=0xfff1)
                        p.section('.text', b'\xa1'+u32(0x4000)+b'\xc3', flags=6, address=0x1000)
                        o.section('.text', b'\xa1'+u32(0)+b'\xc3', flags=6)
                        pd = p.section('.data', u32(1), address=0x4000)
                        od = o.section('.data', u32(1))
                        p.symbol('x', 0x4000, 4, kind=1, binding=program_binding, section=pd)
                        target = o.symbol('x', 0, 4, kind=1, binding=candidate_binding, section=od if defined else 0)
                        p.symbol('f', 0x1000, 6); o.symbol('f', 0, 6)
                        o.relocation(1, [(1, target, 1)])
                        rows, code = compare(ELF(p.build()), ELF(o.build()), name='f')
                        self.assertEqual(code, 0 if (candidate_binding == 0) == (program_binding == 0) else 1)

    def test_duplicate_function_names_require_unique_candidate_file(self):
        for repeated_file in (False, True):
            p, o = Writer(2), Writer(1)
            p.section('.text', b'\xc3\xc3', flags=6, address=0x1000)
            o.section('.text', b'\xc3', flags=6)
            for index, file in enumerate(('a.cpp', 'a.cpp' if repeated_file else 'b.cpp')):
                p.symbol(file, kind=4, binding=0, section=0xfff1)
                p.symbol('f', 0x1000+index, 1, binding=0)
            o.symbol('b.cpp' if not repeated_file else 'a.cpp', kind=4, binding=0, section=0xfff1)
            o.symbol('f', 0, 1, binding=0)
            rows, code = compare(ELF(p.build()), ELF(o.build()), name='f')
            self.assertEqual((rows[0]['state'], code), ('unusable', 2) if repeated_file else ('exact', 0))
            if repeated_file: self.assertEqual(rows[0]['reason'], 'file record name occurs 2 times; pass --file-record')


    def test_function_relative_pc32_identity(self):
        for wrong in (False, True):
            p, o = identity_pair(mode='self', wrong=wrong, pc32=True)
            rows, code = compare(ELF(p), ELF(o), name='f')
            self.assertEqual((rows[0]['state'], code), ('different', 1) if wrong else ('exact', 0))

    def test_unknown_sized_object_extent_is_unusable(self):
        p, o = identity_pair()
        image = ELF(o); data = bytearray(o)
        sym = next(s for s in image.symtab if s.name == 'a')
        struct.pack_into('<I', data, image.section(sym.table).offset+sym.index*16+8, 0)
        rows, code = compare(ELF(p), ELF(bytes(data)), name='f')
        self.assertEqual((rows[0]['state'], code), ('unusable', 2))
        self.assertIn('sized covering symbol', rows[0]['reason'])


    def test_local_symbol_never_borrows_another_file_scope(self):
        p, o = identity_pair()
        e = ELF(p); b = bytearray(p)
        file = next(s for s in e.symtab if s.kind == 4)
        name_table = e.section(e.section(file.table).link)
        b[name_table.offset+1:name_table.offset+9] = b'else.cpp'
        rows, code = compare(ELF(bytes(b)), ELF(o), name='f')
        self.assertEqual((rows[0]['state'], code), ('unverified', 1))

    def test_plt_binding_must_fit_global_reference(self):
        p, _ = pair(plt=True)
        e = ELF(p); b = bytearray(p)
        dynamic = next(s for s in e.sections if s.name == '.dynsym')
        b[dynamic.offset+16+12] = 2  # Local function, despite the imported name.
        with self.assertRaisesRegex(Unusable, 'PLT symbol binding'):
            ELF(bytes(b))

    def test_anonymous_original_code_is_not_a_constant(self):
        p, o = self.data_pair(merge=True)
        e = ELF(p); b = bytearray(p)
        shoff = struct.unpack_from('<I', p, 32)[0]
        index = next(i for i, s in enumerate(e.sections) if s.name == '.rodata')
        struct.pack_into('<I', b, shoff+index*40+8, 6)
        rows, code = compare(ELF(bytes(b)), ELF(o), name='f')
        self.assertEqual((rows[0]['state'], code), ('unverified', 1))

    def test_next_function_start_does_not_belong_to_previous_function(self):
        p, o = Writer(2), Writer(1)
        p.section('.text', b'\xa1'+u32(0x1006)+b'\xc3'+b'\x90'*4, flags=6, address=0x1000)
        o.section('.text', b'\xa1'+u32(6)+b'\xc3\x90', flags=6)
        p.symbol('f', 0x1000, 6); o.symbol('f', 0, 6)
        p.symbol('next', 0x1008, 1); o.symbol('next', 6, 1)
        target = o.symbol('', kind=3, binding=0, section=1)
        o.relocation(1, [(1, target, 1)])
        rows, code = compare(ELF(p.build()), ELF(o.build()), name='f')
        self.assertEqual((rows[0]['state'], code), ('different', 1))


    def test_one_past_uninitialised_object_stays_unverified(self):
        for side in ('candidate', 'program'):
            p, o = Writer(2), Writer(1)
            p.section('.text', b'\xa1'+u32(0x4004)+b'\xc3', flags=6, address=0x1000)
            o.section('.text', b'\xa1'+u32(4)+b'\xc3', flags=6)
            p.symbol('f', 0x1000, 6); o.symbol('f', 0, 6)
            pd = p.section('.data', u32(1), kind=8 if side == 'program' else 1, address=0x4000)
            od = o.section('.data', u32(1), kind=8 if side == 'candidate' else 1)
            p.symbol('last', 0x4000, 4, kind=1, section=pd)
            o.symbol('last', 0, 4, kind=1, section=od)
            target = o.symbol('', kind=3, binding=0, section=od)
            o.relocation(1, [(1, target, 1)])
            rows, code = compare(ELF(p.build()), ELF(o.build()), name='f')
            self.assertEqual((rows[0]['state'], code), ('unverified', 1))
