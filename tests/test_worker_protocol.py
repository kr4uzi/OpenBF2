"""Protocol regressions isolate each boundary with all earlier guards satisfied."""
import contextlib
import csv
import hashlib
import io
import json
import os
import runpy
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
            w.run(c, 'small', 'first', folder, trial=True)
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
        self.assertEqual(w.run(c, 'small', 'first', folder, trial=True)['status'], 'completed')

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
        def polling(*args, **limits):
            nonlocal count
            count += 1
            if count == 2: self.candidate(folder, data=b'half')
            if count == 3: (folder/'try/f/1/candidate.cpp').write_bytes(b'complete')
            return inspect(*args, **limits)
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
            self.assertEqual(w.run(c, 'small', 'first', folder, compare)['status'], 'failed')
        # g was first seen only after the writer was ended, so it cannot settle.
        self.assertFalse((folder/'try/g/1/result.txt').exists())
        self.assertEqual(self.metadata(folder)['status'], 'interrupted' if interrupt else 'failed')

    def test_timeout_does_not_settle_new_candidate_written_during_slow_hook(self):
        self.final_submission(False)

    def test_interrupt_does_not_settle_new_candidate_written_during_slow_hook(self):
        self.final_submission(True)

    def test_successful_output_does_not_pause_and_nonmatching_run_resets_count(self):
        c = self.fixture("print('LIMIT'); sys.exit(0)\n")
        w.pause(c, 'first')
        data = w.scheduling(c); data['pauses']['first']['until'] = 0
        w.atomic_json(w.schedule_path(c), data)
        result = w.run(c, 'small', 'first', w.create_job(c, 'small', ['f'], trial=True))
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
        w.run(c, 'small', 'first', w.create_job(c, 'small', ['f'], trial=True))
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
            result = w.run(c, 'small', 'first', folder, trial=True)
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
        with patch.object(w.os, 'scandir', side_effect=PermissionError('unreadable')), self.assertRaisesRegex(ReconError, 'cannot inspect directory'):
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
        with patch.object(w.os, 'killpg', side_effect=[PermissionError(), None, ProcessLookupError()]) as kill:
            w.end_group(proc)
        self.assertIn((123, signal.SIGKILL), [call.args for call in kill.call_args_list])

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
        real_link = os.link
        def fsync(fd):
            inspected.append(w.inspect_job(folder, data, 3))
            self.assertFalse((folder/'try/f/1/candidate.cpp').exists())
            return real_fsync(fd)
        def link(before, after, **kwargs):
            self.assertTrue(Path(before).name.startswith('.candidate-'))
            self.assertEqual(Path(before).read_bytes(), source.read_bytes())
            real_link(before, after, **kwargs)
            # Stand in for the engine after the complete submission is visible.
            Path(after).with_name('result.txt').write_text('engine result')
        with patch.object(sys, 'argv', [str(folder/'try.sh'), 'f', str(source)]), \
             patch.object(os, 'fsync', side_effect=fsync), patch.object(os, 'link', side_effect=link), \
             patch.object(os, 'rename', side_effect=AssertionError('submission must use hard link')), \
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
        self.assertEqual(w.run(c, 'small', 'first', folder, trial=True)['status'], 'completed')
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

    def test_snapshot_is_private_in_engine_tree_and_removed(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        self.candidate(folder)
        paths = []
        def compare(function, path):
            paths.append(path)
            self.assertEqual(path.parent.parent, self.root/'state/compare')
            self.assertEqual(stat.S_IMODE(path.parent.stat().st_mode), 0o700)
            return 'verdict'
        w.run(c, 'small', 'first', folder, compare)
        self.assertFalse(paths[0].parent.exists())

    def test_changed_snapshot_stores_no_verdict(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        candidate = self.candidate(folder)
        def compare(function, path):
            path.write_bytes(b'other content')
            return 'verdict'
        with self.assertRaisesRegex(ReconError, 'changed compare snapshot') as error:
            w.run(c, 'small', 'first', folder, compare)
        self.assertEqual(len(str(error.exception).splitlines()), 1)
        self.assertEqual(self.metadata(folder)['results'], {})
        self.assertFalse(candidate.with_name('result.txt').exists())

    def test_resume_removes_abandoned_compare_snapshot(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        stale = self.root/'state/compare/recon-compare-abandoned'
        stale.mkdir(parents=True, mode=0o700)
        (stale/'candidate.cpp').write_bytes(b'old')
        w.run(c, 'small', 'first', folder, trial=True)
        self.assertFalse(stale.exists())

    def test_worker_tmpdir_is_engine_created_and_bounded(self):
        c = self.fixture("""
assert Path(os.environ['TMPDIR']) == Path.cwd()/'work/tmp'
assert Path(os.environ['TMPDIR']).is_dir()
Path(os.environ['TMPDIR'], 'draft').write_bytes(b'x'*65536)
""")
        folder = w.create_job(c, 'small', ['f'])
        result = w.run(c, 'small', 'first', folder, trial=True)
        self.assertEqual(result['status'], 'completed')
        data = self.metadata(folder)
        self.assertEqual(list((folder/'work/tmp').iterdir()), [])
        (folder/'work/draft').write_bytes(b'x'*65536)
        with patch.object(w, 'MAX_CANDIDATE_BYTES', 32768), self.assertRaisesRegex(ReconError, 'draft size limit'):
            w.inspect_job(folder, data, 3)

    def test_submit_collision_keeps_both_candidates_and_waits_for_own_result(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        source = folder/'work/draft.cpp'; source.write_bytes(b'mine')
        real_link = os.link
        real_rename = os.rename
        linked = []
        def publish(before, after, operation, **kwargs):
            linked.append(Path(after))
            if len(linked) == 1:
                # Another caller wins between number selection and publication.
                Path(after).write_bytes(b'other caller')
                Path(after).with_name('result.txt').write_text('other result')
            operation(before, after, **kwargs)
            Path(after).with_name('result.txt').write_text('my result')
        def link(before, after, **kwargs):
            publish(before, after, real_link, **kwargs)
        def rename(before, after):
            publish(before, after, real_rename)
        with patch.object(sys, 'argv', [str(folder/'try.sh'), 'f', str(source)]), \
             patch.object(os, 'link', side_effect=link), \
             patch.object(os, 'rename', side_effect=rename), \
             contextlib.redirect_stdout(io.StringIO()) as output:
            runpy.run_path(str(folder/'try.sh'), run_name='__main__')
        self.assertEqual((folder/'try/f/1/candidate.cpp').read_bytes(), b'other caller')
        self.assertEqual((folder/'try/f/2/candidate.cpp').read_bytes(), b'mine')
        self.assertEqual(output.getvalue(), 'my result\n')

    def test_candidate_publication_pair_is_ignored_until_temporary_is_removed(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        candidate = self.candidate(folder)
        temporary = candidate.with_name('.candidate-'+'d'*32)
        os.link(candidate, temporary)
        self.assertEqual(w.inspect_job(folder, self.metadata(folder), 3), [])
        temporary.unlink()
        self.assertEqual(w.inspect_job(folder, self.metadata(folder), 3), [('f', 1, candidate)])

    def test_disappearing_entries_are_skipped_but_other_lstat_errors_refuse(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        data = self.metadata(folder)
        for relative, directory in [('work/draft', False), ('work/directory', True),
                                    ('try/f/1/.candidate-'+'e'*32, False)]:
            with self.subTest(relative=relative):
                path = folder/relative
                path.parent.mkdir(parents=True, exist_ok=True)
                if directory: path.mkdir()
                else: path.write_bytes(b'draft')
                real_lstat = Path.lstat
                def vanish(current, *args, **kwargs):
                    if current == path:
                        if directory: current.rmdir()
                        else: current.unlink()
                    return real_lstat(current, *args, **kwargs)
                with patch.object(Path, 'lstat', vanish):
                    self.assertEqual(w.inspect_job(folder, data, 3), [])
        path = folder/'work/denied'; path.write_bytes(b'draft')
        real_lstat = Path.lstat
        def denied(current, *args, **kwargs):
            if current == path: raise PermissionError('denied')
            return real_lstat(current, *args, **kwargs)
        with patch.object(Path, 'lstat', denied), self.assertRaisesRegex(ReconError, 'cannot inspect'):
            w.inspect_job(folder, data, 3)

    def test_limit_pattern_does_not_override_timeout_interrupt_or_hook_failure(self):
        for mode in ('timeout', 'interrupt', 'hook'):
            with self.subTest(mode=mode):
                c = self.fixture("print('LIMIT', flush=True)\nPath('answer.md').write_text('ready')\nwhile True: time.sleep(.01)\n")
                w.atomic_json(w.schedule_path(c), {'pauses': {}, 'cursors': {}})
                c.data['models']['first']['time_limit'] = .15
                folder = w.create_job(c, 'small', ['f'])
                self.candidate(folder)
                def compare(*args):
                    deadline = time.monotonic()+5
                    while not (folder/'answer.md').exists():
                        if time.monotonic() > deadline: self.fail('worker did not print limit')
                        time.sleep(.01)
                    if mode == 'interrupt': raise CommandInterrupted()
                    if mode == 'hook':
                        time.sleep(.1)
                        raise ReconError('hook failed')
                    return 'verdict'
                if mode == 'timeout':
                    result = w.run(c, 'small', 'first', folder, compare)
                    self.assertEqual(result['status'], 'timeout')
                else:
                    with self.assertRaises(CommandInterrupted if mode == 'interrupt' else ReconError):
                        w.run(c, 'small', 'first', folder, compare)
                record = self.metadata(folder)['runs'][-1]
                self.assertEqual(record['limit_message'], '')
                self.assertNotIn('first', w.scheduling(c)['pauses'])

    def test_positive_command_exit_with_hook_failure_is_not_limited(self):
        c = self.fixture("print('LIMIT', flush=True); sys.exit(2)\n")
        folder = w.create_job(c, 'small', ['f'])
        self.candidate(folder)
        real_start = subprocess.Popen
        def start(*args, **kwargs):
            proc = real_start(*args, **kwargs)
            proc.wait(timeout=5)
            return proc
        def compare(*args): raise ReconError('hook failed')
        with patch.object(w.subprocess, 'Popen', side_effect=start), self.assertRaisesRegex(ReconError, 'hook failed'):
            w.run(c, 'small', 'first', folder, compare)
        self.assertEqual(self.metadata(folder)['runs'][-1]['exit_status'], 2)
        self.assertEqual(self.metadata(folder)['runs'][-1]['limit_message'], '')
        self.assertNotIn('first', w.scheduling(c)['pauses'])

    def test_group_members_settle_before_pipe_drain_starts(self):
        proc = Mock(pid=123)
        members = [True, True, False]
        with patch.object(w.os, 'killpg') as kill, patch.object(w.time, 'sleep') as sleep:
            def signal_group(pid, sig):
                if sig == 0 and members.pop(0): return None
                if sig == 0: raise ProcessLookupError()
            kill.side_effect = signal_group
            w.end_group(proc)
        self.assertFalse(members)
        self.assertTrue(sleep.called)

    def test_log_write_failure_is_failed_and_records_reason(self):
        c = self.fixture("print('output', flush=True)\n")
        folder = w.create_job(c, 'small', ['f'])
        real_start = w.CommandLog.start
        def start(capture, pipe):
            capture.log.close()
            capture.log = Mock()
            capture.log.write.side_effect = OSError('log write failed')
            real_start(capture, pipe)
        with patch.object(w.CommandLog, 'start', start), self.assertRaisesRegex(ReconError, 'log write failed'):
            w.run(c, 'small', 'first', folder, trial=True)
        record = self.metadata(folder)['runs'][-1]
        self.assertEqual(record['status'], 'failed')
        self.assertIn('log write failed', record['reason'])

    def test_every_end_group_wait_is_bounded_and_timeout_does_not_escape(self):
        proc = Mock(pid=123)
        proc.wait.side_effect = subprocess.TimeoutExpired('worker', .15)
        with patch.object(w.os, 'killpg', side_effect=PermissionError()), \
             patch.object(w, 'GROUP_END_SECONDS', .01, create=True):
            w.end_group(proc)
        self.assertTrue(all(call.kwargs.get('timeout') is not None for call in proc.wait.call_args_list))

    def test_shutdown_wait_timeout_still_finishes_log_status_and_attempt_rows(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        real_end = w.end_group
        real_finish = w.CommandLog.finish
        finished = []
        def end(proc):
            with patch.object(proc, 'wait', side_effect=subprocess.TimeoutExpired('worker', .15)), \
                 patch.object(w.os, 'killpg', side_effect=PermissionError()), \
                 patch.object(w, 'GROUP_END_SECONDS', .01, create=True):
                return real_end(proc)
        def finish(capture):
            real_finish(capture)
            finished.append(capture.log.closed)
        with patch.object(w, 'end_group', side_effect=end), patch.object(w.CommandLog, 'finish', finish):
            result = w.run(c, 'small', 'first', folder, trial=True)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(finished, [True])
        self.assertEqual(self.metadata(folder)['runs'][-1]['status'], 'failed')
        with (self.root/'state/attempts.csv').open() as stream:
            self.assertEqual([r['verdict'] for r in csv.DictReader(stream)], ['failed'])

    def test_job_copy_directory_is_a_note_and_does_not_block_resume_or_hide_error(self):
        c = self.fixture("Path('job.json').unlink(); Path('job.json').mkdir()\n")
        folder = w.create_job(c, 'small', ['f'])
        self.candidate(folder)
        def compare(*args):
            deadline = time.monotonic()+5
            while not (folder/'job.json').is_dir():
                if time.monotonic() > deadline: self.fail('worker did not replace job copy')
                time.sleep(.01)
            raise ReconError('original hook error')
        with self.assertRaisesRegex(ReconError, 'original hook error'):
            w.run(c, 'small', 'first', folder, compare)
        record = json.loads(self.manifest(folder).read_bytes())['runs'][-1]
        self.assertEqual(len(record['job_copy_note'].splitlines()), 1)
        self.assertIn('original hook error', record['error'])
        c.data['models']['first']['argv'] = [sys.executable, '-c', 'pass']
        self.assertEqual(w.run(c, 'small', 'first', folder, lambda *a: 'verdict')['status'], 'completed')

    def test_second_interrupt_after_final_pass_save_keeps_attempt_row(self):
        c = self.fixture('while True: time.sleep(.01)\n')
        folder = w.create_job(c, 'small', ['f'])
        self.candidate(folder)
        real_save = w.save_job
        def save(current, metadata):
            real_save(current, metadata)
            if metadata['results']: raise CommandInterrupted(repeated=True)
        def compare(*args):
            # First interruption leaves the candidate stable for the extra pass.
            if not getattr(compare, 'called', False):
                compare.called = True
                raise CommandInterrupted()
            return 'compared verdict'
        with patch.object(w, 'save_job', side_effect=save), self.assertRaises(CommandInterrupted):
            w.run(c, 'small', 'first', folder, compare)
        self.assertTrue(self.metadata(folder)['results']['f/1']['row_pending'])
        c.data['models']['first']['argv'] = [sys.executable, '-c', 'pass']
        w.run(c, 'small', 'first', folder, lambda *a: self.fail('must recover verdict'))
        with (self.root/'state/attempts.csv').open() as stream:
            rows = [r for r in csv.DictReader(stream) if r['attempts'] == '1']
        self.assertEqual([(r['attempts'], r['verdict']) for r in rows], [('1', 'compared verdict')])

    def test_killed_in_place_writer_does_not_make_partial_candidate_stable(self):
        c = self.fixture("while True: time.sleep(.01)\n")
        c.data['models']['first']['time_limit'] = .05
        folder = w.create_job(c, 'small', ['f'])
        real_end = w.end_group
        def end(proc):
            # A last in-place write occurs immediately before the writer is killed.
            self.candidate(folder, data=b'partial')
            return real_end(proc)
        calls = []
        with patch.object(w, 'end_group', side_effect=end):
            result = w.run(c, 'small', 'first', folder, lambda *a: calls.append(a) or 'verdict')
        self.assertEqual(result['status'], 'failed')
        self.assertIn('without verdict', result['reason'])
        self.assertEqual(calls, [])
        self.assertEqual(self.metadata(folder)['results'], {})


    def test_tmp_allows_special_entries_large_files_and_many_entries_but_total_is_bounded(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        data = self.metadata(folder); tmp = folder/'work/tmp'
        # Synthetic metadata exercises kind handling without binding a socket
        # on hosts whose process sandbox forbids local sockets/FIFOs.
        for name in ('socket', 'fifo'): (tmp/name).touch()
        target = self.root/'outside'; target.write_bytes(b'keep')
        (tmp/'link').symlink_to(target)
        (tmp/'large').write_bytes(b'x'*(w.MAX_CANDIDATE_BYTES+1))
        baseline = sum(1 for _ in folder.rglob('*'))
        for n in range(30): (tmp/str(n)).touch()
        real_stat = Path.lstat
        def special(path, *args, **kw):
            info = real_stat(path, *args, **kw)
            if path.parent == tmp and path.name in ('socket', 'fifo'):
                values = list(info)
                values[0] = (stat.S_IFSOCK if path.name == 'socket' else stat.S_IFIFO) | 0o600
                return os.stat_result(values)
            return info
        read = w.job_read
        def never_read_tmp(folder, path, limit):
            self.assertNotIn(tmp, path.parents)
            return read(folder, path, limit)
        with patch.object(Path, 'lstat', special), patch.object(w, 'job_read', side_effect=never_read_tmp):
            with patch.object(w, 'MAX_ENTRIES', baseline):
                self.assertEqual(w.inspect_job(folder, data, 3), [])
            with patch.object(w, 'MAX_JOB_BYTES', w.MAX_CANDIDATE_BYTES), self.assertRaisesRegex(ReconError, 'total size'):
                w.inspect_job(folder, data, 3)
        self.assertEqual(w.run(c, 'small', 'first', folder, trial=True)['status'], 'completed')
        self.assertEqual(list(tmp.iterdir()), [])
        self.assertEqual(target.read_bytes(), b'keep')

    def test_tmp_emptied_after_group_even_when_worker_failed(self):
        c = self.fixture("Path('work/tmp/left').write_text('left'); sys.exit(1)\n")
        folder = w.create_job(c, 'small', ['f'])
        self.assertEqual(w.run(c, 'small', 'first', folder, trial=True)['status'], 'failed')
        self.assertEqual(list((folder/'work/tmp').iterdir()), [])

    def test_once_observed_candidate_compared_after_kill(self):
        c = self.fixture('while True: time.sleep(.01)\n')
        c.data['models']['first']['time_limit'] = .01
        folder = w.create_job(c, 'small', ['f'])
        self.candidate(folder)
        calls = []
        result = w.run(c, 'small', 'first', folder, lambda *a: calls.append(1) or 'verdict')
        self.assertEqual(result['status'], 'timeout')
        self.assertEqual(calls, [1])
        self.assertIn('f/1', self.metadata(folder)['results'])

    def test_completed_with_unobserved_published_candidate_is_failed(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        def end(proc):
            proc.wait(timeout=5)
            self.candidate(folder)
        with patch.object(w, 'end_group', side_effect=end), patch.object(w, 'group_exists', return_value=True):
            r = w.run(c, 'small', 'first', folder, trial=True)
        self.assertEqual(r['status'], 'failed')
        self.assertIn('without verdict', r['reason'])

    def test_append_then_interrupt_replays_pending_row_once(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        self.candidate(folder)
        append = w.append_attempt
        def interrupted(*args, **kw):
            append(*args, **kw)
            if args[4] == 1: raise CommandInterrupted()
        with patch.object(w, 'append_attempt', side_effect=interrupted), self.assertRaises(CommandInterrupted):
            w.run(c, 'small', 'first', folder, lambda *a: 'verdict')
        self.assertTrue(self.metadata(folder)['results']['f/1']['row_pending'])
        w.run(c, 'small', 'first', folder, lambda *a: self.fail('already judged'))
        with (self.root/'state/attempts.csv').open() as stream:
            rows = [r for r in csv.DictReader(stream) if r['attempts'] == '1']
        self.assertEqual(len(rows), 1)
        self.assertFalse(self.metadata(folder)['results']['f/1']['row_pending'])

    def test_job_rules_are_short_worker_only_and_trial_explicit(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'], trial=True)
        rules = (folder/'AGENTS.md').read_text()
        self.assertIn('C++98', rules)
        self.assertNotIn('PLAN.md', rules)
        self.assertLess(len(rules), 1500)
        self.assertTrue((folder/'TASK.md').read_text().startswith('Read nothing outside this folder.'))
        self.assertIn('placeholder on purpose; submit a small dummy body', (folder/'TASK.md').read_text())
        (folder/'AGENTS.md').write_text('changed')
        with self.assertRaisesRegex(ReconError, 'protected packet'):
            w.inspect_job(folder, self.metadata(folder), 3)


    def test_trial_conversion_keeps_explicit_task_and_protected_hash(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        w.run(c, 'small', 'first', folder, trial=True)
        task = (folder/'TASK.md').read_bytes()
        self.assertIn(b'placeholder on purpose; submit a small dummy body', task)
        self.assertEqual(self.metadata(folder)['protected']['TASK.md'], hashlib.sha256(task).hexdigest())

    def test_attempt_identity_keeps_distinct_jobs_with_identical_row_values(self):
        c = self.fixture('pass\n')
        (self.root/'state').mkdir(exist_ok=True)
        for identity in ('one/f/1', 'two/f/1', 'one/f/1'):
            w.append_attempt(c, 'f', 'small', 'first', 1, 'verdict', 0, timestamp=1, identity=identity)
        with (self.root/'state/attempts.csv').open() as stream:
            rows = list(csv.DictReader(stream))
        self.assertEqual([r['job_attempt'] for r in rows], ['one/f/1', 'two/f/1'])
        with self.assertRaisesRegex(ReconError, 'conflicting replay'):
            w.append_attempt(c, 'f', 'small', 'first', 1, 'other verdict', 0, timestamp=1, identity='one/f/1')


    def test_compare_area_cleans_leftovers_without_locks(self):
        c = self.fixture('pass\n')
        base = self.root/'state/compare'
        base.mkdir(parents=True)
        (base/'.lock').touch()  # A leftover registry from an older run.
        stale = base/'recon-compare-old'; stale.mkdir()
        (stale/'candidate.cpp').write_bytes(b'old')
        outside = self.root/'outside'; outside.mkdir()
        (outside/'keep').write_bytes(b'keep')
        (base/'link').symlink_to(outside, target_is_directory=True)
        with patch.object(w.fcntl, 'flock', side_effect=AssertionError('comparison must not lock')):
            with w.compare_area(c) as area:
                self.assertEqual(list(base.iterdir()), [area])
                self.assertEqual(stat.S_IMODE(area.stat().st_mode), 0o700)
            self.assertEqual(list(base.iterdir()), [])
        self.assertEqual((outside/'keep').read_bytes(), b'keep')

    def test_compare_base_link_refused_before_cleanup(self):
        c = self.fixture('pass\n')
        target = self.root/'outside'; target.mkdir()
        (self.root/'state').mkdir(exist_ok=True)
        (self.root/'state/compare').symlink_to(target, target_is_directory=True)
        with self.assertRaisesRegex(ReconError, 'links forbidden'):
            with w.compare_area(c): self.fail('must refuse')
        self.assertEqual(list(target.iterdir()), [])


    def test_published_pair_without_verdict_cannot_complete(self):
        c = self.fixture('pass\n')
        folder = w.create_job(c, 'small', ['f'])
        candidate = self.candidate(folder)
        os.link(candidate, candidate.with_name('.candidate-'+'f'*32))
        # Publish the pair only after startup's recovery cleanup.
        inspect = w.inspect_job
        def inspection(*args, **limits):
            pair = candidate.with_name('.candidate-'+'f'*32)
            if not pair.exists(): os.link(candidate, pair)
            return inspect(*args, **limits)
        with patch.object(w, 'inspect_job', side_effect=inspection):
            result = w.run(c, 'small', 'first', folder, trial=True)
        self.assertEqual(result['status'], 'failed')
        self.assertIn('without verdict', result['reason'])
