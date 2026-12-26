"""Read-only, checkpoint-scoped accounting on synthetic worker manifests."""
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest

from recon import auto_blockers, auto_efficiency, auto_supervise, loop
from recon.config import ReconError
from recon.util import atomic_json, digest


class Efficiency(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=root)
        self.state = root/'state'
        self.queue = self.state/'auto-pool/units/3:7'
        self.sha = '3'*64
        self.sid = '3:9'
        plan = dict(profile=dict(program_sha256=self.sha), pilot=[dict(symbol=self.sid)], remainder=[])
        self.parent = digest(plan)
        atomic_json(self.queue/'plan.json', plan)
        self.run = dict(finished={})
        self.claims = {}

    def snapshot(self, *units):
        atomic_json(self.queue/'run.json', self.run)
        auto_supervise._save(self.config.root/auto_supervise.RECORD, dict(
            status='running', version=1, claims=self.claims, dispatched=len(self.claims), published=list(units)))

    def claim(self, queue, runs, *, outcome='parked', tier='small', evidence=()):
        sid = self.sid
        self.claims[digest([queue, sid])] = sid
        key = loop.session_key(self.sha, sid, True, queue=queue)
        model = 'private-model'
        job = digest([key, tier, model])
        atomic_json(self.state/'loops'/(key+'.json'), dict(jobs={tier: job}))
        protected = {k: self.sha for k in ('TASK.md', 'try.sh', 'AGENTS.md', 'packet/f/packet.md')}
        results = {f'f/{i}': dict(verdict='private-output', evidence=row, sha256=self.sha)
                   for i, row in enumerate(evidence, 1)}
        task = dict(model=model, request=dict(symbol=sid))
        meta = dict(task=task, trial=True, attempts=4, functions=['f'], tier=tier, status='running',
                    protected=protected, results=results, runs=[dict(
                        dict(key_name='private-route', seconds=1, status='completed'), **run) for run in runs])
        path = self.state/'manifests'/(job+'.json')
        atomic_json(path, meta)
        if outcome:
            self.run['finished'][sid] = dict(status=outcome, runs=[dict(tier=tier, job=job)], worker_inputs='first')
        return path

    def replay(self, judge):
        old = json.loads((self.queue/'plan.json').read_text())
        new = dict(old, profile=dict(old['profile'], judge_sha256=judge))
        atomic_json(self.queue/'plan.json', new)
        auto_efficiency.migrate_sessions(self.queue, old, new)
        return digest(new)

    def test_replay_preserves_costs_across_a_later_retry_and_another_replay(self):
        self.claim(self.parent, [dict(cost=1.5)])
        self.snapshot()
        first = auto_efficiency.report(self.config)
        parent = self.replay('a'*64)
        self.assertEqual(auto_efficiency.report(self.config), first)
        retry = digest([parent, self.sid, 'first', 'reason'])
        self.run['retried'] = {self.sid: dict(queue=retry, reason='reason',
                                              report=self.run['finished'].pop(self.sid))}
        self.claim(retry, [dict(cost=2.5)], tier='large', outcome='exact', evidence=[dict(state='exact')])
        self.snapshot()
        before = auto_efficiency.report(self.config)
        self.assertEqual((before['claims'], before['retry_claims'], before['parked_claims'],
                          before['exact_functions'], before['unresolved_claims'], before['cost_usd']),
                         (2, 1, 1, 1, 0, 4))
        frozen = {p: p.read_bytes() for p in self.state.rglob('*.json')
                  if p.name not in ('plan.json', 'session-plans.json')}
        self.replay('b'*64)
        self.assertEqual(auto_efficiency.report(self.config), before)
        self.assertEqual({p: p.read_bytes() for p in frozen}, frozen)
        del self.claims[digest([self.parent, self.sid])]
        self.snapshot()
        self.assertEqual(auto_efficiency.report(self.config)['cost_usd'], 2.5)
        self.run['retried'][self.sid]['queue'] = digest('other')
        self.snapshot()
        with self.assertRaisesRegex(ReconError, 'inconsistent supervisor retry'):
            auto_efficiency.report(self.config)

    def test_session_history_requires_matching_inputs_and_a_settled_run(self):
        self.claim(self.parent, [dict(cost=1)])
        self.snapshot()
        old = json.loads((self.queue/'plan.json').read_text())
        for changed in (dict(old, profile=dict(program_sha256='0'*64)),
                        dict(old, pilot=[dict(symbol=self.sid, unit='9:9')])):
            with self.assertRaisesRegex(ReconError, 'changed population'):
                auto_efficiency.migrate_sessions(self.queue, old, changed)
        self.run['paused'] = {}
        self.snapshot()
        with self.assertRaisesRegex(ReconError, 'unfinished session'):
            auto_efficiency.migrate_sessions(self.queue, old, dict(old, changed=True))
        del self.run['paused']
        self.snapshot()
        self.replay('a'*64)
        history = self.queue/'session-plans.json'
        record = json.loads(history.read_text())
        record['prior'] = ['b'*64]
        atomic_json(history, record)
        with self.assertRaisesRegex(ReconError, 'session plan history'):
            auto_efficiency.report(self.config)
        history.unlink()
        self.assertEqual(auto_efficiency.report(self.config)['unresolved_claims'], 1)

    def test_completed_retry_before_replay_stays_exhausted(self):
        self.claim(self.parent, [dict(cost=1)])
        retry = digest([self.parent, self.sid, 'first', 'reason'])
        self.run['retried'] = {self.sid: dict(queue=retry, reason='reason',
                                              report=self.run['finished'].pop(self.sid))}
        self.claim(retry, [dict(cost=2)])
        self.snapshot()
        self.replay('a'*64)
        plan = json.loads((self.queue/'plan.json').read_text())
        state = json.loads((self.queue/'run.json').read_text())
        self.assertIsNone(auto_blockers.retry(self.config, plan, plan['pilot'][0],
                                              dict(state='different'), state, None))
        result = auto_efficiency.report(self.config)
        self.assertEqual((result['parked_claims'], result['retry_claims'], result['cost_usd']), (2, 1, 3))

    def test_multiple_retry_claims_and_interrupted_final_attempt_across_plan_migrations(self):
        from recon import auto_retries
        self.claim(self.parent, [dict(cost=1)])
        self.snapshot()
        for i in range(3):
            self.replay(str(i+4)*64)
            plan = json.loads((self.queue/'plan.json').read_text())
            entry = auto_retries.prepare(plan, self.run, self.sid, 'headers')
            self.run.setdefault('retried', {})[self.sid] = entry
            self.run['finished'].pop(self.sid)
            self.claim(entry['queue'], [dict(cost=i+2)], outcome='parked' if i < 2 else None)
            self.snapshot()
        # Identical human-readable reasons still produce unique claims and sessions.
        self.assertEqual(len(self.claims), 4)
        report = auto_efficiency.report(self.config)
        self.assertEqual((report['claims'], report['retry_claims'], report['parked_claims'],
                          report['cost_usd']), (4, 3, 3, 10))
        self.claim(entry['queue'], [dict(cost=4)], outcome='exact')
        self.snapshot()
        report = auto_efficiency.report(self.config)
        self.assertEqual((report['exact_functions'], report['cost_usd']), (1, 10))
        entry['previous']['previous']['queue'] = digest('changed')
        self.snapshot()
        with self.assertRaisesRegex(ReconError, 'inconsistent supervisor retry'):
            auto_efficiency.report(self.config)

    def test_absent_and_unresolved_never_invent_denominators_or_spend(self):
        self.assertEqual(auto_efficiency.report(self.config)['status'], 'absent')
        self.assertFalse((self.state/'loops').exists())
        self.claims[digest('other')] = self.sid
        self.snapshot()
        result = auto_efficiency.report(self.config)
        self.assertEqual(result['unresolved_claims'], 1)
        for key in ('cost_usd', 'cost_per_exact_function_usd', 'cost_per_accepted_unit_usd',
                    'known_cost_per_exact_function_usd', 'known_cost_per_accepted_unit_usd'):
            self.assertIsNone(result[key])

    def test_retry_resume_and_publication_are_counted_once(self):
        repeat = 'Identical source already measured. Try a different expression or request a declaration.'
        self.claim(self.parent, [dict(cost=1), dict(cost=2, status='truncated', consume_attempt=True),
                                 dict(cost=3, header_requests={'f': 'private-request'})],
                   evidence=[dict(state='different', diagnostics=repeat), {}])
        retry = digest([self.parent, self.sid, 'first', 'reason'])
        self.run['retried'] = {self.sid: dict(queue=retry, reason='reason',
                                              report=self.run['finished'].pop(self.sid))}
        self.claim(retry, [dict(cost=4)], tier='large', outcome='exact', evidence=[dict(state='exact')])
        self.snapshot('3:8', '3:8', '3:7')
        (self.state/'usage.jsonl').write_text('{"cost":1000}\n')
        result = auto_efficiency.report(self.config)
        self.assertEqual(result, auto_efficiency.report(self.config))
        self.assertNotIn('private-', json.dumps(result))
        self.assertEqual({k: result[k] for k in ('claims', 'retry_claims', 'exact_functions', 'accepted_units',
                                               'finished_claims', 'parked_claims')},
                         dict(claims=2, retry_claims=1, exact_functions=1, accepted_units=2, finished_claims=2,
                              parked_claims=1))
        self.assertEqual((result['requests'], result['worker_seconds'], result['attempts']), (4, 4, 3))
        self.assertEqual((result['header_requests'], result['identical_attempts'], result['truncated_requests']),
                         (1, 1, 1))
        self.assertEqual((result['known_identical_cost_usd'], result['known_truncated_cost_usd']), (1, 2))
        self.assertEqual(result['cost_per_exact_function_usd'], 10)
        self.assertEqual(result['cost_per_accepted_unit_usd'], 5)
        self.assertEqual(result['tiers']['large']['exact_functions'], 1)
        self.assertEqual(result['tiers']['small']['cost_usd'], 6)
        # A later supervisor that claimed just the retry has its own denominator and spend.
        del self.claims[digest([self.parent, self.sid])]
        self.snapshot()
        result = auto_efficiency.report(self.config)
        self.assertEqual((result['cost_usd'], result['requests'], result['jobs']), (4, 1, 1))
        self.assertIsNone(result['cost_per_accepted_unit_usd'])

    def test_unsettled_and_unknown_costs_keep_partial_totals_only(self):
        self.claim(self.parent, [dict(cost=2), dict(cost=None), dict(cost=7, delivery_uncertain=True),
                                 dict(status='running')], outcome=None, evidence=[dict(state='exact')])
        self.snapshot('3:7')
        result = auto_efficiency.report(self.config)
        self.assertEqual((result['unfinished_claims'], result['exact_functions']), (1, 0))
        self.assertEqual((result['requests'], result['unknown_cost_requests'], result['pending_requests']),
                         (3, 2, 1))
        self.assertIsNone(result['cost_usd'])
        self.assertIsNone(result['cost_per_accepted_unit_usd'])
        self.assertEqual(result['known_cost_per_accepted_unit_usd'], 2)

    def test_missing_manifest_and_tampering(self):
        path = self.claim(self.parent, [dict(cost=2)])
        self.snapshot()
        meta = json.loads(path.read_text())
        meta['task']['request']['symbol'] = '3:1'
        atomic_json(path, meta)
        with self.assertRaisesRegex(ReconError, 'unrelated'):
            auto_efficiency.report(self.config)
        path.unlink()
        self.assertEqual(auto_efficiency.report(self.config)['unresolved_claims'], 1)
        (self.config.root/auto_supervise.RECORD).write_text('{}')
        with self.assertRaisesRegex(ReconError, 'checkpoint'):
            auto_efficiency.report(self.config)
