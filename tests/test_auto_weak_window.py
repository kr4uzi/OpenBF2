"""Scheduling leads must expire without writing or substituting owner evidence."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_owners, auto_promote, auto_weak_tasks, auto_weak_window as window


class WeakWindow(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(TemporaryDirectory())).resolve()
        self.pin = root/'blocked.json'
        self.pin.write_bytes(b'checked')
        self.config = SimpleNamespace(root=root, attribution_run='a', attribution_pass=5)
        self.path, self.key = 'src/Example.cpp', '3:1'
        self.policy = SimpleNamespace(owners=None, mapped={}, partial={}, live={'src/H.h': 'a'},
                                      weak_origins={self.path: (self.pin, sha256(b'checked').digest())})
        self.row = dict(state='exact', dependencies={}, facts=[])
        self.state = dict(snapshot='a', files={self.path: 'a', 'src/Example.h': 'h'}, type_trials={})
        self.owner = auto_owners.Owner(None, self.state, dict(units={self.key: self.path}, pilot=[]),
                                       self.key, {}, {'3:2': self.row})
        self.ready = [(self.owner, None), (SimpleNamespace(key='3:9'), None)]
        self.symbols = {'3:'+str(i) for i in range(10, 16)}
        self.providers = set()

    def begin(self, fresh=True):
        requests = [(self.path, self.symbols, {})] if fresh else []
        window.prepare(self.config, self.policy, {self.path: self.owner}, self.providers, requests)
        self.policy.weak_tasks = []
        self.policy.weak_members = {}
        self.policy.weak_snapshots = {}
        self.policy.scope = {self.key: self.path}
        waiting = {sid: {path} for path, symbols, _ in requests for sid in symbols}
        with patch.object(auto_weak_tasks, 'sites', return_value={s: (self.key, s) for s in waiting}):
            auto_weak_tasks.route(self.policy, None, {self.path: self.owner}, [self.owner],
                                  waiting, {self.path: 10}, {}, {})
        window.routed(self.config, self.policy)
        return requests

    def repair(self, *members, header='src/Example.h'):
        old = self.state['snapshot']
        new = old+'x'
        trial = dict(kind='reference-family', status='accepted', members=list(members),
                     headers=[header], owners=[self.key], before_snapshot=old, snapshot=new)
        self.state['snapshot'] = new
        self.state['type_trials'][new] = trial
        self.state['files'].update({self.path: new, header: new})
        for sid in members:
            self.row['facts'].extend(['binding '+sid, 'checks function '+sid])
        return trial

    def held(self, ready=None, requested=None):
        waiting = {}
        selected = window.coalesce(self.config, ready or self.ready, waiting, self.policy.live | {auto_owners.MAPPING: 'm'},
                                   dict(units=self.policy.mapped), requested or {}, lambda _: self.providers)
        self.assertEqual(self.key in waiting, self.ready[0] not in selected)
        return self.key in waiting

    def test_extend_group_then_flush(self):
        self.assertIsNone(window.remaining(self.config, self.owner))
        self.begin()
        self.repair('3:10', '3:11')
        self.assertTrue(self.held())
        self.assertEqual(window.remaining(self.config, self.owner), 4)
        self.config.attribution_pass += 1
        self.assertEqual(self.begin(False), [(self.path, self.symbols-{'3:10', '3:11'}, {})])
        self.assertEqual(self.policy.weak_members[self.key].keys(), self.symbols-{'3:10', '3:11'})
        self.assertEqual(self.policy.weak_snapshots[self.key], self.state['snapshot'])
        self.assertTrue(all(t['carried'] for t in self.policy.weak_tasks))
        self.assertFalse(self.held())
        self.repair('3:12')
        self.assertTrue(self.held())
        self.config.attribution_pass += 1
        self.begin(False)
        self.repair('3:13')
        self.assertEqual(window.remaining(self.config, self.owner), 2)
        self.assertFalse(self.held())
        self.config.attribution_pass += 1
        self.assertFalse(self.begin(False))
        self.assertEqual(self.pin.read_bytes(), b'checked')

    def test_last_gap_or_no_other_work(self):
        self.begin()
        self.repair('3:10')
        self.assertFalse(self.held(self.ready[:1]))
        self.assertFalse(self.held(requested={self.key: ['src/Other.cpp']}))
        self.config.attribution_pass += 1
        self.begin(False)
        self.repair('3:11', '3:12', '3:13', '3:14')
        self.assertFalse(self.held())
        self.assertEqual(window.remaining(self.config, self.owner), 1)

    def test_group_only_edits_to_the_same_nonadjacent_header(self):
        header = 'src/Interfaces/Example.h'
        files = self.state['files']
        files[header] = files.pop('src/Example.h')
        path = '/checkout/'+header
        self.row['dependencies'][path] = dict(path=path, sha256=files[header])
        self.begin()
        trial = self.repair('3:10', header=header)
        self.row['dependencies'][path]['sha256'] = files[header]
        self.assertTrue(self.held())
        trial['headers'] = ['src/Example.h']
        self.assertFalse(self.held())
        trial['headers'] = ['src/Other/Example.h']
        files['src/Other/Example.h'] = files.pop(header)
        self.assertFalse(self.held())

    def test_explicit_and_pending(self):
        self.begin()
        self.repair('3:10')
        self.assertTrue(self.held())
        args = self.config, {self.key: self.owner}, {}, {}, dict(units={}), 1
        proof = dict(owners={self.key: self.owner.checkpoint}, order=[self.key])
        for unit, pending in [(self.key, None), (None, proof)]:
            selected, waiting = auto_promote._select(*args, unit, 1, pending)
            self.assertEqual(selected, self.ready[:1])
            self.assertFalse(waiting)

    def test_reject_stale_or_different_edits(self):
        self.begin()
        trial = self.repair('3:10')
        self.assertTrue(self.held())
        trial['kind'] = 'another'
        self.assertFalse(self.held())
        trial['kind'] = 'reference-family'
        self.row['facts'].pop()
        self.assertFalse(self.held())
        self.row['facts'].append('checks function 3:10')
        self.state['files']['src/X.h'] = 'changed'
        self.assertFalse(self.held())
        self.config.attribution_pass += 1
        self.assertFalse(self.begin(False))

    def test_production_and_provider_changes(self):
        self.begin()
        self.repair('3:10')
        self.policy.live['src/X.h'] = 'changed'
        self.assertFalse(self.held())
        del self.policy.live['src/X.h']
        self.assertTrue(self.held())
        self.providers.add('3:12')
        self.assertFalse(self.held())
        self.config.attribution_pass += 1
        self.assertFalse(self.begin(False))

    def test_restart_or_lost_receipt(self):
        self.begin()
        self.repair('3:10')
        self.config.attribution_run = 'b'
        self.assertIsNone(window.remaining(self.config, self.owner))
        self.assertFalse(self.held())
        self.config.attribution_run = 'a'
        self.pin.write_bytes(b'changed')
        self.assertIsNone(window.remaining(self.config, self.owner))
        self.assertFalse(self.held())
        self.config.attribution_pass += 1
        self.assertFalse(self.begin(False))
