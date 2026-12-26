"""Private byte intervals, evidence isolation and dashboard commands."""
from hashlib import sha256
import json
from pathlib import Path
from types import SimpleNamespace
import tempfile
import unittest
from unittest.mock import patch

from recon import auto_console as console, auto_console_queue as queue, auto_supervise, experimental
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest
from support import RootCase


class Dashboard(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.cfg = SimpleNamespace(root=self.root, data=dict(reference=dict(commit='local')), original=lambda _: None)
        atomic_json(self.root/'state/auto-next/baseline.json', {})
        self.profile = dict(program_sha256='original')
        self.image = SimpleNamespace(symtab=[])
        self.owners = {}
        for i in range(2):
            key = '3:'+str(i+1)
            hooks = dict(getObjectRange='3:'+str(i+10), objectHasRange='3:'+str(i+20))
            row = dict(number=1, name='test', arguments=['int'], result='int', min_args=0, max_args=1,
                       kind=1, size=168, sizes=dict(console._RANGE), hooks=hooks)
            self.owners[key] = dict(unit=key, namespace='dice::hfe::world', anchor=console._PORTAL,
                                    deterministic=True, file=f'File{i}.cpp', classes={1: row})
            # The first functions overlap across two otherwise disjoint batches.
            for index, value, size in ((i+10, 100+i*10, 23), (i+20, 200+i*10, 7)):
                self.image.symtab.append(SimpleNamespace(table=3, index=index, value=value,
                                                         size=size, binding=2, kind=2))
        self.enterContext(patch.object(experimental.ELF, 'read', return_value=self.image))
        self.enterContext(patch.object(console, 'compiler_profile', return_value=self.profile))
        self.enterContext(patch.object(experimental.auto_console_inventory, 'inventory', return_value=self.owners))
        self.build = self.enterContext(patch.object(console, 'compile_batch'))
        self.match = dict(program_sha256='original', functions=dict(exact=1), bytes=dict(exact=20, total=1000))
        self.enterContext(patch.object(experimental.production, '_dashboard', return_value=self.match))
        self.events = self.enterContext(patch.object(experimental.production, 'events', return_value=[
            dict(dashboard=digest(self.match), intervals=[[90, 110]])]))

    def save(self, i, **changes):
        owner = self.owners['3:'+str(i+1)]
        selected = console.eligible(owner)
        key = queue._key(self.cfg, self.profile, owner, 0, selected)
        data = b'// test\n'
        matches = {'3:'+str(i+10): 23}
        if i == 0:
            matches['3:20'] = 7
        props = [{k: r[k] for k in ('number', 'name', 'result', 'hooks')} for r in selected]
        report = dict(unit=owner['unit'], offset=0, scope='private', status='measured',
                      matches=matches, exact_functions=len(matches), exact_bytes=sum(matches.values()),
                      classes=1, properties=props, unresolved_layouts=[] if i else [1],
                      admission=dict(blockers=[dict(code='missing_weak_providers')]),
                      program_sha256='original', profile=digest(self.profile),
                      reference='local', source_sha256=sha256(data).hexdigest())
        report.update(changes)
        folder = self.root/'state/auto-console'/digest(report)
        atomic_bytes(folder/owner['file'], data)
        atomic_json(folder/'measurement.json', report)
        queue._save(self.cfg, key, dict(status='measured', receipt=digest(report)))

    def test_unique_ranges_gaps_and_overlap_do_not_modify_evidence(self):
        self.save(0)
        self.save(1)
        files = {f: f.read_bytes() for f in self.root.rglob('*') if f.is_file()}
        report = experimental.snapshot(self.cfg)
        self.assertEqual(report['batches']['exact_bytes'], 53)
        self.assertEqual(report['totals'], dict(measured=2, supported=2, known=2, methods=4, matched_methods=3,
                                                 unique_bytes=40, all_methods=1, layouts=1, all_with_layout_gap=1))
        self.assertEqual(report['production']['overlap'], 10)
        self.assertEqual(report['missing'], dict(objectHasRange=1))
        text = experimental.dashboard(self.cfg)
        self.assertIn('10 overlap production and 30 lie outside', text)
        self.assertIn('missing weak providers (1)', text)
        self.assertIn('4.00%', text)
        self.assertIn('2.00%', text)
        self.assertEqual({f: f.read_bytes() for f in self.root.rglob('*') if f.is_file()},
                         {**files, self.root/experimental.PATH: text.encode()})
        self.build.assert_not_called()

    def test_current_partition_only_and_unknown_overlap(self):
        self.save(0)
        self.profile['kit'] = 'updated'
        self.save(1)
        self.events.return_value = []
        report = experimental.snapshot(self.cfg)
        self.assertEqual(report['batches']['remaining'], 1)
        self.assertEqual(report['totals']['unique_bytes'], 23)
        self.assertIsNone(report['production']['overlap'])
        self.assertIn('Overlap is unknown', experimental.render(report))
        self.match['program_sha256'] = 'other'
        self.assertIsNone(experimental.snapshot(self.cfg)['production'])

    def test_refuse_foreign_hook_layout_receipt_or_binary(self):
        for changes in (dict(matches={'3:11': 23}, exact_functions=1), dict(unresolved_layouts=[5]),
                        dict(profile='other'), dict(program_sha256='other')):
            with self.subTest(changes=changes):
                self.save(0, **changes)
                with self.assertRaises(ReconError):
                    experimental.dashboard(self.cfg)
        self.save(0)
        self.image.symtab[0].size = 25
        with self.assertRaises(ReconError):
            experimental.dashboard(self.cfg)
        self.assertFalse((self.root/experimental.PATH).exists())

    def test_refuse_linked_output(self):
        destination = self.root/'docs'
        destination.mkdir()
        (self.root/'state/auto-console').symlink_to(destination)
        with self.assertRaisesRegex(ReconError, 'linked'):
            experimental.dashboard(self.cfg)
        self.assertEqual(list(destination.iterdir()), [])


class DashboardCLI(RootCase):
    def test_empty_checkout_needs_no_originals_and_forbids_compilation(self):
        output = self.cli('auto', 'console', '--dashboard', check=True).stdout
        self.assertIn('No automatic compiler baseline', output)
        self.assertEqual(output, (self.root/experimental.PATH).read_text())
        for args in (('console', '--limit', '1'), ('console', '--unit', '3:1'), ('efficiency',)):
            self.assertNotEqual(self.cli('auto', *args, '--dashboard').returncode, 0)

    def test_cheap_last_checkpoint_stays_out_of_worker_totals(self):
        console_row = dict(scope='private', measured=2, failed=0, batches=5, remaining=3, classes=42,
                           exact_functions=37, exact_bytes=3000)
        auto_supervise._save(self.root/auto_supervise.RECORD, dict(
            version=1, status='running', claims={}, dispatched=0, passes=11, last=dict(console=console_row)))
        report = json.loads(self.cli('auto', 'efficiency', check=True).stdout)
        self.assertEqual(report['console_experiment']['summed_method_bytes'], 3000)
        self.assertEqual(report['console_experiment']['checkpoint'], 11)
        self.assertEqual(report['exact_functions'], 0)
        self.assertIsNone(report['production'])
        self.assertFalse((self.root/experimental.PATH).exists())
