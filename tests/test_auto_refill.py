"""Only checked production declarations can unlock an additional parked body trial."""
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

import test_auto_published
from recon import auto_blockers, auto_refill, auto_schedule


class ProductionCallees(unittest.TestCase):
    setUp = test_auto_published.PublishedTest.setUp
    partial = test_auto_published.PublishedTest.partial
    store = test_auto_published.PublishedTest.store
    reseal = test_auto_published.PublishedTest.reseal

    def caller(self):
        self.sid = '33:30'
        self.item = dict(symbol=self.sid, unit='33:3')
        with patch('recon.auto_promote._registered', return_value={'33:3': 'src/Caller.cpp'}):
            policy = self.policy = auto_schedule.Policy(self.config, self.profile, production=True)
        policy.direct = {self.sid: frozenset({'33:11', '33:12', '33:13'})}
        view = SimpleNamespace(root=self.root, exact_callees={self.sid: []})
        row = dict(state='different', dependencies={})
        plan = dict(profile=self.profile, pilot=[], remainder=[self.item])
        prior = auto_blockers.evidence(view, plan, self.item, row, {})
        state = dict(finished={self.sid: dict(status='parked', worker_inputs=prior)})
        self.q = SimpleNamespace(view=view, rows={self.sid: row}, plan=plan, state=state,
                                 interrupted=False, replay=[], refresh=Mock())
        return prior

    def retry(self):
        q = self.q
        auto_refill.bind(self.policy, [q])
        return auto_blockers.retry(q.view, q.plan, self.item, q.rows[self.sid], q.state, {})

    def test_fresh_partial_receipt_unlocks_one_retry_for_a_new_declaration(self):
        self.partial()
        self.reseal()
        prior = self.caller()
        self.assertEqual(self.retry(), 'new exact direct callee declaration')
        self.assertEqual(self.q.view.exact_callees[self.sid], [
            dict(unit='33:2', symbol='33:11', declaration='int value();')])
        self.q.refresh.assert_called_once_with()
        prior['callees'] = ['33:11']
        self.assertIsNone(self.retry())
        self.q.refresh.assert_called_once_with()
        prior['callees'] = []
        self.q.state['retried'] = {self.sid: {}}
        self.assertIsNone(self.retry())
        del self.q.state['retried']
        self.policy.direct.clear()
        self.assertIsNone(self.retry())
        self.assertFalse(auto_refill.hints(self.q.view, self.item))

    def test_partial_marker_without_a_receipt_is_never_enough(self):
        self.partial()
        self.reseal().unlink()
        self.caller()
        self.assertIsNone(self.retry())
        self.assertFalse(self.q.view.exact_callees[self.sid])

    def test_changed_production_inputs_withdraw_the_declaration(self):
        self.partial()
        receipt = self.reseal()
        self.caller()
        for name in [self.mapping, 'src/t.h', 'src/B.cpp', receipt]:
            with self.subTest(name=name):
                self.assertIsNotNone(self.retry())
                path = self.root/name
                prior = path.read_bytes()
                path.write_bytes(prior+b' ')
                self.assertIsNone(self.retry())
                self.assertFalse(self.q.view.exact_callees[self.sid])
                path.write_bytes(prior)

    def test_observation_removal_and_malformed_callee_history_do_not_earn_retries(self):
        self.partial()
        self.reseal()
        prior = self.caller()
        prior.update(observation='a'*64, callees='')
        with patch.object(auto_blockers.auto_evidence, 'strength',
                          return_value=dict(correspondence=prior['correspondence'], type_evidence=True)):
            self.assertIsNone(self.retry())
