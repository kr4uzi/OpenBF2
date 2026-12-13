"""Allocated-section closure from hand-made ELF files, without symbol boundaries."""
import contextlib
import copy
import io
import json
from pathlib import Path
import tempfile
import unittest

from match import ELF, Unusable
from match.__main__ import main
from match.ownership import check_boundaries
from match.unit import compare_unit
from match_fixtures import Writer, u32


def neighbours(spans=((0, 4, 4), (4, 4, 4)), *, size=8, kind=1,
               prefix=0, tail=0, fill=b'\0', arrays=False, reverse=False, base=0x4000, bss_markers=False, named=False, absolute_markers=False, places=2):
    """Each unnamed input has a unique function reference or constructor target."""
    p = Writer(2)
    code = b''.join((b'\xc3' if arrays else (b'\xa1'+u32(base+lo)+b'\xc3')*places)
                    for lo, _, _ in spans)
    text = p.section('.text', code, flags=6, address=0x1000)
    data = bytearray(fill*(size+prefix+tail))
    section = '.ctors' if arrays else '.bss' if kind == 8 else '.data'
    width = 1 if arrays else 6*places
    if arrays:
        for n, (lo, _, _) in enumerate(spans):
            data[prefix+lo:prefix+lo+4] = u32(0x1000+n)
    ps = p.section(section, bytes(data), kind=kind, flags=3,
                   address=base-prefix, align=1)
    records = {}
    for n in reversed(range(len(spans))) if reverse else range(len(spans)):
        records[n] = p.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1)
        p.symbol('f'+str(n), 0x1000+n*width, width, binding=0, section=text)
        if named:
            lo, length, _ = spans[n]
            p.symbol('object'+str(n), base+lo, length, binding=0, kind=1, section=ps)
    if bss_markers:
        marker_section = 0xfff1 if absolute_markers else ps
        p.symbol('__bss_start', base-prefix, kind=0, section=marker_section)
        p.symbol('_end', base+size+tail, kind=0, section=marker_section)
    program = ELF(p.build())
    objects, reports = [], []
    for n, (lo, length, alignment) in enumerate(spans):
        o = Writer(1)
        o.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1)
        ot = o.section('.text', b'\xc3' if arrays else (b'\xa1'+u32(0)+b'\xc3')*places, flags=6)
        f = o.symbol('f'+str(n), 0, width, binding=0, section=ot)
        od = o.section(section, u32(0) if arrays else bytes(data[prefix+lo:prefix+lo+length]),
                       kind=kind, flags=3, size=length, align=alignment)
        if named:
            o.symbol('object'+str(n), 0, length, binding=0, kind=1, section=od)
        if arrays:
            o.relocation(od, [(0, f, 1)])
        else:
            target = o.symbol('', kind=3, binding=0, section=od)
            o.relocation(ot, [(1+6*j, target, 1) for j in range(places)])
        obj = ELF(o.build())
        objects.append(obj)
        reports.append(compare_unit(program, obj, file_record=records[n])[0])
    return program, objects, reports, ps


class ContributionsTests(unittest.TestCase):
    def joint(self, spans=((0, 4, 4), (4, 4, 4)), **kw):
        p, objects, reports, _ = neighbours(spans, **kw)
        self.assertTrue(all(r['state'] == 'complete' for r in reports), reports)
        return check_boundaries(p, reports, all_units=True, objects={r['unit']['index']: o for r, o in zip(reports, objects)})

    def test_symbol_less_constructor_neighbours_tile_in_address_order(self):
        for reverse in (False, True):
            p, objects, reports, section = neighbours(arrays=True, reverse=reverse)
            self.assertTrue(all(r['state'] == 'complete' for r in reports), reports)
            self.assertFalse(any(s.section == section for s in p.symtab))
            self.assertEqual(check_boundaries(p, list(reversed(reports)), all_units=True, objects={r['unit']['index']: o for r, o in zip(reports, objects)})[1], 0)
            for n, r in enumerate(reports):
                c = next(c for c in r['contributions'] if c['section'] == section)
                self.assertEqual((c['output_section'], c['start'], c['size'], c['alignment'], c['basis']),
                                 ('.ctors', 0x4000+4*n, 4, 4, 'array entry'))

    def test_hole_between_unnamed_neighbours_is_open_even_without_all_units(self):
        p, objects, reports, section = neighbours(((0, 4, 4), (8, 4, 4)), size=12)
        for all_units in (False, True):
            r, code = check_boundaries(p, reports, all_units=all_units, objects={r['unit']['index']: o for r, o in zip(reports, objects)})
            self.assertEqual(code, 1, r)
            self.assertIn(dict(section=section, name='.data', start=0x4004, end=0x4008,
                               state='open', reason='uncovered program bytes'), r['contributions'])

    def test_overlapping_unnamed_contributions_are_rejected(self):
        r, code = self.joint(((0, 8, 4), (4, 8, 4)), size=12, kind=8)
        self.assertEqual(code, 1, r)
        self.assertTrue(any(c['state'] == 'overlapping' and c['start'] == 0x4004 and
                            c['end'] == 0x4008 for c in r['contributions']))

    def test_named_overlap_remains_visible_when_units_reject_foreign_records(self):
        p, objects, reports, _ = neighbours(((0, 8, 4), (4, 8, 4)), size=12, kind=8, named=True)
        self.assertTrue(all(r['state'] == 'incomplete' for r in reports), reports)
        r, code = check_boundaries(p, reports, all_units=True, objects={r['unit']['index']: o for r, o in zip(reports, objects)})
        self.assertEqual(code, 1, r)
        self.assertTrue(any(c['state'] == 'overlapping' for c in r['contributions']), r)

    def test_alignment_padding_and_fill_are_checked(self):
        for kind in (1, 8):
            r, code = self.joint(((0, 1, 1), (16, 4, 16)), size=20, kind=kind)
            self.assertEqual(code, 0, r)
            self.assertTrue(any(c.get('reason') == 'linker alignment padding' for c in r['contributions']))
            # Aligned later input, but a whole alignment quantum remains.
            r, code = self.joint(((0, 1, 1), (17, 4, 16)), size=21, kind=kind, base=0x3fff)
            self.assertEqual(code, 1, r)
        r, code = self.joint(((0, 4, 4), (16, 4, 16)), size=20, fill=b'x')
        self.assertEqual(code, 1, r)

    def test_start_and_end_are_open_ends_until_all_units(self):
        for prefix, tail in ((4, 0), (0, 4), (4, 4)):
            p, objects, reports, _ = neighbours(prefix=prefix, tail=tail)
            self.assertTrue(all(r['state'] == 'complete' for r in reports), reports)
            r, code = check_boundaries(p, reports)
            self.assertEqual(code, 0, r)
            self.assertEqual(r['open_ends'], bool(prefix)+bool(tail))
            self.assertEqual(check_boundaries(p, reports, all_units=True, objects={r['unit']['index']: o for r, o in zip(reports, objects)})[1], 1)

    def test_missing_last_bss_object_leaves_an_open_range(self):
        p, objects, reports, section = neighbours(kind=8)
        # Remove the final input contribution entirely; the first unit remains complete.
        r, code = check_boundaries(p, reports[:1], all_units=True, objects={r['unit']['index']: o for r, o in zip(reports[:1], objects[:1])})
        self.assertEqual(reports[0]['state'], 'complete')
        self.assertEqual(code, 1, r)
        self.assertTrue(any(c.get('section') == section and c['start'] == 0x4004 and
                            c['end'] == 0x4008 and c['state'] == 'open' for c in r['contributions']))

    def test_other_object_is_compared_and_covers_remainder(self):
        p, objects, reports, _ = neighbours()
        r, code = check_boundaries(p, reports[:1], all_units=True, objects={reports[0]['unit']['index']: objects[0]}, others=objects[1:])
        self.assertEqual(code, 0, r)
        self.assertEqual(r['other_objects'][0]['state'], 'complete')
        changed = bytearray(objects[1].data)
        changed[objects[1].section(2).offset] = 1
        r, code = check_boundaries(p, reports[:1], all_units=True, objects={reports[0]['unit']['index']: objects[0]}, others=[ELF(bytes(changed))])
        self.assertEqual(code, 1, r)
        self.assertEqual(r['other_objects'][0]['state'], 'incomplete')
        with self.assertRaisesRegex(Unusable, 'relocatable'):
            check_boundaries(p, reports, others=[p])

    def test_contribution_report_validation(self):
        p, objects, reports, _ = neighbours()
        for mutate in (lambda r: r.pop('contributions'),
                       lambda r: r['contributions'][0].update(start=-1),
                       lambda r: r['contributions'][0].update(alignment=3),
                       lambda r: r['contributions'].append(r['contributions'][0])):
            r = copy.deepcopy(reports[0]); mutate(r)
            with self.assertRaises(Unusable):
                check_boundaries(p, [r])

    def test_gnu_bss_final_word_rounding_requires_script_markers(self):
        for absolute in (False, True):
            for markers, tail, expected in ((False, 3, 1), (True, 3, 0), (True, 7, 1)):
                p, objects, reports, _ = neighbours(((0, 4, 4), (4, 1, 1)), size=5, tail=tail,
                                              kind=8, bss_markers=markers, absolute_markers=absolute)
                r, code = check_boundaries(p, reports, all_units=True, objects={r['unit']['index']: o for r, o in zip(reports, objects)})
                self.assertEqual(code, expected, r)
                if not expected:
                    self.assertTrue(any('GNU i386 .bss' in c.get('reason', '') for c in r['contributions']))

    def test_other_without_file_record_uses_named_global_evidence(self):
        p = Writer(2)
        ps = p.section('.data', u32(1)+u32(2), flags=3, address=0x4000, align=4)
        record = p.symbol('u.cpp', kind=4, binding=0, section=0xfff1)
        p.symbol('local', 0x4000, 4, binding=0, kind=1, section=ps)
        p.symbol('external_input', 0x4004, 4, kind=1, section=ps)
        o = Writer(1)
        o.symbol('u.cpp', kind=4, binding=0, section=0xfff1)
        sec = o.section('.data', u32(1), flags=3, align=4)
        o.symbol('local', 0, 4, binding=0, kind=1, section=sec)
        other = Writer(1)
        sec = other.section('.data', u32(2), flags=3, align=4)
        other.symbol('external_input', 0, 4, kind=1, section=sec)
        program = ELF(p.build())
        report, _ = compare_unit(program, ELF(o.build()), file_record=record)
        r, code = check_boundaries(program, [report], all_units=True, objects={record: ELF(o.build())}, others=[ELF(other.build())])
        self.assertEqual(code, 0, r)

    def test_code_linker_padding_uses_nops_and_later_input_alignment(self):
        for gap, fill, expected in ((3, b'\x90'*3, 0), (3, b'\x8d\x76\0', 0),
                                    (3, b'\0'*3, 1), (7, b'\x90'*7, 1)):
            p = Writer(2)
            sec = p.section('.text', b'\xc3'+fill+b'\xc3', flags=6, address=0x1000)
            records = []
            for n, offset in enumerate((0, gap+1)):
                records.append(p.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1))
                p.symbol('f'+str(n), 0x1000+offset, 1, binding=0, section=sec)
            program = ELF(p.build())
            reports = []; objects = []
            for n in range(2):
                o = Writer(1)
                o.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1)
                sec = o.section('.text', b'\xc3', flags=6, align=4)
                o.symbol('f'+str(n), 0, 1, binding=0, section=sec)
                report, code = compare_unit(program, ELF(o.build()), file_record=records[n])
                self.assertEqual(code, 0, report)
                reports.append(report); objects.append(ELF(o.build()))
            r, code = check_boundaries(program, reports, all_units=True, objects={r['unit']['index']: o for r, o in zip(reports, objects)})
            self.assertEqual(code, expected, r)

    def test_duplicate_array_target_does_not_choose_a_base(self):
        p, objects, _, section = neighbours(arrays=True)
        data = bytearray(p.data)
        offset = p.section(section).offset
        data[offset+4:offset+8] = data[offset:offset+4]
        program = ELF(bytes(data))
        record = next(s.index for s in program.symtab if s.name == '0.cpp')
        report, code = compare_unit(program, objects[0], file_record=record)
        self.assertEqual(code, 1, report)
        self.assertTrue(any(c['state'] == 'unverified' and 'bases disagree' in c.get('reason', '')
                            for c in report['checks']))
        c = next(c for c in report['contributions'] if c['input_name'] == '.ctors')
        self.assertIsNone(c['start'])

    def test_merged_suffix_entries_can_share_bytes_inside_one_input(self):
        p, o = Writer(2), Writer(1)
        for w in (p, o):
            w.symbol('u.cpp', kind=4, binding=0, section=0xfff1)
        pt = p.section('.text', b'\xa1'+u32(0x4000)+b'\xc3'+b'\xa1'+u32(0x4001)+b'\xc3',
                       flags=6, address=0x1000)
        ot = o.section('.text', b'\xa1'+u32(0)+b'\xc3'+b'\xa1'+u32(6)+b'\xc3', flags=6)
        p.section('.rodata', b'hello\0', address=0x4000)
        od = o.section('.rodata.str1.1', b'hello\0ello\0', flags=2|16|32, entry=1)
        for n in range(2):
            p.symbol('f'+str(n), 0x1000+6*n, 6, binding=0, section=pt)
            o.symbol('f'+str(n), 6*n, 6, binding=0, section=ot)
        target = o.symbol('', kind=3, binding=0, section=od)
        o.relocation(ot, [(1, target, 1), (7, target, 1)])
        program = ELF(p.build())
        report, code = compare_unit(program, ELF(o.build()), file_record=1)
        self.assertEqual(code, 0, report)
        r, code = check_boundaries(program, [report], all_units=True, objects={1: ELF(o.build())})
        self.assertEqual(code, 0, r)

    def test_other_cli_roundtrip(self):
        p, objects, reports, _ = neighbours()
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root/'p').write_bytes(p.data)
            (root/'other.o').write_bytes(objects[1].data)
            (root/'unit.o').write_bytes(objects[0].data)
            (root/'report.json').write_text(json.dumps(reports[0]))
            args = ['boundaries', '--program', str(root/'p'), str(root/'report.json'), '--all-units',
                    '--object', str(reports[0]['unit']['index'])+'='+str(root/'unit.o')]
            with contextlib.redirect_stdout(io.StringIO()) as out:
                self.assertEqual(main(args), 1)
                self.assertEqual(main(args+['--other', str(root/'other.o')]), 0)
            self.assertIn('boundaries: closed', out.getvalue())
