"""Several build hosts: validation, spreading, fail-over, waiting times and the one kit identity, with fake hosts
which run the real handlers in this process or in fresh local Python processes, without a kit or network."""
from concurrent.futures import ThreadPoolExecutor
from copy import copy
import gzip
from hashlib import sha256
import io
import json
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile
import threading
import time
from types import SimpleNamespace
from unittest.mock import patch
import unittest

from recon import auto_advance, auto_dashboard, auto_supervise, build, remote, remote_hosts, remote_pool
from recon.config import Config, ReconError
from support import RootCase


KIT = 'gcc336-i386'
NAMES = ('zero', 'one', 'two')
DOWN = ("import sys; sys.stderr.write('ssh: connect to host fixture port 22: No route to host\\n'); "
        "sys.exit(255)")

# The transmitted modules run unchanged. Only the compiler and engine boundary is replaced. A host compiles
# 'die' only without a file 'die' in its folder: with it, its helper ends by a signal in the middle of a request.
# 'hang' takes 30 s where the folder holds a file 'hangs', 'nap' takes 1.5 s everywhere.
_HOST = """
import os, signal, time
from pathlib import Path
from subprocess import CompletedProcess
import recon.build

def identity(config, kit):
    return dict(kit=kit, image=Path('tag').read_text(), rootfs='a'*64)

def cold(config, kit, command, **kwargs):
    return CompletedProcess(command, 0, stdout='cold '+Path.cwd().name)

class Runner:
    def __init__(self, config):
        self.stats = dict(starts=0, commands=0)
    def __enter__(self):
        return self
    def __exit__(self, *args):
        pass
    def run(self, kit, command, *, work, sources, pins, identity):
        if sources is None:
            return None
        if command[0] == 'hang' and Path('hangs').exists():
            time.sleep(30)
        if command[0] == 'nap':
            time.sleep(1.5)
        if command[0] == 'die' and Path('die').exists():
            os.kill(os.getpid(), signal.SIGKILL)
        self.stats['starts'] = 1
        self.stats['commands'] += 1
        (work/'unit.o').write_text(command[0]+' '+Path.cwd().name)
        (work/'unit.d').write_text('dependencies')
        return CompletedProcess(command, int(command[0] == 'fail'), stdout=Path.cwd().name)

recon.build.kit_identity = identity
recon.remote.toolchains.run = cold
recon.remote.toolchains.engine = lambda *a, **k: CompletedProcess([], 0, stdout=Path('tag').read_text())
recon.remote_runner.Runner = Runner
recon.remote_pool.main()
"""


class Fixture(RootCase):
    """A coordinator and three host checkouts with the same fixture kit."""
    def setUp(self):
        super().setUp()
        for workspace in (self.root, *(self.root/name for name in NAMES)):
            kit = workspace/'toolchains'/KIT
            kit.mkdir(parents=True)
            (kit/'lock').write_text('0'*64+' 1 https://invalid.example/foo fixture 1 - -\n')
            (kit/'expect.toml').write_text('compiler="cxx"')
        for name in NAMES:
            host = self.root/name
            (host/'recon.toml').write_text('')
            (host/'tag').write_text('verified')
            install = host/'cache/toolchains'/KIT
            (install/'rootfs/usr/bin').mkdir(parents=True)
            (install/'rootfs/usr/bin/cxx').write_text('compiler')
            (install/'built.json').write_text('{}')
            (host/'cache/downloads').mkdir()
            (host/'cache/downloads'/('0'*64+'.deb')).write_text('x')
        key = self.root/'test-key'
        key.write_text('unused')
        self.tables = [dict(host=f'runner@{name}.invalid', identity_file=str(key), root='/test kit')
                       for name in NAMES]
        self.work = self.root/'cache/work/job'
        self.work.mkdir(parents=True)
        self.tree = self.work/'tree'
        self.tree.mkdir()
        (self.tree/'a.cpp').write_text('input fixture')
        self.down = set()
        # Long enough never to end by itself during a test: expire() ends it.
        self.enterContext(patch.object(remote_hosts, 'WAIT_SECONDS', 60))
        self.enterContext(patch.object(remote_hosts, 'BOUND_SECONDS', 150))
        self.lines = []
        self.enterContext(patch.object(remote_hosts, 'log', side_effect=lambda *a, **k: self.lines.append(
            ' '.join(map(str, a)))))
        self.addCleanup(remote_hosts._states.clear)

    def configure_hosts(self, count, *, array=True):
        config = Config(self.root)
        value = self.tables[:count] if array else self.tables[0]
        config.local['build_host'] = config.data['build_host'] = value
        return config

    def expire(self, config, number):
        """The waiting time of a host which is down ends now."""
        state = remote_hosts.state(config)
        self.assertGreater(state.until[number], time.monotonic())
        state.until[number] = 0

    def host(self, argv):
        """The folder of the host an SSH command line names."""
        return self.root/argv[-2].split('@')[1].split('.')[0]

    def compile(self, config, command, work=None):
        return remote.run(config, KIT, [command], work=work or self.work, sources=self.tree)


class Validation(Fixture):
    def test_one_table_keeps_its_messages_and_an_array_is_checked_alike(self):
        config = self.configure_hosts(1, array=False)
        self.assertTrue(remote.enabled(config))
        self.assertEqual(remote.hosts(config), [self.tables[0]])
        for key, value, message in [('host', '-oProxyCommand=x', r'^build_host\.host: expected user@host$'),
                                    ('root', '/a/../b', r'^build_host\.root: expected a canonical absolute path$'),
                                    ('identity_file', 'relative', r'^build_host\.identity_file: expected a canonical')]:
            with self.subTest(key=key), patch.dict(config.local['build_host'], {key: value}):
                with self.assertRaisesRegex(ReconError, message):
                    remote.enabled(config)
        config.data['build_host'] = dict(self.tables[1])
        with self.assertRaisesRegex(ReconError, r'^build_host: set host, identity_file and root only in recon'):
            remote.enabled(config)
        config = self.configure_hosts(3)
        self.assertTrue(remote.enabled(config))
        self.assertEqual(remote.hosts(config), self.tables)
        twice = dict(self.tables[0], host='other@ZERO.invalid', root='/elsewhere')
        extra = dict(self.tables[1], workers=2)
        for value, message in [([], r'^build_host: expected one to 8 host tables'),
                               ([self.tables[0]]*9, r'^build_host: expected one to 8 host tables'),
                               ([self.tables[0], extra], r'^build_host\[1\]: set host, identity_file and root'),
                               ([self.tables[0], 'host'], r'^build_host\[1\]: set host'),
                               ([self.tables[0], dict(self.tables[1], host='one.invalid')],
                                r'^build_host\[1\]\.host: expected user@host$'),
                               ([dict(self.tables[0], root='relative')], r'^build_host\[0\]\.root: expected a canon'),
                               ([self.tables[0], self.tables[1], twice], r'^build_host\[2\]\.host: the same host twice'),
                               ([self.tables[0], dict(self.tables[1], build_host=[self.tables[2]])],
                                r'^build_host\[1\]: set host')]:
            with self.subTest(value=value):
                config.local['build_host'] = config.data['build_host'] = value
                with self.assertRaisesRegex(ReconError, message):
                    remote.enabled(config)
        config.local['build_host'], config.data['build_host'] = self.tables[:2], self.tables[:1]
        with self.assertRaisesRegex(ReconError, 'only in recon.local.toml'):
            remote.enabled(config)

    def test_local_file_only_and_nested_hosts_refused(self):
        text = ''.join(f'[[build_host]]\nhost = "{t["host"]}"\nidentity_file = "{t["identity_file"]}"\n'
                       f'root = "{t["root"]}"\n' for t in self.tables[:2])
        (self.root/'recon.local.toml').write_text(text)
        self.assertEqual(remote.hosts(Config(self.root)), self.tables[:2])
        (self.root/'recon.local.toml').write_text(text+'[[build_host]]\nhost = "x@y"\n')
        with self.assertRaisesRegex(ReconError, r'build_host\[2\]'):
            Config(self.root)
        (self.root/'recon.local.toml').unlink()
        committed = (self.root/'recon.toml').read_text()
        (self.root/'recon.toml').write_text(committed+text)
        with self.assertRaisesRegex(ReconError, 'build_host: set only in recon.local.toml'):
            Config(self.root)
        (self.root/'recon.toml').write_text(committed)
        host = self.root/'zero'
        (host/'recon.local.toml').write_text(text)
        with patch.object(remote, 'Config', return_value=Config(host)):
            with self.assertRaisesRegex(ReconError, 'nested remote execution'):
                remote.serve(io.BytesIO(), io.BytesIO())
            with self.assertRaisesRegex(ReconError, 'nested remote execution'):
                remote_pool.serve(io.BytesIO(), io.BytesIO())

    def test_capacity_for_callers(self):
        local = SimpleNamespace(root=self.root, local={}, data={})
        self.assertEqual([remote.connections(local, n) for n in (0, 3)], [0, 3])
        one, two = self.configure_hosts(1, array=False), self.configure_hosts(2)
        self.assertEqual([remote.connections(one, n) for n in (0, 1, 4)], [0, 1, 4])
        self.assertEqual([remote.connections(two, n) for n in (0, 1, 4)], [0, 2, 8])
        self.assertEqual(remote.connections(SimpleNamespace(kit_config=two, root=self.tree), 3), 6)
        two.data['run'] = dict(two.data.get('run', {}), compile_workers=3)
        seen = {}

        def step(view, *args, **kwargs):
            seen['width'] = view.compile_workers
            return {'study': {'status': 'validated'}, 'production': {'status': 'current'}}

        with patch.object(auto_advance, 'run', side_effect=step), patch.object(auto_supervise, 'log'), \
                patch.object(auto_dashboard, 'run', side_effect=lambda c, go: go()), \
                patch.object(auto_supervise.time, 'sleep'), patch.object(remote, 'pool') as pool:
            auto_supervise.run(two)
        self.assertEqual(pool.call_args.args[1], 3)
        self.assertEqual(seen['width'], 6)


class OneShot(Fixture):
    """Without reuse: each exchange is a fresh connection, looped back into the real handler of the host."""
    def setUp(self):
        super().setUp()
        self.sent = []
        self.enterContext(patch.object(remote.subprocess, 'run', side_effect=self.loopback))
        self.enterContext(patch.object(remote.toolchains, 'run', side_effect=self.container))
        self.enterContext(patch.object(build, 'kit_identity', side_effect=lambda config, kit: dict(
            kit=kit, image=(config.root/'tag').read_text(), rootfs='0'*64)))
        self.serving = None
        self.enterContext(patch.object(remote, 'Config', side_effect=lambda root: Config(self.serving)))

    def loopback(self, argv, *, stdin, stdout, stderr, timeout):
        self.assertEqual(argv[:3], ['ssh', '-T', '-o'])
        host = self.host(argv)
        data = stdin.read()
        stdin.seek(0)
        self.sent.append((host.name, argv[:-1], gzip.decompress(data)))
        if host.name in self.down:
            return subprocess.CompletedProcess(argv, 255, stderr=b'ssh: connect to host fixture: No route to host')
        self.serving = host
        try:
            remote.serve(stdin, stdout)
        except ReconError as error:
            return subprocess.CompletedProcess(argv, 1, stderr=str(error).encode())
        return subprocess.CompletedProcess(argv, 0, stderr=b'')

    def container(self, config, kit, command, **kwargs):
        if kwargs['merged']:
            work = Path(kwargs['work'])
            (work/'unit.o').write_text(command[0]+' '+config.root.name)
            (work/'unit.d').write_text('dependencies')
        return subprocess.CompletedProcess(command, int(command[0] == 'fail'), config.root.name, None)

    def test_one_host_sends_the_same_requests_in_both_shapes(self):
        streams = []
        for config in (self.configure_hosts(1, array=False), self.configure_hosts(1)):
            self.sent.clear()
            identity = remote.identity(config, KIT)
            self.assertEqual(self.compile(config, 'one').stdout, 'zero')
            self.assertEqual(remote.run(config, KIT, ['--version']).stdout, 'zero')
            streams.append(self.sent[:])
        self.assertEqual(streams[0], streams[1])
        pins = remote.pins(self.configure_hosts(1), KIT)
        expected = []
        for message, files in [(dict(action='identity', kit=KIT, pins=pins), {}),
                               (dict(action='run', command=['one'], sources=True, kit=KIT, pins=pins),
                                {'sources/a.cpp': self.tree/'a.cpp'}),
                               (dict(action='run', command=['--version'], sources=False, kit=KIT, pins=pins), {})]:
            frame = io.BytesIO()
            remote.pack(frame, message, files)
            expected.append(gzip.decompress(frame.getvalue()))
        self.assertEqual([data for _, _, data in streams[0]], expected)
        self.assertEqual(identity['compiler_sha256'], sha256(b'compiler').hexdigest())
        self.down.add('zero')
        for _ in range(2):
            with self.assertRaisesRegex(remote.Unreachable, r'^build_host: SSH exit 255: ssh: connect to host'):
                remote.identity(self.configure_hosts(1, array=False), KIT)
        self.assertEqual([name for name, _, _ in self.sent[-2:]], ['zero', 'zero'])
        self.assertEqual(remote_hosts._states, {})

    def test_first_host_up_in_order_checks_identity_and_passes_on_a_failure(self):
        config = self.configure_hosts(3)
        self.down.add('zero')
        self.assertEqual(self.compile(config, 'one').stdout, 'one')
        self.assertEqual((self.work/'unit.o').read_text(), 'one one')
        # The first host failed on its identity request, the second showed its identity before its compile.
        self.assertEqual([(name, json.loads(data.split(b'\n')[0])[0]['action']) for name, _, data in self.sent],
                         [('zero', 'identity'), ('one', 'identity'), ('one', 'run')])
        self.sent.clear()
        self.assertEqual(remote.identity(config, KIT)['image'], 'verified')
        self.assertEqual(self.compile(config, 'fail').returncode, 1)
        self.assertEqual([name for name, _, _ in self.sent], ['one', 'one'])
        self.assertEqual(len(self.lines), 1)
        self.assertIn('build_host[0] runner@zero.invalid gave no reply, waits 60 s', self.lines[0])
        # After its waiting time the first host takes work again, after its identity.
        self.down.clear()
        self.expire(config, 0)
        self.sent.clear()
        self.assertEqual(self.compile(config, 'two').stdout, 'zero')
        self.assertEqual([name for name, _, _ in self.sent], ['zero', 'zero'])
        self.assertIn('answers again', self.lines[-1])

    def test_no_host_left_and_own_replies_are_not_passed_on(self):
        config = self.configure_hosts(2)
        self.down.update(('zero', 'one'))
        with self.assertRaisesRegex(remote.Unreachable, r'^build_host: SSH exit 255: ssh: connect'):
            self.compile(config, 'one')
        self.assertEqual(len(self.sent), 2)
        self.down.clear()
        self.expire(config, 0)
        self.expire(config, 1)
        lock = self.root/'zero/toolchains'/KIT/'lock'
        lock.write_text('changed')
        self.sent.clear()
        with self.assertRaisesRegex(ReconError, r'^build_host: SSH exit 1: build_host: differing kit lock') as caught:
            self.compile(config, 'one')
        self.assertNotIsInstance(caught.exception, remote.Unreachable)
        self.assertEqual([name for name, _, _ in self.sent], ['zero'])
        self.assertFalse((self.work/'unit.o').exists())

    def test_another_identity_stops_and_names_both_hosts(self):
        config = self.configure_hosts(2)
        reference = remote.identity(config, KIT)
        (self.root/'one/tag').write_text('different')
        self.down.add('zero')
        with self.assertRaisesRegex(ReconError, r'^build_host: build_host\[1\] runner@one\.invalid reports another '
                                                r'identity of gcc336-i386 than build_host\[0\] runner@zero\.invalid$'):
            self.compile(config, 'one')
        self.assertFalse((self.work/'unit.o').exists())
        self.assertEqual([(name, json.loads(data.split(b'\n')[0])[0]['action']) for name, _, data in self.sent],
                         [('zero', 'identity'), ('zero', 'run'), ('one', 'identity')])
        self.assertEqual(remote_hosts.state(config).references[KIT], (reference, 'build_host[0] runner@zero.invalid'))


    def test_with_no_host_up_a_request_goes_to_the_host_which_returns_first(self):
        config = self.configure_hosts(2)
        self.down.update(('zero', 'one'))
        with self.assertRaisesRegex(remote.Unreachable, r'^build_host: SSH exit 255: ssh: connect'):
            self.compile(config, 'one')
        state = remote_hosts.state(config)
        until = state.until[:]
        # Both wait. A request soon after is sent as with one host, and its failure does not lengthen the wait.
        with self.assertRaisesRegex(remote.Unreachable, r'^build_host: SSH exit 255: ssh: connect'):
            self.compile(config, 'one')
        self.assertEqual([name for name, _, _ in self.sent], ['zero', 'one', 'zero'])
        self.assertEqual((state.until, state.failures, len(self.lines)), (until, [1, 1], 2))
        self.down.clear()
        self.assertEqual(self.compile(config, 'two').stdout, 'zero')
        self.assertEqual([(name, json.loads(data.split(b'\n')[0])[0]['action']) for name, _, data in self.sent[3:]],
                         [('zero', 'identity'), ('zero', 'run')])
        self.assertEqual(state.failures, [0, 1])
        self.assertIn('build_host[0] runner@zero.invalid answers again', self.lines[-1])

    def test_the_key_of_every_host_is_a_private_input(self):
        second = self.root/'second-key'
        second.write_text('unused')
        self.tables[1] = dict(self.tables[1], identity_file=str(second))
        for count, key in ((1, self.root/'test-key'), (2, second)):
            config = self.configure_hosts(count, array=count > 1)
            with self.assertRaisesRegex(ReconError, r'^build_host: private input refused$'):
                remote.exchange(config, KIT, dict(action='run', command=['one'], sources=True),
                                {'sources/a.h': key}, self.work)
        self.assertEqual(self.sent, [])
        second.unlink()
        with self.assertRaisesRegex(ReconError, r'^build_host: missing configured SSH identity file$'):
            remote.exchange(self.configure_hosts(2), KIT, dict(action='identity'), {})

    def test_a_later_process_keeps_the_reference_identity_of_an_earlier_one(self):
        config = self.configure_hosts(2)
        reference = remote.identity(config, KIT)
        [stored] = (self.root/'cache/build-hosts').iterdir()
        # A new process while the first host is down meets a second host with another identity.
        remote_hosts._states.clear()
        (self.root/'one/tag').write_text('different')
        self.down.add('zero')
        with self.assertRaisesRegex(ReconError, r'^build_host: build_host\[1\] runner@one\.invalid reports another '
                                                r'identity of gcc336-i386 than build_host\[0\] runner@zero\.invalid '
                                                r'in cache/build-hosts/'+stored.name+'$'):
            self.compile(config, 'one')
        self.assertFalse((self.work/'unit.o').exists())
        remote_hosts._states.clear()
        (self.root/'one/tag').write_text('verified')
        self.assertEqual(remote.identity(config, KIT), reference)
        self.assertEqual(self.compile(config, 'one').stdout, 'one')
        # One host keeps nothing.
        stored.unlink()
        self.down.clear()
        remote.identity(self.configure_hosts(1, array=False), KIT)
        self.assertEqual(list((self.root/'cache/build-hosts').iterdir()), [])


class Health(unittest.TestCase):
    """The rules of the waiting time and of a time-out, with a fake call in place of SSH."""
    def setUp(self):
        self.enterContext(patch.object(remote_hosts, 'log'))
        self.hosts = remote_hosts.Hosts([dict(host='a@a'), dict(host='b@b')])
        self.identity = dict(kit=KIT, image='image', rootfs='0'*64, compiler_sha256='1'*64)
        self.hosts.checked = [{KIT}, {KIT}]
        self.request = dict(action='run', kit=KIT, pins={})

    def test_waiting_time_grows_up_to_its_bound_and_one_request_returns(self):
        def lost(*args):
            raise remote.Unreachable('build_host: SSH exit 255: lost')
        waits = []
        with patch.object(remote_hosts, 'WAIT_SECONDS', 10), patch.object(remote_hosts, 'BOUND_SECONDS', 35):
            for _ in range(4):
                self.hosts.until[0] = 0
                trial = self.hosts.begin(0)
                self.assertEqual(trial, bool(waits))
                # A host with its one request takes no other.
                self.assertEqual(self.hosts.usable(0, time.monotonic()), not trial)
                self.assertIsNone(self.hosts.begin(0) if trial else None)
                self.assertEqual(self.hosts.attempt(0, trial, lost, self.request, {}, None, lost)[0], None)
                waits.append(round(self.hosts.until[0]-time.monotonic()))
                self.assertFalse(self.hosts.usable(0, time.monotonic()))
                self.assertEqual(self.hosts.checked[0], set())
                self.hosts.checked[0].add(KIT)
        self.assertEqual(waits, [10, 20, 35, 35])
        self.hosts.until[0] = 0
        trial = self.hosts.begin(0)
        self.assertEqual(self.hosts.attempt(0, trial, lambda *a: dict(returncode=0), self.request, {}, None, None),
                         (dict(returncode=0), None))
        self.assertEqual((self.hosts.failures[0], self.hosts.trial[0], self.hosts.begin(0)), (0, False, False))

    def test_a_time_out_is_the_requests_own_while_the_host_shows_its_identity_on_a_fresh_connection(self):
        def slow(*args):
            raise remote.TimedOut('build_host: SSH operation timed out')
        probes = []

        def answers(message):
            probes.append(message)
            return dict(identity=self.identity)
        self.hosts.references[KIT] = self.identity, 'build_host[1] b@b'
        with self.assertRaises(remote.TimedOut):
            self.hosts.attempt(0, False, slow, self.request, {}, None, answers)
        self.assertEqual(probes, [dict(action='identity', kit=KIT, pins={})])
        self.assertEqual(self.hosts.failures[0], 0)
        # A returning host whose one request is slow is up again and has no request left.
        self.hosts.failures[0], self.hosts.trial[0] = 1, True
        with self.assertRaises(remote.TimedOut):
            self.hosts.attempt(0, True, slow, self.request, {}, None, answers)
        self.assertEqual((self.hosts.failures[0], self.hosts.trial[0]), (0, False))

        def silent(message):
            raise remote.Unreachable('build_host: SSH exit 255: no route')
        self.assertIsInstance(self.hosts.attempt(0, False, slow, self.request, {}, None, silent)[1], remote.TimedOut)
        self.assertEqual(self.hosts.failures[0], 1)
        self.hosts.failures[0], self.hosts.trial[0] = 1, True
        with self.assertRaisesRegex(ReconError, r'^build_host: build_host\[0\] a@a reports another identity'):
            self.hosts.attempt(0, True, slow, self.request, {}, None,
                               lambda message: dict(identity=dict(self.identity, image='other')))
        self.assertEqual(self.hosts.trial[0], False)

    def test_the_reference_identity_is_kept_for_later_processes_by_kit_and_pins(self):
        store = Path(self.enterContext(tempfile.TemporaryDirectory()))/'cache/build-hosts'
        other = dict(self.identity, image='other')
        first = remote_hosts.Hosts(self.hosts.settings, store)
        first.check(0, KIT, dict(lock='1'), dict(identity=self.identity))
        self.assertEqual(first.references[KIT], (self.identity, 'build_host[0] a@a'))
        [path] = store.iterdir()
        self.assertTrue(path.name.startswith(KIT+'-'))
        later = remote_hosts.Hosts(self.hosts.settings, store)
        with self.assertRaisesRegex(ReconError, r'^build_host: build_host\[1\] b@b reports another identity of '
                                                r'gcc336-i386 than build_host\[0\] a@a in cache/build-hosts/'
                                                + path.name+'$'):
            later.check(1, KIT, dict(lock='1'), dict(identity=other))
        self.assertEqual(later.checked[1], set())
        later.check(1, KIT, dict(lock='1'), dict(identity=self.identity))
        # Other pins are another installation of the kit: its first answer is its reference.
        remote_hosts.Hosts(self.hosts.settings, store).check(1, KIT, dict(lock='2'), dict(identity=other))
        self.assertEqual(len(list(store.iterdir())), 2)
        path.write_text('{')
        with self.assertRaisesRegex(ReconError, r'^build_host: invalid stored identity of gcc336-i386 in cache/'):
            remote_hosts.Hosts(self.hosts.settings, store).check(0, KIT, dict(lock='1'), dict(identity=other))

    def test_stopping_and_replies_of_the_host_are_never_passed_on(self):
        def refused(*args):
            raise ReconError('build_host: SSH exit 1: build_host: differing kit lock or expectations')
        trial = True
        self.hosts.trial[0] = trial
        with self.assertRaisesRegex(ReconError, 'differing'):
            self.hosts.attempt(0, trial, refused, self.request, {}, None, None)
        self.assertEqual((self.hosts.failures[0], self.hosts.trial[0]), (0, False))
        with patch.object(remote_hosts.lifetime, 'stopping', threading.Event()) as stopping:
            stopping.set()
            with self.assertRaises(remote.Unreachable):
                self.hosts.attempt(0, False, lambda *a: (_ for _ in ()).throw(remote.TimedOut('x')),
                                   self.request, {}, None, None)
        self.assertEqual(self.hosts.failures[0], 0)
        self.assertEqual(remote.ended(255), True)
        self.assertEqual([remote.ended(s) for s in (None, 0, -9, 130, 1, 2, 127)],
                         [True, True, True, True, False, False, False])


class Pooled(Fixture):
    """With reuse: each host helper is a fresh local Python process with that host's folder."""
    def setUp(self):
        super().setUp()
        self.popen = subprocess.Popen
        self.processes = []
        self.frames = []
        self.enterContext(patch.object(remote_pool.subprocess, 'Popen', side_effect=self.start))
        self.enterContext(patch.object(remote.subprocess, 'run', side_effect=AssertionError('unexpected one-shot')))
        send = remote_pool._send

        def record(stream, message, files, limit):
            frame = io.BytesIO()
            remote.pack(frame, message, files)
            self.frames.append(gzip.decompress(frame.getvalue()))
            return send(stream, message, files, limit)
        self.enterContext(patch.object(remote_pool, '_send', side_effect=record))

    def start(self, argv, **kwargs):
        self.assertEqual(argv[0], 'ssh')
        self.assertIn('StrictHostKeyChecking=yes', argv)
        host = self.host(argv)
        if host.name in self.down:
            proc = self.popen([sys.executable, '-c', DOWN], **kwargs)
        else:
            code = shlex.split(argv[-1])[-1]
            path = Path(remote.__file__).resolve().parents[1]
            code = f'import sys; sys.path.insert(0, {str(path)!r})\n'+code.replace('recon.remote_pool.main()', _HOST)
            proc = self.popen([sys.executable, '-B', '-c', code], cwd=host, **kwargs)
        self.processes.append((host.name, proc))
        return proc

    def started(self):
        return [name for name, _ in self.processes]

    def bounded(self, count, seconds):
        """Several hosts and the bound of an exchange, which is container.timeout plus one minute."""
        config = self.configure_hosts(count)
        config.data['container'] = dict(config.data.get('container', {}), timeout=seconds-60)
        return config

    def job(self, config, name, command):
        """One compile of its own tree and work folder, for requests at the same time."""
        work = self.root/'cache/work'/name
        (work/'tree').mkdir(parents=True)
        (work/'tree/f.cpp').write_text(name)
        return remote.run(copy(config), KIT, [command], work=work, sources=work/'tree').stdout

    def test_one_host_sends_the_same_frames_in_both_shapes(self):
        streams = []
        for config in (self.configure_hosts(1, array=False), self.configure_hosts(1)):
            self.frames.clear()
            with remote.pool(config, 2) as channels:
                remote.identity(config, KIT)
                self.assertEqual(self.compile(config, 'one').stdout, 'zero')
                (self.tree/'b.h').write_text('header')
                self.assertEqual(self.compile(config, 'two').stdout, 'zero')
                (self.tree/'b.h').unlink()
                self.assertEqual(remote.run(config, KIT, ['--version']).stdout, 'cold zero')
                self.assertEqual(channels.host_stats, [dict(requests=4, failures=0, resends=0)])
                self.assertEqual((channels.stats['requests'], channels.stats['ssh_starts']), (4, 1))
            streams.append(self.frames[:])
        self.assertEqual(streams[0], streams[1])
        self.assertEqual([json.loads(f.split(b'\n')[0])[0]['action'] for f in streams[0]],
                         ['identity', 'run', 'run', 'run'])
        self.assertEqual(list(json.loads(streams[0][0].split(b'\n')[0])[0]),
                         ['action', 'kit', 'pins', 'manifest', 'serial'])
        self.assertEqual(remote_hosts._states, {})
        self.down.add('zero')
        config = self.configure_hosts(1, array=False)
        with remote.pool(config, 1) as channels:
            for _ in range(2):
                with self.assertRaisesRegex(remote.Unreachable, r'^build_host: SSH exit 255: ssh: connect to host'):
                    remote.identity(config, KIT)
            self.assertEqual(channels.host_stats, [dict(requests=0, failures=2, resends=0)])
        self.assertEqual(self.started()[-2:], ['zero', 'zero'])

    def test_two_hosts_spread_by_busy_channels_and_ties_go_to_the_first(self):
        config = self.configure_hosts(2)
        with remote.pool(config, 2) as channels:
            for command in ('one', 'two', 'three'):
                self.assertEqual(self.compile(config, command).stdout, 'zero')
            self.assertEqual(self.started(), ['zero'])
            barrier = threading.Barrier(2, timeout=20)
            exchange = remote_pool._Channel.exchange

            def together(channel, *args):
                if not channel.serial and channel.number == 1 or channel.serial == 4:
                    barrier.wait()
                return exchange(channel, *args)

            def job(n):
                work = self.root/'cache/work'/str(n)
                (work/'tree').mkdir(parents=True)
                (work/'tree/f.cpp').write_text(str(n))
                return remote.run(copy(config), KIT, ['c'+str(n)], work=work, sources=work/'tree').stdout

            with patch.object(remote_pool._Channel, 'exchange', together), ThreadPoolExecutor(2) as tasks:
                self.assertEqual(sorted(tasks.map(job, range(2))), ['one', 'zero'])
            self.assertEqual(channels.host_stats, [dict(requests=5, failures=0, resends=0),
                                                   dict(requests=2, failures=0, resends=0)])
            self.assertEqual(channels.stats['ssh_starts'], 2)
        self.assertEqual([p.poll() for _, p in self.processes], [0, 0])

    def test_a_host_which_dies_in_a_request_passes_it_on_once(self):
        config = self.configure_hosts(2)
        (self.root/'zero/die').touch()
        with remote.pool(config, 1) as channels:
            remote.identity(config, KIT)
            result = self.compile(config, 'die')
            self.assertEqual((result.returncode, result.stdout), (0, 'one'))
            self.assertEqual(sorted(p.name for p in self.work.iterdir()), ['tree', 'unit.d', 'unit.o'])
            self.assertEqual((self.work/'unit.o').read_text(), 'die one')
            self.assertEqual(channels.host_stats, [dict(requests=1, failures=1, resends=0),
                                                   dict(requests=2, failures=0, resends=1)])
            self.assertEqual(channels.stats['requests'], 3)
            self.assertEqual([json.loads(f.split(b'\n')[0])[0]['action'] for f in self.frames],
                             ['identity', 'run', 'identity', 'run'])
            # While it waits, the other host takes the work without another identity request.
            self.assertEqual(self.compile(config, 'next').stdout, 'one')
            self.assertEqual(self.started(), ['zero', 'one'])
        self.assertLess(self.processes[0][1].poll(), 0)
        self.assertEqual(self.processes[1][1].poll(), 0)

    def test_a_host_down_at_the_start_returns_after_its_waiting_time(self):
        config = self.configure_hosts(2)
        self.down.add('zero')
        with remote.pool(config, 1) as channels:
            self.assertEqual(remote.identity(config, KIT)['image'], 'verified')
            self.assertEqual(self.compile(config, 'one').stdout, 'one')
            self.assertEqual(self.started(), ['zero', 'one'])
            self.assertEqual(channels.host_stats, [dict(requests=0, failures=1, resends=0),
                                                   dict(requests=2, failures=0, resends=1)])
            self.expire(config, 0)
            self.assertEqual(self.compile(config, 'two').stdout, 'one')
            self.assertEqual(self.started(), ['zero', 'one', 'zero'])
            self.assertIn('waits 120 s', self.lines[-1])
            self.down.clear()
            self.expire(config, 0)
            self.assertEqual(self.compile(config, 'three').stdout, 'zero')
            self.assertEqual(self.started(), ['zero', 'one', 'zero', 'zero'])
            self.assertEqual([json.loads(f.split(b'\n')[0])[0]['action'] for f in self.frames[-2:]],
                             ['identity', 'run'])
            self.assertIn('answers again', self.lines[-1])
            self.assertEqual(channels.host_stats[0], dict(requests=2, failures=2, resends=0))

    def test_another_identity_and_refusals_of_a_host_stop(self):
        config = self.configure_hosts(2)
        with remote.pool(config, 1):
            reference = remote.identity(config, KIT)
            (self.root/'one/tag').write_text('different')
            (self.root/'zero/die').touch()
            with self.assertRaisesRegex(ReconError, r'^build_host: build_host\[1\] runner@one\.invalid reports '
                                                    r'another identity of gcc336-i386 than build_host\[0\]'):
                self.compile(config, 'die')
            self.assertFalse((self.work/'unit.o').exists())
            self.assertEqual(remote_hosts.state(config).references[KIT],
                             (reference, 'build_host[0] runner@zero.invalid'))
        self.assertEqual(self.started(), ['zero', 'one'])
        (self.root/'zero/die').unlink()
        (self.root/'one/tag').write_text('verified')
        remote_hosts._states.clear()
        with remote.pool(config, 1) as channels:
            self.assertEqual(self.compile(config, 'fail').returncode, 1)
            (self.root/'zero/toolchains'/KIT/'lock').write_text('changed')
            with self.assertRaisesRegex(ReconError, 'differing kit lock') as caught:
                remote.identity(config, KIT)
            self.assertNotIsInstance(caught.exception, remote.Unreachable)
            self.assertEqual(channels.host_stats[1], dict(requests=0, failures=0, resends=0))
            self.assertEqual(remote_hosts.state(config).failures, [0, 0])
        self.assertEqual(self.started(), ['zero', 'one', 'zero'])


    def test_a_slow_request_on_a_host_which_answers_is_its_own_time_out(self):
        config = self.bounded(2, 3)
        (self.root/'zero/hangs').touch()
        with remote.pool(config, 1) as channels:
            remote.identity(config, KIT)
            with self.assertRaisesRegex(remote.TimedOut, r'^build_host: SSH operation timed out$'):
                self.compile(config, 'hang')
            # The host showed its identity on a fresh channel: not passed on, not down.
            self.assertEqual(self.started(), ['zero', 'zero'])
            self.assertEqual([json.loads(f.split(b'\n')[0])[0]['action'] for f in self.frames],
                             ['identity', 'run', 'identity'])
            self.assertEqual(remote_hosts.state(config).failures, [0, 0])
            self.assertEqual(channels.host_stats, [dict(requests=2, failures=1, resends=0),
                                                   dict(requests=0, failures=0, resends=0)])
            self.assertEqual(self.compile(config, 'one').stdout, 'zero')
        self.assertEqual(self.lines, [])

    def test_a_host_which_goes_silent_passes_its_request_on_although_it_answered_others(self):
        config = self.bounded(2, 6)
        (self.root/'zero/hangs').touch()
        with remote.pool(config, 2) as channels:
            remote.identity(config, KIT)
            self.assertEqual(self.compile(config, 'one').stdout, 'zero')
            results = {}

            def job(name, command):
                results[name] = self.job(config, name, command)
            hanging = threading.Thread(target=job, args=('a', 'hang'))
            hanging.start()
            time.sleep(0.5)
            # The second host is busy, so the next request ties and takes a new channel of the first host.
            busy = threading.Thread(target=job, args=('x', 'nap'))
            busy.start()
            time.sleep(0.3)
            job('b', 'b')
            # From now on the first host answers nothing new: its identity request on a fresh channel fails.
            self.down.add('zero')
            hanging.join()
            busy.join()
            self.assertEqual(results, dict(a='one', x='one', b='zero'))
            self.assertEqual(remote_hosts.state(config).failures, [1, 0])
            self.assertEqual(channels.host_stats[1]['resends'], 1)
            self.assertEqual([c.number for c in channels.idle], [1])
        self.assertIn('build_host[0] runner@zero.invalid gave no reply, waits 60 s', self.lines[-1])

    def test_an_error_of_this_side_in_a_request_is_no_lost_host(self):
        config = self.configure_hosts(2)
        with remote.pool(config, 1) as channels:
            remote.identity(config, KIT)
            victim = self.tree/'gone.h'
            victim.write_text('x')
            changes = remote_pool._changes

            def vanish(files, previous):
                result = changes(files, previous)
                victim.unlink(missing_ok=True)
                return result
            with patch.object(remote_pool, '_changes', side_effect=vanish), \
                    self.assertRaisesRegex(ReconError, r'^build_host: SSH channel closed: \[Errno 2\]') as caught:
                self.compile(config, 'one')
            self.assertNotIsInstance(caught.exception, remote.Unreachable)
            self.assertEqual(remote_hosts.state(config).failures, [0, 0])
            self.assertEqual(channels.host_stats[1], dict(requests=0, failures=0, resends=0))
            self.assertEqual(self.compile(config, 'two').stdout, 'zero')
        self.assertEqual(self.lines, [])

    def test_a_returning_host_takes_one_request_while_the_other_host_takes_the_rest(self):
        config = self.configure_hosts(2)
        self.down.add('zero')
        with remote.pool(config, 2) as channels:
            self.assertEqual(self.compile(config, 'one').stdout, 'one')
            self.down.clear()
            self.expire(config, 0)
            results, state = {}, remote_hosts.state(config)

            def job(name, command):
                results[name] = self.job(config, name, command)

            def until(condition):
                deadline = time.monotonic()+20
                while not condition() and time.monotonic() < deadline:
                    time.sleep(0.01)
                self.assertTrue(condition())
            first = threading.Thread(target=job, args=('a', 'nap'))
            first.start()
            until(lambda: state.trial[0])
            busy = threading.Thread(target=job, args=('x', 'nap'))
            busy.start()
            until(lambda: channels.loads == [1, 1])
            # Both hosts have one busy channel: the tie would go to the first host, which has its one request.
            job('b', 'b')
            first.join()
            busy.join()
        self.assertEqual(results, dict(a='zero', x='one', b='one'))

    def test_with_no_host_up_a_request_goes_to_the_host_which_returns_first(self):
        config = self.configure_hosts(2)
        self.down.update(('zero', 'one'))
        with remote.pool(config, 1) as channels:
            with self.assertRaisesRegex(remote.Unreachable, r'^build_host: SSH exit 255: ssh: connect'):
                self.compile(config, 'one')
            state = remote_hosts.state(config)
            until = state.until[:]
            with self.assertRaisesRegex(remote.Unreachable, r'^build_host: SSH exit 255: ssh: connect'):
                self.compile(config, 'one')
            self.assertEqual((self.started(), state.until), (['zero', 'one', 'zero'], until))
            self.down.clear()
            self.assertEqual(self.compile(config, 'two').stdout, 'zero')
            self.assertEqual(self.started(), ['zero', 'one', 'zero', 'zero'])
            self.assertEqual(state.failures, [0, 1])
            self.assertEqual(channels.host_stats, [dict(requests=2, failures=2, resends=0),
                                                   dict(requests=0, failures=1, resends=1)])

    def test_the_idle_channels_of_a_host_without_a_reply_are_closed(self):
        config = self.configure_hosts(2)
        with remote.pool(config, 2) as channels:
            remote.identity(config, KIT)
            # Three requests at a time: two channels of the first host, one of the second.
            with ThreadPoolExecutor(3) as tasks:
                self.assertEqual(sorted(tasks.map(lambda n: self.job(config, str(n), 'nap'), range(3))),
                                 ['one', 'zero', 'zero'])
            self.assertEqual(sorted(c.number for c in channels.idle), [0, 0, 1])
            (self.root/'zero/die').touch()
            self.assertEqual(self.compile(config, 'die').stdout, 'one')
            self.assertEqual([c.number for c in channels.idle], [1])
            self.assertTrue(all(p.poll() is not None for name, p in self.processes if name == 'zero'))




class Callers(Fixture):
    """Callers which size compiler work take the connections of every host. Local processes do not grow."""
    def hosts(self, count):
        config = self.configure_hosts(count, array=count > 1)
        config.data['run'] = dict(config.data.get('run', {}), compile_workers=3)
        config.data['tiers'] = dict(medium=dict(sessions=['model']))
        return config

    def test_bulk_commands_take_the_connections_of_every_host(self):
        from recon import __main__ as cli, auto_extend, bulk, bulk_agent
        seen = []

        class Stop(Exception):
            pass

        def measure(config, stop=False):
            seen.append(config.compile_workers)
            if stop:
                raise Stop
            return None, {}
        for count in (1, 2):
            config = self.hosts(count)
            with patch.object(remote, 'pool') as pool, patch.object(bulk, 'measure', side_effect=measure), \
                    patch.object(cli, 'Config', return_value=config), patch.object(cli, 'print'), \
                    patch.object(auto_extend, 'extended', return_value=config):
                self.assertEqual(cli.main(['auto', 'bulk']), 0)
                self.assertEqual(pool.call_args.args[1], 3)
            with patch.object(remote, 'pool') as pool, \
                    patch.object(bulk, 'measure', side_effect=lambda config: measure(config, True)):
                with self.assertRaises(Stop):
                    bulk_agent.operate(config, 'medium', 1)
                self.assertEqual(pool.call_args.args[1], 3)
        self.assertEqual(seen, [3, 3, 6, 6])

    def test_header_probes_take_the_connections_of_every_host(self):
        from contextlib import nullcontext
        from recon import auto_header_pool as header_pool
        profile = dict(kit='example', program='bf2-linux-ia32', identity=dict(kit='example'),
                       spec=dict(compiler='cxx', kit='example', options=[], includes=['src', 'include']))
        files = {'Sample.h': b'namespace ns { struct Example { int value; }; }\n'}
        executor, widths = header_pool.ThreadPoolExecutor, []

        def recorded(max_workers):
            widths.append(max_workers)
            return executor(max_workers=max_workers)
        with patch.object(header_pool, '_pins', return_value=(profile, {})), \
                patch.object(header_pool.type_inventory, 'headers', return_value=('a'*40, files)), \
                patch.object(header_pool.build, 'kit_identity', return_value=profile['identity']), \
                patch.object(header_pool, 'probe', return_value=dict(status='failed', reason='bad')), \
                patch.object(header_pool, 'ThreadPoolExecutor', side_effect=recorded), \
                patch.object(remote, 'pool', return_value=nullcontext()) as pool, patch('builtins.print'):
            for count in (1, 2):
                config = self.hosts(count)
                config.data['run']['compile_workers'] = 1
                header_pool.run(config, compile=True, workers=2)
                self.assertEqual(pool.call_args.args[1], 1)
        self.assertEqual(widths, [1, 2])

    def test_local_check_processes_do_not_grow_with_the_hosts(self):
        import concurrent.futures
        import os
        from recon import auto_promote
        widths = []

        class Stop(Exception):
            pass

        def executor(width, **kwargs):
            widths.append(width)
            raise Stop
        records = {str(n): dict(bodies=[]) for n in range(10)}
        with patch.object(concurrent.futures, 'ProcessPoolExecutor', side_effect=executor), \
                patch.object(os, 'cpu_count', return_value=4), \
                patch.object(os, 'process_cpu_count', return_value=4, create=True):
            for total in (4, 8):
                with self.assertRaises(Stop):
                    auto_promote._measure_pair(SimpleNamespace(compile_workers=total), None, {}, {}, records)
        self.assertEqual(widths, [3, 3])


if __name__ == '__main__':
    unittest.main()
