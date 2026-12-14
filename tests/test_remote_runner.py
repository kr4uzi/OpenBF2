"""Warm GCC lifecycle in private trees with a simulated container engine."""
from pathlib import Path
import subprocess
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import remote_runner as warm
from recon.config import ReconError
from recon.util import atomic_json, file_hash


KIT = 'gcc336-i386'
COMPILE = ['g++-3.3', '-march=i686', '-fno-exceptions', '-DDEDICATED=1', '-O2', '-I', '/checkout/src',
           '-MD', '-MF', 'unit.d', '-MT', 'unit.o', '-c', '/checkout/src/Unit.cpp', '-o', 'unit.o']
SCAN = COMPILE[:-4]+['-E', COMPILE[-3], '-o', 'unit.i']


class RunnerTests(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=root, data={'container': {'timeout': 19}})
        folder = root/'toolchains'/KIT
        folder.mkdir(parents=True)
        (folder/'lock').write_text('dummy')
        (folder/'expect.toml').write_text('compiler = "g++-3.3"')
        self.pins = {p.name: file_hash(p) for p in folder.iterdir()}
        kit = root/'cache/toolchains'/KIT
        self.driver = kit/'rootfs/usr/bin/g++-3.3'
        self.driver.parent.mkdir(parents=True)
        self.driver.write_bytes(b'fixed')
        self.image = 'b'*64
        self.identity = dict(kit=KIT, image='sha256:'+self.image, rootfs='a'*64,
                             compiler_sha256=file_hash(self.driver))
        atomic_json(kit/'built.json', dict(lock=self.pins['lock'], rootfs=self.identity['rootfs']))
        self.parent = root/'cache/work'
        self.sources = self.parent/'private/sources'
        self.source = self.sources/'src/Unit.cpp'
        self.source.parent.mkdir(parents=True)
        self.source.write_text('one')
        self.result = 0
        self.mode = ''
        self.history = []
        self.engine = self.enterContext(patch.object(warm.toolchains, 'engine', side_effect=self.simulate))
        self.runner = self.enterContext(warm.Runner(self.config))

    def simulate(self, _config, args, **kw):
        self.history.append(args)
        out = b''
        if args[0] == 'ps':
            out = ''
        elif args[0] == 'image':
            out = self.image.encode()
        elif args[0] == 'run':
            self.assertIn('--read-only', args)
            self.assertIn('--network=none', args)
            self.assertIn('--pull=never', args)
            self.assertIn('--rm', args)
            self.assertIn('--stop-signal=SIGKILL', args)
            self.assertIn('--stop-timeout=0', args)
            self.assertIn(self.image, args)
            self.assertEqual(args[args.index('--mount')+1],
                             f'type=bind,src={self.runner.checkout},dst=/checkout,readonly')
            self.assertEqual(args[args.index('--volume')+1], str(self.runner.work)+':/work:rw')
            self.assertEqual(kw['timeout'], 19)
            self.assertEqual(list(self.runner.work.iterdir()), [])
            if self.mode == 'start-timeout':
                raise subprocess.TimeoutExpired(args, 19)
        elif args[0] == 'exec':
            self.assertEqual(args[1:4], ['--workdir', '/work/job', self.runner.name])
            self.assertEqual(kw['timeout'], 19)
            self.assertEqual(kw['stdin'], subprocess.DEVNULL)
            job = self.runner.work/'job'
            self.assertEqual(list(job.iterdir()), [])
            self.assertEqual(list(self.runner.checkout.rglob('*.cpp')), [self.runner.checkout/'src/Unit.cpp'])
            self.assertEqual((self.runner.checkout/'src/Unit.cpp').read_bytes(), self.source.read_bytes())
            (job/'unit.d').write_text('dependencies')
            if self.mode == 'timeout':
                raise subprocess.TimeoutExpired(args, 19)
            if self.mode == 'symlink':
                (job/args[-1]).symlink_to(self.source)
            elif self.mode == 'residue':
                (job.parent/'stray').write_text('unexpected')
            elif self.mode != 'missing':
                (job/args[-1]).write_bytes(self.source.read_bytes())
            return subprocess.CompletedProcess(args, self.result, b'compiler\r\n', None)
        elif args[0] != 'rm':
            self.fail(args)
        return subprocess.CompletedProcess(args, 0, out, b'')

    def execute(self, command=COMPILE):
        work = self.parent/f'out-{len(self.history)}'
        work.mkdir(exist_ok=True)
        self.output = work
        return self.runner.run(KIT, command, work=work, sources=self.sources,
                               pins=self.pins, identity=self.identity)

    def assert_closed(self):
        self.assertEqual(self.history[-1][0], 'rm')
        self.assertFalse(list(self.parent.glob('run-*')))
        self.assertFalse(list((self.config.root/'state/holders').glob('*.lock')))

    def test_warm_scan_compile_reuse_and_clean_close(self):
        self.assertEqual(self.execute(SCAN).stdout, 'compiler\r\n')
        self.assertEqual([p.name for p in self.output.iterdir()], ['unit.d'])
        self.source.write_text('two')
        self.assertEqual(self.execute().returncode, 0)
        self.assertEqual((self.output/'unit.o').read_text(), 'two')
        self.assertEqual(list(self.runner.checkout.iterdir()), [])
        self.assertEqual(list(self.runner.work.iterdir()), [])
        self.assertEqual(self.runner.stats, dict(starts=1, commands=2))
        self.runner.close()
        self.runner.close()
        self.assert_closed()
        self.assertEqual(sum(args[0] == 'rm' for args in self.history), 1)

    def test_unsupported_commands_request_cold_fallback(self):
        for bad in (['g++-3.3', '--version'], ['sh', '-c', 'true'], COMPILE[:-1]+['other.o'],
                    COMPILE[:1]+['-B/tmp']+COMPILE[1:], COMPILE[:1]+['@extra']+COMPILE[1:],
                    COMPILE[:-3]+['/checkout/../private.cpp', '-o', 'unit.o']):
            self.assertIsNone(self.execute(bad))
        self.assertTrue(warm.supported('gcc424-i386', ['gcc-4.2', *SCAN[1:]]))
        self.engine.assert_not_called()

    def test_timeout_and_failure_retire_worker(self):
        for failure in ('start-timeout', 'timeout', 'symlink', 'missing', 'residue'):
            with self.subTest(failure=failure):
                self.mode = failure
                with self.assertRaises(ReconError):
                    self.execute()
                self.assertFalse(list(self.output.iterdir()))
                self.assert_closed()

    def test_compiler_error_returns_diagnostics_without_partial_outputs(self):
        self.result = 1
        self.assertEqual(self.execute().returncode, 1)
        self.assertFalse(list(self.output.iterdir()))
        self.result = 0
        self.source.write_text('corrected')
        self.execute()
        self.assertEqual((self.output/'unit.o').read_text(), 'corrected')
        self.assertEqual(self.runner.stats['starts'], 1)

    def test_pin_image_and_driver_changes_abort_before_exec(self):
        self.execute()
        self.image = 'c'*64
        with self.assertRaisesRegex(ReconError, 'image'):
            self.execute()
        self.assert_closed()
        self.image = 'b'*64
        with patch.dict(self.pins, lock='wrong'), self.assertRaisesRegex(ReconError, 'compiler'):
            self.execute()
        self.driver.write_bytes(b'changed')
        with self.assertRaisesRegex(ReconError, 'compiler'):
            self.execute()
        self.assertEqual(self.runner.stats['commands'], 1)

    def test_linked_inputs_dirty_work_and_disconnect(self):
        self.execute()
        (self.sources/'link').symlink_to(self.source)
        with self.assertRaisesRegex(ReconError, 'linked'):
            self.execute()
        self.assert_closed()
        (self.sources/'link').unlink()
        with self.assertRaisesRegex(ReconError, 'dirty'):
            self.runner.run(KIT, SCAN, work=self.sources, sources=self.sources,
                            pins=self.pins, identity=self.identity)
        with self.assertRaises(BrokenPipeError):
            with self.runner:
                self.execute()
                raise BrokenPipeError('disconnected')
        self.assert_closed()

    def test_lease_rotation_replaces_container(self):
        self.execute()
        old = self.runner.name
        self.runner.rotate = 0
        self.execute()
        self.assertNotEqual(old, self.runner.name)
        self.assertIn(['rm', '--force', old], self.history)
