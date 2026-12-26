"""Weighted alignment distinguishes code generation changes without claiming a match."""
import unittest

from recon.auto_instruction_score import align, LIMIT


def row(text, raw, offset=0, **extra):
    mnemonic, _, operands = text.partition(' ')
    return dict(mnemonic=mnemonic, operands=operands, bytes=raw, offset=offset, **extra)


class Instructions(unittest.TestCase):
    def test_alignment_preserves_long_tail_and_accounts_for_insertions_and_deletions(self):
        target = [row('push %ebp', '55'), row('mov %esp,%ebp', '89 e5', 1), row('pop %ebp', '5d', 3)]
        actual = [target[0], row('nop', '90', 1), dict(target[1], offset=2), dict(target[2], offset=4)]
        self.assertEqual(align(target, actual).counts, {'extra': 1})
        self.assertEqual(align(actual, target).counts, {'missing': 1})
        self.assertEqual(align(target, target).score, 1000)
        self.assertIn('+1 nop', align(target, actual).text)

    def test_order_and_registers_are_less_costly_than_changed_operations(self):
        a, b = row('push %eax', '50'), row('push %ecx', '51', 1)
        order = align([a, b], [dict(b, offset=0), dict(a, offset=1)])
        self.assertEqual(order.counts, {'order': 1})
        self.assertEqual(align([a], [b]).counts, {'register': 1})
        self.assertGreater(order.score, align([a, b], [row('pop %eax', '58'), b]).score)

    def test_specific_operand_categories(self):
        for kind, a, b in (
                ('stack', 'sub $0x20,%esp', 'subl $0x24, %esp'),
                ('stack', 'mov -0xc(%ebp),%eax', 'movl -0x4(%ebp),%eax'),
                ('displacement', 'mov 0x4(%eax),%ecx', 'movl (%eax),%ecx'),
                ('constant', 'mov $0x1,%eax', 'movl $0x2,%eax'),
                ('opcode', 'movb $0x1,(%eax)', 'movl $0x1,(%eax)'),
                ('operands', 'mov %eax,(%ecx)', 'mov (%ecx),%eax'),
                ('branch', 'jne L0001', 'je L0001'),
                ('call', 'call *0x18(%edx)', 'calll *0x1c(%edx)')):
            with self.subTest(kind=kind, a=a):
                advice = align([row(a, '11')], [row(b, '22')])
                self.assertEqual(advice.counts, {kind: 1})
                self.assertIn(' -> ', advice.text)

    def test_renumbered_edges_and_shifted_calls_are_resolved_by_identity(self):
        before = [row('je L0007', '74 05'), row('call _Z4workv@plt', 'e8 a0 00 00 00', 2),
                  row('ret', 'c3', 7)]
        after = [row('jz L0008', '74 06'), row('nop', '90', 2),
                 row('calll _Z4workv', 'e8 fc ff ff ff', 3), row('retl', 'c3', 8)]
        self.assertEqual(align(before, after).counts, {'extra': 1})
        after[0]['operands'] = 'L0003'
        self.assertEqual(align(before, after).counts['branch'], 1)
        for dest in ('?', '_Z5otherv'):
            after[2]['operands'] = dest
            self.assertEqual(align(before, after).counts['call'], 1)

    def test_instruction_text_is_short_and_does_not_repeat_embedded_strings(self):
        a = row('mov $0x8910,%eax', 'b8 10 89 00 00', inferred=['inferred string: "private"'])
        b = row('movl $0x0,%eax', 'b8 00 00 00 00', inferred=['R_386_32: IID_Class'])
        advice = align([a], [b])
        self.assertIn('IID_Class', advice.text)
        self.assertNotIn('private', advice.text)
        self.assertEqual(advice.counts, {'reference': 1})
        self.assertLess(len(align([row('call '+'A'*2000, 'e8')], [b]).text), 400)
        self.assertIsNone(align([], [a]))
        self.assertIsNone(align([a]*(LIMIT+1), [b]))
        self.assertIsNone(align([a]*LIMIT, [b]*LIMIT))
