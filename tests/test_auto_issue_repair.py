"""Issue scheduling narrows local proposals only, never the consumers checked."""
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from recon import auto, auto_plan, auto_repair as repair, auto_returns, auto_type_plan, comparison
from recon.util import atomic_bytes, digest


class IssueRepair(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=root, issue_skipped=set())
        self.folder = auto_plan.folder(self.config)
        atomic_bytes(self.folder/'current'/auto_returns.BASE, b'// fixture')
        self.items = [dict(unit='3:1', symbol='3:'+str(n), prototype='A::f()') for n in (11, 12, 13)]
        self.plan = dict(units={'3:1': 'src/A.cpp'}, profile=dict(program_sha256='a'*64),
                         pilot=[], remainder=self.items)
        self.current = {i['symbol']: dict(state='different', dependencies={'/checkout/'+auto_returns.BASE: {}})
                        for i in self.items}
        self.report = dict(status='parked', header_request='header', runs=[])
        self.state = dict(files={auto_returns.BASE: 'old'}, finished={})
        self.args = self.config, self.plan, object(), self.state, self.current
        self.proposal = dict(kind='base', type='A', changes={auto_returns.BASE: 'new'})
        self.enterContext(patch.object(repair, 'log'))
        self.db = self.enterContext(patch.object(repair.disasm, 'open_index', return_value=Mock()))
        self.enterContext(patch.object(repair, 'callees', return_value=[]))
        self.request = self.enterContext(patch.object(repair.auto_types, 'proposals', return_value=[self.proposal]))
        self.returns = self.enterContext(patch.object(auto_returns, 'propose', return_value=None))
        self.linked = self.enterContext(patch.object(auto_type_plan, 'proposals', return_value=[]))
        self.check = self.enterContext(patch.object(repair, 'check', side_effect=lambda *args:
            dict(status='rejected', symbol=args[6]['symbol'], kind=args[7]['kind'])))

    def test_assigned_structural_candidate_precedes_unrelated_requests_and_returns(self):
        self.config.issue_owners = {'3:11': '3:12', '3:12': '3:12'}
        self.config.issue_priority = {'3:11': 30, '3:12': 20}
        self.state['finished'] = {'3:11': self.report, '3:13': self.report}
        self.returns.side_effect = lambda *args: self.proposal if args[-1]['symbol'] != '3:12' else None

        def generate(config, plan, image, current, files):
            # The structural generator deduplicates methods of the same class.
            yield plan['remainder'][0], self.proposal

        self.linked.side_effect = generate
        result = repair.prerequisite(*self.args, requests=True)
        self.assertEqual(result['symbol'], '3:12')
        self.request.assert_not_called()
        self.assertEqual(self.returns.call_count, 1)
        self.assertIs(self.check.call_args.args[1], self.plan)
        self.assertEqual(len(self.plan['remainder']), 3)
        self.assertFalse(self.config.issue_skipped)
        self.db.return_value.close.assert_called_once()

    def test_assignment_filters_virtual_return_but_unassigned_work_remains(self):
        self.config.issue_owners = {'3:11': '3:99', '3:12': '3:99'}
        self.returns.return_value = dict(self.proposal, kind='virtual-return')
        self.assertEqual(repair.prerequisite(*self.args)['symbol'], '3:13')
        self.returns.assert_called_once()
        self.assertFalse(self.config.issue_skipped)
        self.db.assert_not_called()

    def test_history_priority_includes_previous_and_excludes_nonowner_before_loading(self):
        self.config.issue_owners = {'3:11': '3:12', '3:12': '3:12'}
        self.config.issue_priority = {'3:11': 100, '3:12': 20}
        self.state['finished'] = {'3:11': dict(self.report, strongest={'invalid': True}), '3:13': self.report}
        _, trials = repair.repair(*self.args, 3, previous={'3:12': self.report})
        self.assertEqual([t['symbol'] for t in trials], ['3:12', '3:13'])
        self.assertEqual(len(self.state['type_trials']), 2)
        self.assertFalse(self.config.issue_skipped)

    def test_skip_only_exhausted_assigned_turns_before_the_trial_limit(self):
        self.config.issue_owners = {sid: sid for sid in (*self.current, '3:99')}
        self.config.issue_priority = {'3:13': 10, '3:12': 5}
        self.state['finished'] = {sid: dict(status='parked', runs=[]) for sid in self.current}
        self.state['finished']['3:12'] = self.report
        repair.repair(*self.args, 0)
        self.assertFalse(self.config.issue_skipped)
        _, trials = repair.repair(*self.args, 1)
        self.assertEqual(trials[0]['symbol'], '3:12')
        self.assertEqual(self.config.issue_skipped, {'3:13'})

    def test_no_rotation_during_pause_interruption_or_missing_index(self):
        self.config.issue_owners = {'3:11': '3:11'}
        self.state['finished']['3:11'] = dict(status='parked', runs=[])
        self.state['batch'] = dict(phase='unfinished')
        self.assertIsNone(repair.prerequisite(*self.args, requests=True))
        self.linked.assert_not_called()
        self.state.pop('batch')
        self.db.return_value = None
        self.assertIsNone(repair.prerequisite(*self.args, requests=True))
        self.db.return_value = Mock()
        self.linked.side_effect = KeyboardInterrupt
        with self.assertRaises(KeyboardInterrupt):
            repair.prerequisite(*self.args, requests=True)
        self.linked.side_effect = lambda *args: (self.folder/'pause').touch() or []
        self.assertIsNone(repair.prerequisite(*self.args, requests=True))
        self.assertFalse(self.config.issue_skipped)

    def test_exhausted_prerequisite_records_only_a_parked_different_owner(self):
        self.config.issue_owners = {sid: sid for sid in self.current}
        self.state['finished'] = {sid: dict(status='parked', runs=[]) for sid in ('3:11', '3:12')}
        self.current['3:12']['state'] = 'unverified'
        self.assertIsNone(repair.prerequisite(*self.args, requests=True))
        self.assertEqual(self.config.issue_skipped, {'3:11'})

    def test_structural_trial_identity_keeps_every_consumer_dependency(self):
        self.config.issue_owners = {'3:11': '3:12', '3:12': '3:12', '3:13': '3:12'}
        self.items[0]['unit'] = '3:2'
        self.plan['units']['3:2'] = 'src/B.cpp'
        self.current['3:11']['dependencies']['extra'] = 'kit'
        self.linked.side_effect = lambda config, plan, *a: [(i, self.proposal) for i in plan['remainder']]
        candidate, = repair.structural(*self.args, {})
        inputs = {i['unit']: self.current[i['symbol']]['dependencies'] for i in self.items}
        self.assertEqual(candidate[0], digest(['3:12', self.proposal, inputs]))

    def test_without_policy_the_existing_return_precedence_stays_intact(self):
        self.returns.return_value = dict(self.proposal, kind='virtual-return')
        self.state['finished'] = {'3:12': self.report}
        self.assertEqual(repair.prerequisite(*self.args, requests=True)['symbol'], '3:11')
        self.db.assert_not_called()
        self.linked.assert_not_called()


class TrialSnapshot(unittest.TestCase):
    def test_only_accepted_repairs_of_checkpointed_work_bind_the_prior_snapshot(self):
        item = dict(symbol='3:11', unit='3:1')
        plan = dict(units={'3:1': 'src/A.cpp'}, pilot=[], remainder=[item])
        row = dict(state='different', percentage=10, facts=[], dependencies={'/checkout/src/A.h': {}})
        current = {'3:11': row}
        proposal = dict(kind='base', type='A', changes={'src/A.h': 'struct A {};\n'})
        for before in ({}, {'snapshot': 'e'*64}):
            with self.subTest(before=before), tempfile.TemporaryDirectory() as tmp:
                config = SimpleNamespace(root=Path(tmp).resolve())
                root = auto_plan.folder(config)
                atomic_bytes(root/'current/src/A.h', b'// old\n')
                state = dict(files=comparison.source_inputs(root/'current'), finished={}, **before)
                with (patch.object(auto, 'Candidate') as candidate,
                      patch.object(auto_plan, 'measure', return_value=current) as measure):
                    candidate.return_value.inputs = state['files']
                    args = config, plan, object(), state, current, 'key', item, proposal, None
                    self.assertNotIn('before_snapshot', repair.check(*args))
                    measure.return_value = {'3:11': dict(row, state='exact', percentage=100)}
                    trial = repair.check(*args)
                self.assertEqual(trial['status'], 'accepted')
                self.assertEqual('before_snapshot' in trial, bool(before))
                self.assertEqual(trial.get('before_snapshot'), before.get('snapshot'))
                self.assertEqual(auto.read(root/'run.json')['type_trials']['key'], trial)
