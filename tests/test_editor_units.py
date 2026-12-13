"""Synthetic project paths, Rich records and an in-memory cabinet fixture."""
from hashlib import sha256
import json

from extract_support import installer
from recon import editor_units, inventory
from recon.config import Config, ReconError
from recon.util import atomic_json, digest
from support import RootCase, make_pe


class EditorTests(RootCase):
    def setUp(self):
        super().setUp()
        self.image = self.root/'installer.exe'
        self.output = self.root/'targets/editor-units.json'
        self.output.parent.mkdir()
        self.retail = self.root/'retail/Game.exe'
        self.retail.parent.mkdir()
        self.retail.write_bytes(make_pe()+b'C:/private/Code/BF2/World/A.cpp\0Code/BF2/net/B.c\0')
        self.editor = dict(path='Game_r.exe', groups=['Editor Root'], deflated=True, volume=2,
                           data=make_pe()+b'D:\\other\\CODE\\BF2\\world\\a.CPP\0Code/bf2/world/A.cpp\0'
                                        b'Code/BF2/Other/A.cpp\0Code/BF2/src/C.c\0')
        self.rows = [{'file': self.retail.name, 'root': 'windows', 'class': 'reconstruct', 'kind': 'program',
                      'size': self.retail.stat().st_size, 'c_cpp_objects': 9,
                      'sha256': sha256(self.retail.read_bytes()).hexdigest()}]
        (self.output.parent/'inventory.csv').write_bytes(inventory.csv_bytes(inventory.FIELDS, self.rows))
        self.install([self.editor, dict(path='dice_py_r.dll', groups=['Editor Root'], data=b'unused'),
                      dict(path='zlib121_r.dll', groups=['Editor Root'], data=b'unused'),
                      dict(self.editor, groups=['Tools'], data=b'wrong group')])

    def install(self, entries):
        data = installer(entries)
        self.image.write_bytes(data)
        self.configure(f'''[originals]
windows = "retail"
[sources.editor]
kind = "sfx-cabinet"
select = ["*.exe", "*.dll"]
size = {len(data)}
sha256 = "{sha256(data).hexdigest()}"
output = "cache/originals/editor"
[programs.game]
root = "windows"
file = "Game.exe"
step = 2
[programs.python]
root = "windows"
file = "dice_py.dll"
[inventory]
case_insensitive_roots = ["windows"]
[inventory.pe_tools.fixture]
c = [95]
cpp = [96]
assembler = [15]
linker = []
resource = []
import = []
export = []
''')
        self.config = Config(self.root)

    def collect(self):
        return editor_units.collect(self.config, self.image)

    def test_object_counts_and_distinct_paths_stay_separate(self):
        result = self.collect()
        self.assertEqual(set(result['programs']), {'game'})
        row = result['programs']['game']
        self.assertEqual((row['editor']['c_objects'], row['editor']['cpp_objects']), (2, 7))
        self.assertEqual((row['unresolved_objects'], row['retail']['objects']), (9, 9))
        self.assertEqual((row['editor']['paths'], row['retail']['paths']), (3, 2))
        self.assertEqual((row['shared_paths'], row['editor_only_paths'], row['retail_only_paths']), (1, 2, 1))
        self.assertNotIn('private', json.dumps(result))
        self.assertNotIn('world', json.dumps(result).lower())
        self.assertFalse((self.root/'cache').exists())
        self.assertFalse((self.root/'state').exists())
        self.assertFalse(self.output.exists())
        self.assertEqual(editor_units.read(self.config), {})
        atomic_json(self.output, result)
        self.assertEqual(editor_units.read(self.config), result['programs'])

    def test_absent_retail_leaves_overlap_unknown(self):
        self.retail.rename(self.root/'missing')
        doc = self.collect()
        atomic_json(self.output, doc)
        row = editor_units.read(self.config)['game']
        self.assertIsNone(row['retail'])
        for key in ('shared_paths', 'editor_only_paths', 'retail_only_paths'):
            self.assertIsNone(row[key])

    def test_corrupt_inputs_and_duplicates_fail_closed(self):
        self.image.write_bytes(b'short')
        with self.assertRaisesRegex(ReconError, 'installer size'):
            self.collect()
        self.install([self.editor])
        self.image.write_bytes(b'x'*self.image.stat().st_size)
        with self.assertRaisesRegex(ReconError, 'installer SHA-256'):
            self.collect()
        data = self.editor['data']
        self.install([dict(self.editor, payload=data[:-1]+b'!')])
        with self.assertRaisesRegex(ReconError, 'MD5'):
            self.collect()
        self.install([self.editor, dict(self.editor, path='game_R.EXE')])
        with self.assertRaisesRegex(ReconError, 'duplicate'):
            self.collect()
        self.install([self.editor])
        self.retail.write_bytes(b'x'*self.retail.stat().st_size)
        with self.assertRaisesRegex(ReconError, 'retail digest'):
            self.collect()

    def test_bad_overlaps_or_inventory_mismatch_survive_no_rehash(self):
        for field in ('shared_paths', 'unresolved_objects', 'retail'):
            doc = self.collect()
            row = doc['programs']['game']
            if field == 'retail':
                row['retail']['sha256'] = '0'*64
            else:
                row[field] = 0
            del doc['checksum']
            doc['checksum'] = digest(doc)
            atomic_json(self.output, doc)
            with self.subTest(field=field), self.assertRaises(ReconError):
                editor_units.read(self.config)

    def test_no_unrooted_or_ambiguous_hints(self):
        data = (b'../World/X.cpp\0notCode/BF2/wrong.c\0Code/BF2/../escape.c\0Code/BF2/header.h\0'
                b'Code/BF2/one/ok.c\0Code/BF2/one/ok.C\0Code/BF2/two/ok.c\0Code/BF2/missing.cpp')
        self.assertEqual(editor_units._paths(data), {b'one/ok.c', b'two/ok.c'})
