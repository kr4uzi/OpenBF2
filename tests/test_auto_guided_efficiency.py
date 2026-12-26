"""Instruction retry accounting follows the retry queue and retained worker evidence."""
import unittest

import test_auto_efficiency
from recon import auto_efficiency, auto_guided
from recon.config import ReconError
from recon.util import digest


class GuidedEfficiency(unittest.TestCase):
    setUp = test_auto_efficiency.Efficiency.setUp
    claim = test_auto_efficiency.Efficiency.claim
    snapshot = test_auto_efficiency.Efficiency.snapshot
    replay = test_auto_efficiency.Efficiency.replay

    def retry(self, *, reason=auto_guided.REASON, outcome='parked', runs=None):
        self.claim(self.parent, [dict(cost=4)], evidence=[dict(state='different', percentage=40)])
        old = self.run['finished'].pop(self.sid)
        retry = digest([self.parent, self.sid, old['worker_inputs'], reason])
        self.run['retried'] = {self.sid: dict(queue=retry, reason=reason, report=old)}
        if runs == []:
            self.claims[digest([retry, self.sid])] = self.sid
            self.run['finished'][self.sid] = dict(status='parked', runs=[])
            return
        kept = dict(state='exact' if outcome == 'exact' else 'different',
                    percentage=100 if outcome == 'exact' else 78.25)
        path = self.claim(retry, runs or [dict(cost=1.5)], outcome=outcome, evidence=[kept])
        if outcome:
            self.run['finished'][self.sid].update(
                instruction_retry=dict(baseline_percentage=53, seed_percentage=74, alignment=815),
                retained='worker', strongest=kept, best=dict(state='different', percentage=99))
        return path

    def report(self):
        self.snapshot()
        return auto_efficiency.report(self.config)

    def test_only_retained_progress_above_local_seed_survives_replay(self):
        self.retry()
        report = self.report()
        self.assertEqual((report['claims'], report['requests'], report['cost_usd']), (2, 2, 5.5))
        guided = report['instruction_retries']
        self.assertEqual(guided, dict(claims=1, finished_claims=1, unfinished_claims=0, unresolved_claims=0,
                                      unmeasured_claims=0, attempts=1, requests=1, improved_functions=1, exact_functions=0,
                                      percentage_points_gained=4.25, pending_requests=0,
                                      unknown_cost_requests=0, cost_usd=1.5, known_cost_usd=1.5))
        self.assertEqual([row[-1] for row in auto_efficiency._sessions(self.config, self.claims)], [False, True])
        self.replay('a'*64)
        self.assertEqual(self.report(), report)
        del self.claims[digest([self.parent, self.sid])]
        self.assertEqual(self.report()['instruction_retries'], guided)

    def test_source_can_be_stronger_than_seed(self):
        self.retry(outcome='exact')
        self.run['finished'][self.sid]['instruction_retry']['baseline_percentage'] = 85.25
        row = self.report()['instruction_retries']
        self.assertEqual((row['improved_functions'], row['percentage_points_gained'], row['exact_functions']),
                         (1, 14.75, 1))

    def test_no_credit_for_ties_local_bodies_or_regressions(self):
        self.retry()
        result = self.run['finished'][self.sid]
        for retained, change in [('worker', dict(percentage=74)), ('worker', dict(percentage=73)),
                                 ('worker', dict(regressions=['lost'])), ('worker', dict(state='unverified')),
                                 ('reference', {}), ('source', {})]:
            with self.subTest(retained=retained, change=change):
                result.update(retained=retained, strongest=dict(dict(percentage=81, state='different'), **change))
                row = self.report()['instruction_retries']
                self.assertEqual((row['improved_functions'], row['percentage_points_gained']), (0, 0))

    def test_pending_unknown_and_unresolved_costs(self):
        path = self.retry(outcome=None, runs=[dict(cost=1), dict(cost=7, delivery_uncertain=True),
                                              dict(status='running')])
        row = self.report()['instruction_retries']
        self.assertEqual((row['unfinished_claims'], row['unknown_cost_requests'], row['pending_requests'],
                          row['requests'], row['known_cost_usd'], row['cost_usd']), (1, 1, 1, 2, 1, None))
        path.unlink()
        row = self.report()['instruction_retries']
        self.assertEqual((row['unresolved_claims'], row['known_cost_usd'], row['cost_usd']), (1, 0, None))

    def test_parked_without_an_eligible_seed_spends_nothing(self):
        self.retry(runs=[])
        row = self.report()['instruction_retries']
        self.assertEqual((row['finished_claims'], row['unmeasured_claims'], row['unresolved_claims']), (1, 1, 0))
        self.assertEqual((row['requests'], row['attempts'], row['cost_usd'], row['improved_functions']),
                         (0, 0, 0, 0))

    def test_incomplete_measurement_keeps_cost_only(self):
        self.retry()
        del self.run['finished'][self.sid]['instruction_retry']['seed_percentage']
        row = self.report()['instruction_retries']
        self.assertEqual((row['unmeasured_claims'], row['requests'], row['cost_usd'],
                          row['improved_functions']), (1, 1, 1.5, 0))

    def test_ordinary_retries_do_not_add_a_guided_report(self):
        self.retry(reason='new header')
        self.assertNotIn('instruction_retries', self.report())

    def test_invalid_fresh_percentage_cannot_be_credited(self):
        self.retry()
        self.run['finished'][self.sid]['instruction_retry']['seed_percentage'] = 101
        with self.assertRaisesRegex(ReconError, 'percentage'):
            self.report()
