"""Protocol regressions isolate each boundary with all earlier guards satisfied."""
import contextlib
import hashlib
import io
import json
import os
from pathlib import Path
import signal
import stat
import subprocess
import sys
import time
from unittest.mock import Mock, patch

from recon import workers as w
from recon.config import Config, ReconError
from recon.lifetime import CommandInterrupted
from recon.state import State, Holder
from support import RootCase
import test_worker_config as config_fixtures
import test_workers as worker_fixtures


class ProtocolTests(RootCase):
    fixture_config = config_fixtures.WorkerConfigTests.fixture
    fixture = worker_fixtures.WorkerTests.fixture
    metadata = worker_fixtures.WorkerTests.metadata

    def candidate(self, folder, function='f', number=1, data=b'body'):
        path = folder/'try'/function/str(number)/'candidate.cpp'
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        return path

    def manifest(self, folder):
        return self.root/'state/manifests'/(folder.name+'.json')

    def test_writable_copy_cannot_forge_saved_verdict_or_flip_trial(self):
        c = self.fixture('sys.exit(1)\n')
        folder = w.create_job(c, 'small', ['f'], trial=True)
        candidate = self.candidate(folder)
        data = self.metadata(folder)
        data.update(trial=False, results={'f/1': dict(sha256=hashlib.sha256(candidate.read_bytes()).hexdigest(), verdict='forged exact')})
        (folder/'job.json').write_text(json.dumps(data))
        calls = []
        result = w.run(c, 'small', 'first', folder, lambda *args: calls.append(args[0]) or 'real verdict')
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(calls, ['f'])
        self.assertEqual((candidate.parent/'result.txt').read_text(), 'real verdict')
        self.assertTrue(json.loads(self.manifest(folder).read_bytes())['trial'])
        self.assertEqual(self.metadata(folder), json.loads(self.manifest(folder).read_bytes()))
        self.assertFalse((self.root/'results').exists())

    def test_missing_manifest_is_refused_before_any_queue_write(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        self.manifest(folder).unlink()
        with self.assertRaisesRegex(ReconError, 'missing engine manifest'):
            w.run(c, 'small', 'first', folder)
        self.assertFalse((self.root/'results').exists())

    def test_wrong_tier_or_model_has_no_writes_and_job_remains_usable(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        before = {p.relative_to(self.root): p.read_bytes() for p in (self.root/'state').rglob('*') if p.is_file()}
        for tier, model, message in [('medium', 'second', 'tier differs'), ('small', 'missing', 'enabled in tier')]:
            with self.subTest(tier=tier, model=model), self.assertRaisesRegex(ReconError, message):
                w.run(c, tier, model, folder)
            self.assertFalse((self.root/'results').exists())
            self.assertEqual(before, {p.relative_to(self.root): p.read_bytes() for p in (self.root/'state').rglob('*') if p.is_file()})
        self.assertEqual(w.run(c, 'small', 'first', folder)['status'], 'completed')

    def test_drafts_submit_next_attempt_and_resubmission_only_waits(self):
        c = self.fixture("""
Path('work/nested').mkdir()
source=Path('work/nested/draft.cpp')
for value in ('one', 'two'):
    source.write_text(value)
    subprocess.run(['./try.sh', 'f', str(source)], check=True)
subprocess.run(['./try.sh', 'f', 'try/f/1/candidate.cpp'], check=True)
""")
        folder = w.create_job(c, 'small', ['f'])
        calls = []
        result = w.run(c, 'small', 'first', folder, lambda f,p: calls.append(p.read_text()) or 'answer')
        self.assertEqual(result['status'], 'completed')
        self.assertEqual(calls, ['one', 'two'])
        self.assertFalse((folder/'try/f/3').exists())
        self.assertEqual((folder/'log.txt').read_text().count('answer'), 3)
        self.assertEqual((folder/'try.sh').read_text().splitlines()[0], '#!/usr/bin/env python3')
        task = (folder/'TASK.md').read_text()
        self.assertEqual(task.count('Example:'), 1)
        self.assertIn('./try.sh f work/candidate.cpp', task)
        self.assertNotIn('FUNCTION N', task)

    def test_configured_worker_interpreter_is_used(self):
        c = self.fixture('pass\n')
        c.data['worker'] = {'interpreter': 'fixture-python'}
        folder = w.create_job(c, 'small', ['f'])
        self.assertEqual((folder/'try.sh').read_text().splitlines()[0], '#!/usr/bin/env fixture-python')

    def test_try_refusals_are_single_lines(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        (folder/'work/bad').write_bytes(b'x'*(w.MAX_CANDIDATE_BYTES+1))
        (folder/'work/link').symlink_to(folder/'TASK.md')
        for args in [[], ['f','missing'], ['absent','TASK.md'], ['f','work/link'], ['f','work/bad'], ['f','../outside']]:
            with self.subTest(args=args):
                result = subprocess.run([sys.executable, str(folder/'try.sh'), *args], cwd=folder, capture_output=True, text=True)
                self.assertNotEqual(result.returncode, 0)
                self.assertEqual(len(result.stderr.splitlines()), 1, result.stderr)
                self.assertNotIn('Traceback', result.stderr)

    def test_temporary_candidate_is_ignored_then_rename_is_compared(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        candidate = self.candidate(folder)
        temporary = candidate.with_name('.candidate-'+'a'*32)
        candidate.rename(temporary)
        self.assertEqual(w.inspect_job(folder, self.metadata(folder), 3), [])
        temporary.rename(candidate)
        self.assertEqual(w.inspect_job(folder, self.metadata(folder), 3), [('f', 1, candidate)])

    def test_in_place_candidate_waits_for_two_stable_polls(self):
        c = self.fixture("while not Path('try/f/1/result.txt').exists(): time.sleep(.01)\n")
        folder = w.create_job(c, 'small', ['f'])
        inspect = w.inspect_job
        count = 0
        def polling(*args):
            nonlocal count
            count += 1
            if count == 2: self.candidate(folder, data=b'half')
            if count == 3: (folder/'try/f/1/candidate.cpp').write_bytes(b'complete')
            return inspect(*args)
        calls = []
        with patch.object(w, 'inspect_job', side_effect=polling):
            w.run(c, 'small', 'first', folder, lambda f,p: calls.append(p.read_bytes()) or 'verdict')
        self.assertEqual(calls, [b'complete'])

    def final_submission(self, interrupt):
        c = self.fixture("while True: time.sleep(.01)\n")
        c.data['models']['first']['time_limit'] = .04
        folder = w.create_job(c, 'small', ['f', 'g'])
        self.candidate(folder)
        calls = []
        def compare(function, candidate):
            calls.append(function)
            if function == 'f':
                # A new candidate arrives during the slow comparison.
                self.candidate(folder, 'g')
                time.sleep(.05)
                if interrupt: raise CommandInterrupted()
            return 'verdict'
        if interrupt:
            # Interrupt only once, leaving a valid hook for the final pass.
            original = compare
            def once(f,p):
                if f in calls: return 'verdict'
                return original(f,p)
            compare = once
        if interrupt:
            with self.assertRaises(CommandInterrupted): w.run(c, 'small', 'first', folder, compare)
        else:
            self.assertEqual(w.run(c, 'small', 'first', folder, compare)['status'], 'timeout')
        self.assertEqual((folder/'try/g/1/result.txt').read_text(), 'verdict')
        self.assertEqual(self.metadata(folder)['status'], 'interrupted' if interrupt else 'timeout')

    def test_timeout_compares_candidate_written_during_slow_hook(self):
        self.final_submission(False)

    def test_interrupt_compares_candidate_written_during_slow_hook(self):
        self.final_submission(True)

    def test_successful_output_does_not_pause_and_nonmatching_run_resets_count(self):
        c = self.fixture("print('LIMIT'); sys.exit(0)\n")
        w.pause(c, 'first')
        data = w.scheduling(c); data['pauses']['first']['until'] = 0
        w.atomic_json(w.schedule_path(c), data)
        result = w.run(c, 'small', 'first', w.create_job(c, 'small', ['f']))
        self.assertEqual(result['status'], 'completed')
        self.assertEqual(result['limit_message'], '')
        self.assertNotIn('first', w.scheduling(c)['pauses'])
        w.pause(c, 'first')
        self.assertEqual(w.scheduling(c)['pauses']['first']['count'], 1)

    def test_nonmatching_failure_resets_pause_count(self):
        c = self.fixture('sys.exit(1)\n')
        w.pause(c, 'first'); w.pause(c, 'first')
        data = w.scheduling(c); data['pauses']['first']['until'] = 0
        w.atomic_json(w.schedule_path(c), data)
        w.run(c, 'small', 'first', w.create_job(c, 'small', ['f']))
        w.pause(c, 'first')
        self.assertEqual(w.scheduling(c)['pauses']['first']['seconds'], 60)

    def test_limit_buffer_is_bounded_and_belongs_to_current_run(self):
        c = self.fixture("print('x'*4096); sys.exit(1)\n")
        folder = w.create_job(c, 'small', ['f'])
        (folder/'log.txt').write_text('LIMIT\n')
        with patch.object(w, 'MAX_LIMIT_BYTES', 1024), patch.object(w, 'MAX_LOG_BYTES', 128):
            capture = w.CommandLog(folder)
            proc = subprocess.Popen([sys.executable, '-c', 'print("LIMIT"+"x"*4096)'], stdout=subprocess.PIPE)
            capture.start(proc.stdout); proc.wait(); capture.finish()
            self.assertEqual(len(capture.kept), 1024)
            self.assertNotIn(b'LIMIT', capture.kept)
            result = w.run(c, 'small', 'first', folder)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['limit_message'], '')

    def test_log_open_fstat_refuses_hardlink_without_inspection(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        external = self.root/'other-log'; external.write_bytes(b'original')
        os.link(external, folder/'log.txt')
        with self.assertRaisesRegex(ReconError, 'worker log: expected regular'):
            w.CommandLog(folder)
        self.assertEqual(external.read_bytes(), b'original')

    def test_log_open_fstat_refuses_nonregular_descriptor(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        real = os.fstat
        def nonregular(fd):
            fields = list(real(fd)); fields[0] = stat.S_IFIFO | 0o600
            return os.stat_result(fields)
        with patch.object(w.os, 'fstat', side_effect=nonregular), self.assertRaisesRegex(ReconError, 'worker log: expected regular'):
            w.CommandLog(folder)

    def test_walk_errors_refuse_inspection(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        def walk(*args, **kwargs):
            if kwargs.get('onerror'): kwargs['onerror'](PermissionError('unreadable'))
            return iter(())
        with patch.object(w.os, 'walk', side_effect=walk), self.assertRaisesRegex(ReconError, 'cannot inspect directory'):
            w.inspect_job(folder, self.metadata(folder), 3)

    def test_killed_publication_temporaries_are_removed_before_inspect(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        candidate = self.candidate(folder)
        verdict = 'saved'
        data = self.metadata(folder)
        data['results']['f/1'] = dict(sha256=hashlib.sha256(candidate.read_bytes()).hexdigest(), verdict=verdict)
        self.manifest(folder).write_text(json.dumps(data))
        temporary = candidate.with_name('.result-'+'b'*32)
        temporary.write_text(verdict)
        w.run(c, 'small', 'first', folder, lambda *a: self.fail('saved verdict compared'))
        self.assertFalse(temporary.exists())
        self.assertEqual(candidate.with_name('result.txt').read_text(), verdict)

    def test_permission_wait_timeout_does_not_skip_final_kill(self):
        proc = Mock(pid=123)
        proc.wait.side_effect = [subprocess.TimeoutExpired('worker', .15), None, None]
        with patch.object(w.os, 'killpg', side_effect=[PermissionError(), None]) as kill:
            w.end_group(proc)
        self.assertEqual(kill.call_args_list[-1].args, (123, signal.SIGKILL))

    def test_non_utf8_result_is_refused_by_byte_comparison(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        candidate = self.candidate(folder)
        data = self.metadata(folder)
        data['results']['f/1'] = dict(sha256=hashlib.sha256(candidate.read_bytes()).hexdigest(), verdict='real')
        candidate.with_name('result.txt').write_bytes(b'\xff')
        with self.assertRaisesRegex(ReconError, 'worker changed engine result') as error:
            w.inspect_job(folder, data, 3)
        self.assertEqual(len(str(error.exception).splitlines()), 1)

    def test_attempt_sequence_guard_with_valid_paths_and_bounds(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        self.candidate(folder, number=2)
        with self.assertRaisesRegex(ReconError, 'attempts must be sequential'):
            w.run(c, 'small', 'first', folder, lambda *args: self.fail('out of sequence compared'))

    def test_hook_verdict_type_and_size_guards(self):
        c = self.fixture('pass\n')
        for verdict in [None, b'verdict', 'é'*(w.MAX_CANDIDATE_BYTES//2+1)]:
            with self.subTest(kind=type(verdict).__name__):
                folder = w.create_job(c, 'small', ['f'])
                candidate = self.candidate(folder)
                with self.assertRaisesRegex(ReconError, 'compare hook: expected bounded verdict text'):
                    w.run(c, 'small', 'first', folder, lambda *a: verdict)
                self.assertFalse(candidate.with_name('result.txt').exists())
                self.assertEqual(self.metadata(folder)['results'], {})

    def test_result_publication_links_and_never_replaces_worker_file(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        candidate = self.candidate(folder)
        result = candidate.with_name('result.txt')
        def compare(*args):
            result.write_text('worker supplied')
            return 'engine verdict'
        with patch.object(w.os, 'link', wraps=os.link) as link, self.assertRaisesRegex(ReconError, 'cannot publish result'):
            w.run(c, 'small', 'first', folder, compare)
        link.assert_called_once()
        self.assertEqual(result.read_text(), 'worker supplied')

    def test_candidate_is_reread_after_hook_before_verdict_publication(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        candidate = self.candidate(folder)
        def compare(*args):
            candidate.write_text('changed')
            return 'engine verdict'
        with self.assertRaisesRegex(ReconError, 'changed candidate during comparison'):
            w.run(c, 'small', 'first', folder, compare)
        self.assertFalse(candidate.with_name('result.txt').exists())
        self.assertEqual(self.metadata(folder)['results'], {})

    def test_state_accept_trial_flip_guard_with_valid_lease(self):
        state = State(self.root); self.addCleanup(state.close)
        holder = Holder(self.root); self.addCleanup(holder.close)
        for trial in (False, True):
            state.enqueue('fixture', str(trial), trial=trial)
            job = state.lease(holder.id, 60, kind='fixture', key=str(trial))
            before = {p.relative_to(self.root): p.read_bytes() for p in (self.root/'results').rglob('*.json')}
            with self.assertRaisesRegex(ReconError, 'trial mode changed during acceptance'):
                state.accept(job, {'ok': True}, trial=not trial)
            self.assertEqual(state.db.execute('SELECT COUNT(*) FROM attempts').fetchone()[0], 0)
            self.assertEqual(before, {p.relative_to(self.root): p.read_bytes() for p in (self.root/'results').rglob('*.json')})
            state.unlease(job)

    def test_submit_publishes_only_after_complete_temporary_write(self):
        import runpy
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        source = folder/'work/draft.cpp'; source.write_bytes(b'complete candidate')
        data = self.metadata(folder)
        inspected = []
        real_fsync = os.fsync
        real_rename = os.rename
        def fsync(fd):
            inspected.append(w.inspect_job(folder, data, 3))
            self.assertFalse((folder/'try/f/1/candidate.cpp').exists())
            return real_fsync(fd)
        def rename(before, after):
            self.assertTrue(Path(before).name.startswith('.candidate-'))
            self.assertEqual(Path(before).read_bytes(), source.read_bytes())
            real_rename(before, after)
            # Stand in for the engine after the complete submission is visible.
            Path(after).with_name('result.txt').write_text('engine result')
        with patch.object(sys, 'argv', [str(folder/'try.sh'), 'f', str(source)]), \
             patch.object(os, 'fsync', side_effect=fsync), patch.object(os, 'rename', side_effect=rename), \
             contextlib.redirect_stdout(io.StringIO()) as output:
            runpy.run_path(str(folder/'try.sh'), run_name='__main__')
        self.assertEqual(inspected, [[]])
        self.assertEqual(output.getvalue(), 'engine result\n')

    def test_work_folder_obeys_existing_link_size_and_entry_bounds(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        data = self.metadata(folder)
        draft = folder/'work/draft'
        draft.symlink_to(folder/'TASK.md')
        with self.assertRaisesRegex(ReconError, 'link'):
            w.inspect_job(folder, data, 3)
        # Link only the draft, leaving protected packet checks satisfied.
        outside = self.root/'draft'; outside.write_bytes(b'body')
        draft.unlink(); os.link(outside, draft)
        with self.assertRaisesRegex(ReconError, 'regular file required: work/draft'):
            w.inspect_job(folder, data, 3)
        draft.unlink(); draft.write_bytes(b'x'*(w.MAX_CANDIDATE_BYTES+1))
        with self.assertRaisesRegex(ReconError, 'draft size limit'):
            w.inspect_job(folder, data, 3)

    def test_pipe_deadline_starts_at_group_end_even_during_final_comparison(self):
        c = self.fixture("""
child = subprocess.Popen([sys.executable, '-c', 'import time; time.sleep(.5)'], start_new_session=True)
Path('answer.md').write_text(str(child.pid))
""")
        folder = w.create_job(c, 'small', ['f'])
        real_start = subprocess.Popen
        def start(*args, **kwargs):
            proc = real_start(*args, **kwargs)
            poll = proc.poll
            def finished():
                result = poll()
                if result is not None and not (folder/'try/f/1/candidate.cpp').exists():
                    self.candidate(folder)
                return result
            proc.poll = finished
            return proc
        def compare(*args):
            # The escaped pipe holder exits during this final comparison.
            time.sleep(.8)
            return 'verdict'
        with patch.object(w.subprocess, 'Popen', side_effect=start), contextlib.redirect_stderr(io.StringIO()) as notes:
            result = w._run(c, 'small', 'first', folder, compare)
        self.assertEqual(result['status'], 'escaped')
        self.assertIn('EOF at drain deadline', notes.getvalue())

    def test_killed_manifest_copy_temporary_is_removed_before_inspection(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        temporary = folder/'.job.jsonabcdefgh'
        temporary.write_bytes(b'partial output copy')
        self.assertEqual(w.run(c, 'small', 'first', folder)['status'], 'completed')
        self.assertFalse(temporary.exists())

    def test_post_link_cleanup_removes_only_the_extra_publication_name(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        candidate = self.candidate(folder)
        temporary = candidate.with_name('.result-'+'c'*32)
        result = candidate.with_name('result.txt')
        temporary.write_text('saved verdict')
        os.link(temporary, result)
        # Exercise cleanup directly, before inspection's separate hard-link rule.
        w.clean_job_temporaries(folder, self.metadata(folder))
        self.assertFalse(temporary.exists())
        self.assertEqual(result.stat().st_nlink, 1)
        self.assertEqual(result.read_text(), 'saved verdict')
