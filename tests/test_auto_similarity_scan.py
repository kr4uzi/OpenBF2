"""Cross-owner resemblance in the original image, independent of reconstruction state."""
from hashlib import sha256
import json
import sqlite3
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_similarity_scan as scan


class SimilarityScan(unittest.TestCase):
    def setUp(self):
        self.db = sqlite3.connect(':memory:')
        self.addCleanup(self.db.close)
        self.db.row_factory = sqlite3.Row
        self.db.executescript('''
            CREATE TABLE functions(id TEXT, name TEXT, address INTEGER, listing TEXT,
                                   metadata TEXT, coverage INTEGER, failure TEXT);
            CREATE TABLE listings(id TEXT, content TEXT);
        ''')
        data = b'\x90'*256
        self.image = SimpleNamespace(symtab=[], data=data, sections=[None, None],
                                     section=lambda i: SimpleNamespace(address=0),
                                     bytes=lambda _, start, size: data[start:start+size])
        self.config = SimpleNamespace(original=lambda p: p)
        self.enterContext(patch.object(scan.ELF, 'read', return_value=self.image))
        self.open = self.enterContext(patch.object(scan.disasm, 'open_index', return_value=self.db))

    def add(self, owner, *, const=False, method='run', param='int', metadata=None, code='90'):
        idx = len(self.image.symtab)+1
        name = '_ZN'+('K' if const else '')+str(len(owner))+owner+str(len(method))+method+'E'+param[0]
        address = 10*idx
        symbol = SimpleNamespace(index=idx, table=1, name=name, value=address, section=1, size=10, kind=2)
        self.image.symtab.append(symbol)
        record = dict(name=name, prototype=owner+'::'+method+'('+param+')'+(' const' if const else ''),
                      symbol_table=1, symbol_index=idx, address=address, size=10, alias='false')
        record.update(metadata or {})
        listing = dict(instructions=[dict(mnemonic='mov', operands=f'{idx}(%eax),%ecx', bytes=code, offset=0)]
                       + [dict(mnemonic='add', operands=f'${i},%ecx', bytes='90', offset=i) for i in range(1, 10)])
        self.db.execute('INSERT INTO listings VALUES(?,?)', (idx, json.dumps(listing)))
        self.db.execute('INSERT INTO functions VALUES(?,?,?,?,?,?,?)',
                        (idx, name, address, idx, json.dumps(record), 1, ''))
        return symbol

    def test_population_and_signatures(self):
        self.add('Left')
        self.add('Right')
        self.add('Third', const=True)
        self.add('Fourth', method='stop')
        self.add('Fifth', param='float')
        self.assertEqual(scan.scan(self.config), {
            '1:1': ('Left::run(int)', '1:2', 'Right::run(int)', 7, 7),
            '1:2': ('Right::run(int)', '1:1', 'Left::run(int)', 7, 7)})
        self.open.assert_called_once_with(self.config, scan.auto_plan.PROGRAM,
                                          expected_sha=sha256(self.image.data).hexdigest())

    def test_untrustworthy_candidates_excluded(self):
        self.add('Left')
        self.add('Right', code='91')
        self.add('Wrong', metadata={'prototype': 'Other::run(int)'})
        self.add('Alias', metadata={'alias': 'true'})
        self.add('Invalid', metadata={'symbol_index': 1})
        original = self.add('Shared')
        self.add('Different').value = original.value
        self.add('Duplicate')
        self.add('Duplicate')
        self.add('Ambiguous')
        self.db.execute('INSERT INTO functions SELECT * FROM functions WHERE id="10"')
        self.assertEqual(scan.scan(self.config), {})

    def test_thresholds_ranking_and_ties(self):
        base = ('1', 'Left', 'one', set(range(6)))
        edge = ('2', 'Right', 'two', set(range(2, 8)))
        self.assertEqual(scan._peers([base, edge])['1'], ('one', '2', 'two', 4, 8))
        for alternate in [('2', 'Right', 'two', set(range(2, 9))),
                          ('2', 'Right', 'two', set(range(3))),
                          ('2', 'Left', 'two', base[3]),
                          ('1', 'Right', 'two', base[3])]:
            self.assertFalse(scan._peers([base, alternate]))
        rows = [base, edge, ('3', 'Third', 'three', base[3]), ('4', 'Fourth', 'four', base[3])]
        self.assertEqual(scan._peers(rows), scan._peers(rows[::-1]))
        self.assertEqual(scan._peers(rows)['1'][3:], (6, 6))

    def test_missing_index(self):
        self.open.return_value = None
        with self.assertRaises(scan.ReconError):
            scan.scan(self.config)
