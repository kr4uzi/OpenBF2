"""Migration must reproduce the original choices from untrimmed discovery drafts."""
from pathlib import Path
import shutil
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto, auto_dependency_retry, auto_discover, auto_fragments, auto_migrate_catalog as catalog
from recon.config import ReconError
from recon.util import atomic_json, digest


class CatalogMigration(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=root)
        self.old = root/'state'
        self.new = root/'private'
        self.key = '33:1'
        self.name = self.key+'-includes'
        self.source = 'src/File.cpp'
        self.text = {self.source: b'#include "File.h"\nvoid f() {}\nvoid g() {}\n'}
        self.units = {self.key: dict(path='File.cpp')}
        self.raw = {}
        for folder, fingerprint in ((self.old, 'original'), (self.new, 'updated')):
            parent = dict(profile=dict(fingerprint=fingerprint))
            (folder/'auto-next/baseline').mkdir(parents=True)
            atomic_json(folder/'auto-next/plan.json', parent)
            atomic_json(folder/'auto-next/baseline.json', dict(plan=digest(parent)))
            base = self.base(folder)
            plan = dict(units={self.key: self.source}, files={}, parent=digest(parent), profile=parent['profile'])
            blocked = dict(status='blocked', plan=digest(plan), reason='missing header')
            atomic_json(base/'plan.json', plan)
            atomic_json(base/'blocked.json', blocked)
            if folder == self.old:
                atomic_json(folder/'auto-pool/catalog.json', dict(revision='pinned', parent=digest(parent),
                                                                 units=self.units))
                pins = dict(plan=digest(plan), failure=digest(blocked), added=['"File.h"'])
            entry = dict(kind='source', name='File.cpp', source=self.source, bodies={'33:2': 'f', '33:3': 'g'})
            raw = dict(plan, description=dict(version=1, defaults={}, option_sets={}, units={self.key: entry}),
                       fragments={'33:2': [2, 3], '33:3': [3, 4]}, include_retry=pins,
                       excluded={}, remainder=[dict(symbol='33:2'), dict(symbol='33:3')])
            self.raw[folder] = dict(raw, include_retry=dict(pins, plan=digest(plan), failure=digest(blocked)))
            selected, _ = auto_fragments.reduce_methods(raw, self.text, {'33:3'})
            if folder == self.old:
                receipt = dict(draft=digest(raw), selected=digest(selected), omit=['33:3'])
            retry = self.retry(folder)
            atomic_json(retry/auto_fragments.RECEIPT, receipt)
            atomic_json(retry/'plan.json', selected)
            baseline = dict(plan=digest(selected), results={'33:2': dict(state='different')})
            check = dict(plan=digest(selected), results={'33:2': dict(state='exact')})
            atomic_json(retry/'baseline.json', baseline)
            atomic_json(retry/'checks'/(digest(check)+'.json'), check)
            atomic_json(retry/'run.json', dict(baseline=digest(baseline), snapshot=digest(check),
                                               finished={'33:2': dict(status='exact')}))

    def base(self, folder):
        return folder/'auto-pool/units'/self.key

    def retry(self, folder):
        return self.base(folder).with_name(self.name)

    def discover(self, view):
        # Supply just the initial file model. Production selection and refresh
        # validate the untrimmed and trimmed data against the actual files.
        self.assertNotEqual(view.queue_root, self.old)
        raw = self.raw[self.new]
        path = self.retry(view.queue_root)
        result = auto_fragments.restore(path, raw, self.text)
        return dict(units=self.units, revision='pinned', parent=raw['parent']), {self.key: result}, None

    def migrate(self):
        with patch.object(auto_discover, 'discover', side_effect=self.discover):
            return catalog.migrate(self.config, self.old, self.new)

    def test_rebinds_selection_and_snapshot_without_touching_history(self):
        previous = self.retry(self.old)
        target = self.retry(self.new)
        original = {p: p.read_bytes() for p in self.old.rglob('*.json')}
        prior_state = auto.read(target/'run.json')
        result = self.migrate()
        plan, _ = auto_fragments.restore(target, self.raw[self.new], self.text)
        self.assertEqual(plan, auto.read(target/'plan.json'))
        self.assertEqual(result, {self.name: dict(before=digest(auto.read(previous/'plan.json')), after=digest(plan))})
        baseline = auto.read(target/'baseline.json')
        state = auto.read(target/'run.json')
        self.assertEqual(baseline['plan'], digest(plan))
        self.assertEqual(state['baseline'], digest(baseline))
        self.assertEqual(state['finished'], prior_state['finished'])
        self.assertEqual(auto.latest(target, baseline, state)['33:2']['state'], 'exact')
        self.assertTrue((target/'checks'/(prior_state['snapshot']+'.json')).exists())
        self.assertEqual(original, {p: p.read_bytes() for p in self.old.rglob('*.json')})

    def test_changed_diagnostic_does_not_inherit_retry(self):
        path = self.base(self.new)/'blocked.json'
        atomic_json(path, dict(auto.read(path), reason='other failure'))
        with self.assertRaisesRegex(ReconError, 'compiler failure'):
            self.migrate()

    def test_changed_untrimmed_draft_is_rejected(self):
        self.raw[self.new]['remainder'][-1]['symbol'] = '33:7'
        with self.assertRaisesRegex(ReconError, 'stale isolated method selection'):
            self.migrate()

    def test_cannot_migrate_into_original(self):
        with self.assertRaisesRegex(ReconError, 'separate private queues'):
            catalog.migrate(self.config, self.old, self.old)

    def test_untouched_boundary_binds_new_parent_run(self):
        for folder in (self.old, self.new):
            atomic_json(self.base(folder)/'run.json', dict(snapshot=folder.name))
        a, b = self.base(self.old), self.base(self.new)
        pins = dict(plan=digest(auto.read(a/'plan.json')), state=digest(auto.read(a/'run.json')), keep=['33:7'])
        self.assertEqual(catalog._pins(a, b, pins), dict(plan=digest(auto.read(b/'plan.json')),
                         state=digest(auto.read(b/'run.json')), keep=pins['keep']))
        with self.assertRaisesRegex(ReconError, 'retry evidence'):
            catalog._pins(a, b, dict(pins, state='stale'))

    def test_blocked_retry_retains_its_reason(self):
        target = self.retry(self.new)
        plan = auto.read(target/'plan.json')
        (target/'baseline.json').unlink()
        (target/'run.json').unlink()
        blocked = dict(plan=digest(plan), reason='separate compiler error', status='blocked')
        atomic_json(target/'blocked.json', blocked)
        changes = self.migrate()
        self.assertEqual(auto.read(target/'blocked.json'), dict(blocked, plan=changes[self.name]['after']))

    def test_dependency_chain_rebinds_only_after_each_failed_predecessor(self):
        # The existing selected include fixture has a checkpoint. Start a
        # separate dependency chain at the failed original in this test.
        names = [self.key+s for s in auto_dependency_retry.SUFFIXES]
        for folder in (self.old, self.new):
            shutil.rmtree(self.retry(folder))
        for i, name in enumerate(names):
            old_parent = self.base(self.old).with_name(names[i-1]) if i else self.base(self.old)
            record = dict(stage=i+1, parent=old_parent.name, plan=digest(auto.read(old_parent/'plan.json')),
                          failure=digest(auto.read(old_parent/'blocked.json')), additions=[])
            for folder in (self.old, self.new):
                plan = dict(auto.read(self.base(folder)/'plan.json'), dependency_retry=record)
                child = self.base(folder).with_name(name)
                atomic_json(child/'plan.json', plan)
                atomic_json(child/'blocked.json', dict(status='blocked', plan=digest(plan), reason='error '+str(i)))
        with patch.object(auto_discover, 'refresh'):
            changes = catalog.migrate(self.config, self.old, self.new)
        self.assertEqual(list(changes), names)
        parent = self.base(self.new)
        for name in names:
            folder = parent.with_name(name)
            receipt = auto.read(folder/'plan.json')['dependency_retry']
            self.assertEqual(receipt['parent'], parent.name)
            self.assertEqual(receipt['plan'], digest(auto.read(parent/'plan.json')))
            self.assertEqual(receipt['failure'], digest(auto.read(parent/'blocked.json')))
            parent = folder
