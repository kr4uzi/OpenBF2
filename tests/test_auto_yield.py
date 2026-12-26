"""Verified bytes require a unique live attribution and measured cost."""
import unittest
from types import SimpleNamespace

from recon import auto_yield, auto_schedule


class YieldTests(unittest.TestCase):
    def data(self):
        rows, live = [], []
        for i in range(28):
            matched = i < 10
            cost = 1 if i < 14 else 2
            row = dict(unit='unit', claim=str(i), symbol=str(i), size=64, body_sha256='body', address=i,
                       status='exact' if matched else 'parked', method='worker', retry=i>=14, baseline=55,
                       program_sha256='test', requests=[dict(status='completed', http=True, cost_usd=cost, seconds=5)])
            rows.append(row)
            if matched:
                live.append(dict(unit='unit', claims=[str(i)], symbol=str(i), body_sha256='body', method='worker'))
        return rows, live

    def test_current_verified_bytes_and_aliases_only(self):
        rows, live = self.data()
        live[0]['claims'].append('other')
        live[1]['body_sha256'] = 'another'
        rows[2]['address'] = rows[3]['address']
        rows[4]['requests'][0]['cost_usd'] = None
        rows[5]['requests'][0]['status'] = 'running'
        result = auto_yield.fit('test', rows, live)
        self.assertEqual(result.total.verified, 5*64)
        self.assertEqual(result.total.claims, 26)
        self.assertIsNone(auto_yield.fit('other', rows, live))
        self.assertIsNone(auto_yield.fit('test', rows, []))
        self.assertIsNone(auto_yield.fit('test', rows+rows, live))

    def test_throughput_and_price_both_affect_estimate(self):
        rows, live = self.data()
        original = auto_yield.fit('test', rows, live)
        score = original.estimate(64, False, 55)
        self.assertGreater(score['weight'], original.estimate(64, True, 55)['weight'])
        self.assertEqual(score['samples'], 14)
        rows[0]['requests'][0]['seconds'] = 300
        rows[1]['requests'][0]['cost_usd'] = 20
        after = auto_yield.fit('test', rows, live).estimate(64, False, 55)
        for key in ('bytes_per_worker_hour','bytes_per_usd','weight'):
            self.assertLess(after[key], score[key])
        self.assertGreater(original.estimate(88, True, 15)['weight'], 0)

    def test_ranking_preserves_dependency_preference(self):
        policy = SimpleNamespace(graph={}, random_seed=42)
        item = dict(unit='1:1', symbol='1:2', size=64)
        base = auto_schedule.sample_body(policy, item)
        item['yield_estimate'] = dict(weight=2)
        improved = auto_schedule.sample_body(policy, item)
        self.assertEqual(base['cost'], 2*improved['cost'])
        self.assertEqual(base['body'], 2*improved['body'])
        self.assertEqual(base['group'],improved['group'])
