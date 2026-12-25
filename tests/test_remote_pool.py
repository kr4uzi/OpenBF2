"""Exercise the in-memory SSH helper in fresh local Python processes, without a kit or network."""
from concurrent.futures import ThreadPoolExecutor
from copy import copy
import io
import json
from pathlib import Path
import shlex
import subprocess
import sys
import threading
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import build, remote, remote_pool
from recon.config import Config, ReconError
from support import RootCase


# Run the transmitted modules. Replace only the compiler/engine boundary.
_HOST = """
from pathlib import Path
from subprocess import CompletedProcess
import recon.build

def identity(config, kit):
    return dict(kit=kit, image='verified', rootfs='a'*64)

def cold(config, kit, command, **kwargs):
    assert kwargs['readonly'] and not kwargs['checkout']
    return CompletedProcess(command, 0, stdout='cold')

class Runner:
    def __init__(self, config):
        self.stats = dict(starts=0, commands=0)
    def __enter__(self):
        return self
    def __exit__(self, *args):
        Path('closed').touch()
    def run(self, kit, command, *, work, sources, pins, identity):
        if sources is None:
            return None
        assert identity['image'] == 'verified' and identity['compiler_sha256']
        assert not list(work.iterdir())
        self.stats['starts'] = 1
        self.stats['commands'] += 1
        files = {p.relative_to(sources).as_posix(): p.read_text() for p in sources.rglob('*') if p.is_file()}
        (work/'unit.o').write_text(command[0])
        (work/'unit.d').write_text('dependencies')
        (work/'extra').write_text('unexpected')
        return CompletedProcess(command, int(command[0]=='fail'), stdout=json.dumps(files))

recon.build.kit_identity = identity
recon.remote.toolchains.run = cold
recon.remote.toolchains.engine = lambda *a, **k: CompletedProcess([], 0, stdout=Path('tag').read_text())
recon.remote_runner.Runner = Runner
recon.remote_pool.main()
"""


class Pool(RootCase):
    def setUp(self):
        super().setUp()
        self.kit = 'gcc336-i386'
        self.host = self.root/'host'
        for workspace in (self.root, self.host):
            kit = workspace/'toolchains'/self.kit
            kit.mkdir(parents=True)
            (kit/'lock').write_text('0'*64+' 1 https://invalid.example/foo fixture 1 - -\n')
            (kit/'expect.toml').write_text('compiler="cxx"')
        (self.host/'recon.toml').write_text('')
        (self.host/'tag').write_text('verified')
        self.install = self.host/'cache/toolchains'/self.kit
        self.driver = self.install/'rootfs/usr/bin/cxx'
        self.driver.parent.mkdir(parents=True)
        self.driver.write_text('compiler')
        (self.install/'built.json').write_text('{}')
        downloads = self.host/'cache/downloads'
        downloads.mkdir()
        (downloads/('0'*64+'.deb')).write_text('x')
        self.config = Config(self.root)
        identity = self.root/'test-key'
        identity.write_text('unused')
        settings = dict(identity_file=str(identity), root='/test kit', host='runner@fixture.invalid')
        self.config.local['build_host'] = self.config.data['build_host'] = settings
        self.work = self.root/'cache/work/job'
        self.work.mkdir(parents=True)
        self.sources = self.work/'tree'
        self.sources.mkdir()
        self.popen = subprocess.Popen
        self.processes = []
        self.enterContext(patch.object(remote_pool.subprocess, 'Popen', side_effect=self.start))
        self.enterContext(patch.object(remote.subprocess, 'run', side_effect=AssertionError('unexpected one-shot')))

    def start(self, argv, **kwargs):
        self.assertEqual(argv[0], 'ssh')
        self.assertIn('StrictHostKeyChecking=yes', argv)
        self.assertIn('BatchMode=yes', argv)
        self.assertIn('ForwardAgent=no', argv)
        self.assertEqual(argv[-2], 'runner@fixture.invalid')
        code = shlex.split(argv[-1])[-1]
        self.assertNotIn('input fixture', code)
        self.assertNotIn(str(self.root), code)
        path = Path(remote.__file__).resolve().parents[1]
        code = f'import sys; sys.path.insert(0, {str(path)!r})\n'+code.replace('recon.remote_pool.main()', _HOST)
        proc = self.popen([sys.executable, '-B', '-c', code], cwd=self.host, **kwargs)
        self.processes.append(proc)
        return proc

    def test_delta_removal_rename_failure_and_cache(self):
        config = copy(self.config)
        proxy = SimpleNamespace(root=self.sources, kit_config=config)
        first = {'a.cpp': 'input fixture', 'b.h': 'old'}
        for name, body in first.items():
            (self.sources/name).write_text(body)
        with remote.pool(proxy, 1) as pool:
            identity = remote.identity(config, self.kit)
            self.assertEqual(identity, remote.identity(proxy, self.kit))
            self.assertEqual(json.loads(build.compile_step(proxy, self.kit, ['one'], self.work).stdout), first)
            self.assertEqual((self.work/'unit.o').read_text(), 'one')
            self.assertFalse((self.work/'extra').exists())
            (self.sources/'b.h').write_text('new')
            fail = build.compile_step(proxy, self.kit, ['fail'], self.work)
            self.assertEqual(fail.returncode, 1)
            self.assertEqual(json.loads(fail.stdout), dict(first, **{'b.h': 'new'}))
            (self.sources/'a.cpp').unlink()
            (self.sources/'b.h').rename(self.sources/'c.h')
            result = build.compile_step(proxy, self.kit, ['two'], self.work)
            self.assertEqual(json.loads(result.stdout), {'c.h': 'new'})
            self.assertEqual(remote.run(config, self.kit, ['--version']).stdout, 'cold')
            self.assertEqual(pool.stats, dict(requests=6, ssh_starts=1, files_sent=4,
                files_reused=1, bytes_sent=len('input fixture')+9, warm_commands=3,
                container_starts=1, identity_checks=1, identity_reuses=5))
        self.assertIsNone(remote_pool.current(config))
        self.assertTrue((self.host/'closed').exists())
        self.assertFalse(list((self.host/'cache/work').iterdir()))
        self.assertEqual([p.poll() for p in self.processes], [0])

    def test_released_channels_are_replaced_by_the_next_command(self):
        (self.sources/'a.cpp').write_text('input fixture')
        remote.release(self.config)
        with remote.pool(self.config, 1) as pool:
            for number in (1, 2):
                build.compile_step(SimpleNamespace(root=self.sources, kit_config=self.config), self.kit, ['one'], self.work)
                self.assertEqual((pool.stats['ssh_starts'], len(pool.idle)), (number, 1))
                remote.release(self.config)
                self.assertEqual(([p.poll() for p in self.processes], pool.idle), ([0]*number, []))

    def test_concurrent_requests_are_bounded_and_isolated(self):
        barrier = threading.Barrier(2, timeout=10)
        exchange = remote_pool._Channel.exchange

        def together(channel, *args):
            if not channel.serial:
                barrier.wait()
            return exchange(channel, *args)

        def job(n):
            work = self.root/'cache/work'/str(n)
            tree = work/'tree'
            tree.mkdir(parents=True)
            (tree/'f.cpp').write_text(str(n))
            command = ['compile'+str(n)]
            result = remote.run(copy(self.config), self.kit, command, work=work, sources=tree)
            self.assertEqual(json.loads(result.stdout), {'f.cpp': str(n)})
            self.assertEqual((work/'unit.o').read_text(), command[0])

        with patch.object(remote_pool._Channel, 'exchange', together), remote.pool(self.config, 2) as pool:
            with ThreadPoolExecutor(max_workers=5) as tasks:
                list(tasks.map(job, range(8)))
            self.assertEqual(pool.stats['ssh_starts'], 2)
            self.assertEqual(pool.stats['requests'], 8)
        self.assertEqual([p.poll() for p in self.processes], [0, 0])

    def test_invalidated_session_does_not_replay(self):
        changes = [(self.driver, 'kit changed'), (self.install/'built.json', 'kit changed'),
                   (self.host/'tag', 'image changed'), (self.host/'toolchains'/self.kit/'lock', 'differing kit')]
        for path, message in changes:
            with self.subTest(path=path), remote.pool(self.config, 1):
                initial = path.read_bytes()
                remote.identity(self.config, self.kit)
                count = len(self.processes)
                path.write_bytes(b'changed')
                with self.assertRaisesRegex(ReconError, message):
                    remote.identity(self.config, self.kit)
                self.assertEqual(len(self.processes), count)
                self.assertIsNotNone(self.processes[-1].poll())
                path.write_bytes(initial)
                remote.identity(self.config, self.kit)
                self.assertEqual(len(self.processes), count+1)

    def test_timeout_reaps_process(self):
        with patch.object(remote_pool, '_bootstrap', return_value='import time; time.sleep(30)'):
            with remote.pool(self.config, 1) as pool:
                with self.assertRaisesRegex(ReconError, 'timed out'):
                    pool.exchange(dict(action='identity', pins={}), {}, None, 0.2)
        self.assertEqual(len(self.processes), 1)
        self.assertIsNotNone(self.processes[0].poll())

    def test_slow_shutdown_reaps_all_without_disclosing_argv(self):
        code = 'import time; time.sleep(30)'
        with patch.object(remote_pool, '_bootstrap', return_value=code):
            channels = [remote_pool._Channel(self.config.local['build_host']) for _ in range(3)]
        with self.assertRaisesRegex(ReconError, 'shutdown timed out') as failure:
            remote_pool._shutdown(channels, timeout=0.2)
        self.assertNotIn('fixture.invalid', str(failure.exception))
        self.assertNotIn(code, str(failure.exception))
        self.assertTrue(all(p.poll() is not None for p in self.processes))

    def test_disabled_nested_and_unwinding(self):
        with remote.pool(Config(self.host), 2) as local, remote.pool(self.config, 0) as disabled:
            self.assertIsNone(local)
            self.assertIsNone(disabled)
        for workers in (True, -1, 5):
            with self.assertRaises(ReconError), remote.pool(self.config, workers):
                self.fail()
        with self.assertRaises(KeyboardInterrupt), remote.pool(self.config, 2) as pool:
            with remote.pool(copy(self.config), 2) as nested:
                self.assertIs(nested, pool)
            remote.identity(self.config, self.kit)
            raise KeyboardInterrupt()
        self.assertIsNone(remote_pool.current(self.config))
        self.assertEqual(self.processes[0].poll(), 0)

    def test_manifest_updates_bind_the_whole_snapshot(self):
        old = {'sources/'+str(i): [i, str(i)] for i in range(500)}
        same = remote_pool._delta(old, old)
        self.assertEqual((same['updates'], same['removed']), ({}, []))
        self.assertLess(len(json.dumps(same)), 150)
        new = dict(old)
        del new['sources/1']
        new['sources/2'] = [2, 'new']
        new['sources/500'] = [500, 'added']
        delta = remote_pool._delta(old, new)
        self.assertEqual(delta['removed'], ['sources/1'])
        self.assertEqual(set(delta['updates']), {'sources/2', 'sources/500'})
        self.assertEqual(remote_pool._expand(old, delta), new)
        self.assertEqual(remote_pool._expand(old, same), old)
        self.assertEqual(remote_pool._expand(old, remote_pool._delta(old, {})), {})
        for bad in (dict(delta, updates={}), dict(delta, removed=[]), dict(delta, digest='bad'),
                    dict(delta, removed=['sources/1']*2), dict(delta, removed=['sources/500']), None):
            with self.assertRaises(ReconError):
                remote_pool._expand(old, bad)
        with self.assertRaisesRegex(ReconError, 'digest mismatch'):
            remote_pool._expand(dict(old, stale=[0, 'old']), same)

    def test_warm_manifest_survives_identity_and_empty_tree(self):
        proxy = SimpleNamespace(kit_config=self.config, root=self.sources)
        (self.sources/'a.cpp').write_text('input fixture')
        with remote.pool(self.config, 1) as pool:
            def read():
                return json.loads(build.compile_step(proxy, self.kit, ['one'], self.work).stdout)

            first = read()
            self.assertEqual(first, {'a.cpp': 'input fixture'})
            remote.identity(self.config, self.kit)
            self.assertEqual(read(), first)
            for path in self.sources.iterdir():
                path.unlink()
            self.assertEqual(read(), {})
            self.assertEqual(pool.stats['files_reused'], len(first))

    def test_stale_content_and_path_escape_rejected(self):
        previous = self.work/'previous'
        (previous/'sources').mkdir(parents=True)
        (previous/'sources/f.h').write_text('changed')
        for name in ('../a', 'sources/../a', 'sources/missing', 'sources/f.h'):
            with self.subTest(name=name), self.assertRaises(ReconError):
                remote_pool._restore(self.work, previous, {}, {name: [7, '0'*64]})

    def test_crossed_reply_never_overwrites_output(self):
        candidate = self.sources/'unit.o'
        candidate.write_bytes(b'new')
        output = self.work/'unit.o'
        output.write_bytes(b'previous')
        frame = io.BytesIO()
        remote.pack(frame, dict(pins={}, serial=1), {'unit.o': candidate})
        for serial, error in ((2, 'sequence mismatch'), (1, 'counters')):
            frame.seek(0)
            with self.assertRaisesRegex(ReconError, error):
                remote.response(frame, {}, self.work, serial=serial)
            self.assertEqual(output.read_bytes(), b'previous')


class Frame(unittest.TestCase):
    def test_bad_lengths(self):
        for frame in (b'x', bytes(8), (101).to_bytes(8, 'big'), (2).to_bytes(8, 'big')+b'x'):
            with self.assertRaises(ReconError):
                remote_pool._receive(io.BytesIO(frame), io.BytesIO(), 100)
