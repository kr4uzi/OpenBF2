"""Offline ELF fixtures for the worker gate. No toolchain settings are inferred."""
import unittest

from match import ELF
from match.unit import run_unit
from match_fixtures import Writer, u32
from test_match_unit import fixture
from test_match_unit_data import data_pair
from recon.assessment import assess, regressions, resolve
from recon.config import ReconError


def key(symbol):
    return f'{symbol.table}:{symbol.index}'


def measure(program, obj, name='f'):
    target, = program.functions[name]
    return assess(program, obj, key(program.file_record(1)), key(target), name)


def call_pair(*, immediate=7, callee='first', relocation=2, binding=0, file='unit.cpp'):
    p, o = Writer(2), Writer(1)
    p.symbol('unit.cpp', binding=0, kind=4, section=0xfff1)
    o.symbol(file, binding=0, kind=4, section=0xfff1)
    old = b'\xb8'+u32(7)+b'\xe8'+u32(2)+b'\xc3'
    new = b'\xb8'+u32(immediate)+b'\xe8'+u32(-4)+b'\xc3'
    p.section('.text', old+b'\xc3'*3, flags=6, address=0x1000)
    o.section('.text', new, flags=6)
    p.symbol('f', 0x1000, len(old), binding=0)
    p.symbol('missing', 0x100b, 1, binding=0)
    p.symbol('other.cpp', binding=0, kind=4, section=0xfff1)
    p.symbol('first', 0x100c, 1)
    p.symbol('second', 0x100d, 1)
    o.symbol('f', 0, len(new), binding=binding)
    o.relocation(1, [(6, o.symbol(callee, section=0), relocation)])
    return ELF(p.build()), ELF(o.build())


def order_pair(*sections):
    p, o = Writer(2), Writer(1)
    for w, base in ((p, 0x1000), (o, 0)):
        w.symbol('unit.cpp', binding=0, kind=4, section=0xfff1)
        w.section('.text', b'\xc3', flags=6, address=base)
        w.symbol('f', base, 1, binding=0)
    section = p.section('.rodata', u32(1)*2, address=0x2000)
    for i, name in enumerate(('first', 'last')):
        p.symbol(name, 0x2000+4*i, 4, binding=0, kind=1, section=section)
    for label, names in sections:
        section = o.section(label, u32(1)*len(names)) if label else 0xfff2
        for i, name in enumerate(names):
            binding = 0 if name in ('first', 'last') else 2
            o.symbol(name, 4*i if label else 4, 4, binding=binding, kind=1, section=section)
    return ELF(p.build()), ELF(o.build())


class AssessmentTests(unittest.TestCase):
    def test_unpaired_data_order_does_not_become_a_verified_fact(self):
        empty = measure(*order_pair())
        for label, objects in (('.gnu.linkonce.r._ZTV1A', ('_ZTV1A',)),
                               ('.extra', ('other', 'another')), (None, ('other',))):
            with self.subTest(label=label):
                p, o = order_pair((label, objects))
                report = run_unit(p, o, 1)[1]
                name = label or 'COMMON'
                self.assertIn(dict(check='order', name=name, state='exact'), report['checks'])
                result = measure(p, o)
                self.assertEqual((result['state'], result['unit_state']), ('exact', 'incomplete'))
                self.assertNotIn('checks order {"name": "'+name+'"}', result['facts'])
                self.assertFalse(regressions(result, empty))
                for group in ('functions', 'headers'):
                    self.assertIn('checks order {"name": "'+group+'"}', result['facts'])

    def test_paired_data_order_remains_protected(self):
        def result(*names):
            return measure(*order_pair(('.data', names)))

        fact = 'checks order {"name": ".data"}'
        unpaired = result('other')
        for names in (('first',), ('first', 'other'), ('first', 'last')):
            with self.subTest(names=names):
                before = result(*names)
                self.assertIn(fact, before['facts'])
                self.assertIn(fact, regressions(before, unpaired))
        self.assertIn(fact, regressions(result('first', 'last'), result('last', 'first')))

    def test_ambiguous_order_labels_keep_every_row(self):
        for first, second, label in (('.same', '.same', '.same'), ('data/a', 'data/b', 'data<path>'),
                                     (None, 'COMMON', 'COMMON')):
            with self.subTest(label=label):
                result = measure(*order_pair((first, ('other',)), (second, ('first',))))
                self.assertEqual(result['facts'].count('checks order {"name": "'+label+'"}'), 2)
        for label in ('functions', 'headers'):
            result = measure(*order_pair((label, ('other',))))
            self.assertEqual(result['facts'].count('checks order {"name": "'+label+'"}'), 2)

    def test_incomplete_unit_and_wrong_bytes_or_call_target(self):
        p, good = call_pair()
        exact = measure(p, good)
        self.assertEqual((exact['state'], exact['unit_state']), ('exact', 'incomplete'))
        immediate = measure(p, call_pair(immediate=8)[1])
        self.assertEqual(immediate['state'], 'different')
        self.assertIn('+0x1', immediate['diagnostics'])
        self.assertIn('original 07', immediate['diagnostics'])
        wrong = call_pair(callee='second')[1]
        self.assertEqual(wrong.bytes(1, 0, 11), good.bytes(1, 0, 11))
        changed = measure(p, wrong)
        self.assertEqual(changed['state'], 'different')
        self.assertIn('expected first, got second', changed['diagnostics'])
        self.assertFalse(regressions(changed, exact))
        self.assertTrue(regressions(exact, changed))

    def test_unsupported_relocation_and_invalid_unit(self):
        for kind in (3, 4, 9, 10, 17):
            result = measure(*call_pair(relocation=kind))
            self.assertEqual((result['state'], result['judge_state']), ('unverified', 'unsupported'))
            self.assertIn('unsupported', result['diagnostics'])
        wrong = measure(*call_pair(file='wrong.cpp'))
        self.assertEqual(wrong['unit_state'], 'unusable')
        self.assertTrue(regressions(wrong, measure(*call_pair())))

    def test_unresolved_bss_is_not_exact_at_100_percent(self):
        # An undefined name of program BSS is established by its name only inside its object.
        for addend, state in ((0, 'exact'), (8, 'unverified')):
            with self.subTest(addend=addend):
                p, o = Writer(2), Writer(1)
                for w, base in ((p, 0x1000), (o, 0)):
                    w.symbol('unit.cpp', binding=0, kind=4, section=0xfff1)
                    w.section('.text', b'\xa1'+u32(0x4000+addend if base else addend)+b'\xc3', flags=6, address=base)
                    w.symbol('f', base, 6, binding=0)
                data = p.section('.bss', kind=8, flags=3, address=0x4000, size=12)
                p.symbol('x', 0x4000, 4, kind=1, section=data)
                o.relocation(1, [(1, o.symbol('x', kind=1, section=0), 1)])
                result = measure(ELF(p.build()), ELF(o.build()))
                self.assertEqual((result['percentage'], result['state']), (100, state))
                if state != 'exact':
                    self.assertIn('uninitialised', result['diagnostics'])

    def test_only_definitions_using_a_provisional_location_are_blocked(self):
        p, o, _ = data_pair(bss=True)
        p, o = ELF(p.build()), ELF(o.build())
        result = measure(p, o, 'read')
        self.assertEqual((result['percentage'], result['state']), (100, 'unverified'))
        self.assertIn('neighbour', result['diagnostics'])
        self.assertEqual(measure(p, o, 'tail')['state'], 'exact')

    def test_pointer_to_provisional_bss_does_not_verify_a_function(self):
        for section, flags in (('.rodata', 2), ('.data', 3)):
            with self.subTest(section=section):
                p, o = Writer(2), Writer(1)
                for w, base, bss, pointer in ((p, 0x1000, 0x4000, 0x5000), (o, 0, 0, 0)):
                    w.symbol('a.cpp', kind=4, binding=0, section=0xfff1)
                    code = b'\xa1'+u32(bss)+b'\xc3\x90\x90\xa1'+u32(pointer)+b'\xc3'
                    w.section('.text', code, flags=6, address=base)
                    w.section('.bss', kind=8, size=8, flags=3, address=bss, align=4)
                    w.section(section, u32(bss), flags=flags, address=pointer, align=4)
                    w.symbol('read', base, 6, binding=0, section=1)
                    w.symbol('indirect', base+8, 6, binding=0, section=1)
                target = o.symbol('', kind=3, binding=0, section=2)
                pointer = o.symbol('', kind=3, binding=0, section=3)
                o.relocation(1, [(1, target, 1), (9, pointer, 1)])
                o.relocation(3, [(0, target, 1)])
                result = measure(ELF(p.build()), ELF(o.build()), 'indirect')
                self.assertEqual((result['percentage'], result['state']), (100, 'unverified'))
                self.assertIn('neighbour', result['diagnostics'])
                self.assertFalse(any(' function ' in fact for fact in result['facts']))

    def test_unambiguous_global_and_weak_emission(self):
        p, o, _ = fixture()
        p, o = ELF(p), ELF(o)
        for name in ('read_data', 'read_bss', 'inline_helper'):
            self.assertEqual(measure(p, o, name)['state'], 'exact')
        p, o, _ = fixture(foreign=True)
        with self.assertRaisesRegex(ReconError, 'owner'):
            measure(ELF(p), ELF(o), 'inline_helper')

    def test_wrong_binding_and_ambiguous_ownership_are_refused(self):
        self.assertEqual(measure(*call_pair(binding=1))['state'], 'unverified')
        p = Writer(2)
        p.section('.text', b'\xc3', flags=6, address=0x1000)
        for name in ('a.cpp', 'b.cpp'):
            p.symbol(name, binding=0, kind=4, section=0xfff1)
        p.symbol('f', 0x1000, 1)
        image = ELF(p.build())
        with self.assertRaisesRegex(ReconError, 'ambiguous'):
            resolve(image, key(image.file_record(1)), key(image.function('f')))
        p.kind = 3
        with self.assertRaisesRegex(ReconError, 'non-PIC'):
            resolve(ELF(p.build()), key(image.file_record(1)), key(image.function('f')))

    def test_incomplete_unit_preserves_verified_data_layout_and_identities(self):
        def result(change):
            p, o, _ = fixture(change=change)
            return measure(ELF(p), ELF(o), 'begin')
        before = result('function')
        self.assertEqual(before['unit_state'], 'incomplete')
        self.assertFalse(regressions(before, result('')))
        for change, lost in [('header', 'function'), ('table', 'data'), ('data', 'data'),
                             ('swapped_functions', 'order'), ('swapped_data', 'order'),
                             ('removed_static', 'startup'), ('bss_size', 'bss'), ('string', 'rodata')]:
            with self.subTest(change=change):
                after = result(change)
                self.assertEqual(after['state'], 'exact')
                self.assertTrue(any(lost in fact for fact in regressions(before, after)))

    def test_exact_section_extension_preserves_previous_proofs(self):
        p = Writer(2)
        p.section('.text', b'\xc3\xc3', flags=6, address=0x1000)
        p.symbol('unit.cpp', binding=0, kind=4, section=0xfff1)
        p.symbol('f', 0x1000, 1, binding=0)
        p.symbol('g', 0x1001, 1, binding=0)
        image = ELF(p.build())
        def result(names):
            o = Writer(1)
            o.symbol('unit.cpp', binding=0, kind=4, section=0xfff1)
            o.section('.text', b'\xc3'*len(names), flags=6)
            for offset, name in enumerate(names):
                o.symbol(name, offset, 1, binding=0)
            return measure(image, ELF(o.build()))
        before, after = result('g'), result('fg')
        self.assertEqual((before['state'], after['state']), ('unverified', 'exact'))
        self.assertFalse(regressions(before, after))
        self.assertTrue(regressions(after, before))
