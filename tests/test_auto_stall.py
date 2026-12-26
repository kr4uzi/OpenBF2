"""Idle supervision does not turn a backlog into match credit or infinite reviews."""
import unittest

from recon import auto_stall
from recon.config import ReconError


class Stall(unittest.TestCase):
    def setUp(self):
        self.last = dict(ledger=dict(ready=0, admissions=0, weak_tasks=2,
                         backlog={'register context': 5, 'dependency': 1, 'body': 5, 'type': 3}),
                         issues=dict(repair_tasks=dict(waiting=2)), blocked_files=1, blocked_owners=2)
        self.s = dict(attribution=dict(run='one'), status='idle', last=self.last)

    def test_prioritize_distinct_responses_until_verified_progress(self):
        prior = {}
        for n in range(3):
            prior = auto_stall.review(self.s, prior, 1000)
            self.assertEqual(len(set(prior['strategies'])), n+1)
            self.s['dispatched'] = n+1
        self.assertIsNone(auto_stall.review(self.s, prior, 1000))
        self.assertEqual(len(auto_stall.review(self.s, prior, 1001)['strategies']), 1)
        with self.assertRaisesRegex(ReconError, 'regressed'):
            auto_stall.review(self.s, prior, 999)
        self.s['attribution']['run'] = 'two'
        self.assertEqual(len(auto_stall.review(self.s, prior, 1000)['strategies']), 1)

    def test_only_settled_idle_work(self):
        for state in ('blocked', 'paused', 'running', 'complete'):
            with self.assertRaises(ReconError):
                auto_stall.review(dict(self.s, status=state), {}, 100)
        with self.assertRaises(ReconError):
            auto_stall.review(dict(self.s, before='checkpoint'), {}, 100)
        report = auto_stall.diagnosis(self.last)
        self.assertEqual((report['dependencies'], report['unhandled_repairs']), (4, 2))

    def test_classify_context_separately_and_exclude_match_credit(self):
        rows = [dict(state='different', blocker='body', context=dict(position=0)),
                dict(state='different', priority=1), dict(state='different', blocker='type'),
                dict(state='build blocked'), dict(state='unverified', deferred='pending'),
                dict(state='different', covered=True), dict(state='exact')]
        self.assertEqual(auto_stall.backlog({'3:1':dict(functions=rows)}),
                         {'register context':1, 'ready':1, 'type':1, 'build blocked':1, 'deferred':1})
