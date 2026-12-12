"""Single coordinator, subprocess worker pool, lease heartbeats and two-step shutdown."""
import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile
import time
import pickle
from .output import status as print, flush
from .config import ReconError
from . import journal
from .stages import registered
from .state import State, Holder
from .util import digest, dumps


class Runner:
    def __init__(self, config, *, test_mode=False, stages=None):
        self.config = config
        self.test_mode = test_mode
        self.stages = registered(config, test_mode) if stages is None else stages
        self.signals = 0
        self.active = {}
        self.state = None
        self.holder = None
        self.identity = None
        self.lifetime = None

    def interrupted(self, signum, frame):
        self.signals += 1
        message = ('interrupted: no new jobs; waiting for running executors\n' if self.signals == 1
                   else 'interrupted again: ending running executors\n')
        try:
            os.write(2, message.encode())
        except OSError:
            pass

    def run(self):
        executor = self.config.data.get('testing', {}).get('executor', '')
        if self.test_mode:
            if executor != 'fake' or self.config.data.get('testing', {}).get('enabled') is not True:
                raise ReconError('--test-mode requires testing.executor="fake" and testing.enabled=true')
        elif executor == 'fake':
            raise ReconError('fake executor requires explicit run --test-mode and testing.enabled=true')
        previous = {sig: signal.signal(sig, self.interrupted) for sig in (signal.SIGINT, signal.SIGTERM, signal.SIGHUP)}
        self.lifetime = os.pipe()
        try:
            with journal.run_lock(self.config.root):
                try:
                    try:
                        return self.run_locked()
                    except Exception:
                        if self.signals:
                            return 130
                        raise
                finally:
                    try:
                        self.end_workers()
                    finally:
                        try:
                            from .toolchains import cleanup
                            cleanup(self.config)
                        finally:
                            if self.state:
                                try:
                                    if self.holder:
                                        self.state.release(self.holder)
                                finally:
                                    self.state.close()
                            if self.identity:
                                self.identity.close()

        finally:
            for fd in self.lifetime:
                os.close(fd)
            for sig, handler in previous.items():
                signal.signal(sig, handler)

    def run_locked(self):
        from .toolchains import cleanup
        cleanup(self.config)
        restored = journal.recover(self.config.root)
        if restored:
            print('restored journal files: ' + ', '.join(restored), flush=True)
        journal.refuse_dirty(self.config.root)
        self.state = State(self.config.root)
        self.identity = Holder(self.config.root)
        self.holder = self.identity.id
        self.state.rebuild()
        recovered = self.state.recover()
        if recovered:
            print(f'recovered {recovered} leases', flush=True)
        for stage in self.stages:
            if self.signals:
                return 130
            inputs = digest(stage.inputs(self.config))
            if (self.state.stage_finished(stage.name, inputs) and stage.outputs_exist(self.config) and
                    self.state.outputs_match(stage.name, stage.outputs(self.config))):
                print(f'{stage.name}: skipped (inputs unchanged)', flush=True)
                continue
            self.state.stage_start(stage.name, inputs)
            try:
                detail = self.stage_action(stage)
            except Exception as error:
                self.state.stage_end(stage.name, 'failed', dumps(error.report) if hasattr(error, 'report') else str(error))
                raise
            if self.signals >= 2:
                self.state.stage_end(stage.name, 'interrupted', 'signal')
                return 130
            self.state.record_outputs(stage.name, stage.outputs(self.config))
            self.state.stage_end(stage.name, detail=dumps(detail) if isinstance(detail, dict) else str(detail or ''))
            print(f'{stage.name}: done', flush=True)
            if self.signals:
                return 130
            if stage.gate and self.config.data['run']['gates'] == 'stop':
                print(f'gate {stage.name}: stopped cleanly; next run continues', flush=True)
                return 0
        return self.queue()

    def stage_action(self, stage):
        # fork preserves stage callables without requiring importable/picklable closures.
        # The child owns a fresh SQLite connection and a separate process group.
        flush()
        with tempfile.TemporaryFile() as result:
            pid = os.fork()
            if pid == 0:
                try:
                    os.setsid()
                    for sig in (signal.SIGINT, signal.SIGTERM, signal.SIGHUP):
                        signal.signal(sig, signal.SIG_DFL)
                    os.close(self.lifetime[1])
                    from .lifetime import watch
                    watch(self.lifetime[0])
                    self.state.close()
                    child_state = State(self.config.root)
                    try:
                        value = (True, stage.action(self.config, child_state))
                    except Exception as error:
                        value = (False, error)
                    finally:
                        child_state.close()
                    pickle.dump(value, result); result.flush()
                    flush()
                    os._exit(0)
                except BaseException:
                    os._exit(1)
            collected = False
            try:
                while True:
                    done, status = os.waitpid(pid, os.WNOHANG)
                    if done:
                        collected = True
                        break
                    if self.signals >= 2:
                        self.kill_stage(pid)
                        collected = True
                        self.state.stage_end(stage.name, 'interrupted', 'signal')
                        return None
                    time.sleep(.03)
                if status:
                    raise ReconError(f'{stage.name}: stage process ended with status {status}')
                result.seek(0)
                ok, value = pickle.load(result)
                if not ok:
                    raise value
                return value
            except BaseException:
                if not collected:
                    self.kill_stage(pid)
                raise

    @staticmethod
    def kill_stage(pid):
        try:
            done, _ = os.waitpid(pid, os.WNOHANG)
            if done:
                return
        except ChildProcessError:
            return
        try:
            os.killpg(pid, signal.SIGKILL)
        except ProcessLookupError:
            try:
                os.kill(pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
        try:
            os.waitpid(pid, 0)
        except ChildProcessError:
            pass

    def launch(self, job):
        request = {'executor': self.config.data.get('testing', {}).get('executor', ''), 'test_mode': self.test_mode,
                   'lifetime_fd': self.lifetime[0],
                   'settings': self.config.data.get('testing', {}),
                   'job': dict(job, root=str(self.config.root), payload=json.loads(job['payload']))}
        stdin = tempfile.TemporaryFile()
        stdout = tempfile.TemporaryFile()
        stderr = tempfile.TemporaryFile()
        stdin.write(dumps(request).encode())
        stdin.seek(0)
        env = dict(os.environ)
        env['PYTHONPATH'] = str(Path(__file__).resolve().parent.parent)
        try:
            proc = subprocess.Popen([sys.executable, '-m', 'recon.worker'], cwd=self.config.root,
                                    stdin=stdin, stdout=stdout, stderr=stderr, env=env, start_new_session=True,
                                    pass_fds=(self.lifetime[0],))
        except BaseException:
            stdin.close(); stdout.close(); stderr.close()
            raise
        stdin.close()
        self.active[proc.pid] = (proc, job, stdout, stderr)

    def queue(self):
        run = self.config.data['run']
        interval = min(1.0, run['lease_seconds'] / 3)
        next_heartbeat = 0
        while True:
            if self.signals >= 2:
                self.end_workers()
                return 130
            now = time.monotonic()
            if now >= next_heartbeat:
                self.state.heartbeat(self.holder, run['lease_seconds'])
                self.state.recover()
                next_heartbeat = now + interval
            if not self.signals:
                while len(self.active) < run['workers'] and not self.signals:
                    job = self.state.lease(self.holder, run['lease_seconds'])
                    if job is None:
                        break
                    if self.signals:
                        self.state.unlease(job)
                        break
                    self.launch(job)
            for pid, (proc, job, stdout, stderr) in list(self.active.items()):
                if proc.poll() is not None:
                    self.complete_worker(pid)
            if not self.active:
                if self.signals:
                    print('interrupted: running executors finished; resume with recon run', flush=True)
                    return 130
                ready = self.state.db.execute("SELECT COUNT(*) FROM jobs j WHERE state='todo' AND NOT EXISTS ("
                                              "SELECT 1 FROM dependencies d JOIN jobs p ON p.id=d.dependency "
                                              "WHERE d.job=j.id AND p.state!='done')").fetchone()[0]
                if ready:
                    continue
                unfinished = self.state.db.execute("SELECT kind,key,state FROM jobs WHERE state!='done' ORDER BY kind,key").fetchall()
                if unfinished:
                    print('queue has unfinished jobs: ' + ', '.join(f"{r['kind']}/{r['key']} ({r['state']})" for r in unfinished), flush=True)
                    return 2
                print('queue complete', flush=True)
                return 0
            time.sleep(0.03)

    def complete_worker(self, pid):
        proc, job, stdout, stderr = self.active.pop(pid)
        stdout.seek(0); stderr.seek(0)
        out, err = stdout.read(), stderr.read()
        stdout.close(); stderr.close()
        if proc.returncode:
            result = {'ok': False, 'reason': err.decode(errors='replace')[-1000:] or f'executor exit {proc.returncode}'}
        else:
            try:
                result = json.loads(out)
                if not isinstance(result, dict) or type(result.get('ok')) is not bool:
                    raise ValueError('expected object with boolean ok')
            except (ValueError, UnicodeError) as error:
                result = {'ok': False, 'reason': f'invalid executor result: {error}'}
        accepted = self.state.accept(job, result, self.config.data['run']['max_attempts'])
        print(f"{job['kind']}/{job['key']}: {'recorded' if accepted else 'stale result ignored'}", flush=True)

    def end_workers(self):
        sent = set()
        for pid, (proc, _, _, _) in list(self.active.items()):
            if proc.poll() is not None:
                self.complete_worker(pid)
                continue
            try:
                os.killpg(proc.pid, signal.SIGTERM)
                sent.add(pid)
            except ProcessLookupError:
                pass
        deadline = time.monotonic() + 0.5
        for pid, (proc, _, stdout, stderr) in list(self.active.items()):
            try:
                proc.wait(timeout=max(0.01, deadline - time.monotonic()))
            except subprocess.TimeoutExpired:
                try:
                    os.killpg(proc.pid, signal.SIGKILL)
                    sent.add(pid)
                except ProcessLookupError:
                    pass
                proc.wait()
            if pid not in sent:
                self.complete_worker(pid)
            else:
                stdout.close(); stderr.close()
                del self.active[pid]
