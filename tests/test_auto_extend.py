"""An exhausted source population may yield new jobs, never new verdicts."""
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto, auto_extend, auto_plan
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


class Extension(unittest.TestCase):
    def setUp(self):
        self.config = SimpleNamespace(root=Path(self.enterContext(tempfile.TemporaryDirectory())).resolve())
        self.view = auto_extend.extended(self.config)
        self.root = auto_plan.folder(self.view)
        self.plan = dict(pilot=[dict(symbol=s, unit='3:1', size=11, address=n+1) for n, s in
                                enumerate(('3:1', '33:57361', '3:2', '3:3', '3:4', '3:5'))],
                         remainder=[dict(symbol='4:'+str(n), unit='4:1', size=10, address=100+n)
                                    for n in range(1, 5)])
        self.rows = {i['symbol']: dict(state='different') for i in self.plan['pilot']+self.plan['remainder']}
        self.rows['3:1']['state'] = 'exact'
        self.rows['3:3']['state'] = 'unverified'
        self.initial = dict(plan=digest(self.plan), results=self.rows)
        self.state = dict(finished={})
        self.enterContext(patch.object(auto_extend, 'log'))

    def groups(self, state):
        return auto_extend.batches(self.root, self.plan, self.initial, state)

    def test_refill_reloads_latest_evidence_and_terminates(self):
        self.assertNotEqual(self.root, auto_plan.folder(self.config))
        groups = self.groups(self.state)
        phase, first = next(groups)
        self.assertEqual([i['symbol'] for i in first], ['33:57361', '4:1', '3:2'])
        saved = auto.read(self.root/'run.json')
        saved['finished']['33:57361'] = dict(status='parked')
        self.assertEqual(next(self.groups(saved)), (phase, first))
        self.state['finished'] = {i['symbol']: dict(status='parked') for i in first}
        self.state['checked'] = [phase]
        snapshot = deepcopy(self.initial)
        snapshot['results']['4:2']['state'] = 'exact'
        self.state['snapshot'] = digest(snapshot)
        atomic_json(self.root/'checks'/(digest(snapshot)+'.json'), snapshot)
        seen = []
        for phase, items in groups:
            self.assertLessEqual(len(items), 3)
            self.state['checked'].append(phase)
            for item in items:
                seen.append(item['symbol'])
                self.state['finished'][item['symbol']] = dict(status='parked')
        self.assertCountEqual(seen, ['3:4', '3:5', '4:3', '4:4'])
        self.assertEqual(list(self.groups(self.state)), [])

    def test_unfinished_parent_is_read_only(self):
        with self.assertRaisesRegex(ReconError, 'complete the original'):
            auto_extend.prepare(self.config)
        self.assertFalse(auto_plan.folder(self.config).exists())

    def test_repaired_type_replays_in_its_own_batch(self):
        self.plan['seeds'] = {'33:57361': 'body'}
        phase, items = next(self.groups(self.state))
        self.assertEqual([i['symbol'] for i in items], ['33:57361'])
        self.state.update(checked=[phase], finished={'33:57361': dict(status='exact')})
        _, items = next(self.groups(self.state))
        self.assertEqual([i['symbol'] for i in items], ['4:1', '3:2', '4:2'])

    def test_refill_needs_replay(self):
        groups = self.groups(self.state)
        next(groups)
        with self.assertRaisesRegex(ReconError, 'replayed'):
            next(groups)

    def test_prior_checks_context_owner_body_and_regressions(self):
        item = self.plan['pilot'][0]
        identity = dict(unit=item['unit'], symbol=item['symbol'])
        context = dict(identity=identity, inputs={}, baseline={})
        key = digest([identity, {}, {}])
        folder = self.config.root/'state/comparisons'/key
        atomic_json(folder/'baseline.json', context)
        body = b'{ return 1; }'
        sha = sha256(body).hexdigest()
        atomic_bytes(folder/sha/'body', body)
        report = dict(state='different')
        row = dict(retained='worker', strongest=dict(context=key, candidate=sha, report=digest(report)))
        atomic_json(folder/sha/'comparison.json', report)
        self.assertEqual(auto_extend.prior(self.config, row, item), body)
        with self.assertRaises(ReconError):
            auto_extend.prior(self.config, row, dict(item, symbol='3:7'))
        atomic_bytes(folder/sha/'body', b'{ return 2; }')
        with self.assertRaises(ReconError):
            auto_extend.prior(self.config, row, item)
        atomic_bytes(folder/sha/'body', body)
        report.update(regressions=['lost'])
        row['strongest']['report'] = digest(report)
        atomic_json(folder/sha/'comparison.json', report)
        with self.assertRaises(ReconError):
            auto_extend.prior(self.config, row, item)
