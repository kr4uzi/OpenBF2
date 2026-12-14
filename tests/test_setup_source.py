"""Offline native setup source staging and Cargo replacement tests."""
import hashlib
import io
import json
import os
from pathlib import Path
import tarfile
import tempfile
import tomllib
import unittest
from unittest.mock import patch

from recon import setup_source as setup
from recon.config import ReconError


def archive(members):
    blob = io.BytesIO()
    with tarfile.open(fileobj=blob, mode='w:gz') as tar:
        for name, content in members:
            item = tarfile.TarInfo(name)
            if content not in (tarfile.SYMTYPE, tarfile.LNKTYPE):
                item.size = len(content)
                tar.addfile(item, io.BytesIO(content))
            else:
                item.type, item.linkname = content, '/outside'
                tar.addfile(item)
    return blob.getvalue()


def sha(data):
    return hashlib.sha256(data).hexdigest()


class Sources(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.cache = self.root/'cache/downloads'
        self.downloads = {}
        self.lock = 'version=4\n[[package]]\nname="rtptool"\n[[package]]\nname="openbf2-rtp-bridge"\n'
        for name in sorted(setup._CRATES):
            key = name+'-1.0.0'
            data = archive([(key+'/Cargo.toml', b'[package]'), (key+'/src/lib.rs', name.encode())])
            self.lock += (f'[[package]]\nname="{name}"\nversion="1.0.0"\nsource="{setup._REGISTRY}"\n'
                          f'checksum="{sha(data)}"\n')
            self.downloads[f'https://static.crates.io/crates/{name}/{key}.crate'] = data
        source = archive([(setup._SOURCE+'/core/rtp-bridge/Cargo.lock', self.lock.encode())])
        self.downloads[setup._URL] = source
        self.enterContext(patch.multiple(setup, _SIZE=len(source), _SHA256=sha(source)))
        self.open = self.enterContext(patch.object(setup.urllib.request, 'build_opener')).return_value.open
        self.open.side_effect = self.fetch

    def fetch(self, url, *, timeout):
        self.assertGreater(timeout, 0)
        stream = io.BytesIO(self.downloads[url])
        stream.status = 200
        return stream

    def work(self):
        return Path(tempfile.mkdtemp(dir=self.root, prefix='private work '))

    def test_isolated_replay_from_seven_verified_cache_entries(self):
        original = os.environ.get('CARGO_HOME')
        for offline in (False, True):
            work = self.work()
            source = setup.prepare(self.root, work, offline=offline)
            self.assertEqual((source/'core/rtp-bridge/Cargo.lock').read_text(), self.lock)
            home = work/'cargo-home'
            config = tomllib.loads((home/'config.toml').read_text())
            self.assertTrue(config['net']['offline'])
            replacement = config['source']['crates-io']['replace-with']
            vendor = Path(config['source'][replacement]['directory'])
            self.assertEqual(vendor, home/'vendor')
            self.assertEqual(len(list(vendor.iterdir())), 6)
            for name in setup._CRATES:
                folder = vendor/(name+'-1.0.0')
                checks = json.loads((folder/'.cargo-checksum.json').read_text())
                self.assertEqual(checks['files'], {'Cargo.toml': sha(b'[package]'), 'src/lib.rs': sha(name.encode())})
                self.assertEqual(checks['package'], sha((self.cache/('openbf2-setup-'+folder.name+'.crate')).read_bytes()))
            self.assertEqual(self.open.call_count, 7)
            self.assertEqual(len(list(self.cache.iterdir())), 7)
            self.assertEqual(os.environ.get('CARGO_HOME'), original)

    def test_missing_offline_corrupt_cache_and_symlink_refused(self):
        self.cache.mkdir(parents=True)
        source = self.cache/(setup._SOURCE+'.tar.gz')
        with self.assertRaisesRegex(ReconError, 'offline'):
            setup.prepare(self.root, self.work(), offline=True)
        source.write_bytes(b'wrong')
        with self.assertRaisesRegex(ReconError, 'mismatch'):
            setup.prepare(self.root, self.work(), offline=False)
        self.assertEqual(source.read_bytes(), b'wrong')
        source.unlink()
        other = self.root/'elsewhere'
        other.write_bytes(self.downloads[setup._URL])
        source.symlink_to(other)
        with self.assertRaises(ReconError):
            setup.prepare(self.root, self.work(), offline=False)
        self.open.assert_not_called()

    def test_corrupt_crate_never_published(self):
        self.downloads[next(iter(self.downloads))] = b'broken'
        with self.assertRaisesRegex(ReconError, 'mismatch'):
            setup.prepare(self.root, self.work(), offline=False)
        self.assertEqual([p.name for p in self.cache.iterdir()], [setup._SOURCE+'.tar.gz'])
        with self.assertRaisesRegex(ReconError, 'redirect'):
            setup._Direct().redirect_request(None)

    def test_unsafe_or_duplicate_members_and_oversized_expansion(self):
        for name, data in [('pkg/../escape', b'x'), ('/abs', b'x'), ('other/file', b'x'),
                           ('pkg/alias', tarfile.SYMTYPE), ('pkg/link', tarfile.LNKTYPE), ('pkg/file', b'x')]:
            with self.assertRaises(ReconError):
                setup._unpack(archive([('pkg/file', b'first'), (name, data)]), self.work()/'pkg')
        with patch.object(setup, '_MAX_EXPANDED', 512), self.assertRaisesRegex(ReconError, 'expansion'):
            setup._unpack(archive([('pkg/a', b'bytes')]), self.work()/'pkg')

    def test_unexpected_registry_or_lock_name_cannot_change_urls(self):
        for old, new in [(setup._REGISTRY, 'other'), ('thiserror-impl', '../other'), ('1.0.0', 'latest')]:
            lock = self.root/'Cargo.lock'
            lock.write_text(self.lock.replace(old, new))
            with self.assertRaises(ReconError):
                setup._crates(lock)
