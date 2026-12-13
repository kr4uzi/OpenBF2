import contextlib
import io
import json
import os
import signal
import time
import unittest
from recon.config import Config
from recon.runner import Runner
from recon.stages import Stage
from recon.state import State
from support import RootCase, git


class RunnerTests(RootCase):
    def setUp(self):
        super().setUp()
        # Exercise startup and final cleanup even on hosts without an engine.
        lock = self.root/'toolchains/cleanup/lock'
        lock.parent.mkdir(parents=True)
        lock.write_text('fixture cleanup lock\n')
        git(self.root, 'add', 'toolchains'); git(self.root, 'commit', '-qm', 'cleanup lock')
        (self.root/'recon.local.toml').write_text('[container]\nengine="./missing-engine"\n')

    def test_stage_input_hash_and_gates(self):
        values={'input':1}
        class Calls:
            def append(inner, value):
                with (self.root/'calls').open('a') as stream: stream.write(value+'\n')
            def __eq__(inner, values):
                return (self.root/'calls').read_text().splitlines() == values
        calls=Calls()
        stages=[Stage('first',lambda c:values,lambda c,s:calls.append('first'),gate=True),
                Stage('second',lambda c:0,lambda c,s:calls.append('second'))]
        self.configure(gates='stop')
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(Runner(Config(self.root),test_mode=True,stages=stages).run(),0)
            self.assertEqual(calls,['first'])
            self.assertEqual(Runner(Config(self.root),test_mode=True,stages=stages).run(),0)
            self.assertEqual(calls,['first','second'])
            values['input']=2
            self.assertEqual(Runner(Config(self.root),test_mode=True,stages=stages).run(),0)
            self.assertEqual(calls,['first','second','first'])
        self.configure(gates='continue')
        values['input']=3
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(Runner(Config(self.root),test_mode=True,stages=stages).run(),0)
        self.assertEqual(calls,['first','second','first','first'])

    def test_queue_retry_dependencies_and_parked_status(self):
        self.configure(sleep=.05,failures=1,extra='dependencies=true')
        self.cli('run','--test-mode',check=True)
        s=State(self.root)
        try:
            self.assertEqual(s.db.execute("SELECT COUNT(*) FROM jobs WHERE state='done'").fetchone()[0],3)
            self.assertEqual(s.db.execute('SELECT COUNT(*) FROM attempts').fetchone()[0],6)
        finally:s.close()
        self.assertEqual(len(self.executions()),6)
        self.cli('run','--test-mode',check=True)
        self.assertEqual(len(self.executions()),6)

    def test_park_and_fake_guard(self):
        self.assertIn('explicit',self.cli('run').stderr)
        self.configure(failures=10,attempts=2,jobs=1)
        r=self.cli('run','--test-mode');self.assertEqual(r.returncode,2,r.stderr)
        status=json.loads(self.cli('status',check=True).stdout)
        self.assertEqual(status['parked'][0]['reason'],'configured failure')
        self.assertEqual(next(stage for stage in status['stages'] if stage['name']=='link')['state'],'todo')
        self.assertEqual(status['jobs'],[{'kind':'fake','state':'parked','count':1}])

    @unittest.skipUnless(hasattr(signal,'SIGKILL'),'requires POSIX signals')
    def test_sigkill_restart_accepts_exactly_once(self):
        self.configure(sleep=.6,jobs=5)
        proc=self.start();self.wait_executions(2)
        proc.kill();proc.communicate(timeout=10)
        r=self.cli('run','--test-mode',check=True)
        self.assertIn('recovered 2 leases',r.stdout)
        s=State(self.root)
        try:
            self.assertEqual(s.db.execute("SELECT COUNT(*) FROM jobs WHERE state='done'").fetchone()[0],5)
            self.assertEqual(s.db.execute('SELECT COUNT(*) FROM attempts WHERE accepted=1').fetchone()[0],5)
            self.assertEqual(s.db.execute('SELECT COUNT(DISTINCT job) FROM attempts WHERE accepted=1').fetchone()[0],5)
        finally:s.close()
        self.assertGreaterEqual(len(self.executions()),7)
        count=len(self.executions());self.cli('run','--test-mode',check=True)
        self.assertEqual(len(self.executions()),count)

    def test_first_sigint_drains_then_resumes(self):
        self.configure(sleep=.6,jobs=5)
        proc=self.start();self.wait_executions(2)
        proc.send_signal(signal.SIGINT)
        out,err=proc.communicate(timeout=10)
        self.assertEqual(proc.returncode,130,out+err)
        self.assertIn('no new jobs',err)
        self.assertEqual(len(self.executions()),2)
        self.cli('run','--test-mode',check=True)
        self.assertEqual(len(self.executions()),5)

    def test_second_sigint_terminates_workers(self):
        self.configure(sleep=10,jobs=5)
        proc=self.start();self.wait_executions(2)
        proc.send_signal(signal.SIGINT)
        time.sleep(.15)
        start=time.monotonic();proc.send_signal(signal.SIGINT)
        out,err=proc.communicate(timeout=5)
        self.assertEqual(proc.returncode,130,out+err)
        self.assertIn('ending running executors',err)
        self.assertLess(time.monotonic()-start,3)
        s=State(self.root)
        try:
            self.assertEqual(s.db.execute("SELECT COUNT(*) FROM jobs WHERE state='leased'").fetchone()[0],0)
            self.assertEqual(s.db.execute('SELECT COUNT(*) FROM attempts WHERE accepted=1').fetchone()[0],0)
        finally:s.close()

    def test_sigterm_drains_and_heartbeat(self):
        self.configure(sleep=1.4,jobs=2)
        proc=self.start();self.wait_executions(2)
        proc.send_signal(signal.SIGTERM)
        out,err=proc.communicate(timeout=10)
        self.assertEqual(proc.returncode,130,out+err)
        s=State(self.root)
        try:self.assertEqual(s.db.execute("SELECT COUNT(*) FROM jobs WHERE state='done'").fetchone()[0],2)
        finally:s.close()

    def test_run_lock(self):
        # The fake worker opens its record for writing while it holds the lease.
        # Give it a reader only after checking the lock and the concurrent status.
        self.configure(jobs=1)
        record = self.root/'executions.jsonl'
        os.mkfifo(record)
        with contextlib.closing(State(self.root)) as state:
            proc = self.start()
            deadline = time.monotonic()+10
            while not state.db.execute("SELECT 1 FROM jobs WHERE state='leased'").fetchone():
                if proc.poll() is not None or time.monotonic() > deadline:
                    self.fail('runner did not lease the fixture job')
                time.sleep(.02)
            other = self.cli('run', '--test-mode')
            self.assertEqual(other.returncode, 2)
            self.assertIn('another recon run', other.stderr)
            status = json.loads(self.cli('status', check=True).stdout)
            self.assertEqual(status['jobs'], [{'kind': 'fake', 'state': 'leased', 'count': 1}])
            with os.fdopen(os.open(record, os.O_RDONLY | os.O_NONBLOCK)) as reader:
                out, err = proc.communicate(timeout=10)
                self.assertEqual(proc.returncode, 0, out+err)
                self.assertEqual(json.loads(reader.read())['key'], 'job-0')

    def test_unimplemented_is_honest(self):
        stages=[Stage('unavailable',lambda c:{},lambda c,s: (_ for _ in ()).throw(ValueError('missing stage')))]
        with self.assertRaisesRegex(ValueError,'missing stage'):
            Runner(Config(self.root),test_mode=True,stages=stages).run()
        s=State(self.root)
        try:self.assertEqual(s.status()['stages'][0]['state'],'failed')
        finally:s.close()

    def test_external_executor_interface(self):
        path=self.root/'recon.toml'
        path.write_text(path.read_text().replace('executor = "fake"','executor = "fixture_executor:execute"'))
        (self.root/'fixture_executor.py').write_text('def execute(job):\n    return {"ok": True, "value": job["payload"]["value"], "cost": {"units": 2}}\n')
        def seed(c,s):s.enqueue('fixture','one',payload={'value':17})
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(Runner(Config(self.root),stages=[Stage('seed',lambda c:0,seed)]).run(),0)
        s=State(self.root)
        try:
            result=json.loads(s.db.execute('SELECT result FROM jobs').fetchone()[0])
            self.assertEqual(result['value'],17)
            self.assertEqual(result['cost'],{'units':2})
        finally:s.close()
