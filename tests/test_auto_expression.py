"""Expression trials use complete, bound, typed local evidence only."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_expression, auto_plan, comparison, rea
from recon.util import atomic_bytes, atomic_json


class Expressions(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        data = b'linked image'
        self.sha = sha256(data).hexdigest()
        self.item = dict(symbol='3:7', unit='3:2', address=4096, size=25, prototype='n::T::f(int)')
        self.config = SimpleNamespace(root=self.root)
        self.path = rea.path(self.config, self.sha, self.item['symbol'])
        self.evidence = 'ev_'+'1'*64
        self.record = dict(sha256=self.sha, item=self.item, result=dict(
            evidence_id=self.evidence, subject=dict(identity=dict(sha256=self.sha)),
            provider=dict(id='ghidra'), operation='procedure_pseudo_code', parameters=dict(procedure='ram:0x1000')))
        self.unit = SimpleNamespace(
            config=self.config, profile=dict(program=auto_plan.PROGRAM, program_sha256=self.sha),
            item=self.item, unit='3:2', original=SimpleNamespace(data=data),
            target=SimpleNamespace(name='_Zf', table=3, index=7, value=4096, size=25),
            source='src/T.cpp', source_root=self.root, inputs={}, task=dict(symbol='3:7'),
            record=dict(bodies={'3:7': 'slot'}), before=dict(state='different', dependencies={}))
        self.unit.body = lambda: comparison.Unit.body(self.unit)
        self.enterContext(patch.object(rea, 'query', side_effect=AssertionError('unexpected live query')))

    def source(self, signature, prototype, fields='', body='{}'):
        self.item['prototype'] = 'n::T::f'+prototype
        code = 'namespace n {\n'+signature+' /* recon:slot */ '+body+' /* end:slot */\n}\n'
        header = 'namespace n {\nstruct T {\n'+fields+'\n};\n}\n'
        for name, text in [('src/T.cpp', code), ('src/T.h', header)]:
            atomic_bytes(self.root/name, text.encode())
            pin = self.unit.inputs[name] = sha256(text.encode()).hexdigest()
            key = '/checkout/'+name
            self.unit.before['dependencies'][key] = dict(path=key, sha256=pin)

    def trial(self, listing):
        self.record['result']['normalized_result'] = listing
        atomic_json(self.path, self.record)
        return auto_expression.propose(self.unit)

    def test_typed_constant_and_equivalent_source(self):
        listing = 'undefined4 _Zf(void)\n{\n  return 1;\n}\n'
        self.source('bool T::f()', '()')
        self.assertEqual(self.trial(listing), (dict(rule='constant', observation=self.evidence),
                                               b'{\n    return true;\n}'))
        self.source('bool T::f()', '()', body='{ /* done */ return true; }')
        self.assertIsNone(self.trial(listing))
        self.source('void T::f()', '()')
        self.assertIsNone(self.trial(listing))
        self.source('int T::f()', '()')
        self.assertIn(b'return -1;', self.trial('int _Zf(void) { return -1; }')[1])

    def test_sentinel_requires_matching_offset_width_and_declared_argument(self):
        listing = ('void _Zf(int param_1,int param_2) { if (param_2 == -1) { param_2 = 0xff; } '
                   '*(char *)(param_1 + 0x4) = (char)param_2; return; }')
        self.source('void T::f(int item)', '(int)', 'int m_size; // +0x0\nunsigned char m_vote; // +0x4')
        note, body = self.trial(listing)
        self.assertEqual(note['rule'], 'sentinel-byte')
        self.assertIn(b'if (item == -1)', body)
        self.assertIn(b'm_vote = static_cast<unsigned char>(item);', body)
        self.assertNotIn(b'param_', body)
        for observed in (listing.replace('0x4', '0x0'), listing.replace('0xff', '0x7f'),
                         listing.replace('param_2 =', 'param_1 =')):
            self.assertIsNone(self.trial(observed))
        (self.root/'src/T.h').write_text('changed')
        self.assertIsNone(self.trial(listing))

    def test_unique_named_member_and_disjoint_stores(self):
        fields = 'bool m_eof; // +0x0\nStream* m_stream; // +0x4'
        self.source('void T::f(Stream* stream)', '(n::Stream*)', fields)
        store = '*(undefined4 *)(param_1 + 4) = param_2;'
        listing = 'void _Zf(int param_1,undefined4 param_2) { '+store+' return; }'
        self.assertEqual(self.trial(listing)[1], b'{\n    m_stream = stream;\n}')
        self.assertIsNone(self.trial(listing.replace('int param_1', 'int *param_1')))
        with patch.dict(self.item, prototype='n::T::f(int)'):
            self.assertIsNone(self.trial(listing))
        both = listing.replace(store, '*(undefined1 *)(param_1 + 0) = 0; '+store)
        self.assertEqual(self.trial(both)[1], b'{\n    m_stream = stream;\n    m_eof = false;\n}')
        self.assertIsNone(self.trial(both.replace('param_1 + 0', 'param_1 + 4')))
        self.source('void T::f(Item* item)', '(n::Item*)', fields)
        self.assertIsNone(self.trial(listing))
        self.source('int T::f() const', '() const', 'int m_size; // +0x0')
        self.assertIn(b'return m_size;', self.trial('int _Zf(int param_1) { return *(int *)(param_1 + 0); }')[1])
        self.source('bool T::f() const', '() const', 'Item** m_parts; // +0x0')
        test = 'bool _Zf(int *param_1) { return *(int *)(*param_1 + 0xc) != 0; }'
        self.assertIn(b'return m_parts[3] != 0;', self.trial(test)[1])
        self.assertIsNone(self.trial(test.replace('0xc', '0x3')))

    def test_unsupported_or_untrusted_listing_is_not_source(self):
        self.source('bool T::f()', '()')
        self.assertIsNone(auto_expression.propose(self.unit))
        listing = 'bool _Zf(void) { return 1; }'
        for snippet in ('2', '0x8048000', '1; run()', '1 /* forged */', '(**(code **)(*param_1 + 4))()'):
            self.assertIsNone(self.trial(listing.replace('1', snippet)))
        for observed in (listing.replace('_Zf', 'other'), listing+listing, listing+' '*4096, None):
            self.assertIsNone(self.trial(observed))
        with patch.dict(self.record, item=dict(self.item, size=1)):
            self.assertIsNone(self.trial(listing))
        with patch.dict(self.record['result']['parameters'], procedure='ram:0x2000'):
            self.assertIsNone(self.trial(listing))
        with patch.object(self.unit.original, 'data', b'changed'):
            self.assertIsNone(self.trial(listing))
        with patch.object(self.unit.target, 'index', 8):
            self.assertIsNone(self.trial(listing))
        with patch.dict(self.unit.before, state='exact'):
            self.assertIsNone(self.trial(listing))
        self.path.write_bytes(b' '*(1 << 20)+self.path.read_bytes())
        self.assertIsNone(auto_expression.propose(self.unit))
        self.trial(listing)
        copy = self.path.rename(self.root/'record')
        self.path.symlink_to(copy)
        self.assertIsNone(auto_expression.propose(self.unit))
