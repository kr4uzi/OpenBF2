"""Cross-owner priorities are temporary hints from measured worker comparisons."""
import unittest
from unittest.mock import patch

import test_auto_schedule
from recon import auto_refill, auto_schedule as schedule
from recon.util import atomic_json, digest


class FamilySelection(unittest.TestCase):
    queue = test_auto_schedule.Schedule.queue
    production = test_auto_schedule.Schedule.production
    measure = test_auto_schedule.Schedule.measure
    worker = test_auto_schedule.Schedule.worker

    def setUp(self):
        test_auto_schedule.Schedule.setUp(self)
        self.production(*(f'3:{i}' for i in range(1, 10)))
        self.policy.random_seed = 0
        self.policy.direct = {}
        self.policy.near_match_attempts = 6
        self.config.parallel_jobs = 3

    def owner(self, n, *, parked=False, method='write(io::Stream*)', pending=12, saved=False):
        key, sid = f'3:{n}', f'3:{n}1'
        self.policy.graph[sid] = dict(truncated=False, unresolved=0, indirect=0, callees=pending,
                                      callers=1, ghidra=True)
        self.policy.direct[sid] = {f'4:{i}' for i in range(pending)}
        q = self.queue([(key, {}, [(sid, 1200)])], pool=True, batch=[sid] if saved else None)
        q.plan['remainder'][0]['prototype'] = f'game::Owner{n}::{method}'
        q.base['plan'] = digest(q.plan)
        q.base['results'][sid]['percentage'] = 97 if method.startswith('write') else 20
        q.state.update(baseline=digest(q.base), snapshot=digest(q.base))
        if parked:
            q.state['finished'][sid] = dict(status='parked', runs=[dict(comparisons=2)],
                                            best=dict(state='different', percentage=97))
        atomic_json(q.root/'plan.json', q.plan)
        atomic_json(q.root/'baseline.json', q.base)
        atomic_json(q.root/'checks'/(digest(q.base)+'.json'), q.base)
        atomic_json(q.root/'run.json', q.state)
        return schedule.Queue(q.view, q.plan, q.state, self.policy)

    def test_namespace_signature_const_and_known_open_dependencies(self):
        def family(prototype, pending=8, **extra):
            return schedule._family(self.policy, dict(prototype=prototype, **extra), pending)
        name = 'game::Brush::apply(io::Stream const*) const'
        key = family(name)
        self.assertTrue(key)
        self.assertEqual(key, family('game::Pen::apply(const io::Stream *) const'))
        for other in ('other::Pen::apply(io::Stream const*) const', 'game::Pen::apply(io::Stream const*)',
                      'game::Pen::apply(io::Stream*) const', 'game::Pen::read(io::Stream const*) const'):
            self.assertNotEqual(key, family(other))
        for bad in ('apply()', 'game::Pen::Pen()', 'game::Pen::~Pen()', 'game::Pen::apply(void (*)())'):
            self.assertIsNone(family(bad))
        for pending in (7, 0, None):
            self.assertIsNone(family(name, pending))
        self.assertIsNone(family(name, retry='fresh evidence'))
        self.config.publication_pilot = True
        self.assertIsNone(family(name))
        self.config.publication_pilot = False
        self.policy.owners = {'3:1'}
        self.assertIsNone(family(name))

    def test_only_checked_distinct_unresolved_owners_count(self):
        a, b = self.owner(1, parked=True), self.owner(2, parked=True)
        target = self.owner(3)
        sample = target.ready[0]['sample']
        for queues in ([a, a, target], [a, target]):
            schedule.family_history(self.policy, queues)
            self.assertFalse(sample['parked_owners'])
        queues = [a, b, target]
        auto_refill.bind(self.policy, queues)
        self.assertEqual(sample['parked_owners'], 2)
        b.rows['3:21']['state'] = 'exact'
        schedule.family_history(self.policy, queues)
        self.assertFalse(sample['parked_owners'])
        b.rows['3:21']['state'] = 'different'
        b.state['finished']['3:21']['runs'] = []
        schedule.family_history(self.policy, queues)
        self.assertFalse(sample['parked_owners'])

    def test_refill_prefers_an_unrelated_open_method_instead_of_a_stalled_near_match(self):
        parked = [self.owner(1, parked=True), self.owner(2, parked=True)]
        q = self.owner(3)
        schedule.family_history(self.policy, [*parked, q])
        heavy = q.plan['remainder'][0]
        other = dict(heavy, symbol='3:32', prototype='game::Owner3::read(io::Stream*)')
        self.policy.direct['3:32'] = self.policy.direct['3:31']
        self.policy.graph['3:32'] = self.policy.graph['3:31']
        q.rows['3:32'] = dict(q.rows['3:31'], percentage=20)
        q.holds['3:3'] = ['3:33', '3:34']
        q.state['finished'] = {sid: dict(status='parked', runs=[]) for sid in q.holds['3:3']}
        q.deferred = {sid: 'waiting for parked functions 3:33, 3:34' for sid in q.rows}
        self.assertLess(auto_refill._candidate(self.policy, q, other, set()),
                        auto_refill._candidate(self.policy, q, heavy, set()))

    def test_parallel_selection_uses_a_different_family_and_does_not_limit_leaves(self):
        a, b = self.owner(1), self.owner(2)
        other = self.owner(3, method='read(io::Stream*)')
        self.assertEqual(schedule._select([a, b, other], 3, False), [a, other])
        c, d = self.owner(4, pending=0), self.owner(5, pending=0)
        self.assertEqual(schedule._select([c, d], 2, False), [c, d])

    def test_alternatives_then_a_single_exploration_and_next_pass_makes_progress(self):
        queues = [self.owner(1, parked=True), self.owner(2, parked=True),
                  self.owner(3), self.owner(4), self.owner(5, method='read(io::Stream*)')]
        self.assertEqual(schedule.dispatch(queues, None, 6), (2, None))
        self.assertEqual(self.calls[0], '3:51')
        self.assertEqual(schedule.dispatch(queues, None, 6), (1, None))
        self.assertCountEqual(self.calls, ['3:31', '3:41', '3:51'])

    def test_only_selected_fresh_expensive_jobs_get_private_dependency_counts(self):
        heavy = self.owner(1, pending=schedule.HEAVY_DEPENDENCIES)
        cheap = self.owner(2, pending=7)
        captured = {}

        def worker(view, plan, state, item, before):
            captured[item['symbol']] = getattr(view, 'automatic_dependencies', None)
            return self.worker(view, plan, state, item, before)

        self.job.side_effect = worker
        self.assertEqual(schedule.dispatch([cheap, heavy], None, 2), (2, None))
        self.assertEqual(captured, {'3:11': {'3:11': 8}, '3:21': None})
        self.assertFalse(hasattr(heavy.view, 'automatic_dependencies'))
        self.assertFalse(hasattr(self.config, 'automatic_dependencies'))
        for i, (name, value) in enumerate((('random_seed', None), ('owners', {'3:4'})), 3):
            q = self.owner(i)
            setattr(self.policy, name, value)
            self.assertEqual(schedule.dispatch([q], None, 1), (1, None))
            self.assertIsNone(captured[f'3:{i}1'])
            self.policy.random_seed = 0

    def test_serial_worker_copy_does_not_leak_into_earned_retry(self):
        q = self.owner(1)
        work = (q, q.rows, ('batch-2', q.plan['remainder']), 1)
        with patch.object(schedule.auto, 'process', return_value={}) as process:
            schedule._process(work, None)
            self.assertEqual(process.call_args.args[0].automatic_dependencies, {'3:11': 12})
            self.assertFalse(hasattr(q.view, 'automatic_dependencies'))
            q.retries['3:11'] = 'fresh evidence'
            schedule._process(work, None)
            self.assertFalse(hasattr(process.call_args.args[0], 'automatic_dependencies'))

    def test_saved_batch_precedes_new_independent_work(self):
        queues = [self.owner(1, parked=True), self.owner(2, parked=True),
                  self.owner(3, saved=True), self.owner(4, pending=0)]
        self.assertEqual(schedule.dispatch(queues, None, 1, resume_only=True), (1, None))
        self.assertEqual(self.calls, ['3:31'])
        self.assertFalse(hasattr(self.job.call_args.args[0], 'automatic_dependencies'))
