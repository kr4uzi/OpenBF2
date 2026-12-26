"""Near-complete consumers compete only for existing comparison slots."""
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_discover, auto_ref_family, auto_supervise, auto_weak_tasks


class CloseRepairs(unittest.TestCase):
    def setUp(self):
        self.policy = SimpleNamespace(weak_tasks=[], weak_snapshots={}, weak_members={}, owners=None, mapped={})
        self.queues = {}

    def add(self, key, count, *, blocked=0, remaining=0, share=50, emitter=None):
        target = emitter or key
        q = self.queues[key] = SimpleNamespace(
            state=dict(snapshot='now'), interrupted=False, replay=[], plan={}, policy=self.policy,
            rows={i: dict(state='different' if i < remaining else 'exact') for i in range(remaining+1)})
        self.policy.weak_snapshots[target] = 'now'
        for i in range(count):
            sid = key+'-'+str(i)
            task = dict(symbol=sid, consumer=key, snapshot='now', share=share, action='locate provider')
            if i >= blocked:
                self.policy.weak_members.setdefault(target, {})[sid] = 'method'
                task.update(emitter=target, action='check emitter' if emitter else 'check local binding')
            self.policy.weak_tasks.append(task)
        return q

    def order(self):
        return [k for k, _ in auto_weak_tasks.repair_order(self.queues.items())]

    def test_close_repair_first_in_actual_family_limit(self):
        self.add('large', 24, share=2500)
        self.add('outside', 2, blocked=1)
        self.add('unmatched', 1, remaining=2)
        self.add('small', 2)
        self.add('closer', 2, share=100)
        self.assertEqual(self.order(), ['closer', 'small', 'unmatched', 'large', 'outside'])
        with patch.object(auto_ref_family, 'replay', return_value={'status':'accepted'}) as replay:
            result = auto_discover._family_replays(self.queues, None, 1)
        replay.assert_called_once_with(self.queues['closer'], None)
        self.assertEqual(result[0]['unit'], 'closer')

    def test_external_provider_prioritized_by_consumer_and_stale_tasks_ignored(self):
        self.add('many', 5)
        supplier = self.add('supplier', 0)
        consumer = self.add('consumer', 1, emitter='supplier')
        self.assertEqual(self.order(), ['supplier', 'many', 'consumer'])
        consumer.state['snapshot'] = 'edited'
        self.assertEqual(self.order(), ['many', 'supplier', 'consumer'])
        consumer.state['snapshot'] = 'now'
        supplier.state['snapshot'] = 'edited'
        self.assertEqual(self.order(), ['many', 'supplier', 'consumer'])

    def test_two_large_binding_returns_can_outrank_one_small_member(self):
        self.add('small', 1, share=8)
        self.add('large', 2, share=700)
        self.add('uncertain', 2, share=1200, blocked=1)
        self.assertEqual(self.order(), ['large', 'small', 'uncertain'])

    def test_distinct_consumers_raise_the_return_of_a_shared_provider_once_per_member(self):
        self.add('local', 1, share=40)
        self.add('supplier', 0)
        self.add('left', 1, share=25, emitter='supplier')
        self.policy.weak_tasks.append(self.policy.weak_tasks[-1].copy())
        self.assertEqual(self.order()[0], 'local')
        self.add('right', 1, share=25, emitter='supplier')
        self.assertEqual(self.order()[0], 'supplier')

    def test_preserve_measured_member_ids_in_pass_summary(self):
        t = dict(kind='reference-family', symbol='3:42', members=['3:1','3:2'],
                 type='providers', unit='3:7', status='accepted')
        row = auto_supervise._report(dict(pool=dict(repairs=[t])))
        self.assertEqual(row['local_search'], [t])

    def test_multiple_close_consumers_can_justify_a_larger_shared_repair(self):
        self.add('small', 1, share=30)
        self.add('shared', 0)
        self.add('one', 3, share=40, emitter='shared')
        self.assertEqual(self.order()[0], 'small')
        self.add('two', 3, share=20, emitter='shared')
        self.assertEqual(self.order()[0], 'shared')
        self.queues['two'].state['snapshot'] = 'edited'
        self.assertEqual(self.order()[0], 'small')
