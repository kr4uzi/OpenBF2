"""Guided retries are a last resort and consume the existing single retry slot."""
from hashlib import sha256
from types import SimpleNamespace
import unittest
from unittest.mock import patch, Mock

from recon import auto, auto_emission, auto_guided as guided, auto_refill, auto_schedule, auto_saved
from recon.config import ReconError
from recon.util import atomic_json, digest
import test_auto_retained


class Guided(unittest.TestCase):
    def setUp(self):
        self.fixture = test_auto_retained.RetainedTests()
        self.fixture.setUp()
        self.addCleanup(self.fixture.doCleanups)
        self.policy = self.fixture.policy
        self.db = self.enterContext(patch.object(guided.disasm, 'open_index', return_value=Mock()))
        self.guide = self.enterContext(patch.object(guided, '_guide'))
        self.guide.return_value.advice.return_value = SimpleNamespace(score=900, counts={'register': 1})

    def queue(self, index=1, pending=0):
        q = self.fixture.queue(index, pending)
        sid, = q.rows
        row = dict(q.rows[sid], percentage=90, judge_state='different')
        sample = dict(plan=q.base['plan'], results={sid: row})
        q.state['snapshot'] = digest(sample)
        q.state['finished'][sid]['retained'] = 'source'
        atomic_json(q.root/'checks'/(q.state['snapshot']+'.json'), sample)
        atomic_json(q.root/'run.json', q.state)
        q.refresh()
        return q

    def offer(self, *queues):
        return auto_refill.replenish(self.policy, queues, image=object())

    def positions(self, count, hits):
        """One guided offer at a time, with real queue holds and worker reservations."""
        self.policy.partial = {}
        self.policy.live = {}
        queues = [self.queue(i) for i in range(1, count+1)]
        measured, claims = [], []
        for q in queues:
            q.view.data = dict(emission=dict(positions=True))
            q.view.reserve_automatic_job = lambda plan, sid, key: claims.append(sid) or False
        self.enterContext(patch.object(guided, 'SMALL', 19))
        self.guide.return_value.advice.return_value = SimpleNamespace(score=900, counts={'order': 1})
        slots = [SimpleNamespace(slot=sid) for q in queues for sid in q.rows]
        self.enterContext(patch.object(auto_emission.emission, 'read', return_value=slots))
        self.enterContext(patch.object(auto_emission.emission, 'positioned', return_value='probe'))
        self.enterContext(patch('recon.rea_queue.before_workers'))

        def measure(view, plan, image, tree, items, **kwargs):
            sid = items[0]['symbol']
            measured.append(sid)
            return {sid: dict(state='exact' if sid in hits else 'different')}

        self.enterContext(patch.object(auto_emission.auto_plan, 'measure', side_effect=measure))
        return queues, measured, claims

    def test_replace_probe_hits_before_spending_the_one_large_retry(self):
        queues, measured, claims = self.positions(5, {'3:11', '3:12', '3:13'})
        report = self.offer(*queues)
        self.assertEqual(report, {'3:11': '3:1'})
        self.assertEqual(auto_schedule.dispatch(queues, object(), 1), (0, 'supervisor function limit'))
        self.assertEqual(measured, ['3:11', '3:12', '3:13']+['3:14']*auto_emission.emission.STATES)
        self.assertEqual(list(report), ['3:11', '3:12', '3:13', '3:14'])
        self.assertEqual(claims, ['3:14'])
        for q in queues[:3]:
            self.assertNotIn('batch', auto.read(q.root/'run.json'))
            self.assertFalse(q.eligible())
        self.assertEqual(auto.read(queues[3].root/'run.json')['batch']['symbols'], claims)

    def test_uncharged_probe_waves_have_a_shared_cap(self):
        queues, measured, claims = self.positions(6, {'3:1'+str(n) for n in range(1, 7)})
        self.offer(*queues)
        self.assertEqual(auto_schedule.dispatch(queues, object(), 2), (0, None))
        self.assertEqual(measured, ['3:11', '3:12', '3:13', '3:14'])
        self.assertEqual(claims, [])
        self.assertEqual(self.policy.emission_budget.replacements, 0)
        self.assertFalse(auto_refill.replace(queues, object()))

    def test_no_replacement_during_recovery_or_pending_local_replay(self):
        queues, measured, claims = self.positions(2, {'3:11'})
        report = self.offer(*queues)
        self.policy.recompilations = SimpleNamespace(run=lambda *_: None, pending=True)
        self.assertEqual(auto_schedule.dispatch(queues, object(), 1), (0, None))
        self.assertEqual(measured, ['3:11'])
        self.assertFalse(auto_refill.replace(queues, object()))
        self.policy.recompilations.pending = False
        self.assertEqual(auto_schedule.dispatch(queues, object(), 1, resume_only=True), (0, None))
        queues[0].view.automatic_remaining = lambda: 0
        self.assertEqual(auto_schedule.dispatch(queues, object(), 1), (0, None))
        queues[0].view.automatic_remaining = lambda: 1
        (queues[1].root/'pause').touch()
        self.assertFalse(auto_refill.replace(queues, object()))
        self.assertEqual(report, {'3:11': '3:1'})
        self.assertEqual(claims, [])

    def test_only_one_replacement_gets_the_extra_probe(self):
        queues, measured, claims = self.positions(4, {'3:11', '3:12'})
        with patch.object(guided, 'SMALL', 512):
            report = self.offer(queues[0])
            self.assertEqual(auto_schedule.dispatch(queues, object(), 4), (0, 'supervisor function limit'))
        self.assertEqual(list(report), ['3:11', '3:12', '3:13'])
        self.assertEqual(measured, ['3:11', '3:12']+['3:13']*auto_emission.emission.STATES)
        self.assertEqual(claims, ['3:13'])
        self.assertFalse(queues[3].eligible())

    def test_selects_leaves_before_more_dependent_work_only_if_idle(self):
        low, high = self.queue(), self.queue(2, 1)
        high.ready = [dict(symbol='3:12')]
        self.assertEqual(self.offer(low, high), {})
        self.guide.assert_not_called()
        high.refresh()
        offered = self.offer(high, low)
        self.assertEqual(list(offered.items()), [('3:11', '3:1'), ('3:12', '3:2')])
        self.assertEqual(low.ready[0]['retry'], guided.REASON)
        self.assertEqual(low.ready[0]['guided'], guided.stamp(low, '3:11'))
        self.assertTrue(high.eligible())
        self.assertNotIn('retried', auto.read(low.root/'run.json'))

    def test_only_spare_slots_go_to_the_next_lowest_dependency_count(self):
        queues = [self.queue(n, pending) for n, pending in enumerate((5, 1, 0, 0, 0, 2), 1)]
        offered = self.offer(*queues)
        self.assertEqual(list(offered), ['3:13', '3:14', '3:15', '3:12'])
        self.assertFalse(queues[0].eligible())
        self.assertFalse(queues[5].eligible())

    def test_one_bounded_wave_and_owner_gates(self):
        queues = [self.queue(n) for n in range(1, 8)]
        self.policy.owner = lambda v, p, k, row: ({}, 'header conflict' if k == '3:1' else None)
        offers = self.offer(*queues)
        self.assertEqual(len(offers), guided.WAVE)
        self.assertNotIn('3:11', offers)
        self.assertEqual(len(set(offers.values())), len(offers))
        self.assertFalse(queues[0].ready)

    def test_no_retry_for_stale_unhelpful_or_missing_feedback(self):
        q = self.queue()
        for advice in (None, SimpleNamespace(score=1000, counts={}),
                       SimpleNamespace(score=699, counts={'register': 1}),
                       SimpleNamespace(score=970, counts={'displacement': 1, 'reference': 2})):
            self.guide.return_value.advice.return_value = advice
            self.assertFalse(self.offer(q))
        self.db.return_value = None
        self.assertFalse(self.offer(q))

    def test_one_large_near_match_only_after_smaller_jobs_and_with_stable_calls(self):
        a, b, small = self.queue(), self.queue(2), self.queue(3)
        sid = '3:11'
        for q in (a, b):
            item, = q.plan['remainder']
            item['size'] = 1060
            self.policy.graph[item['symbol']].update(callees=12, indirect=2, unresolved=1)
        for advice in (dict(score=900, counts={'register': 1}),
                       dict(score=830, counts={'opcode': 1}),
                       dict(score=900, counts={'call': 1, 'order': 1})):
            self.guide.return_value.advice.return_value = SimpleNamespace(**advice)
            self.assertFalse(self.offer(a, b))
        self.guide.return_value.advice.return_value = SimpleNamespace(score=900, counts={'opcode': 1})
        for target, change in [(self.policy.graph[sid], dict(truncated=True)),
                               (self.policy.graph[sid], dict(unresolved=3)),
                               (self.policy.graph[sid], dict(callees=17)),
                               (a.rows[sid], dict(percentage=89.99)),
                               (a.plan['remainder'][0], dict(size=2049))]:
            with patch.dict(target, change):
                self.assertFalse(self.offer(a))
        self.assertEqual(self.offer(b, small, a), {'3:13': '3:3'})
        self.assertEqual(self.offer(b, a), {'3:11': '3:1'})
        self.assertFalse(b.eligible())

    def test_no_header_data_prior_retry_or_instruction_duplicate(self):
        q = self.queue()
        job = q.state['finished']['3:11']
        for target, change in [(job, dict(instruction_feedback=True)), (job, dict(header_request='missing type')),
                               (job, dict(worker_inputs={})), (job, dict(status='exact')),
                               (q.state, dict(retried={'3:11': {}})), (self.policy.covered, {'3:11':'3:1'}),
                               (q.rows['3:11'], dict(percentage=100)), (q.rows['3:11'], dict(regressions=[1])),
                               (self.policy.graph['3:11'], dict(truncated=True)),
                               (self.policy.graph['3:11'], dict(indirect=auto_schedule.HEAVY_DEPENDENCIES)),
                               (q.plan['seeds'], {'3:11':'old'}), (q.deferred, {'3:11':'waiting on a peer'})]:
            with self.subTest(change=change), patch.dict(target, change):
                self.assertFalse(self.offer(q))
        self.policy.config.publication_pilot = True
        self.assertFalse(self.offer(q))
        self.guide.assert_not_called()

    def test_restart_after_reservation_then_budget_pause_reuses_the_same_debit(self):
        q = self.queue()
        previous = q.state['finished']['3:11']
        claims = []
        def reserve(plan, sid, key):
            claims.append(key)
            if len(claims) == 1:
                raise RuntimeError('crash before queue write')
            return True

        def restart():
            return auto_schedule.Queue(q.view, q.plan, auto.read(q.root/'run.json'), self.policy)

        q.view.reserve_automatic_job = reserve
        self.assertTrue(self.offer(q))
        with (patch('recon.rea_queue.before_workers'), patch.object(auto, 'status', return_value={}),
              patch.object(auto, 'dispatch', return_value=dict(status='budget', symbol='3:11', reason='pause'))):
            with self.assertRaisesRegex(RuntimeError, 'crash'):
                auto_schedule.dispatch([q], None, 1)
            replay = restart()
            self.assertEqual(replay.retries, {'3:11': guided.REASON})
            self.assertEqual(auto_schedule.dispatch([replay], None, 1, resume_only=True), (0, 'pause'))
            paused = restart()
            self.assertEqual(paused.retries, {})
            self.assertEqual(paused.state['retried']['3:11']['report'], previous)
            self.assertEqual(auto_schedule.dispatch([paused], None, 1, resume_only=True), (0, 'pause'))
        self.assertEqual(claims, [digest([digest(q.plan), '3:11', previous['worker_inputs'], guided.REASON])]*3)

    def test_crash_replay_rejects_changed_previous_report(self):
        q = self.queue()
        self.offer(q)
        q.state['batch'] = dict(phase='batch-2', symbols=['3:11'], guided=q.guided)
        q.state['finished']['3:11']['reason'] = 'changed'
        with self.assertRaisesRegex(ReconError, 'changed saved instruction'):
            q.refresh()

    def test_aligned_seed_must_bind_to_current_source_and_dependencies(self):
        q = self.queue()
        item = q.plan['remainder'][0]
        job = q.state['finished']['3:11']
        e = job['runs'][0]['evidence'][0]
        body = b'{ return 2; }'
        self.assertEqual(e['candidate'], sha256(body).hexdigest())
        unit = SimpleNamespace(config=q.view, program=q.plan['profile']['program'], plan=q.plan,
                               profile=q.plan['profile'], original=object(), item=item, inputs=q.state['files'],
                               before=q.rows['3:11'], body=lambda b=None: b or b'{ return 1; }')
        report = dict(source_sha256=e['candidate'])
        saved = SimpleNamespace(body=body, percentage=87, dependencies=dict(unit.inputs), report=report)
        self.guide.return_value.advice.side_effect = lambda r: SimpleNamespace(
            score=980 if r is report else 900, counts={'stack': 1})
        with patch.object(auto_saved, '_read', return_value=saved):
            with patch.dict(saved.dependencies, {'src/other.h':'stale'}):
                guided.seed(unit, job)
                self.assertFalse(hasattr(unit, 'prior_body'))
            with patch.dict(report, source_sha256='wrong'):
                guided.seed(unit, job)
                self.assertFalse(hasattr(unit, 'prior_body'))
            guided.seed(unit, job)
            self.assertEqual(unit.prior_body[1], body)
            self.assertTrue(unit.instruction_retry)
