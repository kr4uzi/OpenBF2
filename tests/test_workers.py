"""Command jobs use invented candidates and an injected engine compare hook."""
import copy
import csv
import json
import os
import resource
from pathlib import Path
import signal
import subprocess
import sys
import time
from unittest.mock import patch

from recon import workers as w
from recon.config import Config, ReconError
from recon.lifetime import CommandInterrupted
from recon.state import State
from support import RootCase
import test_worker_config as config_fixtures


class WorkerTests(RootCase):
    fixture_config = config_fixtures.WorkerConfigTests.fixture

    def fixture(self, code):
        c = self.fixture_config()
        script = self.root/'fake_command.py'
        script.write_text('from pathlib import Path\nimport os, sys, time, subprocess, signal\n'+code)
        for model in c.data['models'].values():
            model['argv'] = [sys.executable, str(script), 'MODEL', 'EFFORT', '{job}', '{prompt}']
        return c

    def metadata(self, folder):
        return json.loads((folder/'job.json').read_text())

    def test_two_tries_are_compared_and_recorded_by_engine(self):
        c = self.fixture('''
for n in (1,2):
    source = Path('answer.md'); source.write_text('body '+str(n))
    subprocess.run([str(Path('try.sh').absolute()), 'function', str(source)], check=True)
print('worker finished')
''')
        folder = w.create_job(c, 'small', ['function'])
        calls = []
        def compare(function, path):
            calls.append((function, path.read_text()))
            return '50% different\n' if len(calls) == 1 else '100% exact\n'
        result = w.run(c, 'small', 'first', folder, compare)
        self.assertEqual(result['status'], 'completed')
        self.assertEqual(calls, [('function','body 1'), ('function','body 2')])
        self.assertIn('100% exact', (folder/'log.txt').read_text())
        self.assertEqual(len(self.metadata(folder)['results']), 2)
        self.assertEqual(result['exit_status'], 0)
        self.assertGreater(result['seconds'], 0)
        self.assertTrue((self.root/'state/attempts.csv').is_file())
        with (self.root/'state/attempts.csv').open() as stream:
            rows = list(csv.DictReader(stream))
        self.assertEqual([row['attempts'] for row in rows], ['1','2'])
        self.assertEqual([row['verdict'] for row in rows], ['50% different\n','100% exact\n'])
        self.assertEqual([row['model'] for row in rows], ['first','first'])

    def test_outside_candidate_is_rejected_without_compare(self):
        c = self.fixture("Path('candidate.cpp').write_text('untrusted')\n")
        folder = w.create_job(c, 'small', ['function'])
        with patch('builtins.print'), self.assertRaisesRegex(ReconError, 'outside try/'):
            w.run(c, 'small', 'first', folder, lambda *a: self.fail('outside candidate compared'))
        self.assertEqual(self.metadata(folder)['status'], 'failed')

    def test_link_in_try_never_reaches_hook(self):
        c = self.fixture("Path('try/function').symlink_to(Path('packet/function').absolute(), target_is_directory=True)\n")
        folder = w.create_job(c, 'small', ['function'])
        with self.assertRaisesRegex(ReconError, 'link'):
            w.run(c, 'small', 'first', folder, lambda *a: self.fail('link compared'))

    def test_job_escape_and_linked_job_refused(self):
        c = self.fixture('pass\n')
        for folder in (self.root, self.root/'state/jobs/../escape', self.root/'elsewhere/job'):
            with self.subTest(folder=folder), self.assertRaisesRegex(ReconError, 'direct folder'):
                w.create_job(c, 'small', ['f'], identifier=str(folder))
        folder = w.create_job(c, 'small', ['f'])
        linked = folder.with_name('linked'); linked.symlink_to(folder, target_is_directory=True)
        with self.assertRaisesRegex(ReconError, 'links'):
            w.run(c, 'small', 'first', linked)

    def test_timeout_ends_whole_process_group_including_stubborn_child(self):
        c = self.fixture('''
child = subprocess.Popen([sys.executable, '-c', 'import signal,time; signal.signal(signal.SIGTERM,signal.SIG_IGN); time.sleep(.6); open("answer.md","w").write("child survived")'])
while True: time.sleep(.1)
''')
        c.data['models']['first']['time_limit'] = .15
        folder = w.create_job(c, 'small', ['function'])
        result = w.run(c, 'small', 'first', folder, trial=True)
        self.assertEqual(result['status'], 'timeout')
        time.sleep(.65)
        self.assertFalse((folder/'answer.md').exists(), 'descendant survived timeout')
        self.assertIsNotNone(result['exit_status'])
        self.assertEqual(self.metadata(folder)['status'], 'timeout')

    def test_limit_message_pauses_then_uses_other_model(self):
        c = self.fixture("print('LIMIT usage exhausted' if sys.argv[1]=='fixture-model' else 'ready')\nsys.exit(1 if sys.argv[1]=='fixture-model' else 0)\n")
        c.local['models']['second']['model'] = 'other-fixture'
        folder, result = w.dispatch(c, 'small', ['function'], trial=True)
        self.assertEqual([run['model'] for run in self.metadata(folder)['runs']], ['first','second'])
        self.assertEqual(result['status'], 'completed')
        pauses = w.worker_status(c)['pauses']
        self.assertIn('first', pauses)
        self.assertEqual(pauses['first']['seconds'], 60)
        self.assertEqual(self.metadata(folder)['runs'][0]['limit_message'], 'LIMIT')
        w.pause(c, 'first')
        self.assertEqual(w.worker_status(c)['pauses']['first']['seconds'], 120)
        self.assertEqual(w.choose(c, 'small'), 'second')
        with self.assertRaisesRegex(ReconError, 'paused'):
            w.run(c, 'small', 'first', w.create_job(c, 'small', ['other']))
        w.pause(c, 'second')
        with self.assertRaisesRegex(ReconError, 'all models paused'):
            w.choose(c, 'small')

    def test_round_robin_is_persisted_and_expired_pause_returns(self):
        c = self.fixture('pass\n')
        self.assertEqual([w.choose(c, 'small') for _ in range(3)], ['first','second','first'])
        w.pause(c, 'second')
        self.assertEqual(w.choose(c, 'small'), 'first')
        with patch('recon.workers.time.time', return_value=time.time()+61):
            self.assertEqual(w.choose(c, 'small'), 'second')

    def test_resume_interrupted_job_keeps_folder_and_returns_lease(self):
        c = self.fixture("Path('answer.md').write_text('best attempt')\n")
        folder = w.create_job(c, 'small', ['function'])
        real = w.inspect_job
        count = 0
        def interrupt(*args, **limits):
            nonlocal count
            count += 1
            if count == 3: raise CommandInterrupted()
            return real(*args, **limits)
        c.data['models']['first']['argv'] = [sys.executable, '-c', 'import time; time.sleep(10)']
        with patch('recon.workers.inspect_job', side_effect=interrupt), self.assertRaises(CommandInterrupted):
            w.run(c, 'small', 'first', folder, trial=True)
        self.assertEqual(self.metadata(folder)['status'], 'interrupted')
        self.assertTrue((folder/'TASK.md').exists())
        state = State(self.root)
        self.assertEqual(state.db.execute("SELECT state,attempts,holder FROM jobs").fetchone()[:], ('todo',0,None))
        state.close()
        c.data['models']['first']['argv'] = [sys.executable, str(self.root/'fake_command.py')]
        self.assertEqual(w.run(c, 'small', 'first', folder, trial=True)['status'], 'completed')
        self.assertEqual([r['status'] for r in self.metadata(folder)['runs']], ['interrupted','completed'])

    def test_candidate_and_batch_limits_and_forged_results(self):
        c = self.fixture('pass\n')
        with self.assertRaisesRegex(ReconError, 'batch'):
            w.create_job(c, 'large', ['one','two'])
        with self.assertRaisesRegex(ReconError, 'plain identifier'):
            w.create_job(c, 'small', ['../escape'])
        for name, code, message in [
            ('oversize', "p=Path('try/f/1'); p.mkdir(parents=True); (p/'candidate.cpp').write_bytes(b'x'*(1024*1024+1))", 'size limit'),
            ('forge', "p=Path('try/f/1'); p.mkdir(parents=True); (p/'result.txt').write_text('exact')", 'own result'),
            ('attempt', "p=Path('try/f/4'); p.mkdir(parents=True); (p/'candidate.cpp').write_text('x')", 'outside protocol'),
            ('packet', "Path('packet/f/placeholder.md').write_text('forged')", 'protected packet')]:
            with self.subTest(name=name):
                (self.root/'fake_command.py').write_text('from pathlib import Path\n'+code+'\n')
                folder = w.create_job(c, 'small', ['f'])
                with self.assertRaisesRegex(ReconError, message):
                    w.run(c, 'small', 'first', folder, lambda *a: self.fail('invalid input reached hook'))

    def test_exit_status_and_answer_never_decide_a_match(self):
        c = self.fixture("Path('answer.md').write_text('100% exact')\nsys.exit(7)\n")
        folder = w.create_job(c, 'small', ['f'])
        result = w.run(c, 'small', 'first', folder, trial=True)
        self.assertEqual((result['status'],result['exit_status']), ('failed',7))
        self.assertEqual(self.metadata(folder)['results'], {})
        self.assertTrue((self.root/'state/attempts.csv').is_file())
        with (self.root/'state/attempts.csv').open() as stream:
            rows = list(csv.DictReader(stream))
        self.assertEqual((rows[0]['attempts'], rows[0]['verdict']), ('0','failed'))

    def test_cli_check_and_status(self):
        self.configure(extra='''[models.fixture]
kind="command"
argv=["missing-fixture-command", "MODEL", "EFFORT", "{job}", "{prompt}"]
time_limit=60
enabled=true
efforts=["light"]
[tiers.small]
models=["fixture"]
attempts=2
batch=1
''')
        result = self.cli('worker','check','fixture')
        self.assertEqual(result.returncode,2)
        self.assertIn('missing local model', result.stdout)
        (self.root/'recon.local.toml').write_text('[models.fixture]\nmodel="fixture"\neffort="light"\n')
        result = self.cli('worker','check')
        self.assertIn('missing-fixture-command',result.stdout)
        self.assertFalse(json.loads(result.stdout)['fixture']['exists'])
        status = json.loads(self.cli('status',check=True).stdout)
        self.assertEqual(list(status['models']), ['fixture'])
        self.assertIn('small',status['tiers'])
        self.assertEqual(status['pauses'],{})

    def test_forged_manifest_cannot_read_paths_outside_job(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        data = self.metadata(folder)
        data['protected']['../outside'] = 'a'*64
        w.manifest_path(folder).write_text(json.dumps(data))
        with self.assertRaisesRegex(ReconError, 'invalid manifest'):
            w.run(c, 'small', 'first', folder, trial=True)

    def test_compare_reads_snapshot_and_unsupported_hook_makes_no_claim(self):
        c = self.fixture("p=Path('try/f/1'); p.mkdir(parents=True); (p/'candidate.cpp').write_text('body')\nwhile not (p/'result.txt').exists(): time.sleep(.01)\n")
        folder = w.create_job(c, 'small', ['f'])
        def compare(function, candidate):
            self.assertNotIn(folder, candidate.parents)
            self.assertEqual(candidate.read_text(), 'body')
            return '42% different\n'
        w.run(c, 'small', 'first', folder, compare)
        folder = w.create_job(c, 'small', ['f'])
        with self.assertRaisesRegex(ReconError, 'no real comparison'):
            w.run(c, 'small', 'first', folder)
        self.assertFalse((folder/'log.txt').exists())
        self.assertFalse((self.root/'results').exists())

    def test_cli_run_uses_existing_job_and_can_mark_it_trial(self):
        c = self.fixture('print("fixture output")\n')
        # A new Config reads only fake command settings written into this fixture.
        p = self.root/'recon.toml'
        p.write_text(p.read_text()+'''\n[models.fixture]
kind="command"
argv=['''+json.dumps(sys.executable)+','+json.dumps(str(self.root/'fake_command.py'))+''']
time_limit=60
enabled=true
efforts=["light"]
[tiers.small]
models=["fixture"]
attempts=2
batch=1
''')
        (self.root/'recon.local.toml').write_text('[models.fixture]\nmodel="fixture"\neffort="light"\n')
        c = Config(self.root)
        for trial in (True, False):
            with self.subTest(trial=trial):
                folder = w.create_job(c, 'small', ['f'])
                result = self.cli('worker','run','--tier','small','--model','fixture','--job',str(folder),
                                  *(['--trial'] if trial else []))
                if not trial:
                    self.assertEqual(result.returncode, 2)
                    self.assertIn('no real comparison', result.stderr)
                    self.assertFalse((folder/'log.txt').exists())
                    self.assertFalse((self.root/'results').exists())
                    continue
                self.assertEqual(result.returncode, 0)
                self.assertEqual(json.loads(result.stdout[result.stdout.index('{'):])['status'],'completed')
                self.assertIn('fixture output',(folder/'log.txt').read_text())
                self.assertEqual(self.metadata(folder)['trial'], trial)
                self.assertEqual((self.root/'results').exists(), not trial)

    def test_job_byte_and_entry_boundaries_target_their_own_caps(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        data = self.metadata(folder)
        paths = list(folder.rglob('*'))
        total = sum(p.stat().st_size for p in paths if p.is_file())
        with patch.object(w, 'MAX_JOB_BYTES', total), patch.object(w, 'MAX_ENTRIES', len(paths)):
            self.assertEqual(w.inspect_job(folder, data, 3), [])
        with patch.object(w, 'MAX_JOB_BYTES', total-1), self.assertRaisesRegex(ReconError,'total size limit'):
            w.inspect_job(folder,data,3)
        with patch.object(w, 'MAX_ENTRIES', len(paths)-1), self.assertRaisesRegex(ReconError,'entry limit'):
            w.inspect_job(folder,data,3)

    def test_large_external_state_file_has_no_child_resource_limits(self):
        import resource
        limits = {name: resource.getrlimit(getattr(resource, name))
                  for name in dir(resource) if name.startswith('RLIMIT_')}
        c = self.fixture("""
import json, resource
Path(__file__).with_name('external-state').write_bytes(b'x'*65536)
Path('answer.md').write_text(json.dumps({name: resource.getrlimit(getattr(resource, name))
    for name in dir(resource) if name.startswith('RLIMIT_')}))
""")
        folder = w.create_job(c, 'small', ['f'])
        with patch.object(w, 'MAX_LOG_BYTES', 2048):
            result = w.run(c, 'small', 'first', folder, trial=True)
        self.assertEqual(result['status'], 'completed')
        self.assertEqual((self.root/'external-state').stat().st_size, 65536)
        self.assertEqual(json.loads((folder/'answer.md').read_text()),
                         {name: list(value) for name, value in limits.items()})

    def test_large_stdout_and_stderr_are_drained_and_log_has_one_marker(self):
        c = self.fixture("""
sys.stdout.buffer.write(b'x'*2048); sys.stdout.flush()
sys.stderr.buffer.write(b'y'*(4*1024*1024)); sys.stderr.flush()
Path('answer.md').write_text('finished writing')
""")
        folder = w.create_job(c, 'small', ['f'])
        with patch.object(w, 'MAX_LOG_BYTES', 2048):
            result = w.run(c, 'small', 'first', folder, trial=True)
        self.assertEqual(result['status'], 'completed')
        self.assertTrue(result['log_truncated'])
        self.assertTrue(self.metadata(folder)['runs'][0]['log_truncated'])
        self.assertEqual((folder/'log.txt').read_bytes(), b'x'*2048+w.LOG_TRUNCATION_MARKER)
        self.assertEqual((folder/'answer.md').read_text(), 'finished writing')

    def test_log_at_bound_is_not_truncated(self):
        c = self.fixture("sys.stdout.buffer.write(b'x'*2048)\n")
        folder = w.create_job(c, 'small', ['f'])
        with patch.object(w, 'MAX_LOG_BYTES', 2048):
            result = w.run(c, 'small', 'first', folder, trial=True)
        self.assertEqual(result['status'], 'completed')
        self.assertFalse(result['log_truncated'])
        self.assertEqual((folder/'log.txt').read_bytes(), b'x'*2048)

    def test_current_run_buffer_detects_limits_independent_of_log_budget(self):
        c = self.fixture("print('x'*4096+'LIMIT'); sys.exit(1)\n")
        folder = w.create_job(c, 'small', ['f'])
        (folder/'log.txt').write_bytes(b'x'*2048)
        with patch.object(w, 'MAX_LOG_BYTES', 2048):
            result = w.run(c, 'small', 'first', folder, trial=True)
        self.assertEqual(result['status'], 'limited')
        self.assertEqual(result['limit_message'], 'LIMIT')
        self.assertNotIn(b'LIMIT', (folder/'log.txt').read_bytes())

    def test_resumed_log_stays_bounded_and_retains_only_one_marker(self):
        c = self.fixture("print('x'*4096); sys.exit(1)\n")
        folder = w.create_job(c, 'small', ['f'])
        with patch.object(w, 'MAX_LOG_BYTES', 2048):
            for _ in range(2):
                result = w.run(c, 'small', 'first', folder, trial=True)
                self.assertEqual(result['status'], 'failed')
                self.assertTrue(result['log_truncated'])
        self.assertEqual((folder/'log.txt').read_bytes(), b'x'*2048+w.LOG_TRUNCATION_MARKER)

    def test_pipe_drains_during_comparison(self):
        c = self.fixture("""
p=Path('try/f/1'); p.mkdir(parents=True); (p/'candidate.cpp').write_text('body')
time.sleep(.1)
sys.stdout.buffer.write(b'x'*(4*1024*1024)); sys.stdout.flush()
Path('answer.md').write_text('drained')
while not (p/'result.txt').exists(): time.sleep(.01)
""")
        folder = w.create_job(c, 'small', ['f'])
        def compare(function, candidate):
            deadline = time.monotonic()+5
            while not (folder/'answer.md').exists():
                if time.monotonic() >= deadline:
                    self.fail('output blocked the command during comparison')
                time.sleep(.01)
            return '42% different\n'
        with patch.object(w, 'MAX_LOG_BYTES', 2048):
            self.assertEqual(w.run(c, 'small', 'first', folder, compare)['status'], 'completed')

    def test_signalled_command_records_signal_name(self):
        c = self.fixture('signal.signal(signal.SIGXFSZ, signal.SIG_DFL)\nos.kill(os.getpid(), signal.SIGXFSZ)\n')
        folder = w.create_job(c, 'small', ['f'])
        result = w.run(c, 'small', 'first', folder, trial=True)
        self.assertEqual((result['status'], result['exit_status'], result['signal']),
                         ('failed', -signal.SIGXFSZ, 'SIGXFSZ'))
        self.assertEqual(self.metadata(folder)['runs'][0]['signal'], 'SIGXFSZ')

    def test_grandchild_holding_pipe_cannot_delay_group_cleanup(self):
        c = self.fixture("""
subprocess.Popen([sys.executable, '-c', '''import subprocess,sys
child = subprocess.Popen([sys.executable, '-c', 'import signal,time; signal.signal(signal.SIGTERM,signal.SIG_IGN); time.sleep(30)'])
print('grandchild started', flush=True)
'''])
time.sleep(.1)
""")
        folder = w.create_job(c, 'small', ['f'])
        started = time.monotonic()
        result = w.run(c, 'small', 'first', folder, trial=True)
        self.assertLess(time.monotonic()-started, 3)
        self.assertEqual(result['status'], 'completed')
        self.assertIn('grandchild started', (folder/'log.txt').read_text())

    def test_pipe_closes_after_bounded_wait_when_holder_escapes_group(self):
        c = self.fixture("""
child = subprocess.Popen([sys.executable, '-c', 'import time; time.sleep(30)'], start_new_session=True)
Path('answer.md').write_text(str(child.pid))
""")
        folder = w.create_job(c, 'small', ['f'])
        started = time.monotonic()
        try:
            result = w.run(c, 'small', 'first', folder, trial=True)
            self.assertLess(time.monotonic()-started, 3)
            self.assertEqual(result['status'], 'escaped')
            self.assertIn('EOF', result['reason'])
            with self.assertRaisesRegex(ReconError, 'escaped job'):
                w.run(c, 'small', 'first', folder, trial=True)
        finally:
            if (folder/'answer.md').exists():
                os.kill(int((folder/'answer.md').read_text()), signal.SIGKILL)

    def test_trial_dispatch_marks_job_comparison_and_process_rows_without_receipts(self):
        c = self.fixture("""
p=Path('try/f/1'); p.mkdir(parents=True); (p/'candidate.cpp').write_text('body')
while not (p/'result.txt').exists(): time.sleep(.01)
""")
        folder, result = w.dispatch(c, 'small', ['f', 'other'], lambda *args: '42% different\n', trial=True)
        self.assertEqual(result['status'], 'completed')
        self.assertTrue(self.metadata(folder)['trial'])
        self.assertFalse((self.root/'results').exists())
        with (self.root/'state/attempts.csv').open() as stream:
            rows = list(csv.DictReader(stream))
        self.assertEqual([(r['function'], r['trial']) for r in rows], [('f', 'true'), ('other', 'true')])
        state = State(self.root)
        self.addCleanup(state.close)
        self.assertTrue(json.loads(state.db.execute('SELECT payload FROM jobs').fetchone()[0])['trial'])
        self.assertTrue(json.loads(state.db.execute('SELECT result FROM attempts').fetchone()[0])['trial'])

    def test_trial_create_job_stays_trial_on_resume_without_flag(self):
        c = self.fixture('sys.exit(1)\n')
        folder = w.create_job(c, 'small', ['f'], trial=True)
        for _ in range(2):
            self.assertEqual(w.run(c, 'small', 'first', folder, trial=True)['status'], 'failed')
        self.assertFalse((self.root/'results').exists())
        self.assertTrue(self.metadata(folder)['trial'])
        with (self.root/'state/attempts.csv').open() as stream:
            self.assertEqual([r['trial'] for r in csv.DictReader(stream)], ['true', 'true'])

    def test_trial_cannot_convert_job_with_existing_runs(self):
        c = self.fixture('sys.exit(1)\n')
        folder = w.create_job(c, 'small', ['f'])
        metadata = w.read_job(folder)
        metadata['runs'].append(dict(status='failed'))
        w.save_job(folder, metadata)
        with self.assertRaisesRegex(ReconError, 'already-run'):
            w.run(c, 'small', 'first', folder, trial=True)
        self.assertFalse(self.metadata(folder)['trial'])

    def test_trial_leaves_existing_receipts_unchanged_on_model_fallback(self):
        c = self.fixture("print('LIMIT' if sys.argv[1]=='fixture-model' else 'ready')\nsys.exit(1 if sys.argv[1]=='fixture-model' else 0)\n")
        c.local['models']['second']['model'] = 'other-fixture'
        state = State(self.root)
        state.enqueue('unrelated', 'preserved')
        state.close()
        before = {p.relative_to(self.root): p.read_bytes() for p in (self.root/'results').rglob('*') if p.is_file()}
        folder, result = w.dispatch(c, 'small', ['f'], trial=True)
        self.assertEqual(result['status'], 'completed')
        self.assertEqual([r['status'] for r in self.metadata(folder)['runs']], ['limited', 'completed'])
        self.assertEqual(before, {p.relative_to(self.root): p.read_bytes()
                                 for p in (self.root/'results').rglob('*') if p.is_file()})
        with (self.root/'state/attempts.csv').open() as stream:
            self.assertEqual([r['trial'] for r in csv.DictReader(stream)], ['true', 'true'])

    def test_trial_refuses_preexisting_queue_definition_without_changing_manifest(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        state = State(self.root)
        state.enqueue('worker', folder.name, tier='small', payload={'folder': folder.name})
        # Simulate disposable state loss while retaining the queue receipt.
        state.db.execute('DELETE FROM jobs')
        state.close()
        before = self.metadata(folder)
        with self.assertRaisesRegex(ReconError, 'versioned definition'):
            w.run(c, 'small', 'first', folder, trial=True)
        self.assertEqual(self.metadata(folder), before)

    def test_trial_manifest_flag_must_be_boolean(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        data = self.metadata(folder)
        data['trial'] = 'false'
        w.manifest_path(folder).write_text(json.dumps(data))
        with self.assertRaisesRegex(ReconError, 'invalid manifest'):
            w.run(c, 'small', 'first', folder, trial=True)

    def test_old_manifest_and_attempt_csv_remain_readable(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        data = self.metadata(folder)
        del data['trial']
        w.manifest_path(folder).write_text(json.dumps(data))
        path = self.root/'state/attempts.csv'
        with path.open('w', newline='') as stream:
            writer = csv.writer(stream)
            writer.writerow(('time', 'function', 'tier', 'model', 'attempts', 'verdict', 'seconds'))
            writer.writerow((1, 'old', 'small', 'first', 1, '50%\ndifferent', 2))
        self.assertEqual(w.run(c, 'small', 'first', folder, trial=True)['status'], 'completed')
        with path.open(newline='') as stream:
            rows = list(csv.DictReader(stream))
        self.assertEqual([r['trial'] for r in rows], ['false', 'true'])
        self.assertEqual(rows[0]['verdict'], '50%\ndifferent')

    def test_worker_lease_does_not_take_another_queued_job(self):
        c = self.fixture('pass\n')
        state = State(self.root)
        state.enqueue('unrelated','earlier',tier=0,priority=100)
        state.close()
        folder = w.create_job(c,'small',['f'])
        w.run(c,'small','first',folder,trial=True)
        state = State(self.root)
        self.addCleanup(state.close)
        self.assertEqual(state.db.execute("SELECT state FROM jobs WHERE kind='unrelated'").fetchone()[0],'todo')
        self.assertEqual(state.db.execute("SELECT tier,state FROM jobs WHERE kind='worker'").fetchone()[:],('small','done'))

    def test_candidate_written_just_before_exit_is_still_compared(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c,'small',['f'])
        calls = []
        def compare(function, candidate):
            calls.append(candidate.read_text())
            return '25% different\n'
        real_start = subprocess.Popen
        def start(*args, **kwargs):
            proc = real_start(*args, **kwargs)
            observe = proc.poll
            def observe_exit():
                status = observe()
                if status is not None:
                    path = folder/'try/f/1'
                    path.mkdir(parents=True, exist_ok=True)
                    (path/'candidate.cpp').write_text('final body')
                return status
            proc.poll = observe_exit
            return proc
        with patch('recon.workers.subprocess.Popen', side_effect=start), patch('recon.workers.end_group', return_value=None):
            self.assertEqual(w._run(c,'small','first',folder,compare)['status'],'completed')
        self.assertEqual(calls,['final body'])
        self.assertEqual((folder/'try/f/1/result.txt').read_text(),'25% different\n')

    def test_directory_swapped_to_link_cannot_receive_engine_result(self):
        c = self.fixture("p=Path('try/f/1'); p.mkdir(parents=True); (p/'candidate.cpp').write_text('body')\nwhile not (p/'result.txt').exists(): time.sleep(.01)\n")
        folder = w.create_job(c,'small',['f'])
        outside = self.root/'outside'; outside.mkdir()
        (outside/'candidate.cpp').write_text('body')
        def compare(function, candidate):
            directory = folder/'try/f/1'
            (directory/'candidate.cpp').unlink(); directory.rmdir()
            directory.symlink_to(outside,target_is_directory=True)
            return '0% different\n'
        with self.assertRaisesRegex(ReconError,'worker path'):
            w.run(c,'small','first',folder,compare)
        self.assertFalse((outside/'result.txt').exists())

    def test_interrupted_result_publication_resumes_without_recomparing(self):
        c = self.fixture("p=Path('try/f/1'); p.mkdir(parents=True,exist_ok=True)\nif not (p/'candidate.cpp').exists(): (p/'candidate.cpp').write_text('body')\nwhile not (p/'result.txt').exists(): time.sleep(.01)\n")
        folder = w.create_job(c,'small',['f'])
        calls = []
        def compare(function,candidate):
            calls.append(function)
            return '75% different\n'
        def interrupt_publication(*args):
            self.assertIn('f/1', self.metadata(folder)['results'])
            raise CommandInterrupted()
        with patch('recon.workers.publish_result',side_effect=interrupt_publication), self.assertRaises(CommandInterrupted):
            w.run(c,'small','first',folder,compare)
        self.assertEqual(self.metadata(folder)['status'],'interrupted')
        self.assertFalse((folder/'try/f/1/result.txt').exists())
        try:
            resumed = w.run(c,'small','first',folder,compare)
        except ReconError as error:
            self.fail(f'saved engine verdict did not resume: {error}')
        self.assertEqual(resumed['status'], 'completed')
        self.assertEqual(calls,['f'])
        self.assertEqual((folder/'try/f/1/result.txt').read_text(),'75% different\n')
        with (self.root/'state/attempts.csv').open() as stream:
            rows = list(csv.DictReader(stream))
        self.assertEqual(rows[0]['attempts'], '1')
        self.assertEqual(rows[0]['verdict'], '75% different\n')


    def test_temporary_entry_and_depth_bounds_include_empty_files_and_links(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        data = self.metadata(folder)
        tmp = folder/'work/tmp'
        (tmp/'directory').mkdir()
        (tmp/'directory/empty').touch()
        outside = self.root/'outside'; outside.mkdir()
        (outside/'preserved').write_text('keep')
        (tmp/'link').symlink_to(outside, target_is_directory=True)
        self.assertEqual(w.inspect_job(folder, data, 3, tmp_entries=3, tmp_depth=2), [])
        with self.assertRaisesRegex(ReconError, 'temporary entry limit'):
            w.inspect_job(folder, data, 3, tmp_entries=2, tmp_depth=2)
        with self.assertRaisesRegex(ReconError, 'temporary depth limit'):
            w.inspect_job(folder, data, 3, tmp_entries=3, tmp_depth=1)
        w.empty_tmp(folder)
        self.assertEqual(list(tmp.iterdir()), [])
        self.assertEqual((outside/'preserved').read_text(), 'keep')

    def test_temporary_limits_fail_runs_even_at_immediate_exit_and_empty_tree(self):
        for pause in ('', 'time.sleep(10)'):
            for limit, code in (
                ('tmp_entries', "[Path('work/tmp/'+str(n)).touch() for n in range(3)]"),
                ('tmp_depth', "Path('work/tmp/a/b/c').mkdir(parents=True)")):
                with self.subTest(limit=limit, pause=pause):
                    c = self.fixture(code+'\n'+pause+'\n')
                    c.data['run'][limit] = 2
                    folder = w.create_job(c, 'small', ['f'])
                    try:
                        result = w.run(c, 'small', 'first', folder, trial=True)
                    except ReconError as error:
                        self.assertIn('temporary', str(error))
                    else:
                        self.assertEqual(result['status'], 'failed')
                        self.assertIn('temporary', result['reason'])
                    self.assertEqual(self.metadata(folder)['status'], 'failed')
                    self.assertEqual(list((folder/'work/tmp').iterdir()), [])

    def test_deep_temporary_inspection_and_cleanup_are_iterative(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        path = folder/'work/tmp'
        for _ in range(110):
            path /= 'd'
            path.mkdir()
        (path/'leaf').touch()
        old_limit = sys.getrecursionlimit()
        try:
            sys.setrecursionlimit(80)
            with self.assertRaisesRegex(ReconError, 'temporary depth limit'):
                w.inspect_job(folder, self.metadata(folder), 3)
            # Python 3.11's rmtree recurses; simulate its failure on newer runtimes.
            with patch.object(w.shutil, 'rmtree', side_effect=RecursionError('recursive cleanup')):
                w.empty_tmp(folder)
        finally:
            sys.setrecursionlimit(old_limit)
        self.assertEqual(list((folder/'work/tmp').iterdir()), [])

    def test_temporary_cleanup_refill_exhausts_operation_budget(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        tmp = folder/'work/tmp'
        rmdir = w.os.rmdir
        listings = 0

        def refill(name, **kwargs):
            nonlocal listings
            listings += 1
            if listings <= 100:
                (tmp/'refilled').touch()
            return rmdir(name, **kwargs)

        with patch.object(w.os, 'rmdir', side_effect=refill):
            with self.assertRaisesRegex(ReconError, str(folder)+'.*operation limit'):
                w.empty_tmp(folder, tmp_entries=1, tmp_depth=1)
        self.assertLess(listings, 100)
        w.empty_tmp(folder)

    def test_temporary_cleanup_depth_is_bounded(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        tmp = folder/'work/tmp'
        path = tmp
        for _ in range(5):
            path /= 'd'
            path.mkdir()
        with patch.object(w, 'MAX_TMP_CLEANUP_DEPTH', 4, create=True):
            with self.assertRaisesRegex(ReconError, str(folder)+'.*depth limit'):
                w.empty_tmp(folder)
        w.empty_tmp(folder)

    def test_temporary_cleanup_limit_marks_job_failed_before_and_after_launch(self):
        for before in (False, True):
            with self.subTest(before=before):
                c = self.fixture("Path('work/tmp/a/b/c').mkdir(parents=True)\n")
                folder = w.create_job(c, 'small', ['f'])
                if before:
                    (folder/'work/tmp/a/b/c').mkdir(parents=True)
                with patch.object(w, 'MAX_TMP_CLEANUP_DEPTH', 2):
                    with self.assertRaisesRegex(ReconError, str(folder)+'.*depth limit'):
                        w.run(c, 'small', 'first', folder, trial=True)
                self.assertEqual(self.metadata(folder)['status'], 'failed')
                w.empty_tmp(folder)

    def test_deep_temporary_cleanup_with_low_descriptor_limit(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        tmp = folder/'work/tmp'
        outside = self.root/'outside'; outside.mkdir()
        (outside/'keep').write_text('preserved')
        old_limit = resource.getrlimit(resource.RLIMIT_NOFILE)
        try:
            resource.setrlimit(resource.RLIMIT_NOFILE, (min(256, old_limit[0]), old_limit[1]))
            for _ in range(2):
                path = tmp
                for _ in range(300):
                    path /= 'd'
                    path.mkdir()
                (path/'leaf').touch()
                (path/'link').symlink_to(outside, target_is_directory=True)
                with self.assertRaisesRegex(ReconError, 'temporary depth limit'):
                    w.inspect_job(folder, self.metadata(folder), 3)
                w.empty_tmp(folder)
                self.assertEqual(list(tmp.iterdir()), [])
        finally:
            resource.setrlimit(resource.RLIMIT_NOFILE, old_limit)
            # Also remove the deep fixture if the regression fails on an older runtime.
            w.empty_tmp(folder)
        self.assertEqual((outside/'keep').read_text(), 'preserved')

    def test_cleanup_of_many_files_at_allowed_depth(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        path = folder/'work/tmp'
        for _ in range(9):
            path /= 'd'
            path.mkdir()
        for i in range(19991):
            (path/str(i)).touch()
        self.assertEqual(w.inspect_job(folder, self.metadata(folder), 3), [])
        w.empty_tmp(folder)
        self.assertEqual(list((folder/'work/tmp').iterdir()), [])

    def test_agent_tokens_use_current_tail_and_count_exact_functions(self):
        from recon.usage import summary
        c = self.fixture("p=Path('try/f/1'); p.mkdir(parents=True); (p/'candidate.cpp').write_text('body')\nprint('TOKENS 2,345')\n")
        c.data['models']['first']['tokens_pattern'] = r'TOKENS ([0-9,]+)'
        folder = w.create_job(c, 'small', ['f', 'g'], trial=True)
        with patch.object(w, 'MAX_LOG_BYTES', 16):
            record = w.run(c, 'small', 'first', folder, lambda *args: '100% exact\n')
        self.assertEqual(record['tokens'], 2345)
        stats = summary(c)['first']
        self.assertEqual((stats['runs'], stats['functions'], stats['exact_functions']), (1, 2, 1))
        self.assertEqual(stats['tokens_per_function'], 1172.5)
        other = w.create_job(c, 'small', ['f'], trial=True)
        c.data['models']['first']['tokens_pattern'] = r'ABSENT ([0-9]+)'
        self.assertIsNone(w.run(c, 'small', 'first', other)['tokens'])
        self.assertEqual(summary(c)['first']['unknown_token_runs'], 1)

    def test_agent_tokens_count_saved_exact_verdict_before_interrupted_publication(self):
        from recon.usage import summary
        c = self.fixture("p=Path('try/f/1'); p.mkdir(parents=True); (p/'candidate.cpp').write_text('body')\nwhile not (p/'result.txt').exists(): time.sleep(.01)\n")
        folder = w.create_job(c, 'small', ['f'], trial=True)
        with patch.object(w, 'publish_result', side_effect=CommandInterrupted()), self.assertRaises(CommandInterrupted):
            w.run(c, 'small', 'first', folder, lambda *args: '100% exact\n')
        self.assertEqual(summary(c)['first']['exact_functions'], 1)
        with (self.root/'state/attempts.csv').open() as stream:
            self.assertEqual(len(list(csv.DictReader(stream))), 1)
