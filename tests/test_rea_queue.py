"""Procedure preparation must not consume jobs, alter inputs or bypass the run lock."""
from contextlib import redirect_stderr, redirect_stdout
from io import StringIO
import json
import subprocess
from types import SimpleNamespace
from unittest.mock import patch

from recon import __main__, auto, journal, rea, rea_index, rea_queue
from recon.config import ReconError
from recon.util import atomic_json
from test_rea import AnalysisFixture


class Preparation(AnalysisFixture):
    def setUp(self):
        super().setUp()
        self.item['prototype'] = 'f()'
        self.other = dict(self.item, symbol='3:2', address=4112, prototype='g()')
        self.config.local['rea'] = dict(command=['unused'])
        self.enterContext(redirect_stderr(StringIO()))

    def warm(self):
        atomic_json(self.path, dict(item=self.item, sha256=self.sha, result=self.result))

    def prepare(self, rows, **options):
        return rea_queue.prepare(self.config, self.profile, rows, collect=True, index=True, **options)

    def batch(self, *, interrupted=False, bound=None):
        q = SimpleNamespace(view=self.config, ready=[self.item, self.other],
                            plan=dict(profile=self.profile), interrupted=interrupted)
        group = [dict(self.item, symbol='3:9'), self.item, self.other]
        return [(q, {}, ('phase', group), bound)]

    def test_inventory_and_positive_limit_count_only_new_queries(self):
        self.warm()
        rows = [dict(self.item, calls=1), self.item, self.other, dict(self.other, symbol='3:3')]
        with (patch.object(rea, 'query', return_value=dict(self.result, parameters=dict(procedure='0x1010'))) as query,
              patch.object(rea_index, 'build', return_value={'failed': 0}) as build):
            report = rea_queue.prepare(self.config, self.profile, rows, collect=False, index=False)
            self.assertEqual(report['counts'], {'cached': 1, 'pending': 2})
            query.assert_not_called()
            build.assert_not_called()
            report = self.prepare(rows, limit=1)
            self.assertEqual(report['eligible'], 3)
            self.assertEqual(report['counts'], {'cached': 1, 'observed': 1, 'pending': 1})
            self.assertEqual(report['attempted'], 1)
            query.assert_called_once()
            build.assert_called_once_with(self.config, self.profile, [self.item, self.other])
            self.assertEqual(self.prepare(rows[:3])['attempted'], 0)
            query.assert_called_once()

    def test_inconsistent_identity_and_changed_input_are_rejected(self):
        with self.assertRaises(ReconError):
            self.prepare([self.item, dict(self.item, size=123)])
        self.config.original('test').write_bytes(b'changed')
        with self.assertRaises(ReconError):
            self.prepare([self.item])

    def test_reject_and_preserve_unrelated_observation(self):
        self.warm()
        before = self.path.read_bytes()
        target = dict(self.item, unit='3:5')
        with patch.object(rea, 'query') as query, patch.object(rea_index, 'build') as build:
            self.assertEqual(self.prepare([target])['counts'], {'failed': 1})
            self.assertEqual(rea.worker_section(self.config, self.profile, target, code_limit=4096), '')
            self.assertEqual(self.path.read_bytes(), before)
            query.assert_not_called()
            build.assert_not_called()

    def test_cancellation_between_queries_and_partial_recovery(self):
        timeout = subprocess.TimeoutExpired(['private'], 3)
        with (patch.object(rea, 'query', side_effect=timeout) as query,
              patch.object(rea_index, 'build', return_value={'failed': 1}) as build):
            report = self.prepare([self.item, self.other], cancel=lambda: query.called)
            self.assertEqual(report['status'], 'cancelled')
            self.assertNotIn('private', str(report))
            query.assert_called_once()
            build.assert_not_called()
            self.warm()
            report = self.prepare([self.other, self.item])
            self.assertEqual(report['status'], 'partial')
            self.assertEqual(report['counts'], dict(failed=1, cached=1))
            build.assert_called_once_with(self.config, self.profile, [self.other, self.item])

    def test_incomplete_provider_output_is_not_persisted(self):
        for result in ({k: v for k, v in self.result.items() if k != 'normalized_result'},
                       dict(self.result, normalized_result='é'*200000)):
            with patch.object(rea, 'query', return_value=result):
                self.assertEqual(self.prepare([self.item])['status'], 'partial')
                self.assertFalse(self.path.exists())

    def test_scheduler_filters_the_batch_and_suppresses_immediate_retries(self):
        with (patch.object(rea, 'query', side_effect=ReconError('unavailable')) as query,
              patch.object(rea_index, 'build', return_value={}) as build,
              patch.object(auto, 'paused', return_value=False)):
            rea_queue.before_workers(self.batch(interrupted=True))
            query.assert_not_called()
            rea_queue.before_workers(self.batch(bound=1))
            self.assertEqual(self.config.analysis_attempted, {'3:1'})
            build.assert_called_once_with(self.config, self.profile, [self.item])
            self.assertEqual(rea.expert(self.config, self.profile, self.item), '')
            query.assert_called_once()

    def test_cache_only_enriches_missing_listings_without_starting_a_provider(self):
        self.config.local['rea']['on_demand'] = False
        self.warm()
        with (patch.object(rea, 'query') as query, patch.object(rea_index, 'build', return_value={}) as build,
              patch.object(auto, 'paused', return_value=False)):
            rea_queue.before_workers(self.batch())
            build.assert_called_once_with(self.config, self.profile, [self.item, self.other])
            self.assertEqual(rea.expert(self.config, self.profile, self.other), '')
            query.assert_not_called()

    def test_linked_query_lock_is_rejected(self):
        path = self.config.root/'cache/analysis'/self.sha/'.query.lock'
        path.parent.mkdir(parents=True)
        path.symlink_to(self.config.root/'other')
        with patch.object(rea, '_invoke') as invoke, self.assertRaises(ReconError):
            rea.collect(self.config, self.profile, self.item)
        invoke.assert_not_called()

    def test_cli_holds_exclusive_lock_only_for_queue_writes(self):
        with (patch.object(__main__, 'Config', return_value=self.config),
              patch.object(rea_queue, 'queue', return_value={'status': 'ok'}) as queue,
              redirect_stdout(StringIO()) as out, journal.run_lock(self.config.root)):
            self.assertEqual(__main__.main(['analysis', 'queue', '--limit', '0']), 2)
            self.assertEqual(__main__.main(['analysis', 'queue', '--all']), 2)
            queue.assert_not_called()
            self.assertEqual(__main__.main(['analysis', 'queue', '--symbol', '3:1']), 0)
            self.assertEqual(json.loads(out.getvalue()), {'status': 'ok'})
            self.assertEqual(queue.call_args.kwargs['symbols'], ['3:1'])
            self.assertEqual(queue.call_args.kwargs['limit'], 0)
