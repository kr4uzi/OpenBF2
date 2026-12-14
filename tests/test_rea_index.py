"""Synthetic linked listings and declaration hints. No live analysis."""
from contextlib import closing
from hashlib import sha256
import json
from pathlib import Path
import sqlite3
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.elf import Symbol
from recon import disasm, rea, rea_index as index, rea_types, type_inventory
from recon.util import atomic_json


class Index(unittest.TestCase):
    def setUp(self):
        folder = self.enterContext(TemporaryDirectory())
        self.root = root = Path(folder).resolve()
        self.config = SimpleNamespace(root=root, original=lambda _: root/'image',
                                      data={'reference': {'commit': 'a'*40}})
        self.db = root/'cache/disasm/listings.sqlite'
        self.db.parent.mkdir(parents=True)
        self.items = []
        self.symbols = []
        image = bytearray(128)
        with closing(sqlite3.connect(self.db)) as db:
            db.executescript('''
                CREATE TABLE listings(id TEXT PRIMARY KEY, content TEXT);
                CREATE TABLE functions(id TEXT PRIMARY KEY, name TEXT, address INTEGER, listing TEXT,
                                       metadata TEXT, coverage INTEGER, failure TEXT);
            ''')
            # f reads and writes through argument one, calls an unknown target and calls g.
            for i, (start, name, ins) in enumerate([
                    (0, 'f', ['55', '89 e5', '8b 45 08', '8b 48 0c', '89 48 14', 'ff 50 04',
                              'e8 2c 00 00 00', '5d', 'c3']),
                    (64, 'g', ['c3']),
                    (96, 'h', ['e8 9b ff ff ff', 'c3']),
                    (112, 'i', ['e9 8b ff ff ff'])], 3):
                instructions = []
                end = start
                for code in ins:
                    instructions.append(dict(offset=end-start, bytes=code))
                    data = bytes.fromhex(code)
                    image[end:end+len(data)] = data
                    end += len(data)
                method = Symbol('_ZN1A1'+name+'Ev', start, end-start, 1, 2, 1, 2, i)
                self.symbols.append(method)
                item = dict(unit='2:1', symbol='2:'+str(i), address=start, size=method.size,
                            prototype='A::'+name+'()')
                self.items.append(item)
                listing = dict(inside_instruction_jumps=[], instructions=instructions,
                               callee_prototypes={'_ZN1A1gEv':'A::g()'})
                metadata = dict(name=method.name, unit_table='2', unit_index='1', symbol_table=2,
                                symbol_index=i, prototype=item['prototype'], address=start, size=method.size)
                db.execute('INSERT INTO listings VALUES(?,?)', (name, json.dumps(listing)))
                db.execute('INSERT INTO functions VALUES(?,?,?,?,?,?,?)',
                           (name, method.name, start, name, json.dumps(metadata), 1, ''))
            db.commit()
        raw = bytes(image)
        (root/'image').write_bytes(raw)
        elf = SimpleNamespace(kind=2, data=raw, sections=[None, 1], symtab=self.symbols, plt={},
                              section=lambda _: SimpleNamespace(kind=1, flags=6, address=0),
                              at=lambda a, n: (1, a), bytes=lambda _, a, n: raw[a:a+n])
        self.profile = dict(program='sample', program_sha256=sha256(raw).hexdigest())
        atomic_json(disasm.index_path(self.config, 'sample'),
                    dict(sha256=self.profile['program_sha256'], database='cache/disasm/listings.sqlite',
                         logic_version=disasm.LOGIC_VERSION, symbols_logic_version=disasm.symbols.LOGIC_VERSION))
        self.item = self.items[0]
        self.path = index._path(self.config, self.profile, self.item)
        self.header = root/'src/A.h'
        self.header.parent.mkdir()
        self.header.write_bytes(b'class A { public:\n int liveCount; // +0x0c\n};\n')
        self.files = {'A.h': b'class A { public:\n int count; // ELF +0x0c\n float flag; // +0x14\n};\n'}
        self.ref = self.enterContext(patch.object(type_inventory, 'headers', return_value=('a'*40, self.files)))
        self.elf = self.enterContext(patch.object(rea_types.ELF, 'read', return_value=elf))
        self.enterContext(patch.object(rea, 'collect', side_effect=AssertionError('started analysis')))

    def build(self, *rows):
        return index.build(self.config, self.profile, list(rows) or [self.item])

    def packet(self, **kwargs):
        return index.packet(self.config, self.profile, self.item, **kwargs)

    def read(self):
        return json.loads(self.path.read_bytes())

    def test_bytes_declarations_and_direction(self):
        self.assertEqual(self.packet(), '')
        result = self.build(self.item, dict(self.item, extra=1))
        self.assertEqual((result['indexed'], result['classes'], result['failed']), (1, 1, 0))
        self.assertEqual((result['incoming'], result['outgoing'], result['unresolved']), (2, 1, 1))
        row = self.read()
        graph = row['core']
        self.assertEqual([(e['symbol'], e['kind']) for e in graph['incoming']], [('2:5','call'), ('2:6','jump')])
        self.assertEqual(graph['outgoing'], [dict(kind='call', site=15, name='A::g()', symbol='2:4')])
        self.assertEqual(graph['unresolved'], [dict(kind='indirect call', site=12, displacement=4)])
        self.assertEqual([(a['operation'],a['offset']) for a in graph['accesses']], [('read',12), ('write',20)])
        self.assertEqual(row['reference']['possible_fields'], [12, 20])
        self.assertEqual(row['production']['possible_fields'], [12])
        self.assertNotIn(str(self.root), str(row))
        self.assertIn('liveCount', self.packet())
        self.assertIn('float flag', self.packet())
        self.assertIn('Unverified', self.packet())
        self.assertIn('A::h()', self.packet())
        self.assertLessEqual(len(self.packet(limit=600).encode()), 600)
        self.assertEqual(self.packet(limit=5), '')

    def test_reuse_with_incremental_growing_cohort_and_late_pseudocode(self):
        self.build()
        self.assertEqual(self.build()['reused'], 1)
        self.elf.assert_called_once()
        self.ref.assert_called_once()
        with patch.object(index, '_candidates', side_effect=AssertionError('scanned all listings again')):
            self.assertEqual(self.build(*self.items)['reused'], 1)
            sha = self.profile['program_sha256']
            proc = rea.path(self.config, sha, self.item['symbol'])
            data = dict(normalized_result='void _ZN1A1fEv(int *param_1) { param_1[3] = 1; _ZN1A1gEv(); }',
                        subject=dict(identity=dict(sha256=sha)), parameters=dict(procedure='ram:0x0'),
                        operation='procedure_pseudo_code', provider=dict(id='ghidra'), evidence_id='ev_'+'b'*64)
            atomic_json(proc, dict(item=self.item, sha256=sha, result=data))
            result = self.build(*self.items)
            self.assertEqual((result['reused'], result['pseudocode']), (3, 1))
            self.assertEqual(self.read()['pseudocode']['accesses'][0]['sites'], [6])
            self.assertIn(data['evidence_id'], self.packet())
            with patch.object(rea_types, 'context', side_effect=AssertionError('reopened image')):
                row = index.observation(self.config, self.profile, dict(self.item, extra=1))
                self.assertEqual(row['calls'][0]['target'], '2:4')
                self.assertIn('A::g()', rea_types.format_hints(row))
                self.assertIsNone(index.observation(self.config, self.profile, dict(self.item, address=1)))
            proc.write_text('invalid')
            self.assertIsNone(index.observation(self.config, self.profile, self.item))
            self.assertNotIn(data['evidence_id'], self.packet())
            self.assertEqual(self.build()['pseudocode'], 0)
            self.assertIn('A::h()', self.packet())

    def test_ambiguities_and_missing_dependencies(self):
        self.symbols.append(Symbol('alias', 64, 1, 1, 2, 1, 2, 7))
        self.files['other.h'] = self.files['A.h']
        self.header.unlink()
        result = self.build(self.item, self.items[1], dict(self.items[2], prototype='different'))
        self.assertEqual((result['failed'], result['indexed']), (2, 1))
        self.assertEqual((result['outgoing'], result['unresolved']), (0, 2))
        self.assertIn('ambiguous declaration', self.packet())
        self.assertNotIn('int count', self.packet())
        self.assertNotIn(str(self.root), str(result))

    def test_clobber_and_control_flow_break_tracking(self):
        for ins in ['8b 40 04', '89 d0', '8a 60 04', '75 02', 'ff d0', '83 c0 08']:
            code = ['55', '89 e5', '8b 45 08', ins, '8b 48 0c']
            self.assertNotIn(12, [x['offset'] for x in index._argument(
                {i: bytes.fromhex(v) for i, v in enumerate(code)})])

    def test_width_conflicts_and_ambiguous_annotations_stay_open(self):
        self.header.write_text('class A { public:\n char byte; // +0x0c\n};\n')
        self.files['A.h'] = b'class A { public:\n int first; // +0x0c\n float second; // +0x0c\n};\n'
        self.build()
        self.assertEqual(self.read()['production']['width_conflicts'], [12])
        self.assertEqual(self.read()['reference']['ambiguous_offsets'], [12])
        self.assertNotIn('(possible)', self.packet())
        self.assertIn('(width conflict)', self.packet())
        self.assertIn('(ambiguous)', self.packet())

    def test_missing_reference_retains_graph_and_no_unbounded_error_output(self):
        self.ref.side_effect = ValueError(str(self.root))
        result = self.build(self.item, *[{} for _ in range(22)])
        self.assertEqual((result['indexed'], result['failed'], len(result['errors'])), (1,22,16))
        self.assertNotIn(str(self.root), str(result))
        self.assertIn('liveCount', self.packet())
        self.assertIn('A::h()', self.packet())
        self.ref.side_effect = None
        self.assertEqual(self.build()['reference'], 1)
        self.db.unlink()
        self.assertIsNone(index.observation(self.config, self.profile, self.item))
        self.assertFalse(self.packet())
        self.assertEqual(self.build()['status'], 'unavailable')

    def test_stale_header_listing_or_cache(self):
        self.build()
        self.header.write_bytes(self.header.read_bytes().replace(b'liveCount', b'updated'))
        self.assertNotIn('liveCount', self.packet())
        self.assertIn('A::h()', self.packet())
        self.assertEqual(self.build()['reused'], 0)
        self.assertIn('updated', self.packet())
        row = self.read()
        row['core']['incoming'][0]['name'] = 'forged'
        atomic_json(self.path, row)
        self.assertEqual(self.packet(), '')
        self.build()
        with closing(sqlite3.connect(self.db)) as db:
            db.execute("UPDATE listings SET content=replace(content,'8b 48 0c','8b 48 14') WHERE id='f'")
            db.commit()
        self.assertFalse(self.packet())
        self.assertEqual(self.build()['failed'], 1)
        self.assertFalse(self.packet())

    def test_no_double_counting_corrupt_caller_or_linked_output(self):
        with closing(sqlite3.connect(self.db)) as db:
            db.execute("UPDATE listings SET content=replace(content,'c3','90') WHERE id='h'")
            db.commit()
        result = self.build()
        self.assertEqual(result['incoming'], 1)
        self.path.unlink()
        self.path.symlink_to(self.header)
        self.assertFalse(self.packet())
        self.assertEqual(self.build()['failed'], 1)
        self.assertIn('liveCount', self.header.read_text())
