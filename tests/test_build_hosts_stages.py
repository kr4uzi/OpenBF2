"""Several build hosts under the stages which compile: every view of the coordinator compiles through its one pool,
a host lost during a pass leaves the pass on the other host, every host lost ends it as a lost single host does,
and a machine can be build host and judge host at once. The hosts are the fake helpers of test_remote_hosts."""
from copy import copy
import subprocess
from types import SimpleNamespace
from unittest.mock import patch

from recon import auto_supervise, bulk, bulk_work, remote, remote_hosts, remote_pool
from recon.config import Config, ReconError
import test_remote_hosts

KIT = test_remote_hosts.KIT


class Stages(test_remote_hosts.Fixture):
    """With reuse: each host helper is a fresh local Python process with that host's folder."""
    start = test_remote_hosts.Pooled.start
    started = test_remote_hosts.Pooled.started

    def setUp(self):
        super().setUp()
        self.popen = subprocess.Popen
        self.processes = []
        self.enterContext(patch.object(remote_pool.subprocess, 'Popen', side_effect=self.start))
        self.enterContext(patch.object(remote.subprocess, 'run', side_effect=AssertionError('unexpected one-shot')))

    def corpus(self, config, count, name='corpus'):
        """A corpus of count units for bulk.compile_all, as the measurement, the trials of answers and the local
        steps of a bulk pass compile them. The compiler 'die' ends the helper of a host with a file 'die'."""
        tree = self.root/'cache/work'/name
        (tree/'src').mkdir(parents=True)
        units = {}
        for number in range(count):
            (tree/f'src/u{number}.cpp').write_text(f'int u{number};\n')
            units[f'1:{number}'] = dict(set='s', origin='project', name=f'src/u{number}.cpp', path=f'src/u{number}.cpp')
        profile = dict(sets=dict(s=dict(kit=KIT, compiler='die', options=[], includes=['src'])))
        return SimpleNamespace(config=config, profile=profile,
                               inputs=lambda unit, overlay: {unit['name']: tree/unit['name']}), units

    def objects(self, name, units):
        return [(self.root/'cache/work'/name/'objects'/key.replace(':', '-')/'unit.o').read_text() for key in units]

    def test_a_host_lost_during_a_pass_leaves_the_pass_on_the_other_host(self):
        config = self.configure_hosts(2)
        (self.root/'zero/die').touch()
        with remote.pool(config, 2) as channels:
            config.compile_workers = remote.connections(config, 2)
            self.assertEqual(config.compile_workers, 4)
            corpus, units = self.corpus(config, 8)
            results = bulk.compile_all(corpus, units, area=self.root/'cache/work/corpus/objects')
            stats = [dict(s) for s in channels.host_stats]
        self.assertEqual([r['status'] for r in results.values()], ['ok']*8)
        self.assertEqual(self.objects('corpus', units), ['die one']*8)
        # The first host took requests and lost them; each went once to the other host, which took the rest.
        self.assertGreaterEqual(stats[0]['failures'], 1)
        self.assertEqual(stats[0]['failures'], stats[1]['resends'])
        self.assertIn('one', self.started())

    def test_every_host_lost_ends_the_pass_as_a_lost_single_host_does(self):
        self.down = {'zero', 'one'}
        messages = []
        for count in (1, 2):
            config = self.configure_hosts(count, array=count > 1)
            with remote.pool(config, 1):
                config.compile_workers = remote.connections(config, 1)
                corpus, units = self.corpus(config, 2, name=f'lost{count}')
                with self.assertRaises(ReconError) as caught:
                    bulk.compile_all(corpus, units, area=self.root/f'cache/work/lost{count}/objects')
            messages.append(str(caught.exception))
            remote_hosts._states.clear()
        self.assertEqual(messages[0], messages[1])
        self.assertRegex(messages[1], r'^build_host: SSH exit 255: ssh: connect to host')
        # The supervisor and the bulk stage read it as before: a lost build host.
        self.assertTrue(auto_supervise._transient(messages[1]))
        self.assertIn('build_host', messages[1])

    def test_every_view_of_the_coordinator_compiles_through_its_one_pool(self):
        config = self.configure_hosts(2)
        config.data.setdefault('models', {})
        with remote.pool(config, 2) as channels:
            queue = self.root/'cache/work/queue/tree'
            queue.mkdir(parents=True)
            (queue/'a.cpp').write_text('queue fixture')
            views = dict(supervisor=copy(config), bulk=bulk_work._views(config),
                         queue=SimpleNamespace(root=queue, kit_config=copy(config)))
            for name, view in views.items():
                with self.subTest(view=name):
                    self.assertIs(remote_pool.current(getattr(view, 'kit_config', view)), channels)
                    # A stage which opens the pool of its view with the same width shares the coordinator's.
                    with remote.pool(getattr(view, 'kit_config', view), 2) as inner:
                        self.assertIs(inner, channels)
            before = channels.stats['requests']
            for name, view in views.items():
                work = self.root/'cache/work'/name
                work.mkdir(parents=True, exist_ok=True)
                sources = queue if name == 'queue' else self.tree
                self.assertEqual(remote.run(view, KIT, ['cxx'], work=work, sources=sources).returncode, 0)
            self.assertGreaterEqual(channels.stats['requests']-before, 3)
            self.assertLessEqual(channels.stats['ssh_starts'], 4)
        self.assertLessEqual(len(self.started()), 4)


class Places(test_remote_hosts.Fixture):
    def test_a_machine_can_be_build_host_and_judge_host_at_once(self):
        first, second = self.tables[:2]
        text = ''.join(f'[[build_host]]\nhost = "{t["host"]}"\nidentity_file = "{t["identity_file"]}"\n'
                       f'root = "{t["root"]}"\n' for t in (first, second))
        text += (f'[judge_hosts]\naudit_percent = 3\n[[judge_hosts.hosts]]\nhost = "{first["host"]}"\n'
                 f'identity_file = "{first["identity_file"]}"\nroot = "/home/judge/recon-judge"\nworkers = 2\n')
        (self.root/'recon.local.toml').write_text(text)
        config = Config(self.root)
        self.assertEqual(remote.hosts(config), [first, second])
        self.assertEqual(config.data['judge_hosts']['hosts'][0]['host'], remote.hosts(config)[0]['host'])
        self.assertEqual(remote.connections(config, 4), 8)
