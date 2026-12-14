"""Exercise durable pass bounds, production guard failures and restart accounting."""
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import __main__ as cli, auto, auto_advance, auto_dashboard, auto_supervise as supervisor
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

    def test_idle_after_one_unchanged_pass_and_no_implicit_worker_budget(self):
        self.step.return_value = measured()
        result = supervisor.run(self.config)
        self.assertEqual((result['status'], result['passes'], result['dispatched']), ('idle', 1, 0))
        self.assertEqual(self.step.call_args.args[1:], (1, 0))
        self.assertEqual(self.step.call_args.kwargs, dict(publish=False, require_validated=True))
        self.dashboard.assert_not_called()
        self.assertEqual(supervisor.status(self.config), result)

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
            run.assert_called_once_with(self.config, 3, 1, passes=2, retries=0, publish=True, windows=False)
            for args in (['supervise', '--passes', '0'], ['supervise', '--limit', '0'],
                         ['supervise', '--retries', '-1'], ['advance', '--passes', '1'],
                         ['promote', '--retries', '0'], ['supervise', '--compile']):
                self.assertEqual(cli.main(['auto', *args]), 2)
