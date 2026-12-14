"""Synthetic project paths, Rich records and editor cabinet fixtures."""
from hashlib import sha256
import json

from extract_support import installer
from recon import editor_units, extract, inventory
from recon.config import Config, ReconError
from recon.journal import run_lock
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

    def configure_editor(self, entries):
        self.install(entries)
        (self.root/'recon.local.toml').write_text('[sources.editor]\npath="installer.exe"\n')
        self.config = Config(self.root)
        return self.root/'cache/originals/editor'

    def test_configured_extraction_maps_groups_and_recovers_cache(self):
        cache = self.configure_editor([
            self.editor,
            dict(path='Editor.exe', groups=['Editor Root'], data=b'editor'),
            dict(path='Plugin/Tool.DLL', groups=['BF2Editor'], data=b'plugin'),
            dict(path='Game_r.exe', groups=['Maya'], data=b'other'),
            dict(path='Tool.DLL', groups=['Navmesh'], data=b'plugin', previous=2),
            dict(path='settings.ini', groups=['BF2Editor'], data=b'settings'),
            dict(path='setup.exe', groups=['<Disk1>Files'], data=b'setup'),
        ])
        expected = self.collect()
        listing = self.cli('extract', 'editor', '--list', check=True).stdout
        self.assertIn('BF2Editor/Plugin/Tool.DLL', listing)
        self.assertNotIn('setup.exe', listing)
        self.assertNotIn('settings.ini', listing)
        self.assertIn('BF2Editor/settings.ini', self.cli('extract', 'editor', '--list', '--all', check=True).stdout)
        self.assertFalse(cache.exists())
        self.assertEqual(editor_units.collect(self.config), expected)
        self.assertEqual({p.relative_to(cache).as_posix(): p.read_bytes()
                          for p in cache.rglob('*') if p.is_file()}, {
            'Game_r.exe': self.editor['data'], 'Editor.exe': b'editor',
            'BF2Editor/Plugin/Tool.DLL': b'plugin', 'Maya/Game_r.exe': b'other',
            'Navmesh/Tool.DLL': b'plugin'})
        self.cli('extract', 'editor', '--write-lock', check=True)
        before = (cache/'Editor.exe').stat().st_mtime_ns
        (cache/'Game_r.exe').write_bytes(b'wrong')
        (cache/'Navmesh/Tool.DLL').unlink()
        self.assertIn('differing: Game_r.exe', self.cli('extract', 'editor', '--check').stderr)
        self.assertEqual(editor_units.collect(self.config), expected)
        self.assertEqual(before, (cache/'Editor.exe').stat().st_mtime_ns)
        self.image.unlink()
        self.cli('extract', 'editor', '--check', check=True)

    def test_invalid_editor_groups_and_ambiguous_destinations_fail_before_writing(self):
        for extra in (dict(groups=['Root - Binaries']), dict(groups=[]),
                      dict(groups=['Editor Root', 'Maya']), dict(path='game_R.EXE')):
            with self.subTest(extra=extra):
                cache = self.configure_editor([self.editor, dict(self.editor, **extra)])
                with self.assertRaisesRegex(ReconError, 'editor (group|destination)'):
                    editor_units.collect(self.config)
                self.assertFalse(cache.exists())
        with self.assertRaisesRegex(ReconError, 'unmapped patch group'):
            extract.destination('Editor Root', 'Game_r.exe')

    def test_full_export_preserves_and_checks_program_lock(self):
        cache = self.configure_editor([self.editor, dict(path='settings.ini', groups=['BF2Editor'], data=b'ini')])
        self.cli('extract', 'editor', '--write-lock', check=True)
        lock = self.root/'targets/sources/editor.lock'
        programs = lock.read_bytes()
        self.cli('extract', 'editor', '--all', check=True)
        self.assertEqual((cache/'BF2Editor/settings.ini').read_bytes(), b'ini')
        self.cli('extract', 'editor', '--all', '--write-lock', check=True)
        self.assertEqual(lock.read_bytes(), programs)
        self.cli('extract', 'editor', '--all', '--check', check=True)
        self.cli('extract', 'editor', '--check', check=True)
        lock.write_bytes(programs.replace(sha256(self.editor['data']).hexdigest().encode(), b'0'*64))
        for flag in ('--check', '--write-lock'):
            self.assertIn('differing: Game_r.exe', self.cli('extract', 'editor', '--all', flag).stderr)

    def test_configured_extraction_respects_run_lock_and_public_pin(self):
        cache = self.configure_editor([self.editor])
        with run_lock(self.root), self.assertRaisesRegex(ReconError, 'another recon run'):
            editor_units.collect(self.config)
        self.config.data['sources']['editor']['sha256'] = '0'*64
        with self.assertRaisesRegex(ReconError, 'pinned editor source'):
            editor_units.collect(self.config)
        self.assertFalse(cache.exists())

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
