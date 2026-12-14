"""Local setup adapter tests using a disposable CLI and tiny synthetic pins."""
from hashlib import sha256
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import ANY, patch

from recon import originals_disc as disc
from recon.config import ReconError


def pin(data):
    return len(data), sha256(data).hexdigest()


# Mirror the install argument order and publication protocol. No game, media,
# other executable or external service is used by the fixture.
CLI = r'''
from hashlib import sha256
import os
from pathlib import Path
import sys
assert sys.argv[1] == 'install' and sys.argv[7:] in ([], ['--no-special-forces'])
image, first, second, support, manifest = map(Path, sys.argv[2:7])
assert image.name == 'my disc' and image.exists()
included = sys.argv[3] == '-'
patch141 = b'first' if included else first.read_bytes()
assert patch141 == b'first' and second.read_bytes() == b'second'
assert not support.exists() and support.parent == Path.cwd()
assert os.environ['HOME'] == os.environ['TMPDIR'] == str(support.parent)
assert not os.getenv('EXAMPLE_SECRET') and not os.getenv('PYTHONPATH')
assert sys.stdin.read() == ''
setup = support / 'Setup'
setup.mkdir(parents=True)
root = 'GameData/1.50-48'
game = support / root
game.mkdir(parents=True)
(game/'a.dll').write_bytes(b'image')
(game/'unrelated.dll').write_bytes(b'unrelated')
ids = ['0'*64]*3 + [sha256(b).hexdigest() for b in (patch141,second.read_bytes(),manifest.read_bytes())]
receipt = ['openbf2-setup-v1',*ids,'generation='+root]
if included:
    edition = 'complete-base' if sys.argv[7:] else 'complete'
    receipt = ['openbf2-setup-v3', *(['0'*64]*3), *ids, 'edition='+edition, receipt[-1]]
(setup/'Receipt-48.txt').write_text('\n'.join(receipt)+'\n')
(setup/'Current.txt').write_text(root+'\nReceipt-48.txt\n')
print('Published /untrusted/path')
'''


class Disc(unittest.TestCase):
    def setUp(self):
        self.root = root = Path(self.enterContext(TemporaryDirectory())).resolve()
        self.spec = dict(command='local command', manifest='edition.tsv', patch141='first patch')
        self.old = root/self.spec['patch141']
        self.new = root/'second patch'
        self.old.write_bytes(b'first')
        self.new.write_bytes(b'second')
        self.manifest = root/self.spec['manifest']
        self.manifest.write_text('synthetic metadata')
        self.image = root/'my disc'
        self.image.write_bytes(b'image file')
        self.command = root/self.spec['command']
        self.cli()
        self.cache = root/'cache'
        self.cache.mkdir()
        (self.cache/'preserved').write_text('preserved')
        self.pins = {'1.41': pin(b'first'), '1.50': pin(b'second')}
        self.enterContext(patch.object(disc, '_PATCHES', self.pins))
        self.enterContext(patch.dict(os.environ, EXAMPLE_SECRET='never sent'))
        patch150 = dict(path=self.new.name, size=self.pins['1.50'][0], sha256=self.pins['1.50'][1])
        self.config = SimpleNamespace(root=root, data=dict(media=dict(bf2_disc=self.image.name),
                                                           sources=dict(patch150=patch150)))
        row = dict(root='windows', format='PE', file='A.dll', size='5', sha256=pin(b'image')[1])
        self.enterContext(patch.object(disc.originals_windows.inventory, 'read_reference', return_value=[row]))

    def cli(self, extra=''):
        self.command.write_text('#!'+sys.executable+'\n'+CLI+'\n'+extra+'\n')
        self.command.chmod(0o700)

    def acquire(self):
        return disc.acquire(self.config, self.spec)

    def clean(self):
        self.assertEqual(list(self.cache.iterdir()), [self.cache/'preserved'])
        self.assertEqual((self.cache/'preserved').read_text(), 'preserved')

    def test_command_isolated_and_only_inventory_bytes_returned(self):
        result = {('windows', 'A.dll'): b'image'}
        self.assertEqual(self.acquire(), result)
        self.clean()
        self.image.unlink()
        self.image.mkdir()
        self.assertEqual(self.acquire(), result)
        self.clean()

    def test_reject_bad_inputs_before_start(self):
        with patch.object(disc, '_install', side_effect=AssertionError('launched unexpectedly')):
            for path, data, error in ((self.old,b'short',r'1.41 patch SHA-256'),
                                      (self.old,b's',r'1.41 patch size'),
                                      (self.new,b'other!',r'1.50 patch SHA-256'),
                                      (self.new,b'',r'1.50 patch size')):
                original = path.read_bytes()
                path.write_bytes(data)
                with self.assertRaisesRegex(ReconError, error):
                    self.acquire()
                path.write_bytes(original)
            self.command.chmod(0o600)
            with self.assertRaisesRegex(ReconError, 'executable'):
                self.acquire()
            self.spec['command'] = self.spec['patch141']
            self.old.chmod(0o700)
            with self.assertRaisesRegex(ReconError, 'separate'):
                self.acquire()
            self.spec['command'] = ''
            with self.assertRaisesRegex(ReconError, 'command'):
                self.acquire()
        self.clean()

    def test_no_receipt_redirects_or_publication_from_changed_inputs(self):
        for code in ("(setup/'Current.txt').write_text('../../elsewhere\\nReceipt-48.txt\\n')",
                     "(setup/'Current.txt').write_text(root+'\\nReceipt-49.txt\\n')",
                     "(setup/'Receipt-48.txt').unlink(); (setup/'Receipt-48.txt').symlink_to(first)",
                     "(setup/'Receipt-48.txt').write_text('overflow'*1000)",
                     "(setup/'Receipt-48.txt').write_text('\\n'.join(receipt[:-1]+['generation='+root+'1'])+'\\n')",
                     "(setup/'Receipt-48.txt').write_text('\\n'.join(receipt[:-2]+['0'*64,receipt[-1]])+'\\n')",
                     "game.rename(support/'other'); game.symlink_to(support/'other')",
                     "manifest.write_text('changed')"):
            with self.subTest(code=code), patch.object(disc.originals_windows, 'acquire', side_effect=AssertionError):
                self.cli(code)
                with self.assertRaises(ReconError):
                    self.acquire()
                self.clean()

    def test_older_and_complete_receipts_and_edition_consistency(self):
        self.cli('''version, edition, count = (2,'deluxe',1) if image.is_file() else (3,'complete',6)
suffix = '-base' if sys.argv[7:] else ''
payload = ['openbf2-setup-v'+str(version)]+['0'*64]*count + ids[-3:] + ['edition='+edition+suffix,receipt[-1]]
(setup/'Receipt-48.txt').write_text('\\n'.join(payload)+'\\n')''')
        self.spec['special_forces'] = False
        self.assertTrue(self.acquire())
        self.image.unlink()
        self.image.mkdir()
        self.spec.pop('special_forces')
        self.assertTrue(self.acquire())
        self.cli("""(setup/'Receipt-48.txt').write_text('\\n'.join(
    ['openbf2-setup-v2', *ids, 'edition=complete', receipt[-1]])+'\\n')""")
        with self.assertRaisesRegex(ReconError, 'Deluxe receipt'):
            self.acquire()
        self.clean()

    def test_default_install_and_explicit_base_only_switch(self):
        self.cli("assert sys.argv[7:] == []")
        self.assertTrue(self.acquire())
        self.cli("assert sys.argv[7:] == ['--no-special-forces']")
        self.spec['special_forces'] = False
        self.assertTrue(self.acquire())
        self.spec['special_forces'] = 'false'
        with self.assertRaisesRegex(ReconError, 'boolean'):
            self.acquire()
        self.clean()

    def test_managed_complete_uses_the_embedded_patch_and_verifies_both_pins(self):
        self.old.unlink()
        self.spec = dict(special_forces=False)
        self.config.data['container'] = dict(extract_timeout=123)
        with patch('recon.setup_tool.prepare', return_value=(self.command, self.manifest, 3)) as prepare:
            self.cli("assert included and sys.argv[7:] == ['--no-special-forces']")
            self.assertEqual(disc.acquire(self.config, self.spec, offline=True), {('windows','A.dll'): b'image'})
            prepare.assert_called_once_with(self.root, ANY, self.image, False, offline=True, timeout=123)
            for index in (-5, -4):  # 1.41 and 1.50 precede manifest, edition, generation
                self.cli(f"receipt[{index}] = 'a'*64\n"
                         "(setup/'Receipt-48.txt').write_text('\\n'.join(receipt)+'\\n')")
                with self.subTest(index=index), self.assertRaises(ReconError):
                    self.acquire()
            self.cli("receipt = ['openbf2-setup-v1',*ids,'generation='+root]\n"
                     "(setup/'Receipt-48.txt').write_text('\\n'.join(receipt)+'\\n')")
            with self.assertRaises(ReconError):
                self.acquire()
        self.clean()

    def test_managed_detection_requires_external_patch_and_matching_version(self):
        self.spec = {}
        for version in (1, 2):
            with (patch('recon.setup_tool.prepare', return_value=(self.command, self.manifest, version)),
                  patch.object(disc, '_install', side_effect=AssertionError('missing external patch')),
                  self.assertRaises(ReconError)):
                self.acquire()
        self.spec['patch141'] = self.old.name
        self.cli("assert not included")
        with patch('recon.setup_tool.prepare', return_value=(self.command, self.manifest, 1)):
            self.assertTrue(self.acquire())
        # Valid regular receipt, but the probe identified a Deluxe disc.
        with (patch('recon.setup_tool.prepare', return_value=(self.command, self.manifest, 2)),
              patch.object(disc.originals_windows, 'acquire', side_effect=AssertionError('edition changed')),
              self.assertRaises(ReconError)):
            self.acquire()
        self.clean()

    def test_managed_patches_are_checked_before_preparing_the_tool(self):
        with patch('recon.setup_tool.prepare', side_effect=AssertionError('prepared unexpectedly')):
            self.spec = dict(patch141=self.old.name)
            self.old.write_bytes(b'wrong')
            with self.assertRaisesRegex(ReconError, '1.41'):
                self.acquire()
            self.spec = {}
            self.new.write_bytes(b'wrong!')
            with self.assertRaisesRegex(ReconError, '1.50'):
                self.acquire()
        self.clean()

    def test_failures_and_timeout_leave_no_content(self):
        self.cli("sys.stderr.write('private text'); sys.exit(7)")
        with self.assertRaisesRegex(ReconError, 'exit 7') as error:
            self.acquire()
        self.assertNotIn('private text', str(error.exception))
        self.clean()
        self.cli("import time; time.sleep(30)")
        self.config.data['container'] = dict(extract_timeout=1)
        with self.assertRaisesRegex(ReconError, 'timed out'):
            self.acquire()
        self.clean()

    def test_linked_cache_and_unpinned_bytes(self):
        self.cli("(game/'a.dll').write_bytes(b'other')")
        with self.assertRaisesRegex(ReconError, 'no inventory-pinned'):
            self.acquire()
        self.clean()
        target = self.root/'other'
        self.cache.rename(target)
        self.cache.symlink_to(target)
        with patch.object(disc, '_install', side_effect=AssertionError), self.assertRaises(ReconError):
            self.acquire()
        self.assertEqual(list(target.iterdir()), [target/'preserved'])
