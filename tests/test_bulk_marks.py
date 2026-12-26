from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer
from recon import build, bulk_marks
from recon.config import ReconError


TEXT = """#line 1 "A/Kit.cpp"
struct Kit { Kit(); int get() const { return m; } int m; };
Kit::Kit()
    : m(0)
{
}
#define BODY(x) int x() { return 1; }
int free(int a,
         int b) { if (a) { return b; } return "}{"[0]; }
"""


class Marks(unittest.TestCase):
    def test_a_body_is_found_by_every_line_of_its_header(self):
        found = bulk_marks.bodies(TEXT)
        self.assertEqual([(a, b) for a, b, _ in found], [(2, 2), (3, 5), (8, 9)])
        self.assertTrue(all(TEXT[at] == '{' for *_, at in found))

    def test_marks_keep_every_line_and_can_be_removed(self):
        labels = {at: '/* RECON: different 9:1 9:2 9:3 and 2 more */' for *_, at in bulk_marks.bodies(TEXT)}
        marked = bulk_marks.annotate(TEXT, labels, '9:5', ['9:8 A::run'])
        self.assertEqual([len(x) <= len(y) for x, y in zip(TEXT.split('\n'), marked.split('\n'))].count(False), 0)
        self.assertEqual(marked.count('\n'), TEXT.count('\n')+1)
        self.assertTrue(marked.startswith('/* RECON: partial 9:5 */ #line 1'))
        self.assertEqual(bulk_marks.strip(marked), TEXT)
        with self.assertRaises(ReconError):
            bulk_marks.annotate(marked, {})

    def test_only_a_body_whose_every_original_is_exact_has_no_mark(self):
        label = bulk_marks._label
        self.assertIsNone(label({'9:1': 'exact', '9:2': 'exact'}))
        self.assertEqual(label({}), '/* RECON: unverified */')
        self.assertEqual(label({'9:1': 'exact', '9:10': 'different', '9:9': 'different'}), '/* RECON: different 9:9 9:10 */')
        self.assertEqual(label({'9:1': 'exact', '': 'unverified'}), '/* RECON: unverified */')
        self.assertEqual(label({f'9:{n}': 'unverified' for n in range(1, 7)}), '/* RECON: unverified 9:1 9:2 9:3 and 3 more */')

    def test_line_tables_number_their_files_from_one(self):
        table = bytes(4+2+4+1+3)+bytes([1])+b'/checkout/src/A\0\0'+b'Kit.cpp\0\1\0\0'+b'../B/Kit.h\0\1\0\0'+b'\0'
        self.assertEqual(bulk_marks._files(table, 0), {1: '/checkout/src/A/Kit.cpp', 2: '/checkout/src/B/Kit.h'})


class Places(unittest.TestCase):
    """The compiler saw a unit under the file name of its record. Its marks belong to the corpus file."""

    def test_a_position_in_the_record_path_marks_the_corpus_file_of_the_unit(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        program = Writer(2)
        code = program.section('.text', bytes(6), flags=6, address=0x1000)
        program.symbol('unit.cpp', binding=0, kind=4, section=0xfff1)
        for n, name in enumerate('fgh'):
            program.symbol(name, 0x1000+2*n, 2, section=code)
        (root/'program').write_bytes(program.build())
        ids = {s.name: build.record_key(s) for s in ELF.read(root/'program').symtab if s.kind == 2}
        units = dict(a=dict(name='console/G/ModuleTool.cpp', path='src/G/ModuleTool.cpp', seed='90054001'),
                     b=dict(name='src/G/SupplyDepot.cpp', path='src/G/supplydepot.cpp'))
        names = ['console/G/ModuleTool.cpp', 'src/G/SupplyDepot.cpp', 'src/G/Shared.h', 'src/G/ModuleTool.cpp']
        for name in names:
            (root/'tree'/name).parent.mkdir(parents=True, exist_ok=True)
            (root/'tree'/name).write_text('\nint f()\n{\n    return 1;\n}\n')
        found = dict(a={'f': ('G/ModuleTool.cpp', 3)},
                     b={'g': ('/checkout/src/G/supplydepot.cpp', 3), 'h': ('/checkout/src/G/Shared.h', 3)})
        for key in units:
            obj = Writer(1)
            obj.symbol(key, binding=0, kind=4, section=0xfff1)
            (root/key).mkdir()
            (root/key/'unit.o').write_bytes(obj.build())
        snapshot = SimpleNamespace(
            corpus=SimpleNamespace(root=root/'tree', config=SimpleNamespace(original=lambda name: root/'program')),
            units=units, scores=dict(a=[['f', 0x1000, 2, 'different', 50]],
                                     b=[['g', 0x1002, 2, 'different', 50], ['h', 0x1004, 2, 'unverified', 100]]))
        builds = {key: dict(status='ok', folder=root/key) for key in units}
        with (patch.object(bulk_marks, '_debug', return_value=builds),
              patch.object(bulk_marks, 'positions', lambda image: found[image.symtab[1].name])):
            marks = bulk_marks.source(snapshot, list(units), names)
        self.assertEqual({name: list(rows.values()) for name, rows in marks.items()}, {
            'console/G/ModuleTool.cpp': [f'/* RECON: different {ids["f"]} */'],
            'src/G/SupplyDepot.cpp': [f'/* RECON: different {ids["g"]} */'],
            'src/G/Shared.h': [f'/* RECON: unverified {ids["h"]} */'],
            'src/G/ModuleTool.cpp': ['/* RECON: unverified */']})


class Placeholders(unittest.TestCase):
    TEXT = ('struct Kit { int f(); /* RECON: placeholder declaration */ public: void g(); };\n'
            'int Kit::f() { return 1; }\n'
            'void Kit::g() /* RECON: placeholder */ { }\n')

    def test_an_installation_keeps_both_marks_and_adds_none_to_a_placeholder(self):
        self.assertEqual(bulk_marks.strip(self.TEXT), self.TEXT)
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        (root/'src').mkdir()
        (root/'src/a.cpp').write_text(self.TEXT)
        snapshot = SimpleNamespace(corpus=SimpleNamespace(root=root, config=SimpleNamespace(original=lambda n: root)),
                                   units=dict(a=dict(name='src/a.cpp', path='src/a.cpp', record='9:1')),
                                   scores=dict(a=[['f', 1, 8, 'different', 90], ['g', 2, 8, 'different', 10]]))
        image = SimpleNamespace(symtab=[SimpleNamespace(name=n, kind=2, value=v, table=9, index=v)
                                        for n, v in (('f', 1), ('g', 2))])
        places = {'f': ('/checkout/src/a.cpp', 2), 'g': ('/checkout/src/a.cpp', 3)}
        with patch.object(bulk_marks.ELF, 'read', return_value=image), \
                patch.object(bulk_marks, 'positions', return_value=places), \
                patch.object(bulk_marks, '_debug', return_value=dict(a=dict(status='ok', folder=root))):
            marks = bulk_marks.source(snapshot, ['a'], ['src/a.cpp'])['src/a.cpp']
        marked = bulk_marks.annotate(self.TEXT, marks)
        self.assertEqual(marked.split('\n')[1:], ['int Kit::f() /* RECON: different 9:1 */ { return 1; }',
                                                  'void Kit::g() /* RECON: placeholder */ { }', ''])
        self.assertEqual(bulk_marks.strip(marked), self.TEXT)

    def test_a_function_with_a_placeholder_is_not_missing(self):
        from recon import bulk_install
        # The object defines the function of a placeholder, which the unit judge finds different.
        report = dict(state='incomplete', checks=[
            dict(check='functions', state='different', name='g', symbol=dict(table=9, index=2)),
            dict(check='functions', state='missing', name='h', symbol=dict(table=9, index=3))])
        measurement = SimpleNamespace(source=lambda *a: (report, None))
        with patch.object(bulk_install, '_measurement', measurement), patch.object(bulk_install.ELF, 'read'):
            rows = bulk_install._check(('unit.o', 1))['missing']
        self.assertEqual(bulk_marks.missing(rows), ['9:3 h'])


def _number(value, size):
    return (value & (1 << 8*size)-1).to_bytes(size, 'little')


def _uleb(value):
    out = bytearray()
    while True:
        out.append(value & 127 | (128 if value > 127 else 0))
        value >>= 7
        if not value:
            return bytes(out)


def _sleb(value):
    out = bytearray()
    while True:
        byte, value = value & 127, value >> 7
        if value == (-1 if byte & 64 else 0):
            return bytes(out+bytes([byte]))
        out.append(byte | 128)


def _table(*shapes):
    """One abbreviation table of (code, tag, [(attribute, form)])."""
    return b''.join(_uleb(code)+_uleb(tag)+b'\0'+b''.join(_uleb(a)+_uleb(f) for a, f in row)+b'\0\0'
                    for code, tag, row in shapes)+b'\0'


FIXED = [(0x03, 0x0e), (0x0b, 0x0b), (0x3e, 0x0c), (0x01, 0x05), (0x02, 0x06), (0x1c, 0x07), (0x11, 0x01),
         (0x49, 0x10), (0x49, 0x11), (0x49, 0x12), (0x49, 0x13), (0x49, 0x14)]
VARIABLE = [(0x03, 0x08), (0x02, 0x0a), (0x02, 0x03), (0x02, 0x04), (0x02, 0x09), (0x1c, 0x0d), (0x1c, 0x0f),
            (0x49, 0x15), (0x0b, 0x16)]
FIRST = _table((1, 0x11, [(0x03, 0x08), (0x10, 0x06)]), (2, 0x24, FIXED), (3, 0x34, VARIABLE),
               (4, 0x2e, [(0x03, 0x08), (0x3a, 0x0b), (0x3b, 0x05), (0x11, 0x01), (0x12, 0x01)]),
               (5, 0x2e, [(0x3a, 0x0b), (0x3b, 0x0b), (0x11, 0x01)]),
               (6, 0x2e, [(0x03, 0x0e), (0x3a, 0x0b), (0x3b, 0x0f), (0x3c, 0x0c)]),
               (7, 0x2e, [(0x31, 0x13), (0x11, 0x01)]), (8, 0x2e, [(0x47, 0x16), (0x11, 0x01)]),
               (9, 0x2e, [(0x03, 0x08), (0x11, 0x01)]), (200, 0x2e, [(0x3a, 0x0f), (0x3b, 0x0d), (0x11, 0x01)]),
               (10, 0x24, [(0x03, 0x20)]))
SECOND = _table((1, 0x11, [(0x10, 0x06)]), (2, 0x2e, [(0x3a, 0x0b), (0x3b, 0x0b), (0x11, 0x01)]),
                (3, 0x2e, [(0x3a, 0x0b), (0x3b, 0x05), (0x3c, 0x0c)]), (4, 0x2e, [(0x11, 0x01), (0x47, 0x12)]))
LINES = (bytes(4+2+4+1+3)+bytes([1])+b'/checkout/src/A\0\0'+b'Kit.cpp\0\1\0\0'+b'../B/Kit.h\0\1\0\0'+b'\0',
         bytes(4+2+4+1+3)+bytes([1])+b'/checkout/src/C\0\0'+b'Two.cpp\0\1\0\0'+b'\0')
FUNCTIONS = dict(f=0x00, g=0x10, g2=0x10, h=0x20, k=0x28, n=0x30, p=0x38, q=0x40, r=0x48, s=0x50, t=0x58, u=0x60,
                 v=0x68)


def debug_object(extra=b'', relocated=True):
    """An object with three compile units of DWARF 2, the first and the last with the same abbreviations."""
    obj = Writer(1)
    text = obj.section('.text', bytes(0x70), flags=6)
    base = obj.symbol('', binding=0, kind=3, section=text)
    symbols = {name: obj.symbol(name, value, 4, section=text) for name, value in FUNCTIONS.items()}
    info, moved, starts = bytearray(), [], []

    def put(*pieces):
        """Bytes, or (address, symbol) for a low address which a relocation moves."""
        for piece in pieces:
            if isinstance(piece, tuple):
                moved.append((len(info), piece[1], 1))
                piece = _number(piece[0], 4)
            info.extend(piece)

    def unit(table):
        starts.append(len(info))
        put(_number(0, 4), _number(2, 2), _number(table, 4), b'\4')

    def end():
        put(b'\0')
        info[starts[-1]:starts[-1]+4] = _number(len(info)-starts[-1]-4, 4)

    unit(0)
    put(_uleb(1), b'a.cpp\0', _number(0, 4))
    # One entry with every form of a fixed size, one with every other form which the reader knows.
    put(_uleb(2), *(_number(n+1, size) for n, size in enumerate((4, 1, 1, 2, 4, 8, 4, 4, 1, 2, 4, 8))))
    put(_uleb(3), b'v\0', b'\2ab', _number(1, 2), b'x', _number(0, 4), _uleb(3), b'xyz', _sleb(-2), _uleb(1000),
        _uleb(5), _uleb(0x0b), b'\7')
    put(_uleb(4), b'f\0', b'\1', _number(7, 2), (0, base), _number(4, 4))
    put(_uleb(5), b'\2\x09', (0x10, base))
    # The first unit starts at 0, so its references are offsets in the section.
    declaration = len(info)
    put(_uleb(6), _number(0, 4), b'\1', _uleb(300), b'\1')
    # h has the declaration as its origin and k as its specification, n has no line and q no relocation.
    put(_uleb(7), _number(declaration, 4), (0, symbols['h']))
    put(_uleb(8), _uleb(0x13), _number(declaration, 4), (0x28, base))
    put(_uleb(9), b'n\0', (0x30, base))
    put(_uleb(200), _uleb(2), _sleb(70), (0x38, base))
    put(_uleb(5), b'\1\x0c', _number(0x40, 4), extra)
    end()
    unit(len(FIRST))
    put(_uleb(1), _number(len(LINES[0]), 4), _uleb(2), b'\1\5', (0x48, base))
    # The other two units start past 0, so their references count from the start of the unit: v has a
    # declaration of the second unit as its specification, u one of the third as its origin.
    declaration = len(info)-starts[-1]
    put(_uleb(3), b'\1', _number(600, 2), b'\1', _uleb(4), (0x68, base), _number(declaration, 2))
    end()
    unit(0)
    put(_uleb(1), b'c.cpp\0', _number(0, 4), _uleb(5), b'\1\x0b', (0x50, base))
    declaration = len(info)-starts[-1]
    put(_uleb(6), _number(0, 4), b'\2', _uleb(400), b'\1', _uleb(7), _number(declaration, 4), (0x60, base))
    end()
    section = obj.section('.debug_info', bytes(info), flags=0)
    obj.section('.debug_abbrev', FIRST+SECOND, flags=0)
    obj.section('.debug_line', b''.join(LINES), flags=0)
    if relocated:
        obj.relocation(section, moved)
    return obj.build()


class Positions(unittest.TestCase):
    """Function positions from hand-made debug sections."""

    def positions(self, data):
        folder = Path(self.enterContext(tempfile.TemporaryDirectory()))
        (folder/'unit.o').write_bytes(data)
        return bulk_marks.positions(ELF.read(folder/'unit.o'))

    def test_every_function_with_a_line_is_located_in_each_compile_unit(self):
        kit, header, two = ('/checkout/src/A/Kit.cpp',), ('/checkout/src/B/Kit.h',), ('/checkout/src/C/Two.cpp',)
        self.assertEqual(self.positions(debug_object()), {
            'f': kit+(7,), 'g': header+(9,), 'g2': header+(9,), 'h': kit+(300,), 'k': kit+(300,), 'p': header+(70,),
            'r': two+(5,), 's': kit+(11,), 'u': header+(400,), 'v': two+(600,)})

    def test_a_function_is_found_only_at_the_address_its_relocation_gives(self):
        self.assertEqual(self.positions(debug_object(relocated=False)), {})

    def test_an_object_without_debug_information_has_no_positions(self):
        obj = Writer(1)
        obj.symbol('f', 0, 1, section=obj.section('.text', b'\xc3', flags=6))
        self.assertEqual(self.positions(obj.build()), {})

    def test_an_entry_with_an_unknown_form_is_unusable(self):
        # Every object above has the shape with this form. No entry of those uses it.
        with self.assertRaises(bulk_marks.Unusable) as raised:
            self.positions(debug_object(_uleb(10)+b'x'))
        self.assertEqual(str(raised.exception), 'debug information: unsupported form')


if __name__ == '__main__':
    unittest.main()
