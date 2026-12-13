"""Synthetic ELF methods and local disassembly index. No external demangler."""
from contextlib import closing
from hashlib import sha256
import json
from pathlib import Path
import sqlite3
import tempfile
from types import SimpleNamespace
import unittest

from match import ELF
from match_fixtures import Writer
from recon import disasm, symbols
from recon.config import ReconError
from recon.type_evidence import TypeEvidence, key
from recon.type_signatures import qualified, signatures
from recon.util import atomic_json


class SignatureTests(unittest.TestCase):
    def setUp(self):
        temp = self.enterContext(tempfile.TemporaryDirectory())
        self.config = SimpleNamespace(root=Path(temp).resolve())
        self.database = self.config.root/'cache/disasm/test.sqlite'
        self.database.parent.mkdir(parents=True)

    def fixture(self, methods):
        image = Writer(2)
        text = image.section('.text', bytes(128), address=0x1000, flags=6)
        for offset, name, _ in methods:
            image.symbol(name, 0x1000+offset, 1, section=text)
        self.program = ELF(image.build())
        self.reader = TypeEvidence(self.program)
        with closing(sqlite3.connect(self.database)) as db:
            db.execute('CREATE TABLE functions (name TEXT, address INTEGER, metadata TEXT)')
            for symbol, (_, name, prototype) in zip(self.program.symtab[1:], methods, strict=True):
                entry = dict(name=name, prototype=prototype, symbol_index=symbol.index, symbol_table=symbol.table,
                             address=symbol.value, size=symbol.size)
                db.execute('INSERT INTO functions VALUES(?,?,?)', (name, symbol.value, json.dumps(entry)))
            db.commit()
        atomic_json(disasm.index_path(self.config, 'test'), dict(
            database='cache/disasm/test.sqlite', logic_version=disasm.LOGIC_VERSION,
            symbols_logic_version=symbols.LOGIC_VERSION, sha256=sha256(self.program.data).hexdigest()))

    def lookup(self, *offsets):
        slots = [self.reader.slot(n, 0x1000+offset) for n, offset in enumerate(offsets)]
        return signatures(self.config, 'test', self.program, dict(groups=[dict(slots=slots)]))

    def test_simple_class_names_only(self):
        self.assertEqual(qualified('_ZTV1C'), 'C')
        self.assertEqual(qualified('_ZTIN4dice3hfe2io9MemStreamE'), 'dice::hfe::io::MemStream')
        for bad in ('C', '_ZTS1C', '_ZTI2C', '_ZTV1C1D', '_ZTVN1C1DEextra', '_ZTVN1C1D',
                    '_ZTVN1C1DIiEE', '_ZTVN1C0E', '_ZTI01C'):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                qualified(bad)

    def test_secondary_thunk_only_resolves_real_method(self):
        method = '_ZNK2ns1C3getEj'
        thunk = '_ZThn16_NK2ns1C3getEj'
        self.fixture([(0, method, 'ns::C::get(unsigned int) const'),
                      (4, thunk, 'non-virtual thunk to ns::C::get(unsigned int) const')])
        rows = self.lookup(4, 4)
        self.assertEqual(set(rows), {method})
        row = rows[method]
        self.assertEqual(row['state'], 'resolved')
        self.assertEqual((row['owner'], row['method'], row['parameters']), ('ns::C', 'get', 'unsigned int'))
        self.assertTrue(row['const'])
        self.assertIsNone(row['return_type'])
        self.assertEqual(row['symbol'], key(self.program.function(method)))
        target, = row['thunks']
        self.assertEqual((target['symbol'], target['this_adjustment']), (key(self.program.function(thunk)), -16))

    def test_destructor_variants_with_aliased_addresses(self):
        names = ['_ZN1CD'+str(n)+'Ev' for n in range(3)]
        self.fixture([(address, name, 'C::~C()') for address, name in zip((0, 4, 4), names)])
        rows = self.lookup(0, 4)
        self.assertEqual([rows[n]['destructor'] for n in names], ['D0', 'D1', 'D2'])
        self.assertEqual({r['method'] for r in rows.values()}, {'~C'})
        self.assertEqual(rows[names[1]]['aliases'], [dict(name=names[2], symbol=rows[names[2]]['symbol'])])

    def test_nested_parameters_and_overloads(self):
        method = '_ZN1C1fEPFviE'
        overload = '_ZN1C1fERK3BoxIiiE'
        self.fixture([(0, method, 'C::f(void (*)(int))'), (4, overload, 'C::f(Box<int, int> const&)')])
        rows = self.lookup(0, 4)
        self.assertEqual(rows[method]['parameters'], 'void (*)(int)')
        self.assertEqual(rows[overload]['parameters'], 'Box<int, int> const&')
        self.assertFalse(rows[overload]['const'])

    def test_unknown_alias_missing_thunk_target_and_ambiguous_definition(self):
        method = '_ZN1C1gEv'
        self.fixture([(0, 'alias', 'alias'), (0, method, 'C::g()'), (4, method, 'C::g()'),
                      (8, '_ZThn8_N1C1fEv', 'non-virtual thunk to C::f()')])
        rows = self.lookup(0, 4, 8, 12)
        self.assertEqual(set(rows), {'alias', method, '_ZN1C1fEv'})
        self.assertTrue(all(r['state'] == 'unresolved' for r in rows.values()))
        self.assertEqual(len(rows[method]['candidates']), 2)
        self.assertIsNone(rows['_ZN1C1fEv']['symbol'])
        self.assertIsNone(rows['alias']['owner'])

    def test_bad_prototypes_or_tampered_slot_are_unresolved(self):
        self.fixture([(0, '_ZN1C1aEv', 'D::a()'), (4, '_ZNK1C1bEi', 'C::b(int)'),
                      (8, '_ZN1C1cEi', 'C::c(int); extra()'), (12, '_ZN1C1dEi', 'C::d(int))'),
                      (16, '_ZN1C1eEv', 'C::e()'), (20, '_ZThn4_N1C1eEv', 'non-virtual thunk to C::e()')])
        self.assertTrue(all(r['state'] == 'unresolved' for r in self.lookup(0, 4, 8, 12).values()))
        slot = self.reader.slot(0, 0x1014)
        slot['targets'][0]['this_adjustment'] = -8
        rows = signatures(self.config, 'test', self.program, dict(groups=[dict(slots=[slot])]))
        self.assertIn('adjustment', rows['_ZN1C1eEv']['reason'])

    def test_index_identity_and_unavailable_metadata(self):
        name = '_ZN1C1fEv'
        self.fixture([(0, name, 'C::f()')])
        with closing(sqlite3.connect(self.database)) as db:
            metadata = json.loads(db.execute('SELECT metadata FROM functions').fetchone()[0])
            metadata['symbol_index'] += 1
            db.execute('UPDATE functions SET metadata=?', (json.dumps(metadata),))
            db.commit()
        self.assertEqual(self.lookup(0)[name]['state'], 'unresolved')
        self.program.data += b'different'
        with self.assertRaisesRegex(ReconError, 'original changed'):
            self.lookup(0)
        disasm.index_path(self.config, 'test').unlink()
        self.assertIn('missing disassembly index', self.lookup(0)[name]['reason'])
