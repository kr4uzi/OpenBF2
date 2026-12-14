"""Header trials have one integration owner and may never trade away a prior match."""
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto, auto_plan, auto_repair as repair, comparison
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


class TypeTrials(unittest.TestCase):
    def setUp(self):
        self.config = SimpleNamespace(root=Path(self.enterContext(tempfile.TemporaryDirectory())).resolve())
        self.root = auto_plan.folder(self.config)
        self.tree = self.root/'current'
        self.paths = ['src/A.cpp', 'src/B.cpp', 'src/V.h']
        for path in self.paths:
            atomic_bytes(self.tree/path, b'// old\n')
        self.state = dict(files=comparison.source_inputs(self.tree), finished={})
        self.items = [dict(symbol='3:'+str(n), unit='3:'+str(n+5)) for n in (1, 2)]
        self.plan = dict(pilot=self.items, remainder=[], units={'3:6': self.paths[0], '3:7': self.paths[1]})
        self.proposal = dict(kind='arithmetic', type='V', changes={'src/V.h': 'struct V { float x,y; };\n'})
        self.before = {'3:1': dict(state='different', facts=['prior'], percentage=20, dependencies={
                            '/checkout/src/V.h': dict(path='/checkout/src/V.h')}),
                       '3:2': dict(state='exact', facts=['other'], percentage=100, dependencies={
                            '/checkout/src/sub/../V.h': dict(path='/checkout/src/V.h')})}
        self.after = deepcopy(self.before)
        self.after['3:1'].update(state='exact', percentage=100)
        self.candidate = self.enterContext(patch.object(auto, 'Candidate')).return_value
        self.candidate.inputs = self.state['files']
        self.candidate.source = self.paths[0]
        self.candidate.body.return_value = b'int f() { return 5; }\n'
        self.measure = self.enterContext(patch.object(auto_plan, 'measure', return_value=self.after))

    def attempt(self):
        return repair.check(self.config, self.plan, None, self.state, self.before, 'trial',
                            self.items[0], self.proposal, b'{ return 5; }')

    def test_structural_proposal_checks_the_body_and_all_receipts_once(self):
        proposal = dict(self.proposal, body='{ return 5; }')
        def candidates():
            return list(repair.structural(self.config, self.plan, None, self.state, self.before, {}))
        with patch('recon.auto_type_plan.proposals', return_value=[(self.items[0], proposal)]):
            candidate, = candidates()
            self.assertEqual(candidate[3], b'{ return 5; }')
            self.state['type_trials'] = {candidate[0]: dict(status='rejected')}
            self.assertEqual(candidates(), [])
            self.before['3:2']['dependencies']['alias'] = 'kit'
            self.assertNotEqual(candidates()[0][0], candidate[0])
            proposal['body'] = 'int f() { return 5; }'
            with self.assertRaises(ReconError):
                candidates()

    def test_consumer_rebuild_and_fresh_replay(self):
        outcome = self.attempt()
        self.assertEqual(outcome['status'], 'accepted')
        self.assertEqual(outcome['owners'], ['3:6', '3:7'])
        self.assertEqual(self.measure.call_count, 2)
        self.assertEqual(self.measure.call_args.args[4], self.items)
        self.assertEqual(comparison.source_inputs(self.tree), self.state['files'])
        self.assertEqual(auto.latest(self.root, {'plan': digest(self.plan)}, self.state), self.after)
        self.assertNotIn('pending_type', self.state)

    def test_reject_lost_facts_or_unresolved_target(self):
        self.after['3:2']['facts'] = []
        self.assertEqual(self.attempt()['status'], 'rejected')
        self.after['3:2']['facts'] = ['other']
        self.after['3:1']['state'] = 'unverified'
        self.assertEqual(self.attempt()['status'], 'rejected')
        self.measure.side_effect = comparison.CompileError('failed')
        self.assertEqual(self.attempt()['status'], 'rejected')
        self.assertEqual(comparison.source_inputs(self.tree), self.state['files'])

    def test_typed_worker_recovers_header_body_and_job_together(self):
        self.state['active'] = dict(symbol='3:1')
        report = dict(symbol='3:1', status='exact', best={'state': 'exact'})
        typed = SimpleNamespace(item=self.items[0], source=self.paths[0],
                                body=lambda body: b'int f() '+body+b'\n')
        proposal = dict(self.proposal, kind='virtual-interface')

        def attempt():
            return repair.check(self.config, self.plan, None, self.state, self.before, 'interface',
                                self.items[0], proposal, b'{ return 7; }', typed=(typed, report))
        self.after['3:2']['facts'] = []
        self.assertEqual(attempt()['status'], 'rejected')
        self.assertEqual(self.state['finished'], {})
        self.assertEqual(comparison.source_inputs(self.tree), self.state['files'])
        self.after['3:2']['facts'] = ['other']
        with patch.object(repair, 'recover', side_effect=KeyboardInterrupt), self.assertRaises(KeyboardInterrupt):
            attempt()
        pending = auto.read(self.root/'run.json')
        pending['pending_type']['worker']['symbol'] = '3:2'
        with self.assertRaisesRegex(ReconError, 'pending interface'):
            auto.recover(self.root, self.plan, pending)
        pending = auto.read(self.root/'run.json')
        auto.recover(self.root, self.plan, pending)
        self.assertNotIn('active', pending)
        self.assertEqual(pending['finished'], {'3:1': report})
        self.assertIn('struct V', (self.tree/'src/V.h').read_text())
        self.assertIn('return 7', (self.tree/'src/A.cpp').read_text())

    def test_changed_or_incomplete_replay_fails_closed(self):
        self.measure.side_effect = [self.after, self.before]
        with self.assertRaisesRegex(ReconError, 'reproduce'):
            self.attempt()
        self.measure.side_effect = [{'3:1': self.after['3:1']}]
        with self.assertRaisesRegex(ReconError, 'incomplete'):
            self.attempt()
        self.assertEqual(comparison.source_inputs(self.tree), self.state['files'])

    def interrupt(self):
        def write(path, data):
            if path == self.tree/self.paths[0]:
                raise KeyboardInterrupt
            atomic_bytes(path, data)
        with patch.object(repair, 'atomic_bytes', side_effect=write), self.assertRaises(KeyboardInterrupt):
            self.attempt()
        self.assertIn('struct V', (self.tree/'src/V.h').read_text())
        self.assertIn('old', (self.tree/'src/A.cpp').read_text())
        return auto.read(self.root/'run.json')

    def test_recover_partial_atomic_replacements(self):
        pending = self.interrupt()
        auto.recover(self.root, self.plan, pending)
        self.assertEqual(comparison.source_inputs(self.tree), pending['files'])
        self.assertEqual((self.tree/'src/A.cpp').read_bytes(), self.candidate.body.return_value)
        self.assertEqual(self.measure.call_count, 2)

    def test_recovery_preserves_foreign_edits(self):
        pending = self.interrupt()
        (self.tree/'src/B.cpp').write_text('user edit')
        with self.assertRaisesRegex(ReconError, 'foreign edit'):
            auto.recover(self.root, self.plan, pending)
        self.assertEqual((self.tree/'src/B.cpp').read_text(), 'user edit')
        self.assertIn('old', (self.tree/'src/A.cpp').read_text())

    def test_saved_diagnostics_must_belong_to_target(self):
        item = self.items[0]
        profile = dict(program='example', program_sha256='a'*64)
        identity = dict(profile, **item)
        key = digest([identity, {}, {}])
        folder = self.config.root/'state/comparisons'/key
        atomic_json(folder/'baseline.json', dict(identity=identity, inputs={}, baseline={}))
        body = b'{ return 5; }'
        sha = sha256(body).hexdigest()
        atomic_bytes(folder/sha/'body', body)
        report = dict(state='compile_failed', diagnostics='error')
        atomic_json(folder/sha/'comparison.json', report)
        evidence = dict(context=key, candidate=sha, report=digest(report), state='compile_failed')
        self.assertEqual(repair.saved(self.config, profile, item, evidence), (body, report))
        with self.assertRaises(ReconError):
            repair.saved(self.config, profile, self.items[1], evidence)
        atomic_bytes(folder/sha/'body', b'changed')
        with self.assertRaises(ReconError):
            repair.saved(self.config, profile, item, evidence)
