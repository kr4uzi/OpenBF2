"""An exact .dtors sentinel can establish a local one-past pointer in startup data."""
import unittest

from match import ELF
from match.function import Judge
from match.unit import run_unit
from match_fixtures import Writer, u32


def startup(*, dynamic=None):
    linked, source = Writer(2), Writer(1)
    for image in linked, source:
        image.symbol('crtstuff.c', binding=0, kind=4, section=0xfff1)
        data = image.section('.data', u32(0)+u32(0x4004 if image is linked else 4),
                             flags=3, address=0x3000 if image is linked else 0, align=4)
        dtors = image.section('.dtors', u32(-1)+(u32(0) if image is linked else b''),
                              flags=3, address=0x4000 if image is linked else 0, align=4)
        image.symbol('__DTOR_LIST__', 0x4000 if image is linked else 0, binding=0, kind=1, section=dtors)
        image.symbol('p.0', 0x3004 if image is linked else 4, binding=0, kind=1, section=data)
    linked.symbol('crtstuff.c', binding=0, kind=4, section=0xfff1)
    linked.symbol('__DTOR_END__', 0x4004, binding=0, kind=1, section=dtors)
    section = source.symbol('', binding=0, kind=3, section=dtors)
    source.relocation(data, [(4, section, 1)])
    if dynamic is not None:
        linked.relocation(data, [(dynamic, 0, 8)])
    return ELF(linked.build()), ELF(source.build())


def data_row(p, o):
    _, report, _ = run_unit(p, o, 1)
    return next(row for row in report['checks']
                if row['check'] == 'data' and row['name'] == '.data' and row.get('extent'))


def change(image, section, offset, value):
    pos = image.section(section).offset+offset
    image.data = image.data[:pos]+u32(value)+image.data[pos+4:]


class StartupSectionEnd(unittest.TestCase):
    def test_exact_paired_contribution_only(self):
        p, o = startup()
        row = data_row(p, o)
        self.assertEqual(row['state'], 'exact', row)
        self.assertEqual(row['section_end']['anchor'], '__DTOR_LIST__')
        self.assertEqual(row['section_end']['target'], '__DTOR_END__')
        self.assertEqual(row['section_end']['offset'], 4)
        # Bare function comparisons have no authority to establish this mapping.
        judge = Judge(p, o, 1)
        judge.candidate_function, judge.fields = None, 0
        field = judge.field(o.relocations[1][0], 1, u32(0x4004), 0x3004, ((1, 0),), 0)
        self.assertNotEqual(field['state'], 'equal')

    def test_wrong_bytes_addend_or_original_pointer(self):
        for linked, section, offset, word in (
                (True, 2, 0, 1), (False, 2, 0, 1), (True, 2, 4, 1),
                (True, 1, 4, 0x4000), (True, 1, 4, 0x4008), (False, 1, 4, 8),
                (True, 1, 0, 7)):
            p, o = startup()
            change(p if linked else o, section, offset, word)
            with self.subTest(linked=linked, section=section, offset=offset, word=word):
                self.assertNotEqual(data_row(p, o)['state'], 'exact')

    def test_overlapping_dynamic_writes_disqualify_each_word(self):
        for address in (0x3003, 0x4000, 0x4006):
            with self.subTest(address=address):
                self.assertNotEqual(data_row(*startup(dynamic=address))['state'], 'exact')

    def test_unproven_end_scope_marker_or_pointer_rejected(self):
        for problem in ('foreign', 'same', 'misplaced', 'missing', 'candidate', 'hidden', 'pointer',
                        'weak', 'alias', 'other-section', 'overlap', 'relocated', 'pc-relative',
                        'duplicate', 'other-use', 'section-symbol', 'unnamed', 'outside'):
            p, o = startup()
            first, pointer, last = p.symtab[2], p.symtab[3], p.symtab[5]
            if problem == 'foreign':
                first.scope = last.scope
            elif problem == 'same':
                last.scope = first.scope
            elif problem == 'misplaced':
                last.value += 4
            elif problem == 'missing':
                last.name = 'unrelated'
            elif problem == 'candidate':
                o.symtab[2].name = 'other'
            elif problem == 'hidden':
                first.visibility = 2
            elif problem == 'pointer':
                pointer.visibility = 2
            elif problem == 'weak':
                last.binding = 2
            elif problem == 'alias':
                p.symtab.append(type(last)('alias', last.value, 0, 0, 1, 2, last.table, 11))
            elif problem == 'other-section':
                p.section(2).name = o.section(2).name = '.ctors'
            elif problem == 'overlap':
                p.sections.append(type(p.section(2))('.alias', 1, 3, 0x4005, 0, 1, 0, 0, 1, 0))
            elif problem == 'relocated':
                o.relocations[2] = [type(o.relocations[1][0])(0, 1, o.symtab[4])]
            elif problem == 'duplicate':
                p.symtab.append(type(first)(first.name, 0x4008, 0, 0, 1, 2, first.table, 11))
            elif problem == 'other-use':
                o.relocations[1].insert(0, type(o.relocations[1][0])(0, 1, o.symtab[4]))
                change(p, 1, 0, 0x4000)
            elif problem == 'section-symbol':
                o.symtab[4].value = 4
                change(o, 1, 4, 0)
            elif problem == 'unnamed':
                pointer.name = o.symtab[3].name = ''
                anchor = o.symtab[2]
                o.symtab.append(type(anchor)('base', 0, 0, 0, 1, 1, anchor.table, 11, anchor.file, anchor.scope))
                p.symtab.append(type(first)('base', 0x3000, 0, 0, 1, 1, first.table, 11, first.file, first.scope))
            elif problem == 'outside':
                o.symtab.append(type(first)('alias', 4, 0, 0, 1, 2, o.symtab[2].table, 11))
            else:
                o.relocations[1][0].kind = 2
                change(p, 1, 4, 0x4004-0x3004-4)
                change(o, 1, 4, 0)
            with self.subTest(problem=problem):
                self.assertNotEqual(data_row(p, o)['state'], 'exact')
