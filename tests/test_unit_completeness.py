"""Coverage of kept headers and complete input data contributions."""
import unittest

from match import ELF
from match.ownership import check_boundaries
from match.unit import compare_unit
from match_fixtures import Writer, u32
from test_boundaries import fixture


def spaced_data(*, hole=True, tail=b'', object_tail=b'', align=4, base=0x4000,
                kind=1, bindings=(0, 0), section='.data'):
    p, o = Writer(2), Writer(1)
    for w in (p, o):
        w.symbol('u.cpp', kind=4, binding=0, section=0xfff1)
    for w, address in ((p, 0x1000), (o, 0)):
        text = w.section('.text', b'\xc3', flags=6, address=address)
        w.symbol('f', address, 1, binding=0, section=text)
    pd = p.section(section, u32(1)+(u32(0xdeadbeef) if hole else b'')+u32(2)+tail,
                   flags=3, address=base, align=4)
    od = o.section(section, u32(1)+u32(2)+object_tail, flags=3, align=align)
    for w, sec, address, delta, binding in ((p, pd, base, 8 if hole else 4, bindings[0]),
                                          (o, od, 0, 4, bindings[1])):
        w.symbol('a', address, 4, binding=binding, kind=kind, section=sec)
        w.symbol('b', address+delta, 4, binding=binding, kind=kind, section=sec)
    return p, o


class UnitCompletenessTests(unittest.TestCase):
    def judge(self, p, o):
        return compare_unit(ELF(p.build()), ELF(o.build()), file_record=1)

    def test_kept_weak_function_and_vtable_without_any_definition_are_open(self):
        for data in (False, True):
            p, _, _, records = fixture(data=data, weak=True)
            _, _, objects, _ = fixture(data=data)
            reports = [compare_unit(p, o, file_record=records[f])[0] for f, o in objects.items()]
            r, code = check_boundaries(p, reports, all_units=True, objects={records[f]: o for f, o in objects.items()})
            self.assertEqual((r['state'], code), ('open', 1), r)
            self.assertEqual(r['weak_symbols'][0]['state'], 'open')
            self.assertEqual(r['weak_symbols'][0]['symbol']['name'], '_ZTV1W' if data else 'weak_function')
            r, code = check_boundaries(p, reports)
            self.assertEqual(code, 0)
            self.assertEqual(r['weak_symbols'][0]['state'], 'open end')

    def test_named_objects_must_keep_section_relative_spacing(self):
        r, code = self.judge(*spaced_data())
        self.assertEqual(code, 1, r)
        self.assertTrue(any(x['name'] == 'b' and x['state'] == 'different' and
                            'spacing' in x.get('reason', '') for x in r['checks']), r)

    def test_unnamed_bytes_inside_contribution_are_compared(self):
        p, o = spaced_data(hole=False, tail=u32(3), object_tail=u32(4))
        r, code = self.judge(p, o)
        self.assertEqual(code, 1, r)
        self.assertTrue(any(x.get('extent') == 'whole contribution' and x['state'] == 'different'
                            for x in r['checks']), r)

    def test_program_tail_beyond_last_contribution_is_joint_evidence(self):
        for tail in (u32(9), b'\0'*4):
            p, o = spaced_data(hole=False, tail=tail)
            r, code = self.judge(p, o)
            self.assertEqual(code, 0, r)
            self.assertEqual(check_boundaries(ELF(p.build()), [r])[1], 0)
            joint, code = check_boundaries(ELF(p.build()), [r], all_units=True, objects={1: ELF(o.build())})
            self.assertEqual(code, 1, joint)
            self.assertTrue(any(x.get('start') == 0x4008 and x['state'] == 'open'
                                for x in joint['contributions']), joint)

    def test_binding_is_compared_for_functions_and_objects(self):
        for kind in (1, 2):
            for bindings in ((1, 2), (2, 1), (0, 1), (1, 0)):
                p, o = spaced_data(hole=False, bindings=bindings if kind == 1 else (0, 0))
                if kind == 2:
                    # Test one function's binding independently of data ownership.
                    for w, binding in ((p, bindings[0]), (o, bindings[1])):
                        w.symbols = [(n, v, z, binding if n == 'f' else b, k, s)
                                     for n, v, z, b, k, s in w.symbols]
                r, code = self.judge(p, o)
                self.assertEqual(code, 1, r)
                self.assertTrue(any(x['state'] == 'different' and 'binding' in x.get('reason', '')
                                    for x in r['checks']), r)

    def test_contribution_base_alignment_is_checked_at_nonzero_symbol_offset(self):
        p, o = spaced_data(hole=False, align=16, base=0x4004)
        for w in (p, o):
            sec = w.sections[2]
            sec['data'] = b'\0'*12+sec['data']; sec['size'] += 12
            w.symbols = [(n, v+12 if n in ('a', 'b') else v, z, b, k, s)
                         for n, v, z, b, k, s in w.symbols]
        r, code = self.judge(p, o)
        self.assertEqual(code, 1, r)
        self.assertTrue(any(x.get('reason') == 'contribution base disproves section alignment'
                            for x in r['checks']), r)

    def test_data_variants_and_bss_keep_relative_spacing(self):
        for section in ('.data.extra', '.rodata.extra', '.bss', '.ctors', '.dtors', '.init_array', '.fini_array'):
            p, o = spaced_data(section=section)
            if section == '.bss':
                for w in (p, o):
                    w.sections[2]['kind'] = 8
            elif section.startswith('.rodata'):
                for w in (p, o):
                    w.sections[2]['flags'] = 2
            r, code = self.judge(p, o)
            self.assertEqual(code, 1, r)
            self.assertTrue(any(x['name'] == 'b' and 'spacing' in x.get('reason', '')
                                for x in r['checks']), r)

    def test_unnamed_constructor_list_disagreeing_bases_are_different(self):
        p, o = Writer(2), Writer(1)
        for w, base in ((p, 0x1000), (o, 0)):
            w.symbol('u.cpp', kind=4, binding=0, section=0xfff1)
            text = w.section('.text', b'\xc3\xc3', flags=6, address=base)
            f = w.symbol('f', base, 1, binding=0, section=text)
            g = w.symbol('g', base+1, 1, binding=0, section=text)
        p.section('.init_array', u32(0x1001)+u32(0x1000), flags=3, address=0x4000, align=4)
        array = o.section('.init_array', u32(0)*2, flags=3, align=4)
        o.relocation(array, [(0, f, 1), (4, g, 1)])
        r, code = self.judge(p, o)
        self.assertEqual(code, 1, r)
        self.assertTrue(any(x['state'] == 'different' and 'bases disagree' in x.get('reason', '')
                            for x in r['checks']), r)

    def test_tls_on_either_side_is_explicitly_unverified(self):
        for side in (0, 1):
            p, o = spaced_data(hole=False)
            w = (p, o)[side]
            w.symbols = [(n, v, z, b, 6 if n in ('a', 'b') else k, s)
                         for n, v, z, b, k, s in w.symbols]
            r, code = self.judge(p, o)
            self.assertEqual(code, 1, r)
            self.assertTrue(any(x['state'] == 'unverified' and 'thread-local' in x.get('reason', '')
                                for x in r['checks']), r)
        for section in ('.tdata', '.tbss.extra'):
            r, code = self.judge(*spaced_data(hole=False, section=section))
            self.assertEqual(code, 1, r)
            self.assertTrue(any('thread-local' in x.get('reason', '') for x in r['checks']), r)
