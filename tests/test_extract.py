import hashlib
import os
from pathlib import Path
import struct
import unittest

from recon.config import Config, ReconError
from recon.extract import safe_path
from extract_support import cabinet, installer, sfx
from support import RootCase


class ExtractTests(RootCase):
    def setUp(self):
        super().setUp()
        self.entries = [
            {'path': 'Client.EXE', 'data': b'stored program'},
            {'path': 'Render.dll', 'data': b'deflated payload'*6000, 'deflated': True, 'volume': 2},
            {'path': 'Alias.dll', 'data': b'deflated payload'*6000, 'previous': 1},
            {'path': 'manual.bin', 'data': b'other', 'groups': ['Support']},
        ]
        self.install(self.entries)

    def install(self, entries, blob=None):
        self.entries = entries
        data = installer(entries) if blob is None else blob
        (self.root/'patch.exe').write_bytes(data)
        self.configure(f'''[sources.fixture]
kind = "sfx-cabinet"
size = {len(data)}
sha256 = "{hashlib.sha256(data).hexdigest()}"
select = ["*.exe", "*.dll"]
output = "cache/originals/fixture"
''')
        (self.root/'recon.local.toml').write_text('[sources.fixture]\npath="patch.exe"\n')

    @property
    def output(self):
        return self.root/'cache/originals/fixture'

    @property
    def lock(self):
        return self.root/'targets/sources/fixture.lock'

    def extract(self, *args, check=True):
        return self.cli('extract', 'fixture', *args, check=check)

    def test_listing_and_all_without_hash_check(self):
        with (self.root/'recon.local.toml').open('a') as stream:
            stream.write('sha256="'+'0'*64+'"\n')
        selected = self.extract('--list').stdout
        self.assertEqual(len(selected.splitlines()), 4)
        self.assertIn('Client.EXE\t14\t'+hashlib.md5(b'stored program').hexdigest(), selected)
        self.assertIn('Root - Binaries\tcabinet-link', selected)
        self.assertNotIn('manual.bin', selected)
        self.assertIn('Support/manual.bin', self.extract('--list', '--all').stdout)
        self.assertFalse(self.output.exists())
        self.assertFalse((self.root/'state/extract/fixture.json').exists())

    def test_extract_stored_deflated_link_and_second_volume(self):
        result = self.extract()
        self.assertIn('4 descriptors; 3 selected;', result.stdout)
        self.assertIn('source SHA-256 100%', result.stderr)
        for entry in self.entries[:3]:
            self.assertEqual((self.output/entry['path']).read_bytes(), entry['data'])
        self.assertFalse((self.output/'Support').exists())

    def test_all_and_out(self):
        self.extract('--all', '--out', 'cache/other', '--write-lock')
        self.assertEqual((self.root/'cache/other/Support/manual.bin').read_bytes(), b'other')
        self.assertIn('Support/manual.bin', self.lock.read_text())
        self.extract('--check', '--out', 'cache/other', '--all')

    def test_resume_keeps_verified_files(self):
        self.extract('--write-lock')
        unchanged = self.output/'Render.dll'
        before = unchanged.stat().st_mtime_ns
        (self.output/'Client.EXE').unlink()
        result = self.extract()
        self.assertIn('14 bytes written; 2 kept', result.stdout)
        self.assertIn('source SHA-256 remembered', result.stderr)
        self.assertEqual(unchanged.stat().st_mtime_ns, before)
        self.assertEqual((self.output/'Client.EXE').read_bytes(), b'stored program')

    def test_resume_replaces_differing_file(self):
        self.extract()
        (self.output/'Client.EXE').write_bytes(b'broken program')
        self.extract()
        self.assertEqual((self.output/'Client.EXE').read_bytes(), b'stored program')

    def test_resume_cleans_interrupted_staging_file_with_all(self):
        self.output.mkdir(parents=True)
        temporary = self.output/('.extract-'+hashlib.sha256(b'Client.EXE').hexdigest())
        temporary.write_bytes(b'interrupted write')
        self.extract('--all', '--write-lock')
        self.assertFalse(temporary.exists())
        self.extract('--all', '--check')

    def test_staging_symlink_is_refused(self):
        self.output.mkdir(parents=True)
        victim = self.root/'victim'
        victim.write_bytes(b'preserved')
        temporary = self.output/('.extract-'+hashlib.sha256(b'Client.EXE').hexdigest())
        temporary.symlink_to(victim)
        self.assertIn('unsafe temporary output', self.extract(check=False).stderr)
        self.assertEqual(victim.read_bytes(), b'preserved')

    def test_corrupt_block_md5_leaves_no_file(self):
        self.install([{'path': 'bad.dll', 'data': b'expected', 'payload': b'bad data', 'deflated': True}])
        result = self.extract(check=False)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('MD5 mismatch', result.stderr)
        self.assertEqual(list(self.output.iterdir()), [])

    def test_bad_hash_never_creates_output_or_receipt(self):
        with (self.root/'recon.local.toml').open('a') as stream:
            stream.write('sha256="'+'0'*64+'"\n')
        result = self.extract(check=False)
        self.assertIn('source SHA-256 mismatch', result.stderr)
        self.assertFalse(self.output.exists())
        self.assertFalse((self.root/'state/extract/fixture.json').exists())

    def test_size_is_checked_even_for_list(self):
        with (self.root/'patch.exe').open('ab') as stream:
            stream.write(b'x')
        self.assertIn('source size mismatch', self.extract('--list', check=False).stderr)

    def test_hash_receipt_invalidated_by_modification_time_and_pin(self):
        self.extract()
        source = self.root/'patch.exe'
        info = source.stat()
        os.utime(source, ns=(info.st_atime_ns, info.st_mtime_ns+1000000))
        self.assertNotIn('remembered', self.extract().stderr)
        with (self.root/'recon.local.toml').open('a') as stream:
            stream.write('sha256="'+'0'*64+'"\n')
        self.assertIn('SHA-256 mismatch', self.extract(check=False).stderr)

    def test_truncated_records_and_trailer(self):
        good = installer(self.entries)
        for blob in (good[:-1], good+b'trailer', good+b'x\0Disk1/x\0v\0', good[:0x310]):
            with self.subTest(length=len(blob)):
                self.install(self.entries, blob)
                self.assertNotEqual(self.extract('--list', check=False).returncode, 0)

    def test_refused_paths_in_every_descriptor_even_unselected(self):
        for path in ('/bad.dll', '\\bad.dll', '../bad.dll', 'sub/../bad.dll', 'C:bad.dll',
                     'C:/bad.dll', '//host/bad.dll', 'sub//bad.dll',
                     'sub/', './bad.dll', 'a./bad.dll', 'a /bad.dll', 'CON.dll', 'COM1.dll', 'bad?.dll'):
            with self.subTest(path=path):
                self.install([{'path': path, 'data': b'bad'}])
                self.assertNotEqual(self.extract('--list', check=False).returncode, 0)
        self.install([{'path': 'bad.dll', 'directory': '/root', 'data': b'bad'}])
        self.assertIn('unsafe pathname', self.extract('--list', check=False).stderr)

    def test_nul_path_is_refused(self):
        # Container strings are NUL-terminated; a NUL cannot occur inside their
        # decoded value. The destination boundary still rejects it explicitly.
        with self.assertRaises(ReconError):
            safe_path('bad\0.dll')

    def test_backslashes_normalized(self):
        self.install([{'path': 'sub\\good.dll', 'data': b'good'}])
        self.extract()
        self.assertEqual((self.output/'sub/good.dll').read_bytes(), b'good')

    def test_later_mapped_descriptor_wins(self):
        self.install([{'path': 'same.dll', 'data': b'old'}, {'path': 'same.dll', 'data': b'new'}])
        self.extract('--write-lock')
        self.assertEqual((self.output/'same.dll').read_bytes(), b'new')
        self.assertEqual(len(self.extract('--list', '--all').stdout.splitlines()), 3)

    def test_two_unranked_candidates_report_groups_and_hashes(self):
        self.install([{'path': 'same.dll', 'data': b'old', 'groups': []},
                      {'path': 'same.dll', 'data': b'new', 'groups': []}])
        result = self.extract('--list', check=False)
        self.assertIn('undecided destination same.dll', result.stderr)
        self.assertIn('descriptor 0 groups=[]', result.stderr)
        self.assertIn('descriptor 1 groups=[]', result.stderr)
        self.assertIn(hashlib.md5(b'new').hexdigest(), result.stderr)

    def test_groups_map_destinations_and_skip_other_languages(self):
        self.install([{'path': 'tool.dll', 'data': b'pb', 'groups': ['Root - PunkBuster']},
                      {'path': 'help.dll', 'data': b'English', 'groups': ['Support - English']},
                      {'path': 'help.dll', 'data': b'French', 'groups': ['Support - French']}])
        self.extract()
        self.assertEqual((self.output/'pb/tool.dll').read_bytes(), b'pb')
        self.assertEqual((self.output/'Support/help.dll').read_bytes(), b'English')

    def test_unknown_group_rejected(self):
        self.install([{'path': 'bad.dll', 'groups': ['unknown']}])
        self.assertIn('unmapped patch group', self.extract('--list', check=False).stderr)

    def test_lock_write_match_and_mismatch(self):
        self.extract('--write-lock')
        lines = self.lock.read_text().splitlines()
        self.assertEqual(lines, sorted(lines))
        self.assertEqual(len(lines), 3)
        self.assertIn('lock matches (3 files)', self.extract('--check').stdout)
        self.extract()
        old = self.lock.read_text()
        self.lock.write_text(old.replace(hashlib.sha256(b'stored program').hexdigest(), '0'*64))
        for args in (('--check',), ()):
            self.assertIn('differing: Client.EXE', self.extract(*args, check=False).stderr)
        self.assertNotEqual(self.lock.read_text(), old)
        self.extract('--write-lock')
        self.assertEqual(self.lock.read_text(), old)

    def test_check_missing_extra_selected_and_differing_rows(self):
        self.extract('--write-lock')
        (self.output/'Alias.dll').unlink()
        (self.output/'Render.dll').write_bytes(b'wrong')
        (self.output/'extra.DLL').write_bytes(b'extra')
        (self.output/'unselected.bin').write_bytes(b'ignored')
        result = self.extract('--check', check=False)
        for message in ('missing: Alias.dll', 'differing: Render.dll', 'extra-selected: extra.DLL'):
            self.assertIn(message, result.stderr)
        self.assertNotIn('unselected.bin', result.stderr)

    def test_extraction_refuses_extra_selected_files(self):
        self.extract('--write-lock')
        (self.output/'extra.dll').write_bytes(b'extra')
        self.assertIn('extra-selected: extra.dll', self.extract(check=False).stderr)
        self.assertIn('extra-selected: extra.dll', self.extract('--write-lock', check=False).stderr)

    def test_check_needs_no_patch(self):
        self.extract('--write-lock')
        (self.root/'patch.exe').unlink()
        self.extract('--check')

    def test_missing_and_malformed_lock(self):
        self.assertIn('lock missing', self.extract('--check', check=False).stderr)
        self.extract('--write-lock')
        for text in ('a\t2\tbad\n', '../a\t1\t'+'0'*64+'\n', self.lock.read_text()*2):
            self.lock.write_text(text)
            self.assertNotEqual(self.extract('--check', check=False).returncode, 0)

    def test_output_links_and_ancestor_links_are_refused(self):
        elsewhere = self.root/'elsewhere'
        elsewhere.mkdir()
        (self.root/'linked').symlink_to(elsewhere, target_is_directory=True)
        for out in ('linked', 'linked/nested'):
            self.assertNotEqual(self.extract('--out', out, check=False).returncode, 0)
        self.extract()
        (self.output/'Client.EXE').unlink()
        (self.output/'Client.EXE').symlink_to(elsewhere/'victim')
        self.assertNotEqual(self.extract(check=False).returncode, 0)
        self.assertFalse((elsewhere/'victim').exists())
        self.assertEqual(list(elsewhere.iterdir()), [])

    def test_nested_output_symlink_and_case_collision(self):
        self.install([{'path': 'nested/good.dll', 'data': b'good'}])
        self.output.mkdir(parents=True)
        target = self.root/'elsewhere'
        target.mkdir()
        (self.output/'nested').symlink_to(target, target_is_directory=True)
        self.assertNotEqual(self.extract(check=False).returncode, 0)
        self.assertEqual(list(target.iterdir()), [])
        (self.output/'nested').unlink()
        (self.output/'Nested').mkdir()
        self.assertIn('ambiguous case', self.extract(check=False).stderr)

    def test_link_validation(self):
        for entry in ({'previous': 0}, {'previous': 100}, {'links': 4}):
            self.install([{'path': 'bad.dll', 'data': b'bad', **entry}])
            self.assertNotEqual(self.extract(check=False).returncode, 0)
            self.assertFalse((self.output/'bad.dll').exists())
        self.install([{'path': 'head.dll', 'data': b'head'},
                      {'path': 'alias.dll', 'data': b'different', 'previous': 0}])
        self.assertIn('invalid cabinet link', self.extract(check=False).stderr)

    def test_cabinet_bounds_cycles_and_deflate_block_errors(self):
        for mode in ('format', 'counts', 'directory', 'record', 'cycle', 'group-range', 'block-size', 'offset', 'volume'):
            with self.subTest(mode=mode):
                records = cabinet([{'path': 'bad.dll', 'data': b'bad', 'deflated': True}])
                header = bytearray(records['Disk1/data1.hdr'])
                record = 548
                if mode == 'format':
                    header[4] ^= 1
                elif mode == 'counts':
                    struct.pack_into('<I', header, 32+40, 100000)
                elif mode == 'directory':
                    struct.pack_into('<H', header, record+62, 100)
                elif mode == 'record':
                    struct.pack_into('<I', header, 32+44, len(header))
                elif mode in ('cycle', 'group-range'):
                    node = 32+struct.unpack_from('<I', header, 32+0x3e)[0]
                    desc = 32+struct.unpack_from('<I', header, node+4)[0]
                    struct.pack_into('<I', header, node+8 if mode == 'cycle' else desc+26,
                                     node-32 if mode == 'cycle' else 20)
                elif mode == 'block-size':
                    records['Disk1/data1.cab'] = bytes(64)+b'\0\0'
                elif mode == 'offset':
                    struct.pack_into('<Q', header, record+18, 999999)
                elif mode == 'volume':
                    struct.pack_into('<H', header, record+85, 3)
                records['Disk1/data1.hdr'] = bytes(header)
                self.install([], sfx(records))
                self.assertNotEqual(self.extract(check=False).returncode, 0)

    def test_source_validation_and_option_combinations(self):
        for text in ('kind="unknown"', 'size=-1', 'sha256="bad"', 'select=[]', 'output=""'):
            (self.root/'recon.local.toml').write_text('[sources.fixture]\npath="patch.exe"\n'+text+'\n')
            self.assertNotEqual(self.extract('--list', check=False).returncode, 0)
        (self.root/'recon.local.toml').write_text('[sources.fixture]\npath="patch.exe"\n')
        for args in (('--list', '--check'), ('--list', '--out', 'other'), ('--check', '--write-lock')):
            self.assertIn('incompatible', self.extract(*args, check=False).stderr)
        self.assertIn('unknown source', self.cli('extract', 'absent').stderr)

    def test_windows_fallback_and_explicit_root(self):
        self.extract()
        with (self.root/'recon.toml').open('a') as stream:
            stream.write('''
[sources.patch150]
kind = "sfx-cabinet"
size = 1
sha256 = "'''+ '0'*64 +'''"
select = ["*.exe"]
output = "cache/originals/fixture"
[originals]
windows = ""
[inventory]
case_insensitive_roots = ["windows"]
[programs.client]
root = "windows"
file = "CLIENT.exe"
''')
        self.assertEqual(Config(self.root).original('client'), self.output/'Client.EXE')
        with (self.root/'recon.local.toml').open('a') as stream:
            stream.write('[originals]\nwindows="explicit"\n')
        (self.root/'explicit').mkdir()
        (self.root/'explicit/CLIENT.exe').write_bytes(b'explicit')
        self.assertEqual(Config(self.root).original('client'), self.root/'explicit/CLIENT.exe')
        (self.root/'recon.local.toml').write_text('[sources.patch150]\noutput="missing"\n')
        with self.assertRaisesRegex(ReconError, 'recon extract patch150'):
            Config(self.root).original('client')


if __name__ == '__main__':
    unittest.main()
