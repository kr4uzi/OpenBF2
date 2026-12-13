"""Regression checks for untested records hidden inside apparent padding."""
import copy
import unittest

from match import ELF
from match.elf import Symbol
from match.ownership import check_boundaries
from match.unit import compare_unit
from match_fixtures import Writer, u32
from test_boundaries import fixture
from test_contributions import neighbours


def hidden_fixture(kind=1, *, symbol_kind=1, binding=0, address=0x4004, size=4,
                   name='hidden', section_name=None):
    p = Writer(2)
    section_name = section_name or ('.bss' if kind == 8 else '.data')
    pt = p.section('.text', b'\xc3\xc3', flags=6, address=0x1000)
    pd = p.section(section_name, bytes(12), kind=kind, flags=3, address=0x4000)
    records = []
    for n in range(2):
        records.append(p.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1))
        p.symbol('f'+str(n), 0x1000+n, 1, binding=0, section=pt)
        p.symbol('data'+str(n), 0x4000+8*n, 4, kind=1, binding=0, section=pd)
    hidden_record = p.symbol('hidden.cpp', kind=4, binding=0, section=0xfff1)
    p.symbol(name, address, size, kind=symbol_kind, binding=binding, section=pd)
    program = ELF(p.build())
    objects, reports = {}, []
    for n, record in enumerate(records):
        o = Writer(1)
        o.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1)
        ot = o.section('.text', b'\xc3', flags=6)
        od = o.section(section_name, bytes(4), kind=kind, flags=3, align=4 if n == 0 else 8)
        o.symbol('f'+str(n), 0, 1, binding=0, section=ot)
        o.symbol('data'+str(n), 0, 4, kind=1, binding=0, section=od)
        objects[record] = ELF(o.build())
        reports.append(compare_unit(program, objects[record], file_record=record)[0])
    return program, objects, reports, hidden_record, pd


class JointGateTests(unittest.TestCase):
    def test_single_reference_zero_contribution_requires_two_exact_neighbours(self):
        for kind in (1, 8):
            p, objects, reports, section = neighbours(((0, 4, 4), (4, 4, 4), (8, 4, 4)),
                                                      size=12, kind=kind, places=1)
            self.assertTrue(all(r['state'] == 'incomplete' for r in reports))
            # Replace the two outer objects with independently anchored inputs.
            # The object code needs the same function extent as the program, so
            # use named objects as the second independent source of location.
            for n in (0, 2):
                o = Writer(1)
                o.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1)
                ot = o.section('.text', b'\xa1'+u32(0)+b'\xc3', flags=6)
                o.symbol('f'+str(n), 0, 6, binding=0, section=ot)
                od = o.section('.bss' if kind == 8 else '.data', bytes(4), kind=kind, flags=3, align=4)
                target = o.symbol('anchor'+str(n), 0, 4, kind=1, binding=1, section=od)
                o.relocation(ot, [(1, target, 1)])
                # Add the program symbol without changing its file-record scopes.
                p.symtab.append(Symbol('anchor'+str(n), 0x4000+4*n, 4, 1, 1, section,
                                       p.symtab[0].table, 100+n))
                objects[n] = ELF(o.build())
            reports = [compare_unit(p, o, file_record=r['unit']['index'])[0]
                       for r, o in zip(reports, objects)]
            mapping = {r['unit']['index']: o for r, o in zip(reports, objects)}
            r, code = check_boundaries(p, reports, all_units=True, objects=mapping)
            self.assertEqual(code, 0, r)
            self.assertEqual(reports[1]['state'], 'incomplete')
            self.assertTrue(any(c['state'] == 'confirmed by neighbours' and c['start'] == 0x4004
                                for c in r['contributions']), r)
            r, code = check_boundaries(p, reports[1:], objects={k: v for k, v in mapping.items()
                                                              if k != reports[0]['unit']['index']})
            self.assertEqual(code, 1, r)
            self.assertFalse(any(c['state'] == 'confirmed by neighbours' for c in r['contributions']))

    def test_two_distinct_reference_fields_suffice_without_named_object(self):
        for kind in (1, 8):
            p, objects, reports, _ = neighbours(kind=kind, places=2)
            self.assertTrue(all(r['state'] == 'complete' for r in reports), reports)
            self.assertEqual(check_boundaries(p, reports, all_units=True,
                objects={r['unit']['index']: o for r, o in zip(reports, objects)})[1], 0)

    def test_missing_anchorless_report_leaves_unassigned_symbols_open(self):
        for data in (False, True):
            p, reports, objects, records = fixture(middle=True, data=data)
            r, code = check_boundaries(p, [reports['a.cpp'], reports['b.cpp']], all_units=True,
                objects={records[f]: objects[f] for f in ('a.cpp', 'b.cpp')})
            self.assertEqual(code, 1, r)
            self.assertTrue(any(c.get('symbol', {}).get('name') == 'g1' and c['state'] == 'open'
                                for c in r['coverage']), r)

    def test_bss_final_rounding_cannot_hide_labels_or_overlapping_symbols(self):
        from match.contributions import bss_end_padding, gap_symbol
        for kind in (0, 1, 2, 3):
            for binding in (0, 1, 2, 10):
                for address, size in ((0x4005, 0), (0x4003, 3)):
                    p, _, _, section = neighbours(((0, 4, 4), (4, 1, 1)), size=5, tail=3,
                                                  kind=8, bss_markers=True)
                    self.assertTrue(bss_end_padding(p, section, 0x4005))
                    p.symtab.append(Symbol('tail_label', address, size, binding, kind, section,
                                           p.symtab[0].table, 100))
                    self.assertFalse(bss_end_padding(p, section, 0x4005))
                    self.assertEqual(gap_symbol(p, section, 0x4005, 0x4008).name, 'tail_label')

    def test_padding_cannot_hide_private_object_or_its_record(self):
        for kind in (1, 8):
            p, objects, reports, record, section = hidden_fixture(kind)
            r, code = check_boundaries(p, reports, all_units=True, objects=objects)
            self.assertEqual(code, 1, r)
            self.assertTrue(any(c.get('section') == section and c.get('start') == 0x4004
                                and c['state'] == 'open' and c.get('symbol') == 'hidden'
                                for c in r['contributions']), r)
            self.assertTrue(any(c.get('index') == record and c.get('name') == 'hidden.cpp'
                                and c['state'] == 'open' for c in r['coverage']), r)

    def test_padding_rejects_every_kind_binding_zero_size_and_overlap(self):
        for kind in (0, 1, 2, 3):
            for binding in (0, 1, 2, 10):
                for address, size in ((0x4004, 0), (0x4002, 4)):
                    p, objects, reports, _, section = hidden_fixture(
                        symbol_kind=kind, binding=binding, address=address, size=size)
                    r, code = check_boundaries(p, reports, objects=objects)
                    self.assertEqual(code, 1, (kind, binding, address, size, r))
                    self.assertTrue(any(c.get('section') == section and c.get('symbol') == 'hidden'
                                        and c['state'] == 'open' for c in r['contributions']), r)

    def test_object_recomparison_rejects_stale_report_fields(self):
        p, objects, reports, _, _ = hidden_fixture()
        for mutate in (lambda r: r.update(state='incomplete'),
                       lambda r: r['counts'].update(exact=999),
                       lambda r: r['contributions'][0].update(alignment=4096),
                       lambda r: r['contributions'][0].update(size=2),
                       lambda r: r.update(claims=[{}]),
                       lambda r: r.update(checks=[])):
            edited = copy.deepcopy(reports)
            mutate(edited[0])
            r, code = check_boundaries(p, edited, objects=objects)
            self.assertEqual(code, 1, r)
            self.assertTrue(any(c.get('reason') == 'stale report' for c in r['reports']), r)

    def test_all_units_requires_objects_even_when_reports_are_honest(self):
        p, _, reports, _, _ = hidden_fixture()
        r, code = check_boundaries(p, reports, all_units=True)
        self.assertEqual(code, 2, r)
        self.assertFalse(r['objects_checked'])

    def test_output_section_names_keep_raw_identity_and_escape_display(self):
        from match.unit import render
        for name in ('.data\nunsafe', '/odd/section', '.data\\x0aunsafe', '.data\u202eunsafe'):
            p, objects, reports, _, _ = hidden_fixture(section_name=name)
            self.assertEqual(reports[0]['contributions'][1]['output_section'], name)
            self.assertNotIn('\u202e', render(reports[0]))
            self.assertNotIn('.data\nunsafe', render(reports[0]))
            r, code = check_boundaries(p, reports, objects=objects)
            self.assertEqual(code, 1, r)
            self.assertTrue(any(c.get('symbol') == 'hidden' for c in r['contributions']), r)

