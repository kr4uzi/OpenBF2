"""Reopen a better measured body only when ordinary work ran out."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto, auto_blockers, auto_plan, auto_refill, auto_retained, auto_schedule, comparison
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


class RetainedTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root, publication_pilot=False)
        self.profile = dict(program=auto_plan.PROGRAM, status='candidate', program_sha256='1'*64, spec=dict(options=[]),
                            kit='kit', language='c++', judge_sha256='2'*64)
        self.policy = SimpleNamespace(config=self.config, profile=self.profile, scope={}, mapped={}, covered={},
                                      owners=None, evidence={}, providers={}, direct={}, graph={}, calls={},
                                      random_seed=None, index=lambda _: None, owner=lambda *_: ({}, None))

    def queue(self, index=1, pending=0):
        key, sid, source = '3:'+str(index), '3:1'+str(index), 'src/File'+str(index)+'.cpp'
        view = SimpleNamespace(root=self.root, publication_pilot=False, pool_unit=key)
        folder = auto_plan.folder(view)
        self.policy.scope[key] = source
        self.policy.direct[sid] = frozenset()
        self.policy.graph[sid] = dict(truncated=False, unresolved=pending, indirect=0,
                                      callees=0, callers=1, ghidra=True)
        item = dict(unit=key, symbol=sid, prototype='f()', size=20)
        record = dict(source=source, bodies={sid: 'slot'})
        text = b'int f() /* recon:slot */ { return 1; } /* end:slot */'
        inputs = {source: sha256(text).hexdigest()}
        atomic_bytes(folder/'baseline'/source, text)
        plan = dict(profile=self.profile, pilot=[], remainder=[item], units={key: source}, seeds={},
                    description=dict(units={key: record}), files=inputs, parent='parent')
        row = dict(state='different', percentage=20, dependencies={}, source_sha256=inputs[source])
        base = dict(plan=digest(plan), results={sid: row})
        atomic_json(folder/'plan.json', plan)
        atomic_json(folder/'baseline.json', base)
        _, state = auto.initialize(view, plan)
        state.update(checked=['baseline'], snapshot=digest(base))
        atomic_json(folder/'checks'/(state['snapshot']+'.json'), base)
        identity = dict(program=self.profile['program'], program_sha256=self.profile['program_sha256'],
                        source=source, symbol=sid, unit=key, description=digest(plan['description']))
        context = digest([identity, inputs, row])
        path = self.root/'state/comparisons'/context
        atomic_json(path/'baseline.json', dict(identity=identity, inputs=inputs, baseline=row,
                                               profile=dict(self.profile, judge_sha256='3'*64)))
        body = b'{ return 2; }'
        saved = sha256(body).hexdigest()
        report = dict(state='different', percentage=86, diagnostics='Original 20 bytes, candidate 20 bytes.',
                      source_sha256=sha256(text.replace(b'return 1', b'return 2')).hexdigest())
        atomic_json(path/saved/'comparison.json', report)
        atomic_bytes(path/saved/'body', body)
        best = dict(context=context, candidate=saved, report=digest(report), **report)
        state['finished'][sid] = dict(symbol=sid, status='parked', strongest=best, best=best, retained='worker',
                                      runs=[dict(evidence=[best], tier='small', attempts=1, tokens=10, cost=0.1,
                                                 unknown_token_runs=0, unknown_cost_runs=0)],
                                      worker_inputs=auto_blockers.evidence(view, plan, item, row, {}))
        atomic_json(folder/'run.json', state)
        return auto_schedule.Queue(view, plan, state, self.policy)

    def test_leaves_first_one_retry_with_a_rechecked_body(self):
        q, other = self.queue(), self.queue(2, 1)
        self.assertFalse(q.eligible())
        self.assertEqual(auto_refill.replenish(self.policy, [other, q]), {'3:11': '3:1'})
        self.assertFalse(other.eligible())
        self.assertEqual(q.retries, {'3:11': auto_retained.REASON})
        previous = q.state['finished']['3:11']
        self.assertNotIn('retried', auto.read(q.root/'run.json'))
        item = q.plan['remainder'][0]
        unit = SimpleNamespace(config=q.view, plan=q.plan, item=item, before=q.rows['3:11'],
                               task=item, source=q.plan['units']['3:1'], inputs=q.state['files'],
                               source_root=q.root/'current', record=q.plan['description']['units']['3:1'])
        unit.body = lambda body: comparison.Unit.body(unit, body)
        q.state['retried'] = {'3:11': dict(reason=auto_retained.REASON, report=previous)}
        with patch.object(auto, 'Candidate', return_value=unit), patch.object(auto.loop, '_solve',
                return_value=dict(status='budget')) as solve:
            auto.dispatch(q.view, q.plan, q.state, item, unit.before)
            self.assertEqual(solve.call_args.args[2].prior_body[1], b'{ return 2; }')
            self.assertEqual(unit.prior_body[0]['prior'], previous['strongest']['context'])
        q.refresh()
        self.assertFalse(q.eligible())
        self.assertEqual(auto_refill.replenish(self.policy, [q, other]), {'3:12': '3:2'})
        with self.assertRaises(ReconError):
            auto_retained.seed(unit, q.state, previous)

    def test_replacement_retains_one_offer_without_reselecting_the_withdrawn_file(self):
        from recon import auto_emission
        queues = [self.queue(n) for n in range(1, 4)]
        self.policy.emission_budget = auto_emission.Budget(probes=0)
        self.policy.refill_offers = {'3:11': '3:1'}
        self.assertTrue(auto_refill.replace(queues, object()))
        self.assertEqual(self.policy.refill_offers, {'3:11': '3:1', '3:12': '3:2'})
        self.assertEqual([q.eligible() for q in queues], [False, True, False])
        self.assertEqual(self.policy.emission_budget.probes, 1)

    def test_rejects_stale_untrusted_or_already_paid_work(self):
        q = self.queue()
        old = q.state['finished']['3:11']
        best = old['strongest']
        sample = self.root/'state/comparisons'/best['context']/best['candidate']
        for obj, change in [(self.policy.covered, {'3:11': '3:1'}), (q.plan, dict(seeds={'3:11': 'prior'})),
                            (q.state, dict(retried={'3:11': {}})), (old, dict(runs=[])),
                            (old, dict(retained='reference')), (old, dict(header_request='missing type')),
                            (self.policy.graph['3:11'], dict(truncated=True)),
                            (self.policy.graph['3:11'], dict(unresolved=auto_schedule.HEAVY_DEPENDENCIES)),
                            (self.profile, dict(kit='changed')), (best, dict(percentage=24))]:
            with self.subTest(change=change), patch.dict(obj, change):
                self.assertFalse(auto_refill.replenish(self.policy, [q]))
        for path in (sample/'body', sample/'comparison.json', sample.parent/'baseline.json',
                     q.root/'current/src/File1.cpp'):
            data = path.read_bytes()
            path.write_bytes(b'changed')
            self.assertFalse(auto_refill.replenish(self.policy, [q]))
            path.write_bytes(data)
        self.assertTrue(auto_refill.replenish(self.policy, [q]))

    def test_header_conflict_does_not_hide_another_registered_owner(self):
        q, other = self.queue(), self.queue(2, 2)
        self.policy.owner = lambda v, *_: ({}, 'header conflicts' if v == q.view else None)
        self.assertEqual(auto_refill.replenish(self.policy, [q, other]), {'3:12': '3:2'})
        self.assertFalse(q.ready)
        self.assertEqual(q.deferred['3:11'], 'header conflicts')

    def test_pilot_and_budget_still_gate_the_retry(self):
        q = self.queue()
        self.config.publication_pilot = True
        self.assertFalse(auto_refill.replenish(self.policy, [q]))
        self.config.publication_pilot = False
        self.assertTrue(auto_refill.replenish(self.policy, [q]))
        old = q.state['finished']['3:11']
        requests = []
        q.view.reserve_automatic_job = lambda plan, sid, key: requests.append((sid, key)) or False
        with patch.object(auto, 'dispatch') as worker, patch('recon.rea_queue.before_workers'):
            self.assertEqual(auto_schedule.dispatch([q], None, 1), (0, 'supervisor function limit'))
            worker.assert_not_called()
        self.assertEqual(requests, [('3:11', digest([digest(q.plan), '3:11', old['worker_inputs'],
                                                      auto_retained.REASON]))])
        self.assertEqual(auto.read(q.root/'run.json')['finished']['3:11'], old)
        self.assertNotIn('retried', auto.read(q.root/'run.json'))

    def test_migration_may_change_object_bytes_but_never_measured_facts(self):
        q = self.queue()
        row = q.rows['3:11']
        row.update(object_sha256='5'*64, diagnostics='replayed')
        self.assertTrue(auto_retained.eligible(q, q.plan['remainder'][0]))
        row.update(facts=['other binding'])
        self.assertFalse(auto_retained.eligible(q, q.plan['remainder'][0]))
