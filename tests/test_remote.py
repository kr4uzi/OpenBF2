"""Loop the SSH transport back through the real handler without opening a connection."""
from hashlib import sha256
import gzip
import io
import json
from pathlib import Path
import subprocess
from unittest.mock import patch

from recon import build, disasm, remote
from recon.config import Config, ReconError
from support import RootCase


class RemoteTests(RootCase):
    def setUp(self):
        super().setUp()
        self.kit = 'gcc336-i386'
        host = self.root/'host'
        for root in (self.root, host):
            folder = root/'toolchains'/self.kit
            folder.mkdir(parents=True)
            (folder/'lock').write_text('fixture')
            (folder/'expect.toml').write_text('compiler="g++-3.3"')
        (host/'recon.toml').write_text('')
        self.local, self.host = Config(self.root), Config(host)
        key = self.root/'fixture-key'
        key.write_text('unused fixture')
        self.settings = dict(host='runner@fixture.invalid', root='/test tree', identity_file=str(key))
        self.local.data['build_host'] = self.local.local['build_host'] = self.settings
        self.work = self.root/'cache/work/job'
        self.work.mkdir(parents=True)
        self.driver = host/'cache/toolchains'/self.kit/'rootfs/usr/bin/g++-3.3'
        self.driver.parent.mkdir(parents=True)
        self.driver.write_bytes(b'compiler')
        self.connection = self.mock(remote.subprocess, 'run', side_effect=self.loopback)
        self.runner = self.mock(remote.toolchains, 'run', side_effect=self.container)
        self.mock(remote, 'Config', return_value=self.host)

    def mock(self, target, key, **kwargs):
        replacement = patch.object(target, key, **kwargs)
        self.addCleanup(replacement.stop)
        return replacement.start()

    def loopback(self, argv, *, stdin, stdout, stderr, timeout):
        self.assertIn('BatchMode=yes', argv)
        self.assertIn('StrictHostKeyChecking=yes', argv)
        self.assertIn('ConnectTimeout=10', argv)
        self.assertIn(self.settings['identity_file'], argv)
        self.assertEqual(argv[-2], self.settings['host'])
        self.assertNotIn('test-option', argv[-1])
        self.assertGreater(timeout, 0)
        try:
            remote.serve(stdin, stdout)
        except ReconError as error:
            return subprocess.CompletedProcess(argv, 1, stderr=str(error).encode())
        return subprocess.CompletedProcess(argv, 0, stderr=b'')

    def container(self, config, kit, command, **kwargs):
        self.assertIs(config, self.host)
        self.assertEqual(kit, self.kit)
        self.assertFalse(kwargs['checkout'])
        self.assertTrue(kwargs['readonly'])
        self.assertTrue(kwargs['capture'])
        work = Path(kwargs['work'])
        self.assertTrue(work.is_relative_to(self.host.root/'cache/work'))
        mounts = {name: path for path, name in kwargs['readonly_sources']}
        if '/checkout' in mounts:
            tree = mounts['/checkout']
            self.assertIn('test-option', command)
            self.assertTrue(kwargs['merged'])
            self.assertEqual({p.relative_to(tree).as_posix() for p in tree.rglob('*') if p.is_file()},
                             self.expected_sources)
            (work/'unit.d').write_text('unit.o: /checkout/src/a.cpp')
            (work/'unit.o').write_bytes(b'\x00\xff')
            (work/'unit.i').write_text('temporary')
        if '/original/program' in mounts:
            self.assertEqual(mounts['/original/program'].read_bytes(), self.original.read_bytes())
            if (work/'names').exists():
                (work/'demangled').write_bytes((work/'names').read_bytes())
            else:
                (work/'objdump.txt').write_text('listing')
        return subprocess.CompletedProcess(command, 0, 'result', None)

    def test_identity_checks_both_pins_and_hashes_driver(self):
        value = dict(kit=self.kit, image='verified', rootfs='0'*64)
        with patch.object(build, 'kit_identity', side_effect=lambda *_: dict(value)):
            measured = remote.identity(self.local, self.kit)
            self.assertEqual(measured, dict(value, compiler_sha256=sha256(b'compiler').hexdigest()))
            for file in ('lock', 'expect.toml'):
                path = self.host.root/'toolchains'/self.kit/file
                original = path.read_bytes()
                path.write_bytes(b'changed')
                with self.assertRaisesRegex(ReconError, 'differing kit'):
                    remote.identity(self.local, self.kit)
                path.write_bytes(original)
        self.assertFalse(list((self.host.root/'cache/work').iterdir()))

    def test_live_checkout_and_pinned_snapshots(self):
        self.expected_sources = {'src/a.cpp', 'include/a.h', 'third_party/a.inc'}
        for name in self.expected_sources | {'keys.local.toml', 'state/private', 'src/unrelated.log'}:
            path = self.root/name
            path.parent.mkdir(exist_ok=True)
            path.write_text('fixture')
        result = build.compile_step(self.local, self.kit, ['test-option'], self.work)
        self.assertEqual(result.stdout, 'result')
        self.assertEqual(result.stderr, '')
        self.assertEqual((self.work/'unit.o').read_bytes(), b'\x00\xff')
        self.assertEqual((self.work/'unit.d').read_text(), 'unit.o: /checkout/src/a.cpp')
        self.assertFalse((self.work/'unit.i').exists())
        snapshot = self.work/'tree'
        (snapshot/'probes').mkdir(parents=True)
        (snapshot/'probes/logic.cpp').write_text('probe')
        self.expected_sources = {'probes/logic.cpp'}
        remote.run(self.local, self.kit, ['test-option'], sources=snapshot, work=self.work)
        self.assertFalse(list((self.host.root/'cache/work').iterdir()))

    def test_disassembly_and_version(self):
        self.original = self.root/'program'
        self.original.write_bytes(b'\x7fELFtest')
        for output in ('objdump.txt', 'demangled'):
            if output == 'demangled':
                (self.work/'names').write_text('names')
            disasm.container_call(self.local, self.kit, self.work, ['test-option'], self.original)
            self.assertEqual((self.work/output).read_text(), 'listing' if output == 'objdump.txt' else 'names')
        self.assertEqual(remote.run(self.local, self.kit, ['compiler', '--version']).returncode, 0)

    def test_local_settings_and_input_boundaries(self):
        self.assertFalse(remote.enabled(self.host))
        self.host.data['build_host'] = self.settings
        with self.assertRaisesRegex(ReconError, 'local'):
            remote.enabled(self.host)
        for key, value in [('host', '-oProxyCommand=hello'), ('root', '/src/../parent'),
                           ('identity_file', 'relative'), ('root', '/root; echo')]:
            with patch.dict(self.settings, {key: value}), self.assertRaises(ReconError):
                remote.enabled(self.local)
        source = self.root/'src'
        source.mkdir()
        (source/'leak').symlink_to(self.root/'seed')
        with self.assertRaisesRegex(ReconError, 'linked'):
            build.compile_step(self.local, self.kit, ['test-option'], self.work)
        (source/'leak').unlink()
        (source/'keys.local.toml').write_text('no upload')
        with self.assertRaisesRegex(ReconError, 'private'):
            build.compile_step(self.local, self.kit, ['test-option'], self.work)
        self.assertFalse(self.connection.called)

    def test_refuse_changed_or_unexpected_outputs(self):
        for name in ('unit.o', '../unit.o', 'keys.local.toml'):
            data = json.dumps([{}, [[name, 4, '0'*64]]]).encode()+b'\ntest'
            with self.assertRaises(ReconError):
                remote.unpack(io.BytesIO(gzip.compress(data)), self.work, reply=True)
        self.assertFalse((self.work.parent/'unit.o').exists())
        self.assertFalse((self.work/'keys.local.toml').exists())
