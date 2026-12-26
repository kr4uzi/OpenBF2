"""Exercise durable pass bounds, production guard failures and restart accounting."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import tempfile
import time
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import __main__ as cli, auto, auto_advance, auto_dashboard, auto_supervise as supervisor, bulk_work, workers
from recon.config import ReconError
from recon.lifetime import CommandInterrupted
from recon.util import atomic_json


def measured(**fields):
    return {'study': {'status': 'validated'}, 'production': {'status': 'current'}, **fields}


class Supervisor(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root)
        self.step = self.enterContext(patch.object(auto_advance, 'run'))
        self.dashboard = self.enterContext(patch.object(auto_dashboard, 'run', side_effect=lambda c, go: go()))
        self.sleep = self.enterContext(patch.object(supervisor.time, 'sleep'))
        self.enterContext(patch.object(supervisor, 'log'))
        self.path = self.root/supervisor.RECORD

    def test_applying_supervisor_scopes_production_objects_and_saves_counts(self):
        seen = []

        def advance(view, *args, **kwargs):
            seen.append(view.production_objects)
            view.production_counts('baseline', 0, 3)
            view.production_counts('proposal', 1, 3)
            return measured()

        self.step.side_effect = advance
        result = supervisor.run(self.config, publish=True)
        self.assertEqual(result['activity']['production_objects'], dict(
            built=1, reused=6, baseline=dict(built=0, reused=3), proposal=dict(built=1, reused=3)))
        self.assertEqual(supervisor.status(self.config), result)
        supervisor.run(self.config, publish=True)
        self.assertIsNot(seen[0], seen[1])
        self.assertFalse(hasattr(self.config, 'production_objects'))

    def test_completed_specialist_decline_permits_exactly_one_more_pass(self):
        folder = self.root/'state/auto-classes/jobs/family-specialist-test'
        original = supervisor.frontier(self.config)
        atomic_json(folder/'request.json', dict(chat_pending=True))
        atomic_json(folder/'answer.json', dict(reply=dict(status='failed')))
        self.assertEqual(original, supervisor.frontier(self.config))

        def skipped(*args, **kwargs):
            atomic_json(folder/'answer.json', dict(reply=dict(status='completed', answer='{}')))
            return measured()

        self.step.side_effect = skipped
        result = supervisor.run(self.config)
        self.assertEqual((result['status'], result['passes'], result['dispatched']), ('idle', 2, 0))

    def test_next_console_batch_is_a_finite_reason_to_continue(self):
        self.step.side_effect = [dict(measured(), console=dict(status='measured', remaining=1)),
                                 dict(measured(), console=dict(status='measured', remaining=0))]
        result = supervisor.run(self.config)
        self.assertEqual((result['status'], result['passes'], result['dispatched']), ('idle', 2, 0))
        self.assertEqual(result['last']['console']['remaining'], 0)

    def test_bulk_jobs_continue_and_a_paused_route_is_waited_for_a_bounded_number_of_times(self):
        self.step.side_effect = [dict(measured(), bulk=dict(status='progress', jobs=2)),
                                 dict(measured(), bulk=dict(status='measured', jobs=1)),
                                 dict(measured(), bulk=dict(status='idle', jobs=0))]
        result = supervisor.run(self.config)
        self.assertEqual((result['status'], result['passes']), ('idle', 3))
        self.step.side_effect = None
        self.step.return_value = dict(measured(), bulk=dict(status='waiting', jobs=0))
        result = supervisor.run(self.config, passes=100)
        self.assertEqual((result['status'], result['passes']), ('idle', 21))

    def test_blocked_bulk_spending_is_the_reported_stop_reason(self):
        reason = 'cumulative spending unknown for key a'
        self.step.return_value = dict(measured(), status='blocked', reason=reason,
                                      bulk=dict(status='unfunded', jobs=0, reason=reason))
        result = supervisor.run(self.config)
        self.assertEqual((result['status'], result['stopped'], result['passes']), ('blocked', reason, 1))

    def test_changed_bulk_ledger_is_part_of_the_frontier(self):
        before = supervisor.frontier(self.config)
        path = self.root/'results/bulk/functions.csv'
        path.parent.mkdir(parents=True)
        path.write_text('name\n')
        self.assertNotEqual(before, supervisor.frontier(self.config))

    def test_private_module_comparisons_are_finite_and_never_consume_dispatches(self):
        self.step.side_effect = [dict(measured(), module=dict(status='comparison_limit', remaining=1)),
                                 dict(measured(), module=dict(status='measured', remaining=0))]
        result = supervisor.run(self.config)
        self.assertEqual((result['status'], result['passes'], result['dispatched']), ('idle', 2, 0))
        self.assertEqual(result['last']['module']['remaining'], 0)

    def test_idle_after_one_unchanged_pass_and_no_implicit_worker_budget(self):
        self.step.return_value = measured()
        result = supervisor.run(self.config)
        self.assertEqual((result['status'], result['passes'], result['dispatched']), ('idle', 1, 0))
        self.assertEqual(self.step.call_args.args[1:], (1, 0))
        self.assertEqual(self.step.call_args.kwargs, dict(publish=False, require_validated=True))
        self.dashboard.assert_not_called()
        self.assertEqual(supervisor.status(self.config), result)

    def test_pass_width_keeps_overall_limit_and_saved_recovery_debits(self):
        self.config.data = dict(run=dict(jobs_per_pass=24))
        self.step.side_effect = CommandInterrupted()
        with self.assertRaises(CommandInterrupted):
            supervisor.run(self.config, limit=27)
        self.assertEqual(self.step.call_args.args[2], 24)
        self.config.data['run']['jobs_per_pass'] = 12
        self.step.side_effect = None
        self.step.return_value = measured()
        supervisor.run(self.config, limit=27, resume=True)
        self.assertEqual(self.step.call_args.args[2], 24)
        supervisor.run(self.config, limit=8)
        self.assertEqual(self.step.call_args.args[2], 8)

    def test_blocked_owner_does_not_starve_independent_work(self):
        def advance(view, units, limit, **kwargs):
            if self.step.call_count == 1:
                atomic_json(self.root/'state/owners/blocked/stamp.json', {})
                return measured(status='blocked', production=dict(status='blocked', owners={
                    '3:1': dict(reason='header conflicts')}))
            atomic_json(self.root/'state/auto-pool/units/3:2/baseline.json', {})
            return measured(production=dict(status='published', accepted=['3:2']))

        self.step.side_effect = advance
        report = supervisor.run(self.config, passes=2, publish=True)
        self.assertEqual(report['reason'], 'pass limit')
        self.assertEqual(report['published'], ['3:2'])
        self.assertEqual(self.dashboard.call_count, 2)

    def test_partial_file_counts_once_only_after_completion(self):
        def advance(view, units, limit, **kwargs):
            if self.step.call_count == 1:
                atomic_json(self.root/'state/owners/blocked/stamp.json', {})
                return measured(production=dict(status='published', accepted=['3:1', '3:2'], partial_units=['3:2']))
            state = supervisor.status(self.config)
            self.assertEqual(state['published'], ['3:1'])
            self.assertEqual(state['partial_units'], ['3:2'])
            return measured(production=dict(status='published', accepted=['3:2']))

        self.step.side_effect = advance
        result = supervisor.run(self.config, passes=2, publish=True)
        self.assertEqual(self.step.call_count, 2)
        self.assertEqual(result['published'], ['3:1', '3:2'])
        self.assertEqual(result['partial_units'], [])

    def test_compiler_activity_visible_before_dispatch_and_survives_resume(self):
        from recon import auto_efficiency

        def local(view, *args, **kwargs):
            view.automatic_phase('local comparisons')
            with ThreadPoolExecutor(3) as pool:
                list(pool.map(lambda i: view.automatic_build(str(i), 'built'), range(6)))
            view.automatic_build('3:1', 'cached')
            view.automatic_build('3:2', 'failed')
            report = auto_efficiency.report(self.config)
            self.assertEqual(report['claims'], 0)
            self.assertEqual(report['activity']['phase'], 'local comparisons')
            self.assertEqual(report['activity']['built'], 6)
            raise CommandInterrupted()

        self.step.side_effect = local
        with self.assertRaises(CommandInterrupted):
            supervisor.run(self.config)
        self.step.side_effect = None
        self.step.return_value = measured(production=dict(status='current', owners={'3:1': dict(trials=[{}, {}])}),
                                          pool=dict(repairs=[{}], local_only=True), repair=dict(trials=[{}]))
        result = supervisor.run(self.config, resume=True)
        report = auto_efficiency.report(self.config)
        self.assertEqual(report['activity'], result['activity'])
        self.assertEqual(report['passes'], 1)
        self.assertEqual(report['activity'], dict(first_pass=1, built=6, cached=1, failed=1, owner_trials=2,
                                                 repairs=2, phase='idle', local_only_passes=1,
                                                 last_build=dict(unit='3:2', status='failed')))

    def test_git_failure_stops_then_resume_retains_delivery_in_status(self):
        self.dashboard.side_effect = [
            dict(status='blocked', publication=dict(status='blocked', reason='remote diverged')),
            measured(publication=dict(status='pushed', commit='b'*40, sources=['src/example.cpp']))]
        result = supervisor.run(self.config, publish=True)
        self.assertEqual((result['status'], result['stopped']), ('blocked', 'remote diverged'))
        self.assertNotIn('last_push', result)
        result = supervisor.run(self.config, publish=True, resume=True)
        self.assertEqual(result['status'], 'idle')
        self.assertEqual(supervisor.status(self.config)['last_push']['commit'], 'b'*40)
        self.assertEqual(result['dispatched'], 0)

    def test_job_budget_independent_of_pass_and_file_limits(self):
        def advance(view, units, limit, **kwargs):
            self.assertEqual(units, 4)
            start = len(calls)
            for i in range(limit):
                self.assertTrue(view.reserve_automatic_job({}, str(start+i)))
                calls.append(i)
            atomic_json(self.root/'state/auto-next/run.json', dict(finished=calls))
            return measured(dispatched=limit)

        calls = []
        self.step.side_effect = advance
        report = supervisor.run(self.config, 4, 5)
        self.assertEqual(report['reason'], 'function limit')
        self.assertEqual((report['passes'], report['dispatched']), (2, 5))
        self.assertEqual(calls, [0, 1, 2, 0, 1])

    def test_crash_between_reservation_and_result_never_debits_twice(self):
        def interrupt(view, *args, **kwargs):
            self.assertTrue(view.reserve_automatic_job({}, '3:1'))
            self.assertEqual(supervisor.status(self.config)['dispatched'], 1)
            raise CommandInterrupted()

        self.step.side_effect = interrupt
        with self.assertRaises(CommandInterrupted):
            supervisor.run(self.config, limit=1)
        self.assertEqual(supervisor.status(self.config)['status'], 'interrupted')

        def recover(view, *args, **kwargs):
            self.assertTrue(view.reserve_automatic_job({}, '3:1'))
            self.assertFalse(view.reserve_automatic_job({}, '3:2'))
            self.assertFalse(view.reserve_automatic_job({'other': True}, '3:1'))
            atomic_json(self.root/'state/auto-next/run.json', dict(finished=['3:1']))
            return measured(dispatched=1)

        self.step.side_effect = recover
        report = supervisor.run(self.config, limit=1)
        self.assertEqual((report['passes'], report['dispatched']), (1, 1))
        self.assertEqual(report['reason'], 'function limit')

    def test_only_guarded_http_routes_overlap(self):
        managed = dict(kind='chat', key='direct')
        data = self.config.data = dict(run=dict(parallel_jobs=3, http_only=True),
            tiers=dict(small=dict(models=['a']), design=dict(models=['b'])),
            models=dict(a=managed, b=managed), spending=dict(provider_managed=['direct']))
        supervisor._configure(self.config)
        self.assertEqual(self.config.parallel_jobs, 3)
        self.assertEqual(self.config.automatic_models, {'a', 'b'})
        data['spending']['daily_limits'] = {'local': 200, 'disabled': 0}
        data['models']['b'] = dict(managed, key='local', max_output_tokens=1024)
        supervisor._configure(self.config)
        self.assertEqual(self.config.parallel_jobs, 3)
        self.assertEqual(self.config.automatic_models, {'a', 'b'})
        for model in (dict(managed, key='local'), dict(managed, key='disabled', max_output_tokens=1024)):
            data['models']['b'] = model
            supervisor._configure(self.config)
            self.assertEqual(self.config.parallel_jobs, 1)
            self.assertFalse(self.config.automatic_models)
        for model in (dict(managed, key='capped'), dict(managed, transport='command'), dict(kind='command')):
            data['models']['b'] = model
            supervisor._configure(self.config)
            self.assertEqual(self.config.parallel_jobs, 1)
        data['models']['b'] = managed
        data['run']['http_only'] = False
        supervisor._configure(self.config)
        self.assertEqual(self.config.parallel_jobs, 3)

    def test_bounded_session_entries_of_a_tier_overlap_and_their_pause_is_waited_out(self):
        managed = dict(kind='chat', key='direct')
        session = dict(kind='command', environment=['PATH'], parallel=2, daily_requests=10)
        data = self.config.data = dict(run=dict(parallel_jobs=3), spending=dict(provider_managed=['direct']),
                                       tiers=dict(small=dict(models=['a'], sessions=['agent'])),
                                       models=dict(a=managed, agent=session))
        supervisor._configure(self.config)
        self.assertEqual((self.config.parallel_jobs, self.config.automatic_models), (3, {'a', 'agent'}))
        # An entry without a listed environment or a bound takes no part, and none does under http_only.
        for model, run in ((dict(session, environment=None), {}),
                           *(({k: v for k, v in session.items() if k != bound}, {}) for bound in workers.ROUTE_BOUNDS),
                           (session, dict(http_only=True))):
            with self.subTest(model=model, run=run):
                data['models']['agent'], data['run'] = model, dict(parallel_jobs=3, **run)
                supervisor._configure(self.config)
                self.assertEqual(self.config.parallel_jobs, 1)
                self.assertFalse(self.config.automatic_models)
        data['models']['agent'], data['run'] = session, dict(parallel_jobs=3)
        # An agent command which no tier names as a session entry still keeps parallel work off.
        data['models']['worker'], data['tiers']['design'] = dict(session), dict(models=['worker'])
        supervisor._configure(self.config)
        self.assertEqual((self.config.parallel_jobs, self.config.automatic_models), (1, frozenset()))
        del data['tiers']['design'], data['models']['worker']
        # Named among the models of a tier as well, the session entry would serve text jobs in the checkout.
        data['tiers']['small']['models'] = ['a', 'agent']
        supervisor._configure(self.config)
        self.assertEqual((self.config.parallel_jobs, self.config.automatic_models), (1, frozenset()))
        data['tiers']['small']['models'] = ['a']
        supervisor._configure(self.config)
        supervisor._configure(self.config)
        # A pass which waits for the paused entry is no pass without progress.
        bulk = dict(status='waiting', jobs=0, reason=bulk_work.PAUSED)
        self.assertFalse(supervisor._held(self.config, bulk))
        workers.pause(self.config, 'agent', started=time.time())
        self.assertTrue(supervisor._held(self.config, bulk))
        self.assertFalse(supervisor._held(self.config, dict(bulk, reason='response failed')))

    def test_concurrent_debits_durable_and_shared_after_interruption(self):
        def wave(view, *args, **kwargs):
            self.assertEqual(view.automatic_remaining(), 3)
            with ThreadPoolExecutor(4) as pool:
                results = list(pool.map(lambda i: view.reserve_automatic_job({}, str(i)), range(12)))
            self.assertEqual(sum(results), 3)
            self.assertEqual(view.automatic_remaining(), 0)
            raise CommandInterrupted()

        self.step.side_effect = wave
        with self.assertRaises(CommandInterrupted):
            supervisor.run(self.config, limit=3)
        saved = supervisor._read(self.path)
        self.assertEqual(len(saved['claims']), 3)

        def recover(view, *args, **kwargs):
            for symbol in saved['claims'].values():
                self.assertTrue(view.reserve_automatic_job({}, symbol))
            self.assertEqual(view.automatic_remaining(), 0)
            self.assertFalse(view.reserve_automatic_job({}, 'another'))
            return measured(production=dict(status='published', accepted=['3:1']))

        self.step.side_effect = recover
        result = supervisor.run(self.config, limit=3, publish=False)
        self.assertEqual((result['dispatched'], result['passes'], result['reason']), (3, 1, 'function limit'))
        self.assertEqual(saved['claims'], supervisor._read(self.path)['claims'])

    def test_supervisor_pool_scoped_to_command(self):
        from recon import remote
        self.config.data = dict(run=dict(compile_workers=4))
        self.step.return_value = measured()
        with patch.object(remote, 'pool') as pool:
            supervisor.run(self.config)
            view = self.step.call_args.args[0]
            pool.assert_called_once_with(view, 4)
            self.assertEqual(view.compile_workers, 4)
            pool.return_value.__exit__.assert_called_once()
            self.assertFalse(hasattr(self.config, 'compile_workers'))

    def test_explicit_resume_guard_and_prior_production_debits(self):
        def blocked(view, *args, **kwargs):
            self.assertTrue(view.reserve_automatic_job({}, '3:1'))
            return measured(dispatched=1, production=dict(status='blocked', reason='stale'))

        self.step.side_effect = blocked
        with self.assertRaisesRegex(ReconError, 'no matching'):
            supervisor.run(self.config, limit=1, resume=True)
        self.assertEqual(supervisor.run(self.config, limit=1)['status'], 'blocked')
        state = supervisor._read(self.path)
        state.pop('pass_start')  # Checkpoints written before per-pass accounting.
        supervisor._save(self.path, state)
        with self.assertRaisesRegex(ReconError, 'no matching'):
            supervisor.run(self.config, limit=2, resume=True)
        self.assertEqual(supervisor._read(self.path), state)

        def recovered(view, *args, **kwargs):
            self.assertEqual(view.automatic_remaining(), 0)
            self.assertFalse(view.reserve_automatic_job({}, '3:2'))
            return measured()

        self.step.side_effect = recovered
        result = supervisor.run(self.config, limit=1, resume=True)
        self.assertEqual(result['reason'], 'function limit')
        self.assertEqual(supervisor._read(self.path)['claims'], state['claims'])
        with self.assertRaisesRegex(ReconError, 'no matching'):
            supervisor.run(self.config, limit=1, resume=True)

    def test_explicit_idle_refill_preserves_paid_jobs_and_does_not_reset_pilot(self):
        self.step.return_value = measured()
        options = dict(limit=6, publish=True, windows=False, units=2, passes=None, retries=1)
        state = dict(version=1, status='idle', reason='no new eligible owners', options=options, passes=5,
                     dispatched=3, claims={str(n): str(n) for n in range(3)}, published=['3:9'], retries=0,
                     pilot=dict(status='passed', used=3, limit=25))
        supervisor._save(self.path, state)
        with self.assertRaisesRegex(ReconError, 'no matching'):
            supervisor.run(self.config, **(options | dict(limit=8)), resume=True)
        self.assertEqual(supervisor._read(self.path), state)

        def next_pass(view, units, limit, **kwargs):
            self.assertFalse(view.publication_pilot)
            self.assertEqual(view.automatic_remaining(), 3)
            self.assertTrue(view.reserve_automatic_job({}, '3:81'))
            return measured(dispatched=1, pool=dict(refill={'3:81': '3:7'}))

        self.step.side_effect = next_pass
        result = supervisor.run(self.config, **options, resume=True)
        self.assertEqual((result['status'], result['passes'], result['dispatched']), ('idle', 6, 4))
        self.assertEqual(result['last']['refill'], {'3:81': '3:7'})
        self.assertEqual(result['pilot'], state['pilot'])
        self.assertEqual(result['published'], state['published'])
        self.assertLessEqual(state['claims'].items(), supervisor._read(self.path)['claims'].items())

    def test_resume_from_empty_validated_ledger_draws_then_stops_when_exhausted(self):
        from recon import auto_explore
        options = dict(limit=6, publish=True, windows=False, units=1, passes=None, retries=1)
        last = supervisor._report(measured(pool=dict(ledger=dict(summary=dict(ready=0, admissions=0)))))
        state = dict(version=1, status='idle', options=options, passes=5, last=last,
                     dispatched=1, claims={'1': '3:1'}, published=[], retries=0,
                     pilot=dict(status='passed', used=1, limit=25))
        supervisor._save(self.path, state)
        policy = SimpleNamespace(owners=None, scope={}, mapped={}, partial={}, providers={}, profile={})
        fresh = {k: (dict(units={k: 'src/F'+k[-1]+'.cpp'}, profile={}, pilot=[],
                          remainder=[dict(symbol='3:8', size=12, address=100)]), {})
                 for k in ('3:2', '3:3')}
        arms = []

        def advance(view, units, limit, **kwargs):
            order = list(fresh)
            choices = auto_explore.select(view, policy, order, fresh, units)
            if choices:
                key, = choices
                arms.append(choices[key]['arm'])
                plan = fresh.pop(key)[0]
                atomic_json(self.root/'state/auto-pool/units'/key/'blocked.json', dict(status='blocked'))
                auto_explore.record(view, key, choices[key], plan, None)
            return measured(pool=dict(selected=list(choices), file_choices=choices,
                                      ledger=dict(summary=dict(ready=0, admissions=len(fresh)))))

        self.step.side_effect = advance
        result = supervisor.run(self.config, **options, resume=True)
        self.assertEqual(arms, ['random', 'ranked'])
        self.assertEqual((result['status'], result['passes'], result['dispatched']), ('idle', 8, 1))
        self.assertEqual(supervisor._read(self.path)['claims'], state['claims'])
        self.assertEqual(result['exploration']['random']['files'], 1)
        self.assertEqual(result['exploration']['ranked']['files'], 1)
        again = supervisor.run(self.config, **options, resume=True)
        self.assertEqual((again['status'], again['passes'], again['dispatched']), ('idle', 9, 1))
        self.assertEqual(arms, ['random', 'ranked'])

    def test_idle_refill_excludes_unpublished_and_exhausted_runs(self):
        options = dict(limit=2, publish=True, windows=False, units=1, passes=None, retries=1)
        state = dict(version=1, status='idle', options=options, passes=1, dispatched=1, claims={'a':'3:1'},
                     published=[], retries=0, pilot=dict(status='passed', limit=25, used=1))
        for changes in (dict(dispatched=2, claims={'a':'3:1', 'b':'3:2'}), dict(before='unfinished'),
                        dict(pilot=dict(status='waiting', limit=25, used=1))):
            supervisor._save(self.path, state | changes)
            with self.assertRaisesRegex(ReconError, 'no matching'):
                supervisor.run(self.config, **options, resume=True)
        self.step.assert_not_called()

    def test_transient_exception_and_caught_remote_failure_are_bounded(self):
        reason = 'build_host: SSH exit 255: connection lost'
        self.step.side_effect = [ReconError(reason), measured(production={'owners': {'3:1': {'reason': reason}}})]
        report = supervisor.run(self.config)
        self.assertEqual((report['status'], report['retries'], report['stopped']), ('blocked', 1, reason))
        self.sleep.assert_called_once()
        self.step.side_effect = [ReconError('build_host: invalid kit identity')]
        with self.assertRaisesRegex(ReconError, 'kit identity'):
            supervisor.run(self.config)

    def test_pause_and_worker_budget_stop_without_retries(self):
        pause = self.root/'state/auto/pause'
        pause.parent.mkdir(parents=True)
        pause.touch()
        self.assertEqual(supervisor.run(self.config)['stopped'], 'pause file')
        self.step.assert_not_called()
        pause.unlink()
        self.step.return_value = measured(stopped='worker budget')
        self.assertEqual(supervisor.run(self.config)['stopped'], 'worker budget')
        self.step.assert_called_once()
        self.sleep.assert_not_called()

    def test_guard_failures_and_bad_checkpoint(self):
        self.dashboard.side_effect = None
        self.dashboard.return_value = dict(status='blocked', dashboard=dict(status='blocked', reason='edited'))
        self.assertEqual(supervisor.run(self.config, publish=True)['stopped'], 'edited')
        self.step.assert_not_called()
        self.step.return_value = dict(study=dict(status='measured'))
        self.assertIn('validated', supervisor.run(self.config)['stopped'])
        atomic_json(self.path, dict(auto.read(self.path), dispatched=8))
        with self.assertRaisesRegex(ReconError, 'checkpoint'):
            supervisor.run(self.config)

    def test_reject_global_production_failure_even_with_queue_progress(self):
        def failed(*args, **kwargs):
            atomic_json(self.root/'state/auto-next/run.json', dict(batch=1))
            return measured(status='blocked', production=dict(status='blocked', reason='modified production files'))
        self.step.side_effect = failed
        report = supervisor.run(self.config, passes=4, publish=True)
        self.assertEqual(report['stopped'], 'modified production files')
        self.step.assert_called_once()

    def test_optional_windows_check_tracks_production_inputs_only(self):
        from recon import auto_windows
        def advance(*args, **kwargs):
            count = self.step.call_count
            atomic_json(self.root/'state/auto-next/run.json', dict(batch=count))
            if count == 3:
                atomic_json(self.root/'targets/bf2-linux-ia32/build.json', dict(updated=True))
            return measured()
        self.step.side_effect = advance
        response = dict(report='state/private', replay=True, status='measured', attempted=2,
                        compiled=2, summary={'scored': 2}, skipped={})
        with patch.object(auto_windows, 'ensure', create=True, side_effect=[ReconError('no input'), response]) as check:
            report = supervisor.run(self.config, passes=3, windows=True)
        self.assertEqual(check.call_count, 2)
        self.assertEqual(report['windows']['summary'], {'scored': 2})
        self.assertEqual(report['published'], [])
        self.assertEqual(report['passes'], 3)
        self.assertTrue(supervisor.status(self.config)['windows']['current_inputs'])
        atomic_json(self.root/'targets/bf2-linux-ia32/build.json', dict(updated=False))
        self.assertFalse(supervisor.status(self.config)['windows']['current_inputs'])

    def test_independent_editor_work_without_shared_objects(self):
        from recon import auto_targets, auto_windows
        self.config.data = dict(programs={'editor-engine': {}})
        self.step.return_value = measured()
        result = dict(status='measured', attempted=1, eligible=2, failures=[],
                      summary={'exact': 0}, rows=[{'report': 'private'}])
        with patch.object(auto_windows, 'ensure', side_effect=ReconError('no current compilation')), \
                patch.object(auto_targets, 'run', return_value=result) as perform:
            report = supervisor.run(self.config, 5, windows=True)
        self.assertEqual(report['windows']['status'], 'blocked')
        self.assertEqual(report['dispatched'], 0)
        self.assertEqual(report['probes']['reports'], ['private'])
        self.assertEqual(perform.call_args.kwargs, dict(units=3, compile=True, advance=True))

    def test_cli_bounds(self):
        with patch.object(cli, 'Config', return_value=self.config), patch.object(cli, 'print'), \
                patch.object(supervisor, 'run', return_value={}) as run:
            self.assertEqual(cli.main(['auto', 'supervise', '--passes', '2', '--units', '3', '--limit', '1',
                                       '--apply', '--retries', '0']), 0)
            run.assert_called_once_with(self.config, 3, 1, passes=2, retries=0, publish=True, windows=False, resume=False)
            self.assertEqual(cli.main(['auto', 'supervise', '--resume']), 0)
            self.assertTrue(run.call_args.kwargs['resume'])
            for args in (['supervise', '--passes', '0'], ['supervise', '--limit', '0'],
                         ['supervise', '--retries', '-1'], ['advance', '--passes', '1'],
                         ['promote', '--retries', '0'], ['supervise', '--compile'], ['advance', '--resume']):
                self.assertEqual(cli.main(['auto', *args]), 2)
