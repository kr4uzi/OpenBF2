"""Independent study, file and dispatch bounds for the automatic pass."""
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import (__main__ as cli, auto, auto_advance as advance, auto_bootstrap, auto_discover,
                   auto_extend, auto_plan, ownership_profile, auto_publish, auto_repair)
from recon.config import ReconError
from recon.util import atomic_json, digest


class Advance(unittest.TestCase):
    def test_new_and_partial_pool_files_do_not_repeat_the_single_body_scan(self):
        queued = SimpleNamespace(pool_unit='3:1')
        for records in ({}, {'3:1': dict(partial={})}):
            with patch.object(auto_plan, 'folder', side_effect=AssertionError):
                self.assertEqual(advance._changes(queued, dict(units=records)), [])

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root, original=lambda _: self.root/'program')
        self.view = auto_extend.extended(self.config)
        self.folder = auto_plan.folder(self.view)
        atomic_json(self.folder/'run.json', dict(snapshot='checked'))
        self.study = self.enterContext(patch.object(ownership_profile, 'run', return_value=dict(status='measured')))
        self.repair = self.enterContext(patch.object(auto_repair, 'run', return_value=dict(trials=[])))
        self.more = self.enterContext(patch.object(auto_extend, 'run', return_value=dict(dispatched=1)))
        self.discover = auto_discover.run
        self.pool = self.enterContext(patch.object(auto_discover, 'run', return_value=dict(dispatched=0)))
        self.bootstrap = self.enterContext(patch.object(auto_bootstrap, 'run', return_value=dict(status='published')))
        self.publish = self.enterContext(patch.object(auto_publish, 'run'))
        self.enterContext(patch.object(auto, 'status', return_value={}))

    def test_bulk_work_precedes_the_queues_until_it_is_idle(self):
        self.study.return_value = dict(status='validated', winner='2')
        self.config.data = {}
        self.config.publication_pilot = False
        with patch('recon.bulk.available', return_value=True), \
                patch('recon.bulk_work.advance', return_value=dict(status='progress', jobs=3)) as bulk, \
                patch.object(advance, '_shared_ready', side_effect=AssertionError):
            result = advance.run(self.config, 1, 3, publish=True, require_validated=True)
        bulk.assert_called_once_with(self.config)
        self.assertEqual((result['bulk']['status'], result['dispatched']), ('progress', 3))
        self.pool.assert_not_called()
        with patch('recon.bulk.available', return_value=True), \
                patch('recon.bulk_work.advance', side_effect=ReconError('bulk: invalid profile')), \
                patch.object(advance, '_shared_ready', return_value=False) as ready:
            result = advance.run(self.config, 1, 3, publish=True, require_validated=True)
        self.assertEqual(result['bulk'], dict(status='blocked', reason='bulk: invalid profile'))
        ready.assert_called()

    def test_blocked_spending_stops_before_the_queues_with_its_reason(self):
        self.study.return_value = dict(status='validated', winner='2')
        self.config.data = {}
        self.config.publication_pilot = False
        reason = 'cumulative spending unknown for key a'
        with patch('recon.bulk.available', return_value=True), \
                patch('recon.bulk_work.advance', return_value=dict(status='unfunded', jobs=0, reason=reason)), \
                patch.object(advance, '_shared_ready', side_effect=AssertionError):
            result = advance.run(self.config, 1, 3, publish=True, require_validated=True)
        self.assertEqual((result['status'], result['reason'], result['dispatched']), ('blocked', reason, 0))
        self.pool.assert_not_called()

    def test_a_waiting_bulk_stage_ends_the_pass_before_the_queues_without_a_block(self):
        self.study.return_value = dict(status='validated', winner='2')
        self.config.data = {}
        self.config.publication_pilot = False
        waiting = dict(status='waiting', jobs=0, reason='model route paused')
        with patch('recon.bulk.available', return_value=True), \
                patch('recon.bulk_work.advance', return_value=waiting), \
                patch.object(advance, '_shared_ready', side_effect=AssertionError):
            result = advance.run(self.config, 1, 3, publish=True, require_validated=True)
        self.assertEqual((result['bulk'], result['dispatched']), (waiting, 0))
        self.assertNotEqual(result.get('status'), 'blocked')
        self.pool.assert_not_called()

    def test_bounded_console_trial_is_private_only_after_pilot(self):
        self.study.return_value = dict(status='validated', winner='2')
        self.config.data = dict(run=dict(workers_first=True))
        self.config.publication_pilot = True
        with patch.object(advance, '_shared_ready', return_value=True), \
                patch.object(advance.auto_evidence, 'ensure', return_value=None), \
                patch.object(advance.auto_promote, 'run', return_value=dict(status='current')), \
                patch('recon.auto_templates.run', return_value=dict(status='idle')), \
                patch('recon.auto_console_queue.run', return_value=dict(status='measured', scope='private')) as run, \
                patch.object(advance, 'production', return_value=dict(status='current')):
            advance.run(self.config, 1, 3, publish=True, require_validated=True)
            run.assert_not_called()
            self.config.publication_pilot = False
            result = advance.run(self.config, 1, 3, publish=True, require_validated=True)
            run.assert_called_once_with(self.config)
            self.assertEqual((result['console']['scope'], result['dispatched']), ('private', 0))

    def test_template_measurements_are_separate_from_dispatch_and_publication(self):
        self.study.return_value = dict(status='validated', winner='2')
        with patch('recon.auto_templates.run', side_effect=ReconError('unavailable copy')) as study:
            result = advance.run(self.config, 1)
        study.assert_called_once_with(self.config)
        self.assertEqual(result['templates'], dict(status='blocked', reason='unavailable copy'))
        self.assertEqual(result['dispatched'], 0)
        self.assertEqual(result['production']['status'], 'published')

    def test_disabled_workers_and_measured_study(self):
        result = advance.run(self.config, 2)
        self.study.assert_called_once_with(self.config, 4)
        self.pool.assert_called_once_with(self.config, 2, 0)
        self.repair.assert_called_once_with(self.config, 1)
        self.more.assert_not_called()
        self.assertEqual(result['production']['status'], 'blocked')
        self.assertEqual(advance.run(self.config, 1, publish=True)['status'], 'blocked')
        self.publish.assert_not_called()
        self.bootstrap.assert_not_called()

    def test_supervisor_never_falls_back_to_unvalidated_dispatch(self):
        result = advance.run(self.config, 1, 2, require_validated=True)
        self.assertEqual(result['status'], 'blocked')
        self.pool.assert_not_called()
        self.more.assert_not_called()
        self.repair.assert_not_called()

    def test_one_job_budget_between_queues(self):
        self.pool.return_value = dict(dispatched=2, continuation=dict(dispatched=1))
        result = advance.run(self.config, 3, 3)
        self.assertEqual(result['dispatched'], 3)
        self.pool.assert_called_once_with(self.config, 3, 3, continuation=True, production=False)
        self.assertEqual(result['continuation']['dispatched'], 1)
        self.assertEqual(result['pool']['dispatched'], 2)
        self.more.assert_not_called()

    def test_checked_shared_header_backlog_precedes_fresh_work_but_never_recovery(self):
        self.study.return_value = dict(status='validated', winner='2')
        atomic_json(self.root/advance.auto_owners.MAPPING, {})
        initial = dict(status='published', accepted=['3:1'])
        with patch.object(advance.auto_promote, 'run', return_value=initial) as local:
            result = advance.run(self.config, 2, 1, publish=True)
            local.assert_called_once_with(self.config, 2, limit=advance.COMPLETION_TRIALS, publish=True,
                                          study=self.study.return_value, shared_only=True)
            self.assertTrue(result['pool']['local_only'])
            self.assertEqual(result['production'], initial)
            self.assertEqual(result['dispatched'], 0)
            self.pool.assert_not_called()
        path = self.root/'state/auto-pool/units/3:2/run.json'
        for state in [dict(active={}), dict(pending_type={}), dict(batch=dict(phase='batch-1', symbols=['3:1']))]:
            atomic_json(path, state)
            self.assertFalse(advance._shared_ready(self.config))
        atomic_json(path, dict(batch=dict(phase='batch-1'), checked=['batch-1']))
        self.assertTrue(advance._shared_ready(self.config))
        path.with_name('pause').touch()
        self.assertFalse(advance._shared_ready(self.config))
        self.more.assert_not_called()

    def local_pass(self, *outcomes):
        """Exercise discovery's actual dispatch decision with one fresh continuation queue."""
        self.study.return_value = dict(status='validated', winner='2')
        self.pool.side_effect = self.discover
        plan = dict(profile=dict(program='sample', program_sha256='a'*64), pilot=[], remainder=[])
        atomic_json(self.folder/'plan.json', plan)
        queue = SimpleNamespace(view=self.view, root=self.folder, plan=plan, state={}, rows={}, interrupted=False, replay=False,
                                dispatched=0, blockers={}, deferred={})
        self.enterContext(patch.object(advance.auto_evidence, 'ensure', return_value=None))
        self.enterContext(patch('recon.auto_templates.run', return_value=dict(status='idle')))
        self.enterContext(patch.object(auto_discover, 'refresh', return_value=(dict(order=[]), {}, None)))
        self.enterContext(patch.object(auto_discover, 'status', return_value={}))
        self.enterContext(patch.object(advance.auto_schedule, 'Policy',
                                       return_value=SimpleNamespace(config=self.config, profile=plan['profile'],
                                                                    scope=None)))
        self.enterContext(patch.object(advance.auto_schedule, 'Queue', return_value=queue))
        self.enterContext(patch.object(advance.auto_schedule, 'rank_types'))
        promote = self.enterContext(patch.object(advance, 'production', side_effect=outcomes))

        def worker(queues, image, limit):
            self.assertEqual(promote.call_count, 1)
            self.assertEqual(limit, 3)
            queues[0].dispatched = 1
            return 1, None

        dispatch = self.enterContext(patch.object(advance.auto_schedule, 'dispatch', side_effect=worker))
        result = advance.run(self.config, 2, 3, publish=True, require_validated=True)
        return result, promote, dispatch

    def test_workers_first_runs_private_jobs_before_one_production_transaction(self):
        self.config.data = dict(run=dict(workers_first=True))
        self.config.publication_pilot = False
        self.study.return_value = dict(status='validated', winner='2')
        checks = []

        def private(config, units, limit, **options):
            self.assertNotIn('before_workers', options)
            checks.append('workers')
            return dict(dispatched=2)

        def shared(*args, **kwargs):
            checks.append('shared')
            return dict(status='published', accepted=['3:7'])

        self.pool.side_effect = private
        with patch.object(advance, '_shared_ready', return_value=True), \
                patch.object(advance.auto_evidence, 'ensure', return_value=None), \
                patch.object(advance.auto_promote, 'run', side_effect=shared), \
                patch('recon.auto_templates.run', return_value=dict(status='idle')), \
                patch.object(advance, 'production') as ordinary:
            result = advance.run(self.config, 4, 24, publish=True, require_validated=True)
        ordinary.assert_not_called()
        self.assertEqual((checks, result['dispatched']), (['workers', 'shared'], 2))

    def test_unclassified_promotion_failure_blocks_fresh_workers(self):
        outcome = dict(status='blocked', owners={'33:1': dict(status='blocked')}, accepted=[])
        result, promote, dispatch = self.local_pass(outcome)
        promote.assert_called_once_with(self.config, self.study.return_value, True, units=2)
        dispatch.assert_not_called()
        self.assertTrue(result['pool']['local_only'])
        self.assertEqual(result['production'], outcome)
        self.assertEqual(result['status'], 'blocked')
        self.assertEqual(result['dispatched'], 0)

    def test_deterministic_rejections_allow_jobs_without_a_second_local_batch(self):
        outcome = dict(status='blocked', owners={'3:1': dict(status='blocked')}, accepted=[],
                       local_rejections=True)
        result, promote, dispatch = self.local_pass(outcome)
        dispatch.assert_called_once()
        promote.assert_called_once()
        self.assertEqual(result['dispatched'], 1)
        self.assertNotIn('local_only', result['pool'])
        self.assertFalse(advance._allow_workers(dict(outcome, accepted=['3:4'])))
        self.assertFalse(advance._allow_workers(dict(outcome, queues={'pool': dict(blocked=1)})))
        self.assertFalse(advance._allow_workers(dict(outcome, owners={'3:2': dict(status='staged')})))

    def test_no_workers_after_inputs_change_or_pending_integration(self):
        with patch('recon.auto_dashboard._inputs', side_effect=['old', 'edited']):
            result, _, dispatch = self.local_pass(dict(status='current'))
        dispatch.assert_not_called()
        self.assertTrue(result['pool']['local_only'])

    def test_pending_production_intent_precludes_dispatch(self):
        with patch.object(advance, '_resume', side_effect=[None, 'owners', 'owners']):
            result, _, dispatch = self.local_pass(dict(status='current'))
        dispatch.assert_not_called()
        self.assertTrue(result['pool']['local_only'])

    def test_newly_published_body_stops_workers_even_with_current_owners(self):
        outcome = dict(status='current', queues={'auto-next': dict(published=1)})
        result, promote, dispatch = self.local_pass(outcome)
        promote.assert_called_once()
        dispatch.assert_not_called()
        self.assertTrue(result['pool']['local_only'])
        self.assertEqual(result['dispatched'], 0)

    def test_no_local_attempt_or_progress_dispatches_then_rechecks_production(self):
        idle = dict(status='current', queues={'auto-next': dict(published=0)})
        after = dict(status='published', accepted=['33:1'])
        result, promote, dispatch = self.local_pass(idle, after)
        dispatch.assert_called_once()
        self.assertEqual(promote.call_count, 2)
        self.assertNotIn('local_only', result['pool'])
        self.assertEqual(result['dispatched'], 1)
        self.assertEqual(result['production'], after)

    def test_shared_limit_after_recovery_and_validated_study(self):
        atomic_json(self.folder/'run.json', dict(snapshot='checked', active={}))
        self.study.return_value = dict(status='validated', winner='2')
        self.pool.return_value = dict(dispatched=1, continuation=dict(dispatched=1))
        result = advance.run(self.config, 2, 3)
        self.more.assert_called_once_with(self.config, limit=3, refill=False, resume_only=True, production=True)
        self.pool.assert_called_once_with(self.config, 2, 2, continuation=True, production=True)
        self.assertEqual(result['dispatched'], 3)
        self.assertEqual(result['continuation']['dispatched'], 2)

    def test_optional_evidence_prepared_only_for_new_automatic_jobs(self):
        with patch.object(advance.auto_evidence, 'ensure', return_value=dict(status='indexed')) as ensure:
            advance.run(self.config, 1)
            ensure.assert_not_called()
            result = advance.run(self.config, 1, 1)
            ensure.assert_called_once_with(self.config)
            self.assertEqual(result['evidence']['status'], 'indexed')

    def test_worker_stop_does_not_fall_through_to_more_work(self):
        self.pool.return_value = dict(dispatched=0, stopped='budget')
        self.assertEqual(advance.run(self.config, 2, 1)['stopped'], 'budget')
        self.more.assert_not_called()
        self.bootstrap.assert_not_called()

    def test_resume_interrupted_dispatch_before_type_trial(self):
        atomic_json(self.folder/'run.json', dict(snapshot='checked', paused={}))
        self.assertIn('stopped', advance.run(self.config, 1))
        self.repair.assert_not_called()
        self.pool.assert_not_called()
        self.more.return_value = dict(dispatched=1, stopped='budget')
        self.assertEqual(advance.run(self.config, 1, 2)['stopped'], 'budget')
        self.more.assert_called_once_with(self.config, limit=2, refill=False, resume_only=True, production=False)
        self.repair.assert_not_called()
        self.pool.assert_not_called()

    def test_pause_or_bad_bound_prevents_study(self):
        for units, jobs in [(0, 1), (1, -1), (True, 1), (1, False)]:
            with self.assertRaises(ReconError):
                advance.run(self.config, units, jobs)
        self.folder.joinpath('pause').touch()
        self.assertEqual(advance.run(self.config, 2, 3)['stopped'], 'pause file')
        self.study.assert_not_called()

    def test_validated_winner_bootstraps_or_recovers_without_dispatch(self):
        self.study.return_value = dict(status='validated', winner='2')
        atomic_json(self.root/auto_bootstrap.RECEIPT, dict(applied=False))
        self.assertIn('stopped', advance.run(self.config, 1, 2))
        self.bootstrap.assert_not_called()
        result = advance.run(self.config, 1, 2, publish=True)
        self.assertEqual(result['production']['status'], 'published')
        self.bootstrap.assert_called_once_with(self.view, profile=ownership_profile.PATH, experiment='2', publish=True)
        self.repair.assert_not_called()
        self.pool.assert_not_called()
        self.more.assert_not_called()

    def test_only_recover_the_pending_symbol_before_queue_changes(self):
        self.study.return_value = dict(status='validated', winner='1')
        atomic_json(self.root/'targets'/auto_plan.PROGRAM/'build.json', {})
        atomic_json(self.folder/'plan.json', dict(version=2))
        origin = dict(plan=digest(dict(version=2)), symbol='3:4')
        atomic_json(self.root/'state/loops/task.json', dict(pending={'before': 'sha'}, automatic=origin))
        self.publish.return_value = dict(blocked=0, published=1, mapped=0, current=0)
        result = advance.run(self.config, 1, 2, publish=True)
        self.assertEqual(result['production']['status'], 'checked')
        self.publish.assert_called_once_with(self.view, symbols=['3:4'], publish=True,
                                             profile=ownership_profile.PATH, experiment='1')
        self.pool.assert_not_called()
        self.repair.assert_not_called()

    def test_command_defaults_and_exit_codes(self):
        with patch.object(cli, 'Config', return_value=self.config), patch.object(cli, 'print'), \
                patch.object(advance, 'run', return_value={}) as run:
            self.assertEqual(cli.main(['auto', 'advance']), 0)
            run.assert_called_once_with(self.config, 1, 0, publish=False)
            for args in (['advance', '--limit', '0'], ['publish', '--apply'], ['bootstrap', '--unit', '3:1'],
                         ['repair', '--units', '1'], ['continue', '--apply'], ['advance', '--profile', 'x']):
                self.assertEqual(cli.main(['auto']+args), 2)
            self.publish.return_value = dict(blocked=256, candidates=256)
            self.assertEqual(cli.main(['auto', 'publish']), 1)

    def test_promote_cli_and_distinct_limits(self):
        from recon import auto_dashboard, auto_promote
        with patch.object(cli, 'Config', return_value=self.config), patch.object(cli, 'print'), \
                patch.object(auto_promote, 'run', return_value=dict(status='verified')) as promote, \
                patch.object(auto_dashboard, 'run', side_effect=lambda _, execute: execute()) as dashboard:
            self.assertEqual(cli.main(['auto', 'promote', '--unit', '3:1', '--limit', '2']), 0)
            promote.assert_called_once_with(self.config, 1, unit='3:1', limit=2, publish=False)
            dashboard.assert_not_called()
            self.assertEqual(cli.main(['auto', 'promote', '--units', '2', '--apply']), 0)
            promote.assert_called_with(self.config, 2, unit=None, limit=1, publish=True)
            dashboard.assert_called_once()
            for args in (['--units', '0'], ['--limit', '-1'], ['--symbol', '3:2'],
                         ['--unit', '3:1', '--units', '2'], ['--profile', 'other']):
                self.assertEqual(cli.main(['auto', 'promote']+args), 2)
