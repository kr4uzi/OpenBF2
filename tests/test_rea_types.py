"""Local pseudocode and an independently indexed synthetic Linux function."""
from hashlib import sha256
import json
from pathlib import Path
import sqlite3
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.elf import Symbol
from recon import rea, rea_types as types
from recon.config import ReconError
from recon.util import atomic_json, file_hash


class Observations(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.config = SimpleNamespace(root=Path(temp.name).resolve(), original=lambda _: None)
        raw = bytes.fromhex('8b 40 0c 89 50 14 ff 50 04 e8 32 00 00 00 c3')
        method = Symbol('_ZN1A1fEv', 0, len(raw), 1, 2, 1, 2, 3)
        target = Symbol('_ZN1A1gEv', 64, 1, 1, 2, 1, 2, 4)
        self.image = SimpleNamespace(kind=2, data=raw, symtab=[method, target], sections=[None, 1],
                                     section=lambda _: SimpleNamespace(address=0),
                                     bytes=lambda _, start, size: raw[start:start+size])
        self.profile = dict(program='sample', program_sha256=sha256(raw).hexdigest())
        self.item = dict(unit='2:1', address=0, size=len(raw), symbol='2:3', prototype='A::f()')
        self.cache = rea.path(self.config, self.profile['program_sha256'], '2:3')
        self.pseudo = '''void _ZN1A1fEv(int *param_1, int param_2) {
    param_1[3] = 0;
    *(int *)(param_2 + 0x14) = 1;
    (**(code **)(*param_1 + 4))(param_1);
    _ZN1A1gEv(param_1);
}'''
        self.listing = dict(name=method.name, prototype='A::f()', unit_table=2, unit_index=1,
                            symbol_table=2, symbol_index=3, address=0, size=len(raw), coverage=True,
                            listing=dict(inside_instruction_jumps=False, callee_prototypes={target.name:'A::g()'},
                                         instructions=[dict(offset=start, bytes=raw[start:end].hex())
                                                       for start, end in ((0,3), (3,6), (6,9), (9,14), (14,15))]))
        self.table = dict(table='2:7', type='2:8', hierarchy={
            '2:8': dict(bases=[dict(type='2:9', offset=8, public=True)]), '2:9': dict(name='_ZTI1B')},
            groups=[dict(subobject_offset=0, slots=[dict(index=0, targets=[dict(symbol='2:3')]),
                                                    dict(index=1, targets=[dict(symbol='2:4')])])])
        self.enterContext(patch.object(types.ELF, 'read', return_value=self.image))
        self.db = self.enterContext(patch.object(types.disasm, 'open_index',
                                                 side_effect=lambda *a, **k: sqlite3.connect(':memory:')))
        self.enterContext(patch.object(types.disasm, 'read_function', return_value=self.listing))
        self.describe = self.enterContext(patch.object(types.TypeEvidence, 'describe', return_value=self.table))
        self.enterContext(patch.object(rea, 'collect', side_effect=AssertionError))

    def save(self, code=None):
        sha = self.profile['program_sha256']
        data = dict(normalized_result=self.pseudo if code is None else code, evidence_id='ev_'+'a'*64,
                    subject=dict(identity=dict(sha256=sha)), parameters=dict(procedure='ram:0x0'),
                    operation='procedure_pseudo_code', provider=dict(id='ghidra'))
        atomic_json(self.cache, dict(item=self.item, sha256=sha, result=data))

    def inspect(self, **kwargs):
        return types.inspect(self.config, self.profile, self.item, **kwargs)

    def test_same_site_numbers_are_only_hints(self):
        self.save()
        with types.context(self.config, self.profile) as index:
            row = self.inspect(context=index)
            self.assertEqual(self.inspect(context=index), row)
        self.db.assert_called_once()
        self.assertEqual(row['state'], 'observed')
        self.assertEqual(row['cache_sha256'], file_hash(self.cache))
        self.assertEqual(row['owner'], 'A')
        self.assertEqual(row['bases'][0]['name'], 'B')
        self.assertEqual(row['memberships'], [dict(subobject_offset=0, slot=0, entry='2:3', adjustment=None)])
        self.assertEqual([(a['parameter'], a['offset'], a['sites']) for a in row['accesses']],
                         [('param_1', 12, [0]), ('param_2', 20, [3])])
        self.assertEqual(row['calls'][0]['target'], '2:4')
        self.assertEqual(row['calls'][0]['site'], 9)
        self.assertEqual(row['dispatch'], [dict(slot=1, offset=4, sites=[6], lines=[4], if_primary_owner='2:4')])
        self.assertTrue(row['limitations'])

    def test_no_alias_or_receiver_guesses(self):
        self.save(self.pseudo.replace('*param_1 + 4', '*piVar2 + 4'))
        self.image.symtab.append(Symbol('alias', 64, 1, 1, 2, 1, 2, 5))
        self.table['groups'][0]['slots'][0]['targets'].append(dict(symbol='2:7'))
        row = self.inspect()
        self.assertFalse(row['calls'] or row['memberships'])
        self.assertNotIn('if_primary_owner', row['dispatch'][0])
        self.describe.side_effect = ValueError('unsupported bases')
        self.assertIsNone(self.inspect()['table'])

    def test_requires_both_sources_and_ignores_comments_and_literals(self):
        self.save('''void _ZN1A1fEv(int *param_1) {
              // _ZN1A1gEv(param_1);
              "param_1[3]"; param_1[1];
              /* (**(code **)(*param_1 + 4))(param_1); */
              (**(code **)(*param_1 + 8))(param_1);
            }''')
        row = self.inspect()
        self.assertFalse(row['accesses'] or row['dispatch'] or row['calls'])
        for raw in ('ff 55 04', 'ff 50 05', '8b 44 24 0c', '89 40 fc', '8b 40 0c 00'):
            self.assertIsNone(types._memory(bytes.fromhex(raw)))

    def test_absence_and_identity_checks(self):
        self.assertEqual(self.inspect()['state'], 'unavailable')
        self.db.assert_not_called()
        self.save()
        with patch.object(types.disasm, 'open_index', return_value=None):
            self.assertEqual(self.inspect()['state'], 'unavailable')
        data = json.loads(self.cache.read_bytes())
        data['result']['parameters']['procedure'] = '0x1'
        atomic_json(self.cache, data)
        with self.assertRaises(ReconError):
            self.inspect()
        self.save(self.pseudo.replace('1fEv', '1gEv'))
        with self.assertRaises(ReconError):
            self.inspect()
        self.save()
        self.listing['listing']['instructions'][0]['bytes'] = '8b4008'
        with self.assertRaises(ReconError):
            self.inspect()

    def test_format_bounds_and_data_fence(self):
        self.save()
        row = self.inspect()
        row['calls'][0]['name'] = 'x\n```\n## forged'
        text = types.format_hints(row)
        self.assertNotIn('\n## forged', text)
        self.assertIn('Unverified', text)
        self.assertIn('````', text)
        self.assertEqual(types.format_hints(row, 12), '')
        self.assertLessEqual(len(types.format_hints(row, 624).encode()), 624)
        self.assertFalse(types.format_hints(dict(state='unavailable')))
