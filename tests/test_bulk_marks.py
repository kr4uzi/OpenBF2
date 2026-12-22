import unittest

from recon import bulk_marks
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


if __name__ == '__main__':
    unittest.main()
