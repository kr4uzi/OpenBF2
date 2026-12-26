"""A reply leaves each stub of the context step as it is and before its function, and never puts the mark of a stub
before a body which is not one."""
import unittest

from recon import bulk_context, bulk_marks, bulk_rules
import test_bulk_rules as t


class Stubs(unittest.TestCase):
    STUB = t.Stubs.STUB
    MARK = ' /* RECON: stub 33:1 */ '
    judge = t.Judge.judge

    def setUp(self):
        t.Stubs.setUp(self)

    def refusal(self, *rows):
        return bulk_rules.added(self.snapshot, {'A/Kit.cpp': list(rows)}, ['u'])

    def test_a_stub_mark_moved_within_one_block_onto_a_real_body_is_refused(self):
        self.assertIn(self.MARK, self.STUB)
        old = self.STUB+'\nint Kit::put(int a)\n{\n'
        new = self.STUB.replace(self.MARK, ' ')+'\nint Kit::put(int a)'+self.MARK+'{\n'
        text = self.text.replace(old, new)
        # The installation would leave the real body without a mark of its own, as if it were exact.
        brace = text.index('{', text.index('int Kit::put(int a)'))
        self.assertTrue(bulk_marks._STUB.search(text, max(0, brace-60), brace))
        self.assertEqual(bulk_context.remove(text)[0], text)
        rows = [t.change(old, new)]
        refusal = 'rule: a stub of the context step is written, moved or changed at A/Kit.cpp:8'
        self.assertEqual(self.refusal(*rows), refusal)
        (good, detail), compiled = self.judge({'A/Kit.cpp': rows}, list(self.scored), self.objects)
        self.assertEqual((good, detail, compiled), (False, refusal, False))

    def test_a_stub_mark_rewritten_in_place_is_refused(self):
        rows = [t.change(self.STUB+'\n', self.STUB.replace('33:1', '33:999')+'\n')]
        self.assertEqual(self.refusal(*rows), 'rule: a mark of the stage at A/Kit.cpp:7; a stub of the context step is '
                                              'written, moved or changed at A/Kit.cpp:7')

    def test_a_stub_which_the_reply_moves_or_removes_is_refused(self):
        spare = 'int Kit::spare()\n'
        for rows in ([t.change(self.STUB+'\n', ''), t.change(spare, self.STUB+'\n'+spare)],
                     [t.change(self.STUB+'\nint Kit::put', '\nint Kit::put')]):
            with self.subTest(rows=rows):
                self.assertTrue(self.refusal(*rows).startswith('rule: '), self.refusal(*rows))
                self.assertIn('a stub of the context step is written, moved or changed', self.refusal(*rows))

    def test_the_function_after_a_stub_may_change(self):
        rows = [t.change(self.STUB+'\nint Kit::put(int a)\n{\n    m = a;\n',
                         self.STUB+'\nint Kit::put(unsigned a)\n{\n    m = (int)a;\n')]
        self.assertEqual(self.refusal(*rows), '')


if __name__ == '__main__':
    unittest.main()
