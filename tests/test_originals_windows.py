"""Synthetic Windows installations and pinned content. No installer or host files needed."""
import csv
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import inventory, originals_windows
from recon.config import ReconError


class Windows(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.home = self.root/'home'
        self.enterContext(patch.object(Path, 'home', return_value=self.home))
        self.enterContext(patch.object(originals_windows.sys, 'platform', 'linux'))
        self.game = self.home/'Library/Application Support/OpenBF2/GameData'
        self.partial = self.root/'partial'
        self.patch = self.root/'patch'
        self.config = SimpleNamespace(root=self.root, data=dict(
            originals=dict(windows=str(self.partial)), sources=dict(patch150=dict(output='patch'))))
        self.inputs = {'BF2ServerLauncher.exe': b'launcher', 'BF2.exe': b'game',
                       'Memory.dll': b'library', 'Other.dll': b'auxiliary'}
        self.expected = {('windows', name): value for name, value in self.inputs.items()}
        self.target = self.root/'targets/inventory.csv'
        self.target.parent.mkdir()
        self.reference(self.inputs)

    def reference(self, inputs):
        with self.target.open('w', newline='') as stream:
            writer = csv.DictWriter(stream, fieldnames=inventory.FIELDS)
            writer.writeheader()
            for name, data in inputs.items():
                writer.writerow(dict(root='windows', file=name, format='PE', bits=32, size=len(data),
                                     sha256=sha256(data).hexdigest()))
            writer.writerow(dict(root='editor', file='BF2_r.exe', format='PE', bits=32, size=1,
                                 sha256=sha256(b'x').hexdigest()))

    def put(self, folder, name, data=None):
        folder.mkdir(parents=True, exist_ok=True)
        (folder/name).write_bytes(self.inputs[name] if data is None else data)

    def test_combine_incomplete_origins_without_modifying_them(self):
        self.put(self.partial, 'Memory.dll')
        self.put(self.partial, 'BF2ServerLauncher.exe', b'old game')
        self.put(self.patch, 'BF2.exe')
        self.put(self.patch, 'BF2_r.exe', b'x')
        self.put(self.game, 'bf2serverlauncher.EXE', b'launcher')
        self.put(self.game, 'Other.dll')
        self.put(self.game, 'unlisted.exe', b'game')

        def snapshot():
            return {path: path.read_bytes() if path.is_file() else None for path in self.root.rglob('*')}

        before = snapshot()
        self.assertEqual(originals_windows.acquire(self.config, installed=self.game), self.expected)
        self.assertEqual(snapshot(), before)
        self.assertEqual(originals_windows.acquire(self.config),
                         {('windows', 'Memory.dll'): b'library', ('windows', 'BF2.exe'): b'game'})

    def test_discovery_only_in_setup_generations(self):
        for name in self.inputs:
            self.put(self.game/'1.50-bad', name, b'old')
            self.put(self.game/'unselected', name)
        first = self.game/'1.50-abcd'
        second = self.game/'1.50-1234'
        self.put(first, 'BF2ServerLauncher.exe')
        self.put(second, 'Other.dll')
        (first/'Registry.con').symlink_to(self.target)
        (first/'unlisted.dll').symlink_to(self.target)
        expected = {('windows', 'BF2ServerLauncher.exe'): b'launcher', ('windows', 'Other.dll'): b'auxiliary'}
        self.assertEqual(originals_windows.acquire(self.config), {})
        with patch.object(originals_windows.sys, 'platform', 'darwin'):
            self.assertEqual(originals_windows.acquire(self.config), expected)
            self.assertEqual(originals_windows.acquire(self.config, installed=first),
                             {('windows', 'BF2ServerLauncher.exe'): b'launcher'})
        for folder in (self.game, self.game.parent):
            self.assertEqual(originals_windows.acquire(self.config, installed=folder), expected)

    def test_missing_and_changed(self):
        self.assertEqual(originals_windows.acquire(self.config), {})
        self.assertFalse((self.root/'cache').exists())
        for path in (Path('relative'), self.root/'absent', self.root/'..'/'other'):
            with self.subTest(path=path), self.assertRaises(ReconError):
                originals_windows.acquire(self.config, installed=path)
        self.put(self.game, 'BF2.exe', b'game changed')
        self.put(self.game, 'Memory.dll', b'damaged')
        self.assertFalse(originals_windows.acquire(self.config, installed=self.game))

    def test_refuse_links_in_input_and_ancestors(self):
        self.put(self.game/'1.50-id', 'BF2.exe')
        linked = self.root/'other'
        linked.symlink_to(self.game, target_is_directory=True)
        for path in (linked, linked/'1.50-id'):
            with self.assertRaises(ReconError):
                originals_windows.acquire(self.config, installed=path)
        (self.game/'1.50-linked').symlink_to(self.game/'1.50-id', target_is_directory=True)
        with self.assertRaises(ReconError):
            originals_windows.acquire(self.config, installed=self.game)
        self.partial.mkdir()
        (self.partial/'bf2.exe').symlink_to(self.game/'1.50-id/BF2.exe')
        with self.assertRaisesRegex(ReconError, 'regular file'):
            originals_windows.acquire(self.config)

    def test_ambiguous_name_and_pins(self):
        self.put(self.partial, 'BF2.exe')
        with patch.object(originals_windows.os, 'listdir', return_value=['BF2.exe', 'bf2.EXE']):
            with self.assertRaisesRegex(ReconError, 'ambiguous case'):
                originals_windows.acquire(self.config)
        for name in ('bf2.EXE', '../BF2.exe', 'nested/x.dll', 'config.ini', 'NUL.exe'):
            self.reference(self.inputs | {name: b'bad'})
            with self.subTest(name=name), self.assertRaises(ReconError):
                originals_windows.acquire(self.config)
