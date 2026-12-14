"""Offline tests with synthetic ELF markers and a shell header that must never run."""
import gzip
import hashlib
import io
from pathlib import Path
import tarfile
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import extract, inventory, originals_linux as linux
from recon.config import ReconError


def member(name, data=b'', kind=tarfile.REGTYPE):
    info = tarfile.TarInfo(name)
    info.type, info.size = kind, len(data)
    return info.tobuf()+data+bytes(-len(data) % 512)


def archive(parts):
    return gzip.compress(b''.join(parts)+bytes(1024), mtime=0)


def sha(data):
    return hashlib.sha256(data).hexdigest()


class LinuxOriginals(unittest.TestCase):
    def setUp(self):
        folder = self.enterContext(tempfile.TemporaryDirectory())
        self.config = SimpleNamespace(root=Path(folder).resolve())
        self.installer = self.config.root/'source.tgz'
        self.cache = self.config.root/linux._CACHE
        self.ref = self.config.root/'targets/inventory.csv'
        self.ref.parent.mkdir()
        self.expected, self.members, self.rows = {}, [], []
        for arch, bits in [('ia-32', 32), ('amd-64', 64)]:
            root = 'linux_'+arch.replace('-', '')
            for name in ['bf2', 'libaidll.so', 'libdice_py.so']:
                data = b'\x7fELF'+bytes([bits//32])+bytes(32)+name.encode()
                self.expected[root, name] = data
                self.members.append(member(f'./bin/{arch}/{name}', data))
                self.rows.append(dict(root=root, file=name, bits=bits, format='ELF', size=len(data),
                                      sha256=sha(data)))
        self.ref.write_bytes(inventory.csv_bytes(inventory.FIELDS, self.rows))
        self.opener = self.enterContext(patch.object(linux.urllib.request, 'build_opener'))
        self.request = self.opener.return_value.open
        self.request.side_effect = AssertionError('unexpected download')

    def fixture(self, members=None, *, extra=b'', bad_header=False, bad_payload=False):
        parts = [member('./bin', kind=tarfile.DIRTYPE), member('./ignored', b'unselected')]
        inner = archive(parts+(self.members if members is None else members))
        digest = '0'*32 if bad_payload else hashlib.md5(inner).hexdigest()
        declared = 0 if bad_header else len(inner)
        header = f'#!/bin/sh\nMD5="{digest}"\nfilesizes="{declared}"\nexit 1\n'.encode()
        outer = archive([member(linux._SCRIPT, header+inner), extra])
        self.installer.write_bytes(outer)
        spec = dict(linux._INSTALLER, size=len(outer), sha256=sha(outer))
        entry = extract.Entry('', len(outer), hashlib.md5(outer).hexdigest(), 0, 0, 0, 0, 0, 0)
        self.enterContext(patch.multiple(linux, _INSTALLER=spec, _OFFSET=len(header),
                                         _LENGTH=len(inner), _PAYLOAD_MD5=digest, _CACHE_ENTRY=entry))
        return spec | dict(path=self.installer.name)

    def test_local_read_only_and_missing_does_not_download(self):
        spec = self.fixture()
        with patch('subprocess.Popen', side_effect=AssertionError('ran a program')):
            for download in (False, True):
                self.assertEqual(linux.acquire(self.config, spec, download=download), self.expected)
        self.installer.unlink()
        with self.assertRaises(ReconError):
            linux.acquire(self.config, spec, download=True)
        self.assertFalse(self.cache.parent.exists())

    def test_only_pinned_source_and_explicit_download(self):
        linux.validate(linux._INSTALLER)
        for bad in [dict(url='https://example.invalid/other'), dict(size=1), dict(sha256='0'*64),
                    dict(path=['test']), dict(output='elsewhere')]:
            with self.assertRaises(ReconError):
                linux.acquire(self.config, linux._INSTALLER | bad, download=True)
        with self.assertRaises(ReconError):
            linux.acquire(self.config, linux._INSTALLER)
        self.assertFalse(self.cache.parent.exists())

    def respond(self, content):
        response = io.BytesIO(content)
        response.status = 200
        self.request.side_effect = None
        self.request.return_value = response

    def test_setup_fills_verified_cache_once_and_refuses_corruption(self):
        self.fixture()
        data = self.installer.read_bytes()
        spec = linux._INSTALLER
        for bad in (data[:-1], data+b'x', data[:-1]+b'x'):
            self.respond(bad)
            with self.assertRaises(ReconError):
                linux.acquire(self.config, spec, download=True)
            self.assertFalse(list(self.cache.parent.iterdir()))
        self.request.reset_mock()
        self.respond(data)
        for download in (True, True, False):
            self.assertEqual(linux.acquire(self.config, spec, download=download), self.expected)
        self.assertEqual(self.cache.read_bytes(), data)
        self.cache.write_bytes(data[:-1]+b'x')
        with self.assertRaisesRegex(ReconError, 'SHA-256'):
            linux.acquire(self.config, spec, download=True)
        self.request.assert_called_once_with(spec['url'], timeout=60)
        with self.assertRaisesRegex(ReconError, 'redirect'):
            linux._NoRedirect().redirect_request(None)

    def test_refuse_linked_input_and_cache_ancestors(self):
        spec = self.fixture()
        alias = self.config.root/'alias'
        alias.symlink_to(self.installer)
        with self.assertRaises(ReconError):
            linux.acquire(self.config, spec | dict(path=alias.name))
        (self.config.root/'cache').symlink_to(self.config.root, target_is_directory=True)
        with self.assertRaises(ReconError):
            linux.acquire(self.config, linux._INSTALLER, download=True)
        self.assertFalse((self.config.root/'downloads').exists())

    def test_only_six_distinct_regular_members_within_bounds(self):
        for parts in [self.members[:-1], self.members+self.members[:1],
                      self.members+[member('../escape')], self.members+[member('link', kind=tarfile.SYMTYPE)],
                      self.members+[member('link', kind=tarfile.LNKTYPE)]]:
            with self.assertRaises(ReconError):
                linux.acquire(self.config, self.fixture(parts))
        with patch.object(linux, '_MAX_TOTAL', 10), self.assertRaisesRegex(ReconError, 'expansion'):
            linux.acquire(self.config, self.fixture())
        for options in [dict(bad_header=True), dict(bad_payload=True), dict(extra=member('other'))]:
            with self.assertRaises(ReconError):
                linux.acquire(self.config, self.fixture(**options))

    def test_required_inventory_sizes_hashes_and_identities(self):
        spec = self.fixture()
        for rows in [self.rows[:-1], self.rows+self.rows[:1],
                     [dict(self.rows[0], size=23)]+self.rows[1:],
                     [dict(self.rows[0], sha256='0'*64)]+self.rows[1:]]:
            self.ref.write_bytes(inventory.csv_bytes(inventory.FIELDS, rows))
            with self.assertRaises(ReconError):
                linux.acquire(self.config, spec)
