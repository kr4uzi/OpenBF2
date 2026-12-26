"""Read-only reconstruction progress from small, local queue fixtures."""
import json
from pathlib import Path
import tempfile
import unittest

from recon import auto_live
from recon.util import atomic_json, digest


def lines(events):
    return [f'{tag} {text}' for tag, text in events]


class PauseTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.path = self.root/'state/auto-next/pause'
        self.path.parent.mkdir(parents=True)
        self.checkpoint = self.root/'state/auto-supervisor.json'
        self.save('running')

    def save(self, status):
        state = dict(version=1, status=status, passes=3)
        atomic_json(self.checkpoint, dict(state, checksum=digest(state)))

    def test_request_survives_temporary_checkpoint_and_repeated_keys(self):
        from types import SimpleNamespace
        from recon import auto_advance

        temporary = self.root/'state/auto/pause'
        temporary.parent.mkdir()
        temporary.write_bytes(b'other controller')
        before = self.checkpoint.read_bytes()
        self.assertIn('Pause requested', auto_live.request_pause(self.root))
        self.assertEqual(temporary.read_bytes(), b'other controller')
        temporary.unlink()
        self.assertTrue(auto_advance._paused(SimpleNamespace(root=self.root)))
        self.path.write_bytes(b'preserve this marker')
        stamp = self.path.stat().st_mtime_ns
        self.assertIn('Waiting', auto_live.request_pause(self.root))
        self.assertEqual(self.path.stat().st_mtime_ns, stamp)
        self.assertEqual(self.path.read_bytes(), b'preserve this marker')
        self.assertEqual(self.checkpoint.read_bytes(), before)
        self.save('paused')
        self.assertIn('Supervisor paused.', auto_live.request_pause(self.root))
        self.assertTrue(self.path.exists())

    def test_viewing_never_creates_a_marker_or_reports_an_early_pause(self):
        self.assertIsNone(auto_live.pause_status(self.root, dict(status='running')))
        self.assertFalse(self.path.exists())
        self.path.touch()
        self.assertIn('Waiting', auto_live.pause_status(self.root, dict(status='running')))
        self.assertIn('Supervisor paused.', auto_live.pause_status(self.root, dict(status='paused')))

    def test_inactive_and_damaged_checkpoints_do_not_pause_a_future_run(self):
        self.save('paused')
        self.assertIn('Supervisor paused.', auto_live.request_pause(self.root))
        self.save('idle')
        with self.assertRaises(ValueError):
            auto_live.request_pause(self.root)
        self.checkpoint.write_text('{"status":"running"}')
        with self.assertRaises(ValueError):
            auto_live.request_pause(self.root)
        self.assertFalse(self.path.exists())

    def test_linked_path_does_not_redirect_a_request(self):
        other = self.root/'elsewhere'
        self.path.symlink_to(other)
        with self.assertRaises(ValueError):
            auto_live.request_pause(self.root)
        self.path.unlink()
        self.path.parent.rmdir()
        other.mkdir()
        self.path.parent.symlink_to(other, target_is_directory=True)
        with self.assertRaises(ValueError):
            auto_live.request_pause(self.root)
        self.assertFalse((other/'pause').exists())


class RecoveryTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.owner = '33:3406'
        self.source = 'src/Scene/Example.cpp'
        self.control = '33:16549'
        self.checkpoint = 'b'*64
        self.queue = self.root/'state/auto-pool/units'/self.owner
        self.ledger = self.root/'state/auto-evidence/ledger.json'
        profile = dict(program='bf2-linux-ia32', program_sha256='a'*64)
        item = dict(unit=self.owner, symbol=self.control, size=48, address=1024, prototype='Example::draw(int)')
        plan = dict(profile=profile, units={self.owner: self.source}, pilot=[], remainder=[item])
        atomic_json(self.queue/'plan.json', plan)
        row = dict(symbol=self.control, size=48, state='different', percentage=42.0, covered=False)
        unit = dict(source=self.source, checkpoint=self.checkpoint, measured=True, mapped=False, functions=[row])
        tasks = [dict(consumer=self.owner, snapshot=self.checkpoint, symbol=f'33:{i}', emitter=self.owner,
                      action='check local binding', measured=[], share=12.0) for i in range(401, 405)]
        doc = dict(**profile, version=1, units={self.owner: unit}, ready=[], weak_tasks=tasks,
                   summary=dict(weak_tasks=len(tasks)))
        atomic_json(self.ledger, dict(doc, checksum=digest(doc)))
        self.run = dict(snapshot=self.checkpoint, type_trials={}, finished={})
        self.save()
        self.state = dict(status='running', passes=8, dispatched=12, before='c'*64, last={}, claims={},
                          attribution=dict(run='d'*32),
                          activity=dict(phase='queue checks', built=10, cached=5, failed=0))
        self.view = auto_live.Recovery(self.root)

    def save(self):
        atomic_json(self.queue/'run.json', self.run)

    def poll(self):
        return lines(self.view.poll(self.state, pid='123'))

    def trial(self, sid, status='accepted', **extra):
        trial = dict(kind='reference-family', type='provider '+sid, symbol=self.control, owners=[self.owner],
                     headers=['src/Scene/Example.h'], status=status, **extra)
        if status == 'accepted':
            trial.update(members=[sid], before_snapshot=self.run['snapshot'], snapshot=digest(trial))
            self.run['snapshot'] = trial['snapshot']
        self.run['type_trials'][digest(trial)] = trial
        self.save()

    def test_existing_trials_are_baseline_and_new_member_is_not_the_control(self):
        self.trial('33:811')
        self.poll()
        self.trial('33:812')
        events = self.poll()
        result, = [line for line in events if '33:812' in line]
        self.assertIn('Example.cpp', result)
        self.assertIn('accepted', result.lower())
        self.assertNotIn(self.control, result)
        self.assertNotIn('33:811', str(events))
        self.assertNotIn('33:812', str(self.poll()))

    def test_invalid_queue_does_not_forget_prior_results_or_repeat_diagnostics(self):
        self.poll()
        self.trial('33:901', status='rejected', reason='queue build failed\n/checkout/src/Scene/Example.h:4: '
                   'error: missing declaration\n\x1b[2Jprivate compiler output')
        result, = [line for line in self.poll() if '33:901' in line]
        self.assertIn('rejected', result.lower())
        self.assertNotIn('private compiler output', result)
        self.assertNotIn('\x1b', result)
        self.assertNotIn('\n', result)
        (self.queue/'run.json').write_bytes(b'{"type_trials":')
        self.poll()
        self.trial('33:902')
        events = self.poll()
        self.assertIn('33:902', str(events))
        self.assertNotIn('33:901', str(events))

    def test_saved_body_has_the_owning_file_and_method(self):
        self.poll()
        for line in (f'Recompiling saved body {self.control} changed inputs 2',
                     f'Saved body {self.control} rejected 52.3'):
            with self.subTest(line=line):
                text = self.view.annotate(line)
                self.assertIn('Example.cpp', text)
                self.assertIn('Example::draw', text)
                self.assertIn(self.control, text)

    def test_matching_worker_pid_required_for_active_function(self):
        self.poll()
        self.state['activity']['phase'] = 'workers'
        self.run['active'] = dict(pid=999, phase='remainder', symbol=self.control)
        self.save()
        self.assertNotIn('Example::draw', str(self.poll()+lines(self.view.summary())))
        self.run['active']['pid'] = 123
        self.save()
        self.assertIn('Example::draw', str(self.poll()+lines(self.view.summary())))

    def test_completed_build_only_reported_when_counts_move(self):
        self.poll()
        self.state['activity'].update(built=11, last_build=dict(unit=self.owner, status='built'))
        events = self.poll()
        self.assertIn('Example.cpp', str(events))
        self.assertNotIn('Example.cpp', str(self.poll()))
        self.state['activity']['built'] += 1
        self.assertIn('Example.cpp', str(self.poll()))

    def test_dependency_summary_comes_from_checked_ledger(self):
        self.poll()
        summary = ' '.join(lines(self.view.summary()))
        self.assertRegex(summary, r'\b4\b')
        damaged = json.loads(self.ledger.read_bytes())
        damaged['weak_tasks'] *= 10
        damaged['summary']['weak_tasks'] = 40
        atomic_json(self.ledger, damaged)
        self.poll()
        self.assertNotRegex(' '.join(lines(self.view.summary())), r'\b40\b')

    def test_opening_mid_run_labels_previous_pass_and_resets_counters_on_new_run(self):
        self.trial('33:401')
        self.state['last'] = dict(local_search=[dict(kind='reference-family', type='provider 33:401',
                                                    symbol=self.control, unit=self.owner, status='accepted')],
                                  recompiles=dict(accepted=0, attempted=5, deferred=3),
                                  owner_trials={self.owner: 2}, accepted=[self.owner], partial_units=[self.owner])
        opened = self.poll()
        prior, = [line for line in opened if '33:401' in line]
        self.assertIn('pass 8', prior)
        self.assertNotIn(self.control, prior)
        self.assertTrue(any('partial' in line and 'Example.cpp' in line for line in opened))
        self.assertTrue(any('3 deferred' in line for line in opened))
        self.assertFalse(any(tag == 'LOCAL' for tag, _ in self.view.summary()))
        self.assertNotIn('33:401', str(self.poll()))
        self.trial('33:402')
        self.assertIn('33:402', str(self.poll()))
        self.assertTrue(any(tag == 'LOCAL' for tag, _ in self.view.summary()))
        self.state.update(last={}, passes=0, attribution=dict(run='e'*32))
        self.assertNotIn('33:402', str(self.poll()))
        self.assertFalse(any(tag == 'LOCAL' for tag, _ in self.view.summary()))

    def test_waiting_list_excludes_stale_work_and_never_appears_active(self):
        doc = json.loads(self.ledger.read_bytes())
        doc.pop('checksum')
        doc['weak_tasks'][0].update(snapshot='e'*64, share=20)
        doc['weak_tasks'][2].update(share=18)
        atomic_json(self.ledger, dict(doc, checksum=digest(doc)))
        self.poll()
        pending = self.view.waiting()
        self.assertEqual(len(pending), 3)
        self.assertTrue(all(tag == 'QUEUED' for tag, _ in pending))
        self.assertNotIn('33:401', str(pending))
        self.assertIn('33:403', str(self.view.waiting(limit=1)))
        self.assertNotIn('33:403', str(lines(self.view.summary())))

    def test_single_file_staging_is_observed_once_and_never_assumed_for_multiple_sources(self):
        self.poll()
        one = dict(kind='source', source=self.source)
        two = dict(kind='source', source='src/Second.cpp')
        work = self.root/'cache/work'
        atomic_json(work/'calibration-probe/build.json', dict(units={self.owner: one}))
        atomic_json(work/'calibration-group/build.json', dict(units={self.owner: one, '33:123': two}))
        events = self.poll()
        staged, = [line for line in events if 'STAGING' in line]
        self.assertIn('Example.cpp', staged)
        self.assertNotIn('Second.cpp', str(events))
        self.assertNotIn('STAGING', str(self.poll()))

    def test_worker_may_already_be_active_when_lock_becomes_visible(self):
        self.run['active'] = dict(pid=123, phase='remainder', symbol=self.control)
        self.save()
        self.assertNotIn('WORKER', str(self.view.poll(self.state, pid=None)))
        self.assertIn('Example::draw', str(self.poll()+lines(self.view.summary())))
        self.view.poll(self.state, pid=None)
        self.assertNotIn('WORKER', str(self.view.summary()))

    def test_log_annotation_distinguishes_files_from_functions_without_writes(self):
        def files():
            return {p: p.read_bytes() for p in self.root.rglob('*') if p.is_file()}

        before = files()
        self.poll()
        line = f'Emission {self.owner} rejected no newly exact function'
        self.assertIn('Example.cpp', self.view.annotate(line))
        self.assertEqual(self.view.annotate(f'Emission {self.control} rejected'), f'Emission {self.control} rejected')
        self.assertEqual(self.view.annotate('Automatic pass 2 jobs reserved 1'), 'Automatic pass 2 jobs reserved 1')
        self.view.summary()
        self.view.waiting()
        self.assertEqual(files(), before)

    def test_bad_first_read_does_not_replay_old_trials(self):
        self.trial('33:811')
        (self.queue/'run.json').write_text('{')
        self.poll()
        self.save()
        self.assertNotIn('33:811', str(self.poll()))
        self.trial('33:812')
        self.assertIn('33:812', str(self.poll()))

    def test_gains_separate_from_private_bytes_and_overlaps(self):
        from unittest.mock import patch
        doc = json.loads(self.ledger.read_bytes())
        del doc['checksum']
        rows = doc['units'][self.owner]['functions']
        rows[0]['state'] = 'exact'
        rows.append(dict(rows[0], symbol='33:50'))
        rows.append(dict(rows[0], symbol='33:51', covered=True))
        spans = {self.control: (100, 48), '33:50': (120, 48), '33:51': (900, 48)}
        atomic_json(self.ledger, dict(doc, checksum=digest(doc)))
        with patch.object(auto_live, '_name_index', return_value=({}, spans)):
            self.poll()
        self.assertEqual(self.view.private, '68 B / 2 functions')
        self.view.production = 777, 60
        self.view.first = 731, 58
        summary = str(self.view.summary())
        self.assertIn('777 B (+46)', summary)
        self.assertIn('60 functions (+2)', summary)
        self.assertIn('68 B / 2 functions', summary)
