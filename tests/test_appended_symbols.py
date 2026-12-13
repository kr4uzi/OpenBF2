"""Symbols localized or created by the linker after all input locals."""
import unittest
import hashlib
from pathlib import Path
import tempfile

from match import ELF
from match.linker import LINKER_NAMES, last_scope_symbols, appended_symbols
from match.ownership import check_boundaries
from match.unit import compare_unit
from match import all as judge
from match_fixtures import Writer, u32


def fixture(*, name='hidden', size=4, kind=1, supplied=True, binding=1, visibility=2,
            changed=False, last=True, inside=False, linker=False, at_end=False):
    p = Writer(2)
    pt = p.section('.text', b'\xc3\xc3', flags=6, address=0x1000)
    pd = p.section('.dynamic' if linker else '.data', bytes(4), kind=6 if linker else 1,
                   flags=3, address=0x4000)
    records, objects = [], {}
    for n in range(2):
        records.append(p.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1))
        p.symbol('f'+str(n), 0x1000+n, 1, binding=0, section=pt)
        if inside and n == 1:
            p.symbol('anchor', 0x4000, 4, binding=0, kind=1, section=pd)
        if n == (1 if last else 0):
            p.symbol(name, 0x4000+(4 if at_end else 0), size, binding=0, kind=kind, section=pd)
        o = Writer(1)
        ot = o.section('.text', b'\xc3', flags=6)
        o.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1)
        o.symbol('f'+str(n), 0, 1, binding=0, section=ot)
        if n == 0 and supplied or n == 1 and inside:
            od = o.section('.data', b'\x01\0\0\0' if changed else bytes(4), flags=3)
            o.symbol('anchor' if inside else name, 4 if at_end else 0, 4 if inside else size, kind=1,
                     binding=0 if inside else binding, visibility=visibility, section=od)
        objects[records[-1]] = ELF(o.build())
    program = ELF(p.build())
    reports = [compare_unit(program, obj, file_record=r)[0] for r, obj in objects.items()]
    return program, objects, reports, records


class AppendedSymbolsTests(unittest.TestCase):
    def test_localized_globals_in_last_object_do_not_push_local_bound(self):
        for visibility in (1, 2):
            with self.subTest(visibility=visibility):
                p, o = Writer(2), Writer(1)
                pt = p.section('.text', b'\xc3', flags=6, address=0x1000)
                pd = p.section('.data', bytes(8), flags=3, address=0x4000)
                p.symbol('last.cpp', binding=0, kind=4, section=0xfff1)
                p.symbol('local', 0x1000, 1, binding=0, section=pt)
                p.symbol('appended', 0x4000, 4, binding=0, kind=1, section=pd)
                p.symbol('localized', 0x4004, 4, binding=0, kind=1, section=pd)
                ot = o.section('.text', b'\xc3', flags=6)
                od = o.section('.data', bytes(4), flags=3)
                o.symbol('last.cpp', binding=0, kind=4, section=0xfff1)
                o.symbol('local', 0, 1, binding=0, section=ot)
                o.symbol('localized', 0, 4, visibility=visibility, kind=1, section=od)
                result = appended_symbols(ELF(p.build()), ELF(o.build()),
                                          [dict(start=0x1000, size=1), dict(start=0x4004, size=4)])
                self.assertEqual([s.name for s in result], ['appended'])

    def test_zero_size_appended_definition_at_contribution_end_is_held(self):
        for changed in (False, True):
            with self.subTest(changed=changed):
                p, objects, reports, _ = fixture(size=0, at_end=True, changed=changed)
                joint, code = check_boundaries(p, reports, objects=objects, all_units=True)
                self.assertEqual(code, int(changed), joint)
                self.assertEqual(joint['appended_symbols'][0]['state'], 'open' if changed else 'closed')

    def test_absent_local_before_last_defined_local_is_missing(self):
        p = Writer(2)
        text = p.section('.text', b'\xc3', flags=6, address=0x1000)
        data = p.section('.data', bytes(4), flags=3, address=0x4000)
        record = p.symbol('last.cpp', kind=4, binding=0, section=0xfff1)
        p.symbol('absent', 0x4000, 4, kind=1, binding=0, section=data)
        p.symbol('later', 0x1000, 1, binding=0, section=text)
        o = Writer(1)
        text = o.section('.text', b'\xc3', flags=6)
        o.symbol('last.cpp', kind=4, binding=0, section=0xfff1)
        o.symbol('later', 0, 1, binding=0, section=text)
        report, code = compare_unit(ELF(p.build()), ELF(o.build()), file_record=record)
        self.assertEqual(code, 1)
        self.assertTrue(any(r['name'] == 'absent' and r['state'] == 'missing' for r in report['checks']))
        self.assertFalse(any(r.get('kind') == 'appended' for r in report['checks']))

    def test_exact_appended_function_requires_exact_defining_contribution(self):
        p = Writer(2)
        text = p.section('.text', b'\xc3'*3, flags=6, address=0x1000)
        objects = {}
        for n in range(2):
            record = p.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1)
            p.symbol('f'+str(n), 0x1000+n*2, 1, binding=0, section=text)
            o = Writer(1)
            ot = o.section('.text', b'\xcc\xc3' if n == 0 else b'\xc3', flags=6)
            o.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1)
            o.symbol('f'+str(n), 0, 1, binding=0, section=ot)
            if n == 0:
                o.symbol('hidden', 1, 1, visibility=2, section=ot)
            objects[record] = ELF(o.build())
        p.symbol('hidden', 0x1001, 1, binding=0, section=text)
        p = ELF(p.build())
        reports = [compare_unit(p, obj, file_record=r)[0] for r, obj in objects.items()]
        joint, code = check_boundaries(p, reports, objects=objects, all_units=True)
        self.assertEqual(code, 1)
        row = joint['appended_symbols'][0]
        self.assertEqual(row['state'], 'open', row)
        self.assertIn('contribution', row['reason'])
        self.assertEqual(row['definitions'][0]['state'], 'unverified')
        self.assertIn('contribution', row['definitions'][0]['reason'])

    def test_appended_local_cannot_distort_neighbouring_globals_ownership(self):
        p = Writer(2)
        pt = p.section('.text', b'\xc3\xc3', flags=6, address=0x1000)
        pd = p.section('.data', bytes(12), flags=3, address=0x4000)
        objects = {}
        for n in range(2):
            record = p.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1)
            p.symbol('f'+str(n), 0x1000+n, 1, binding=0, section=pt)
            if n == 0:
                p.symbol('anchor', 0x4008, 4, kind=1, binding=0, section=pd)
            o = Writer(1)
            ot = o.section('.text', b'\xc3', flags=6)
            o.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1)
            o.symbol('f'+str(n), 0, 1, binding=0, section=ot)
            if n == 0:
                od = o.section('.data', bytes(12), flags=3)
                o.symbol('anchor', 8, 4, kind=1, binding=0, section=od)
                o.symbol('__dso_handle', 0, 0, kind=1, visibility=2, section=od)
                o.symbol('global_data', 4, 4, kind=1, section=od)
            objects[record] = ELF(o.build())
        p.symbol('__dso_handle', 0x4000, 0, kind=1, binding=0, section=pd)
        p.symbol('global_data', 0x4004, 4, kind=1, section=pd)
        p = ELF(p.build())
        reports = [compare_unit(p, obj, file_record=r)[0] for r, obj in objects.items()]
        # An earlier unit alone has no authority to discard a last-scope anchor.
        self.assertEqual(reports[0]['state'], 'incomplete')
        self.assertEqual(reports[-1]['state'], 'complete')
        joint, code = check_boundaries(p, reports, objects=objects, all_units=True)
        self.assertEqual(code, 0, joint)
        with tempfile.TemporaryDirectory() as temporary:
            manifest = []
            for record, obj in objects.items():
                path = Path(temporary)/str(record)
                path.write_bytes(obj.data)
                manifest.append(dict(unit=judge.key(p.symtab[0].table, record), object=str(path),
                                     sha256=hashlib.sha256(obj.data).hexdigest(), kind='source', status='built'))
            measured = judge.measure(p, manifest)
        self.assertEqual(measured['joint']['state'], 'closed', measured)
        self.assertEqual(measured['units_complete'], 2)

    def test_hidden_and_internal_global_and_weak_definitions_close(self):
        for binding in (1, 2):
            for visibility in (1, 2):
                for other in (False, True):
                    with self.subTest(binding=binding, visibility=visibility, other=other):
                        p, objects, reports, records = fixture(binding=binding, visibility=visibility)
                        self.assertTrue(all(r['state'] == 'complete' for r in reports), reports)
                        self.assertTrue(any(c.get('kind') == 'appended' and c['state'] == 'boundary'
                                            for c in reports[-1]['checks']))
                        others = [objects.pop(records[0])] if other else []
                        joint, code = check_boundaries(p, reports[1:] if other else reports,
                                                      objects=objects, others=others, all_units=True)
                        self.assertEqual(code, 0, joint)
                        self.assertEqual(joint['appended_symbols'][0]['state'], 'closed')

    def test_appended_function_does_not_reassign_neighbouring_global_ledger_rows(self):
        p = Writer(2)
        pt = p.section('.text', b'\xc3'*4, flags=6, address=0x1000)
        objects = {}
        for n in range(2):
            record = p.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1)
            p.symbol('f'+str(n), 0x1002+n, 1, binding=0, section=pt)
            o = Writer(1)
            if n == 0:
                hidden = o.section('.text.hidden', b'\xc3', flags=6)
            ot = o.section('.text', b'\xc3'*(2 if n == 0 else 1), flags=6)
            o.symbol(str(n)+'.cpp', kind=4, binding=0, section=0xfff1)
            o.symbol('f'+str(n), 1 if n == 0 else 0, 1, binding=0, section=ot)
            if n == 0:
                o.symbol('hidden', 0, 1, section=hidden, visibility=2)
                o.symbol('global_function', 0, 1, section=ot)
            objects[record] = ELF(o.build())
        p.symbol('hidden', 0x1000, 1, binding=0, section=pt)
        p.symbol('global_function', 0x1001, 1, section=pt)
        p = ELF(p.build())
        reports = [compare_unit(p, o, file_record=r)[0] for r, o in objects.items()]
        joint, code = check_boundaries(p, reports, objects=objects, all_units=True)
        self.assertEqual(code, 0, joint)
        with tempfile.TemporaryDirectory() as temporary:
            manifest = []
            for record, obj in objects.items():
                path = Path(temporary)/str(record)
                path.write_bytes(obj.data)
                manifest.append(dict(unit=judge.key(p.symtab[0].table, record), object=str(path),
                                     sha256=hashlib.sha256(obj.data).hexdigest(), kind='source', status='built'))
            measured = judge.measure(p, manifest)
        self.assertEqual(measured['joint']['state'], 'closed', measured)
        self.assertEqual(measured['functions_exact'], 4)
        first = next(iter(objects))
        for row in measured['ledger']:
            if row['name'] in ('global_function', 'hidden'):
                self.assertEqual(row['unit'], judge.key(p.symtab[0].table, first), row)

    def test_linker_names_require_zero_size_and_no_supplied_definition(self):
        p, objects, reports, _ = fixture(name='_DYNAMIC', size=0, supplied=False, linker=True)
        joint, code = check_boundaries(p, reports, objects=objects, all_units=True)
        self.assertEqual(code, 0, joint)
        self.assertEqual(joint['appended_symbols'][0]['state'], 'linker-made')
        self.assertIn('_DYNAMIC', joint['linker_made']['names'])
        for size, supplied in ((4, False), (0, True)):
            p, objects, reports, _ = fixture(name='_DYNAMIC', size=size, supplied=supplied,
                                             visibility=0, linker=True)
            joint, code = check_boundaries(p, reports, objects=objects, all_units=True)
            self.assertEqual(code, 1, joint)
            self.assertEqual(joint['appended_symbols'][0]['state'], 'open')
            self.assertNotIn('_DYNAMIC', joint['linker_made']['names'])

    def test_zero_size_startup_definition_needs_exact_whole_contribution(self):
        for changed in (False, True):
            p, objects, reports, _ = fixture(name='__dso_handle', size=0, changed=changed)
            joint, code = check_boundaries(p, reports, objects=objects, all_units=True)
            self.assertEqual(code, int(changed), joint)
            self.assertEqual(joint['appended_symbols'][0]['state'], 'open' if changed else 'closed')
            self.assertNotIn('__dso_handle', joint['linker_made']['names'])

    def test_localized_function_definition_uses_function_and_relocation_judge(self):
        for changed in (False, True):
            p = Writer(2)
            pt = p.section('.text', b'\xc3\xc3\xe8'+u32(-7)+b'\xc3', flags=6, address=0x1000)
            objects, records = {}, []
            for n in range(2):
                record = p.symbol(str(n)+'.cpp', binding=0, kind=4, section=0xfff1)
                records.append(record)
                p.symbol('f'+str(n), 0x1000+n, 1, binding=0, section=pt)
                o = Writer(1)
                ot = o.section('.text', b'\xc3', flags=6)
                o.symbol(str(n)+'.cpp', binding=0, kind=4, section=0xfff1)
                f = o.symbol('f'+str(n), 0, 1, binding=0, section=ot)
                if n == 0:
                    hidden = o.section('.text.hidden', (b'\xcc' if changed else b'\xe8')+u32(-4)+b'\xc3', flags=6)
                    o.symbol('hidden', 0, 6, section=hidden, visibility=2)
                    o.relocation(hidden, [(1, f, 2)])
                objects[record] = ELF(o.build())
            p.symbol('hidden', 0x1002, 6, binding=0, section=pt)
            p = ELF(p.build())
            reports = [compare_unit(p, o, file_record=r)[0] for r, o in objects.items()]
            self.assertEqual(reports[-1]['state'], 'complete', reports[-1])
            joint, code = check_boundaries(p, reports, objects=objects, all_units=True)
            self.assertEqual(code, int(changed), joint)
            self.assertEqual(joint['appended_symbols'][0]['state'], 'open' if changed else 'closed')
            with tempfile.TemporaryDirectory() as temporary:
                manifest = []
                for record, obj in objects.items():
                    path = Path(temporary)/str(record)
                    path.write_bytes(obj.data)
                    manifest.append(dict(unit=judge.key(p.symtab[0].table, record), object=str(path),
                                         sha256=hashlib.sha256(obj.data).hexdigest(), kind='source', status='built'))
                measured = judge.measure(p, manifest)
                self.assertEqual(measured['joint']['state'], 'open' if changed else 'closed')
                row = next(r for r in measured['ledger'] if r['name'] == 'hidden')
                self.assertEqual(row['state'], 'near' if changed else 'exact', row)

    def test_abs_and_notype_markers_outside_contributions(self):
        for section in (0xfff1, 1):
            p, objects, _, records = fixture(name='__init_array_end', size=0, supplied=False, kind=0)
            symbol = last_scope_symbols(p)[-1]
            symbol.section, symbol.value = section, 0x1002
            # Remove the now unused ordinary data section from coverage.
            p.sections[2].size = 0
            reports = [compare_unit(p, o, file_record=r)[0] for r, o in objects.items()]
            joint, code = check_boundaries(p, reports, objects=objects, all_units=True)
            self.assertEqual(code, 0, joint)
            self.assertEqual(joint['appended_symbols'][0]['state'], 'linker-made')

    def test_unknown_or_wrong_definition_stays_open_by_name(self):
        for supplied, visibility, changed in ((False, 2, False), (True, 0, False),
                                               (True, 3, False), (True, 2, True)):
            p, objects, reports, _ = fixture(supplied=supplied, visibility=visibility, changed=changed)
            joint, code = check_boundaries(p, reports, objects=objects, all_units=True)
            self.assertEqual(code, 1, joint)
            self.assertEqual(joint['appended_symbols'][0]['symbol']['name'], 'hidden')
            self.assertEqual(joint['appended_symbols'][0]['state'], 'open')
        self.assertNotIn('__dso_handle', LINKER_NAMES)
        self.assertNotIn('__i686.get_pc_thunk.bx', LINKER_NAMES)

    def test_missing_local_inside_last_contribution_stays_missing(self):
        p, objects, reports, _ = fixture(supplied=False, inside=True)
        self.assertTrue(any(c['name'] == 'hidden' and c['state'] == 'missing'
                            for c in reports[-1]['checks']), reports[-1])
        self.assertFalse(any(c.get('kind') == 'appended' for c in reports[-1]['checks']))
        self.assertEqual(check_boundaries(p, reports, objects=objects, all_units=True)[1], 1)

    def test_nonlast_scope_is_unchanged(self):
        p, objects, reports, _ = fixture(supplied=False, last=False)
        self.assertTrue(any(c['name'] == 'hidden' and c['state'] == 'missing'
                            for c in reports[0]['checks']), reports[0])
        self.assertFalse(any(c.get('kind') == 'appended' for c in reports[0]['checks']))
        self.assertEqual(check_boundaries(p, reports, objects=objects, all_units=True)[1], 1)

    def test_without_last_object_record_remains_uncovered(self):
        p, objects, reports, records = fixture(name='_DYNAMIC', size=0, supplied=False, linker=True)
        objects.pop(records[-1])
        joint, code = check_boundaries(p, reports[:-1], objects=objects, all_units=True)
        self.assertEqual(code, 1, joint)
        self.assertFalse(joint['appended_symbols'])
        self.assertTrue(any(c.get('index') == records[-1] for c in joint['coverage']))
        self.assertNotIn('_DYNAMIC', joint['linker_made']['names'])

    def test_reports_alone_cannot_settle_appended_symbols(self):
        p, _, reports, _ = fixture(name='_DYNAMIC', size=0, supplied=False, linker=True)
        joint, code = check_boundaries(p, reports)
        self.assertEqual(code, 1, joint)
        self.assertEqual(joint['appended_symbols'][0]['state'], 'open')

    def test_unlocated_contribution_cannot_prove_symbol_is_outside(self):
        p, objects, _, records = fixture(supplied=False)
        o = Writer(1)
        o.symbol('1.cpp', binding=0, kind=4, section=0xfff1)
        ot = o.section('.text', b'\xc3', flags=6)
        o.symbol('f1', 0, 1, binding=0, section=ot)
        o.section('.data', bytes(4), flags=3)
        objects[records[-1]] = ELF(o.build())
        report, code = compare_unit(p, objects[records[-1]], file_record=records[-1])
        self.assertEqual(code, 1, report)
        self.assertTrue(any(c['name'] == 'hidden' and c['state'] == 'missing' for c in report['checks']))
        self.assertFalse(any(c.get('kind') == 'appended' for c in report['checks']))
