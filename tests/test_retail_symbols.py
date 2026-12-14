"""Offline cross-ABI identity tests with a tiny linked ELF and signature index."""
from hashlib import sha256
import json
from pathlib import Path
import sqlite3
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer
from recon import retail_symbols as retail


VOTE = '?layVote@Vote@hfe@dice@@QAE_NHH@Z'
SYMBOL = '_ZN4dice3hfe4Vote7layVoteEii'
PROTO = 'dice::hfe::Vote::layVote(int, int)'
HEADER = 'class Vote { public: bool layVote(int a, int b); };'


class RetailSymbolTests(unittest.TestCase):
    def fixture(self, names, definitions, header=HEADER, *, owner='Vote', index=True):
        temp = self.enterContext(tempfile.TemporaryDirectory())
        path = Path(temp)/'original'
        obj = Writer(2)
        obj.section('.text', bytes(64), address=0x1000, flags=6)
        obj.symbol('Emitter.cpp', kind=4, binding=0, section=0xfff1)
        obj.symbol('a', 0x1000, 1, binding=0)
        obj.symbol('b', 0x103f, 1, binding=0)
        for name, _, offset, binding in definitions:
            obj.symbol(name, 0x1000+offset, 2, binding=binding)
        path.write_bytes(obj.build())
        image = ELF.read(path)
        db = None
        if index:
            db = sqlite3.connect(':memory:')
            db.execute('CREATE TABLE functions (name TEXT, address INTEGER, metadata TEXT)')
            for symbol, (_, prototype, _, _) in zip(image.symtab[4:], definitions, strict=True):
                row = dict(name=symbol.name, prototype=prototype, symbol_index=symbol.index,
                           symbol_table=symbol.table, address=symbol.value, size=symbol.size)
                db.execute('INSERT INTO functions VALUES(?,?,?)', (symbol.name, symbol.value, json.dumps(row)))
        source = ('namespace dice { namespace hfe {\n'+header+'\n} }').encode()
        files = {retail.HEADERS[owner]: source}
        config = SimpleNamespace(original=lambda program: path)
        with patch.object(retail.type_inventory, 'headers', return_value=('1'*40, files)), \
                patch.object(retail.disasm, 'open_index', return_value=db) as lookup:
            report = retail.map_methods(config, names, image)
        lookup.assert_called_once_with(config, retail.PROGRAM, expected_sha=sha256(image.data).hexdigest())
        self.assertEqual(report['headers'][retail.HEADERS[owner]], sha256(source).hexdigest())
        self.assertEqual(json.loads(json.dumps(report)), report)
        return report['methods']

    def test_complete_windows_signature_and_overload(self):
        hints = {VOTE: {'rva': 0}, VOTE.replace('QAE', 'QBE'): None,
                 VOTE.replace('_N', 'H'): None, VOTE.replace('HH', 'HM'): None}
        methods = self.fixture(hints, [(SYMBOL[:-1]+'f', PROTO.replace(', int', ', float'), 8, 1),
                                       (SYMBOL, PROTO, 10, 1)])
        row = methods.pop(VOTE)
        self.assertEqual((row['state'], row['prototype'], row['stack_bytes']), ('unique', PROTO, 8))
        candidate, = row['candidates']
        self.assertEqual(candidate['name'], SYMBOL)
        self.assertEqual(candidate['symbol'], '3:5')
        self.assertEqual((candidate['unit'], candidate['file']), ('3:1', 'Emitter.cpp'))
        self.assertTrue(all(r['state'] == 'unresolved' and not r['candidates'] for r in methods.values()))

    def test_variants_and_weak_emission(self):
        ctor, dtor = '??0Vote@hfe@dice@@QAE@XZ', '??1Vote@hfe@dice@@QAE@XZ'
        rows = self.fixture([ctor, dtor], [
            ('_ZN4dice3hfe4VoteC2Ev', 'dice::hfe::Vote::Vote()', 6, 1),
            ('_ZN4dice3hfe4VoteD1Ev', 'dice::hfe::Vote::~Vote()', 10, 2),
            ('_ZN4dice3hfe4VoteC1Ev', 'dice::hfe::Vote::Vote()', 8, 1)],
            'struct Vote { Vote(); ~Vote(); };')
        self.assertEqual([c['variant'] for c in rows[ctor]['candidates']], ['C1', 'C2'])
        self.assertEqual({row['state'] for row in rows.values()}, {'variants'})
        entry, = rows[dtor]['candidates']
        self.assertEqual((entry['variant'], entry['binding'], entry['file']), ('D1', 'weak', 'Emitter.cpp'))
        self.assertTrue(any('weak' in issue for issue in rows[dtor]['issues']))

    def test_substitutions_and_unknown_return_buffer(self):
        multiply = '?mult@Mat3@hfe@dice@@QAEAAU123@ABU123@0@Z'
        operator = '??DMat3@hfe@dice@@QBE?AU012@ABU012@@Z'
        rows = self.fixture([multiply, operator], [
            ('_ZNK4dice3hfe4Mat3mlERKS1_', 'dice::hfe::Mat3::operator*(dice::hfe::Mat3 const&) const', 8, 1),
            ('_ZN4dice3hfe4Mat34multERKS1_S3_', 'dice::hfe::Mat3::mult(dice::hfe::Mat3 const&, '
             'dice::hfe::Mat3 const&)', 12, 1)],
            'struct Mat3 { Mat3 operator*(const Mat3&) const; Mat3& mult(const Mat3&, const Mat3&); };',
            owner='Mat3')
        self.assertEqual({row['state'] for row in rows.values()}, {'unique'})
        self.assertEqual(rows[multiply]['stack_bytes'], 8)
        self.assertIsNone(rows[operator]['stack_bytes'])

    def test_missing_and_untrusted_index(self):
        self.assertEqual(self.fixture([VOTE], [])[VOTE]['state'], 'missing')
        for index in (True, False):
            row = self.fixture([VOTE], [(SYMBOL, PROTO+' const', 8, 1)], index=index)[VOTE]
            self.assertEqual((row['state'], row['candidates']), ('unresolved', []))
        row = self.fixture([VOTE], [(SYMBOL[:-1]+'f', PROTO, 8, 1)])[VOTE]
        self.assertEqual(row['state'], 'missing')

    def test_duplicates_and_aliases(self):
        for extra in [(SYMBOL, PROTO, 10, 1), ('alias', 'alias()', 8, 1)]:
            row = self.fixture([VOTE], [(SYMBOL, PROTO, 8, 1), extra])[VOTE]
            self.assertEqual(row['state'], 'ambiguous')
        self.assertEqual(self.fixture([VOTE], [], HEADER+HEADER)[VOTE]['state'], 'ambiguous')
        for header in ('// '+HEADER, HEADER.replace('public:', 'private:'), '#if OPTIONAL\n'+HEADER+'\n#endif'):
            self.assertEqual(self.fixture([VOTE], [], header)[VOTE]['state'], 'unresolved')
