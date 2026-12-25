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


if __name__ == '__main__':
    unittest.main()
