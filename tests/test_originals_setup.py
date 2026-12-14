"""Exercise cold setup, offline verification, user overrides and independent groups."""
from contextlib import redirect_stderr, redirect_stdout
from hashlib import sha256
from io import StringIO
from unittest.mock import patch

from recon import __main__, inventory, journal, originals_linux, originals_setup
from recon.config import Config, ReconError
from support import PACKAGE_ROOT, RootCase


class OriginalSetup(RootCase):
    def setUp(self):
        super().setUp()
        self.configure('''
[media]
bf2_install="game"
[inventory]
case_insensitive_roots=["windows"]
[programs.client]
root="windows"
file="Launcher.exe"
[programs.server]
root="linux_amd64"
file="bf2"
[programs.editor]
root="editor"
file="BF2Editor.exe"
[sources.editor]
kind="sfx-cabinet"
size=42
sha256="aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
output="cache/originals/editor"
select=["*.exe", "*.dll"]
''')
        self.images = {('windows', 'Launcher.exe'): b'original',
                       ('windows', 'other.dll'): b'support',
                       ('linux_ia32', 'bf2'): b'ia32', ('linux_amd64', 'bf2'): b'amd64',
                       ('editor', 'BF2Editor.exe'): b'editor'}
        self.game = self.root/'game'
        self.game.mkdir()
        (self.game/'LAUNCHER.EXE').write_bytes(b'original')
        (self.game/'other.dll').write_bytes(b'support')
        self.cache = self.root/'cache/originals'
        self.inv = self.root/'targets/inventory.csv'
        self.inv.parent.mkdir()
        self.write_pins()
        self.settings = self.root/'recon.local.toml'

    def write_pins(self, classes=None):
        rows = [dict({'class': (classes or {}).get(name, 'reconstruct')},
                     root=root, file=name, size=len(b), sha256=sha256(b).hexdigest(),
                     format='PE' if root in ('windows', 'editor') else 'ELF')
                for (root, name), b in self.images.items()]
        self.inv.write_bytes(inventory.csv_bytes(inventory.FIELDS, rows))

    def run_setup(self, *args):
        with redirect_stdout(StringIO()) as out, redirect_stderr(StringIO()) as err:
            code = __main__.main(['--root', str(self.root), 'setup', '--only', 'originals', *args])
        return code, out.getvalue()+err.getvalue()

    def test_install_from_case_insensitive_input_then_verify_without_original_or_lock(self):
        code, out = self.run_setup('--name', 'windows')
        self.assertEqual(code, 0, out)
        dest = self.cache/'windows/Launcher.exe'
        self.assertEqual(Config(self.root).original('client'), dest)
        self.assertEqual(dest.read_bytes(), b'original')
        stamp = dest.stat()
        self.game.rename(self.root/'moved')
        self.assertIn('0 added', self.run_setup('--name', 'windows', '--offline')[1])
        with journal.run_lock(self.root):
            self.assertEqual(self.run_setup('--name', 'windows', '--check')[0], 0)
            self.assertEqual(self.run_setup('--name', 'windows')[0], 2)
        self.assertEqual(stamp.st_mtime_ns, dest.stat().st_mtime_ns)
        dest.write_bytes(b'modified')
        for options in [(), ('--check',)]:
            self.assertIn('changed original', self.run_setup('--name', 'windows', *options)[1])
            self.assertEqual(dest.read_bytes(), b'modified')

    def test_incomplete_install_does_not_publish_a_subset_or_use_unpinned_files(self):
        (self.game/'other.dll').write_bytes(b'changed')
        before = self.inv.read_bytes()
        code, out = self.run_setup('--name', 'windows')
        self.assertEqual(code, 1)
        self.assertIn('other.dll', out)
        self.assertFalse(self.cache.exists())
        self.assertEqual(self.inv.read_bytes(), before)
        del self.images['windows', 'Launcher.exe']
        self.write_pins()
        self.assertIn('missing inventory pin', self.run_setup('--name', 'windows')[1])

    def test_check_never_runs_installers_or_creates_state(self):
        with patch.object(originals_setup, '_windows', side_effect=AssertionError('searched inputs')):
            self.assertEqual(self.run_setup('--name', 'windows', '--check')[0], 1)
        self.assertFalse((self.root/'state').exists())
        self.assertFalse(self.cache.exists())

    def test_edition_specific_libraries_do_not_gate_reconstruction_or_calibration(self):
        self.images['windows', 'Edition.dll'] = b'variant one'
        self.images['windows', 'Optional.dll'] = b'not supplied'
        self.write_pins({'Edition.dll': 'library', 'Optional.dll': 'library', 'other.dll': 'calibration'})
        (self.game/'Edition.dll').write_bytes(b'variant two')
        code, text = self.run_setup('--name', 'windows')
        self.assertEqual(code, 0, text)
        self.assertIn('2 optional library files', text)
        self.assertFalse((self.cache/'windows/Edition.dll').exists())
        self.settings.write_text('[originals]\nwindows="game"\n')
        code, text = self.run_setup('--name', 'windows', '--check')
        self.assertEqual(code, 0, text)
        self.assertIn('2 optional library files', text)
        (self.game/'other.dll').unlink()
        code, text = self.run_setup('--name', 'windows', '--check')
        self.assertEqual(code, 1)
        self.assertIn('other.dll', text)
        self.assertNotIn('Optional.dll', text)

    def test_configured_external_folder_is_preserved_even_when_missing_an_input(self):
        self.settings.write_text('[originals]\nwindows="existing"\n')
        existing = self.root/'existing'
        existing.mkdir()
        (existing/'Launcher.exe').write_bytes(b'original')
        code, text = self.run_setup('--name', 'windows')
        self.assertEqual(code, 1)
        self.assertIn('read-only', text)
        self.assertFalse((existing/'other.dll').exists())
        self.assertEqual(Config(self.root).original('client'), existing/'Launcher.exe')
        self.assertFalse(self.cache.exists())

    def test_linked_parent_rejected_and_unrelated_folder_preserved(self):
        self.cache.mkdir(parents=True)
        (self.cache/'windows').symlink_to(self.game)
        self.assertEqual(self.run_setup('--name', 'windows')[0], 1)
        with self.assertRaisesRegex(ReconError, 'unsafe original cache'):
            Config(self.root).original('client')

    def test_partial_setup_keeps_other_groups_and_never_downloads_on_check(self):
        code, out = self.run_setup('--offline')
        self.assertEqual(code, 1)
        self.assertIn('linux', out)
        self.assertIn('editor', out)
        self.assertIn('windows 2 verified', out)
        self.assertEqual(Config(self.root).original('client').read_bytes(), b'original')

    def test_linux_download_flag_pins_and_reuse(self):
        c = Config(self.root)
        c.data['original_setup'] = dict(linux=originals_linux._INSTALLER)
        with patch.object(__main__, 'Config', return_value=c), patch.object(originals_linux, 'acquire') as fetch:
            self.assertEqual(self.run_setup('--check', '--name', 'linux')[0], 1)
            fetch.assert_not_called()
            fetch.return_value = self.images | {('linux_amd64', 'bf2'): b'wrong'}
            self.assertEqual(self.run_setup('--offline', '--name', 'linux')[0], 1)
            self.assertFalse(fetch.call_args.kwargs['download'])
            self.assertFalse(self.cache.exists())
            fetch.return_value = self.images
            self.assertEqual(self.run_setup('--name', 'linux')[0], 0)
            self.assertTrue(fetch.call_args.kwargs['download'])
            self.assertEqual(self.run_setup('--name', 'linux')[0], 0)
            self.assertEqual(fetch.call_count, 2)
            self.assertEqual(c.original('server').read_bytes(), b'amd64')

    def test_editor_requires_references_as_well_as_primary_images(self):
        target = self.cache/'editor'
        target.mkdir(parents=True)
        lock = self.root/'targets/sources/editor.lock'
        lock.parent.mkdir()
        lock.write_text(''.join(f'{name}\t{len(data)}\t{sha256(data).hexdigest()}\n' for name, data in
                                [('BF2Editor.exe', b'editor'), ('Example_r.dll', b'reference')]))
        (target/'BF2Editor.exe').write_bytes(b'editor')
        self.assertIn('Example_r.dll', self.run_setup('--name', 'editor', '--check')[1])
        (target/'Example_r.dll').write_bytes(b'reference')
        self.assertEqual(self.run_setup('--name', 'editor', '--check')[0], 0)
        (target/'Example_r.dll').write_bytes(b'wrong')
        self.assertEqual(self.run_setup('--name', 'editor')[0], 1)

    def test_config_and_argument_errors(self):
        for args in [('--name', 'typo'), ('--resolve',), ('--update',)]:
            self.assertEqual(self.run_setup(*args)[0], 2)
        self.assertEqual(self.cli('setup', '--only', 'ref', '--offline').returncode, 2)
        for body in ['[original_setup.linux]\nurl="http://example.invalid"', 'original_setup=1',
                     '[original_setup.windows]\ncommand=true', '[original_setup]\nunknown=true',
                     '[original_setup.windows]\nspecial_forces=1']:
            self.settings.write_text(body)
            with self.assertRaises(ReconError):
                Config(self.root)
        self.settings.unlink()
        self.configure('[original_setup.windows]\ncommand="no"')
        with self.assertRaisesRegex(ReconError, 'only in recon.local.toml'):
            Config(self.root)

    def test_explicit_disc_mode_does_not_fall_back_to_the_installed_game(self):
        self.settings.write_text('[original_setup.windows]\nspecial_forces=false\n')
        code, text = self.run_setup('--name', 'windows')
        self.assertEqual(code, 1)
        self.assertIn('sources.patch150.path', text)
        self.assertFalse(self.cache.exists())
        with patch('recon.originals_disc.acquire', return_value=self.images) as disc:
            self.assertEqual(self.run_setup('--name', 'windows')[0], 0)
            self.assertFalse(disc.call_args.args[1]['special_forces'])

    def test_local_example_accepts_both_routes_without_activating_empty_overrides(self):
        example = (PACKAGE_ROOT/'recon.local.example.toml').read_text()
        (self.root/'recon.toml').write_bytes((PACKAGE_ROOT/'recon.toml').read_bytes())
        self.settings.write_text(example)
        config = Config(self.root)
        linux = config.data['original_setup']['linux']
        self.assertEqual(linux['path'], '')
        self.assertIn(linux['url'], example)
        self.assertIn(linux['sha256'], example)
        self.assertIn(originals_linux._CACHE, example)
        self.assertEqual(config.data['media']['bf2_install'], '')
        self.assertEqual(config.data['media']['bf2_disc'], '')
        self.assertEqual(config.data['original_setup']['windows']['patch141'], '')
        self.assertEqual(config.data['sources']['patch150']['path'], '')
        with (patch('recon.originals_windows.acquire') as installed,
              patch('recon.originals_disc.acquire') as disc):
            originals_setup._windows(config, offline=True)
            installed.assert_called_once_with(config, installed=None)
            self.settings.write_text(example.replace('bf2_install = ""', 'bf2_install = "game"'))
            config = Config(self.root)
            originals_setup._windows(config, offline=True)
            installed.assert_called_with(config, installed=self.game)
            disc.assert_not_called()
            before, after = example.split('[sources.patch150]')
            sample = before+'[sources.patch150]'+after.replace('path = ""', 'path = "patch150.exe"', 1)
            for first in ('', 'patch141.exe'):
                self.settings.write_text(sample.replace('bf2_disc = ""', 'bf2_disc = "game.iso"')
                                         .replace('patch141 = ""', f'patch141 = "{first}"'))
                config = Config(self.root)
                originals_setup._windows(config, offline=True)
                disc.assert_called_with(config, {'patch141': first}, offline=True)
