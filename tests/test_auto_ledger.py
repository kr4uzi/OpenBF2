"""Private scheduling snapshots over temporary queues, without starting workers."""
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_graph, auto_ledger as ledger, auto_supervise
from recon.config import ReconError
from recon.util import digest


def plan(n, *symbols):
    unit = '3:'+str(n)
    items = [dict(unit=unit, symbol='3:'+str(s), size=s, address=s*100, prototype='f()') for s in symbols]
    return dict(units={unit: f'src/F{n}.cpp'}, pilot=items[:1], remainder=items[1:])


class Ledger(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.path = self.root/ledger.PATH
        self.config = SimpleNamespace(root=self.root)
        self.signals = {'3:12': dict(ghidra=True, truncated=False, callers=3, callees=1,
                                     indirect=0, unresolved=0, accesses=2)}
        self.policy = SimpleNamespace(config=self.config, profile=dict(program='sample', program_sha256='a'*64),
                                      mapped={'3:1'}, live={'src/F1.cpp': 'b'*64}, covered={'3:14': '3:1'},
                                      providers={'3:2': ['src/F1.cpp']}, graph=self.signals)
        self.measured, self.draft, self.blocked = plan(1, 11, 12, 13, 14), plan(2, 21), plan(3, 31)

    def test_index_reads_all_members_and_only_refreshes_on_request(self):
        plans = [self.measured, self.draft, self.blocked]
        items = [item for p in plans for item in p['pilot']+p['remainder']]
        args = self.config, self.policy.profile, items
        self.policy.graph = {'stale': {}}
        with (patch.object(auto_graph, 'signals', return_value=self.signals) as read,
              patch.object(auto_graph, 'prepare', return_value=dict(indexed=6)) as build):
            self.assertEqual(ledger.index(self.policy, plans), {})
            read.assert_called_once_with(*args, direct=self.policy.direct)
            self.assertEqual(self.policy.graph, self.signals)
            build.assert_not_called()
            read.return_value = {}
            self.assertEqual(ledger.index(self.policy, plans, prepare=True), dict(indexed=6))
            build.assert_called_once_with(*args, limit=1024)
            self.assertEqual(read.call_count, 2)
            self.assertEqual(self.policy.graph, {})
        self.assertFalse(self.path.exists())

    def test_near_match_preview_and_supervisor_require_a_completed_pilot(self):
        self.config.data = dict(run=dict(near_match_attempts=5), tiers=dict(large={}))
        with patch.object(auto_graph, 'signals', return_value={}):
            ledger.index(self.policy, [self.measured])
            self.assertEqual(self.policy.near_match_attempts, 0)
            with patch.object(ledger, '_pilot_remaining', return_value=0):
                ledger.index(self.policy, [self.measured])
                self.assertEqual(self.policy.near_match_attempts, 5)
            for pilot in (True, False):
                self.config.publication_pilot = pilot
                ledger.index(self.policy, [self.measured])
                self.assertEqual(self.policy.near_match_attempts, 0 if pilot else 5)

    def test_sampling_obeys_the_live_and_preview_pilot(self):
        self.config.data = dict(run=dict(random_seed=0))
        with patch.object(auto_graph, 'signals', return_value={}):
            ledger.index(self.policy, [self.measured])
            self.assertIsNone(self.policy.random_seed)
            with patch.object(ledger, '_pilot_remaining', return_value=0):
                ledger.index(self.policy, [self.measured])
                self.assertEqual(self.policy.random_seed, 0)
            for pilot in (True, False):
                self.config.publication_pilot = pilot
                ledger.index(self.policy, [self.measured])
                self.assertEqual(self.policy.random_seed, None if pilot else 0)

    def test_snapshot_keeps_queue_states_and_ranks_separate_from_measurements(self):
        items = self.measured['pilot']+self.measured['remainder']
        ready = [dict(i, calls=0, headers=1, unresolved=0, graph=self.signals.get(i['symbol']),
                      pseudocode='private text') for i in items[:2]]
        rows = {i['symbol']: dict(state='different', percentage=90, diagnostics='private text') for i in items}
        rows['3:14']['state'] = 'exact'
        q = SimpleNamespace(plan=self.measured, ready=ready, rows=rows, state=dict(snapshot='c'*64),
                            deferred={'3:13': 'outside selected owners'}, replay=['3:11'],
                            blockers={'3:13': dict(kind='type', reason='private text')})
        drafts = {'3:1': (self.measured, {}), '3:2': (self.draft, {}), '3:3': (self.blocked, {})}
        report = ledger.snapshot(self.config, self.policy, [q], drafts, ['3:1', '3:2'],
                                 dict(indexed=1, failed=2, errors=['private text']))
        doc = json.loads(self.path.read_bytes())
        self.assertEqual(doc.pop('checksum'), digest(doc))
        self.assertEqual(doc['production'], digest(self.policy.live))
        self.assertEqual(doc['program_sha256'], self.policy.profile['program_sha256'])
        self.assertEqual(report['summary'], dict(units=3, functions=6, graphs=1, ghidra=1, ready=2, admissions=1))
        self.assertEqual(doc['summary'], report['summary'])
        self.assertEqual(doc['ready'], ['3:12', '3:11'])
        self.assertEqual([r['symbol'] for r in report['next']], doc['ready'])
        self.assertEqual(doc['replay'], [['3:11']])
        self.assertEqual(doc['admissions'], ['3:2'])
        measured, draft, blocked = (doc['units'][f'3:{n}'] for n in (1, 2, 3))
        self.assertTrue(measured['mapped'])
        self.assertEqual(measured['checkpoint'], q.state['snapshot'])
        self.assertIsNone(measured['unit_gaps'])
        first, second, deferred, covered = measured['functions']
        self.assertEqual((first['priority'], second['priority']), (2, 1))
        self.assertEqual((second['state'], second['graph']), ('different', self.signals['3:12']))
        self.assertEqual((deferred['priority'], deferred['blocker']), (None, 'type'))
        self.assertTrue(covered['covered'])
        self.assertEqual(draft['needed_by'], ['src/F1.cpp'])
        self.assertEqual(draft['functions'][0]['state'], 'unmeasured')
        self.assertEqual(blocked['functions'][0]['state'], 'build blocked')
        self.assertFalse(blocked['measured'])
        self.assertNotIn('private text', json.dumps([doc, report]))
        self.assertNotIn(str(self.root), json.dumps([doc, report]))

    def test_ledger_refuses_linked_destination(self):
        target = self.root/'unrelated'
        target.write_bytes(b'keep')
        self.path.parent.mkdir(parents=True)
        self.path.symlink_to(target)
        with self.assertRaises(ReconError):
            ledger.snapshot(self.config, self.policy, [], {}, [], {})
        self.assertEqual(target.read_bytes(), b'keep')

    def test_preview_uses_resume_budget_without_migrating_stored_checkpoint(self):
        path = self.root/auto_supervise.RECORD
        state = dict(version=1, options=dict(limit=1000), status='blocked', dispatched=2,
                     pilot=dict(status='waiting', limit=3, used=2))
        auto_supervise._save(path, state)
        before = path.read_bytes()
        report = ledger.snapshot(self.config, self.policy, [], {}, [], {})
        self.assertEqual(report['pilot_remaining'], 23)
        self.assertEqual(json.loads(self.path.read_bytes())['pilot_remaining'], 23)
        self.assertEqual(path.read_bytes(), before)
        auto_supervise._save(path, dict(state, options=dict(limit=3)))
        self.assertEqual(ledger._pilot_remaining(self.config), 1)
        self.config.publication_pilot = True
        self.config.pilot_remaining = 4
        self.assertEqual(ledger._pilot_remaining(self.config), 4)
        self.config.publication_pilot = False
        self.assertEqual(ledger._pilot_remaining(self.config), 0)
