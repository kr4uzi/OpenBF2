"""Instruction similarity is bounded advisory evidence, independent of the matcher."""
from hashlib import sha256
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_similarity as similar, worker_context


def instructions(displacement):
    lines = [('push', '%ebp'), ('mov', '%esp,%ebp'), ('mov', '0x8(%ebp),%eax'),
             ('cmp', '$0x5,%eax'), ('je', 'L0008'), ('mov', displacement+'(%eax),%ecx'),
             ('add', '%ecx,%eax'), ('mov', '%eax,0x4(%ecx)'), ('pop', '%ebp'), ('ret', '')]
    return [dict(offset=i, mnemonic=op, operands=args, bytes='90') for i, (op, args) in enumerate(lines)]


class Similar(unittest.TestCase):
    def setUp(self):
        symbols, records = {}, {}
        for index, owner in enumerate(('Left', 'Right', 'Third'), 1):
            name = '_ZN2ns'+str(len(owner))+owner+'3runEi'
            value = index*10
            symbols[index] = SimpleNamespace(table=1, index=index, name=name, value=value,
                                             size=10, section=1)
            records[name] = dict(name=name, symbol_table=1, symbol_index=index, address=value,
                                 size=10, failure='', coverage=True, prototype='ns::'+owner+'::run(int)',
                                 listing=dict(instructions=instructions('0x'+str(index*4))))
        self.records, self.symbols = records, symbols
        self.record = records[symbols[1].name]
        data = b'\x90'*40
        image = SimpleNamespace(tables={1: symbols}, section=lambda _: SimpleNamespace(address=0),
                                data=data, bytes=lambda _, start, size: data[start:start+size])
        cfg = SimpleNamespace(data=dict(chat=dict(packet_bytes=3000)))
        self.unit = SimpleNamespace(config=cfg, profile=dict(program_sha256=sha256(data).hexdigest()),
                                    original=image, program=similar.auto_plan.PROGRAM, item=dict(symbol='1:1'),
                                    target=symbols[1], source='src/Left.cpp', automatic_worker=True,
                                    body=lambda: b'{ return 0; }')
        self.rows = [('1:2', symbols[2].name, 'src/Right.cpp', '{ return m_field; }')]
        self.enterContext(patch.object(similar.auto_exemplars, 'candidates', return_value=self.rows))
        self.enterContext(patch.object(similar.disasm, 'open_index', return_value=SimpleNamespace(close=lambda: None)))
        self.enterContext(patch.object(similar.disasm, 'read_function', side_effect=lambda db, name: records[name]))

    def hint(self, available=2000):
        return similar.section(self.unit, self.record, available)

    def test_match_prints_literal_differences_not_a_verdict(self):
        text = self.hint()
        self.assertIn('Right::run(int)', text)
        self.assertIn('m_field', text)
        self.assertIn('0x8(%eax),%ecx → +5 mov 0x4(%eax),%ecx', text)
        self.assertNotIn('exact', text)
        self.assertEqual(self.hint(len(text.encode())-1), '')
        self.assertEqual(self.hint(len(text.encode())), text)

    def test_incomplete_listing_or_wrong_source_program_omits_example(self):
        other = self.records[self.symbols[2].name]
        for record in (self.record, other):
            for change in (dict(coverage=False), dict(failure='partial'), dict(symbol_index=9),
                           dict(address=1), dict(size=1), dict(prototype='unrelated')):
                with self.subTest(change=change), patch.dict(record, change):
                    self.assertFalse(self.hint())
            for change in (dict(offset=1), dict(bytes='91')):
                with patch.dict(record['listing']['instructions'][0], change):
                    self.assertFalse(self.hint())
        self.unit.profile['program_sha256'] = '0'*64
        self.assertFalse(self.hint())

    def test_unsupported_ambiguous_and_weak_similarity_are_silent(self):
        self.rows.append(('1:3', self.symbols[3].name, 'src/Third.cpp', '{ return m_other; }'))
        self.assertFalse(self.hint())
        self.rows.pop()
        other = self.records[self.symbols[2].name]
        with patch.dict(other, prototype='ns::Right::run(bool)'):
            self.assertFalse(self.hint())
        self.unit.source = self.rows[0][2]
        self.assertFalse(self.hint())
        shape = similar._shape(instructions('0x4'))
        method = similar._member(self.record)
        self.assertFalse(similar._rank(method, shape, dict(method, method='unrelated'), instructions('0x8')))
        self.assertIsNone(similar._rank(method, shape, method, [dict(mnemonic='nop', operands='')]*12))
        self.assertNotEqual(similar._shape([dict(mnemonic='mov', operands='$0x4,%eax')]),
                            similar._shape([dict(mnemonic='mov', operands='$0x8,%eax')]))

    def test_prompt_adds_only_whole_optional_section_after_required_material(self):
        compare = SimpleNamespace(unit=self.unit, baseline=dict(state='different', percentage=67, diagnostics=''))
        self.enterContext(patch.object(worker_context.virtual_context, 'render', return_value='slots\n'))
        self.unit.cross_context = lambda: 'other evidence\n'
        text = worker_context.enrich(compare, 'listing\n', function=self.record)
        self.assertIn('slots\nother evidence\n## Similar measured method', text)
        self.unit.config.data['chat']['packet_bytes'] = len(text.encode())-1
        self.assertEqual(worker_context.enrich(compare, 'listing\n', function=self.record),
                         text.partition('## Similar measured method')[0])
