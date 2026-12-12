import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import time
from unittest.mock import patch

from recon import journal
from recon.config import ReconError
from recon.identify import identify
from recon.state import State, Holder
from support import RootCase, PACKAGE_ROOT, make_pe, make_elf, git


class RepairTests(RootCase):
    def test_late_accept_by_own_holder(self):
        s = State(self.root); self.addCleanup(s.close)
        h = Holder(self.root); self.addCleanup(h.close)
        s.enqueue('work', 'late'); job = s.lease(h.id, 1)
        with patch('recon.state.time.time', return_value=time.time() + 100):
            self.assertTrue(s.accept(job, {'ok': True}))
        self.assertEqual(s.db.execute('SELECT state FROM jobs').fetchone()[0], 'done')

    def test_only_failure_results_consume_attempts(self):
        s = State(self.root); self.addCleanup(s.close)
        h = Holder(self.root); self.addCleanup(h.close)
        s.enqueue('work', 'retry')
        for _ in range(4):
            job = s.lease(h.id, 1); s.unlease(job)
        job = s.lease(h.id, 1); s.accept(job, {'ok': False}, 2)
        self.assertEqual(s.db.execute('SELECT attempts,state FROM jobs').fetchone()[:], (1, 'todo'))
        job = s.lease(h.id, 1); s.accept(job, {'ok': True}, 2)
        self.assertEqual(s.db.execute('SELECT attempts FROM jobs').fetchone()[0], 1)

    def test_pe_without_rich_header(self):
        data = bytearray(make_pe()); data[0x80:0xb0] = bytes(0x30)
        path = self.root/'fixture'; path.write_bytes(data)
        self.assertEqual(identify(path)['rich'], [])

    def test_delay_imports_rva_and_va(self):
        import struct
        for bits, attrs in ((32, 1), (32, 0), (64, 1)):
            data = bytearray(make_pe(bits)); opt = 0x118
            struct.pack_into('<I' if bits == 32 else '<Q', data, opt+(28 if bits == 32 else 24), 0x400000)
            struct.pack_into('<II', data, opt+(96 if bits == 32 else 112)+13*8, 0x1100, 64)
            struct.pack_into('<8I', data, 0x500, attrs, 0x1180+(0x400000 if not attrs else 0), 0, 0, 0, 0, 0, 0)
            data[0x580:0x589] = b'LATE.dll\0'
            path = self.root/'fixture'; path.write_bytes(data)
            self.assertEqual(identify(path)['delay_imported_dlls'], ['LATE.dll'])

    def test_identify_output_does_not_block_restart_but_edits_do(self):
        (self.root/'original').write_bytes(make_elf())
        (self.root/'recon.local.toml').write_text('[originals]\nf="."\n[programs.fixture]\nroot="f"\nfile="original"\n')
        self.cli('identify', '--program', 'fixture', check=True)
        self.cli('run', '--test-mode', check=True)
        (self.root/'targets/fixture/identify.json').write_text('foreign')
        self.assertIn('foreign', self.cli('run', '--test-mode').stderr)

    def test_journal_refuses_unrecorded_post_crash_edit(self):
        (self.root/'src').mkdir(); p = self.root/'src/a'; p.write_text('original')
        git(self.root, 'add', 'src'); git(self.root, 'commit', '-qm', 'source')
        journal.begin(self.root, ['src/a'])
        p.write_text('post crash edit')
        with self.assertRaisesRegex(ReconError, 'content.*src/a'):
            journal.recover(self.root)
        self.assertEqual(p.read_text(), 'post crash edit')

    def test_sighup_drains(self):
        self.configure(sleep=.4, jobs=2)
        proc = self.start(); self.wait_executions(2); proc.send_signal(signal.SIGHUP)
        out, err = proc.communicate(timeout=5)
        self.assertEqual(proc.returncode, 130, out+err)

    def test_external_worker_kill_consumes_failure(self):
        self.configure(sleep=10, jobs=1, workers=1)
        proc = self.start(); self.wait_executions(1)
        # The fixture records the worker PID.
        record = json.loads(self.executions()[0])
        os.kill(record['pid'], signal.SIGKILL)
        self.wait_executions(2)
        proc.send_signal(signal.SIGTERM); time.sleep(.1); proc.send_signal(signal.SIGTERM)
        proc.communicate(timeout=5)
        s = State(self.root); self.addCleanup(s.close)
        self.assertEqual(s.db.execute('SELECT attempts FROM jobs').fetchone()[0], 1)

    def test_second_signal_stops_stage(self):
        script = '''
import time
from recon.config import Config
from recon.runner import Runner
from recon.stages import Stage
def stage(c,s):
    (c.root/'started').write_text('yes')
    time.sleep(30)
raise SystemExit(Runner(Config(ROOT),test_mode=True,stages=[Stage('slow',lambda c:0,stage)]).run())
'''.replace('ROOT', repr(str(self.root)))
        proc = subprocess.Popen([sys.executable, '-c', script], env=dict(os.environ, PYTHONPATH=str(PACKAGE_ROOT)), stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        try:
            deadline = time.monotonic()+5
            while not (self.root/'started').exists() and time.monotonic()<deadline: time.sleep(.02)
            self.assertTrue((self.root/'started').exists())
            proc.send_signal(signal.SIGTERM); time.sleep(.1); proc.send_signal(signal.SIGTERM)
            proc.communicate(timeout=2)
            self.assertEqual(proc.returncode, 130)
        finally:
            if proc.poll() is None: proc.kill()
            proc.communicate()

    def test_startup_signal_error_returns_130(self):
        from recon.runner import Runner
        from recon.config import Config
        runner = Runner(Config(self.root), test_mode=True)
        def startup(root):
            runner.interrupted(signal.SIGTERM, None)
            raise ReconError('git interrupted')
        with patch('recon.journal.recover', side_effect=startup):
            self.assertEqual(runner.run(), 130)

    def test_worker_ends_when_coordinator_is_killed(self):
        self.configure(sleep=30, jobs=1, workers=1)
        proc = self.start(); self.wait_executions(1)
        pid = json.loads(self.executions()[0])['pid']
        def cleanup_worker():
            try: os.killpg(pid, signal.SIGKILL)
            except ProcessLookupError: pass
        self.addCleanup(cleanup_worker)
        proc.kill(); proc.communicate(timeout=5)
        # A finished orphan is observable as a receipt only through a coordinator;
        # inspect liveness directly, allowing the kernel time to deliver pipe EOF.
        deadline = time.monotonic()+3
        while time.monotonic() < deadline:
            try: os.kill(pid, 0)
            except ProcessLookupError: break
            time.sleep(.02)
        else: self.fail('worker survived coordinator death')

    def test_launcher_rejects_old_python(self):
        shim = self.root/'python3'
        shim.write_text('#!'+sys.executable+'\nimport runpy, sys\nsys.version_info=(3,10,0)\nif sys.argv[1] == "-c": exec(sys.argv[2])\nelse:\n    sys.argv=["recon", *sys.argv[3:]]\n    runpy.run_module("recon", run_name="__main__")\n')
        shim.chmod(0o755)
        r = subprocess.run([str(PACKAGE_ROOT/'recon.sh'), 'config'], capture_output=True, text=True,
                           env=dict(os.environ, PATH=str(self.root)+os.pathsep+os.environ['PATH']))
        self.assertEqual(r.returncode, 2, r.stdout+r.stderr)
        self.assertEqual(r.stderr.strip(), 'recon: Python 3.11 or newer is required')

    def test_committed_files_alone_rebuild_results(self):
        s = State(self.root)
        h = Holder(self.root); self.addCleanup(h.close)
        s.enqueue('work', 'committed'); job = s.lease(h.id, 10)
        s.accept(job, {'ok': True, 'body': 'return 7;'})
        s.close()
        # Exercise the repository's ignore rules and ordinary staging. Explicitly
        # adding results would conceal an accidentally reintroduced ignore rule.
        (self.root/'.gitignore').write_text((PACKAGE_ROOT/'.gitignore').read_text())
        git(self.root, 'add', '.'); git(self.root, 'commit', '-qm', 'results')
        self.assertEqual(len(git(self.root, 'ls-files', 'results').splitlines()), 2)
        destination = self.root/'clean'; destination.mkdir()
        for name in git(self.root, 'ls-files', 'results').splitlines():
            p = destination/name; p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(git(self.root, 'show', 'HEAD:'+name))
        rebuilt = State(destination); self.addCleanup(rebuilt.close); rebuilt.rebuild()
        row = rebuilt.db.execute('SELECT state,result FROM jobs').fetchone()
        self.assertEqual(row['state'], 'done')
        self.assertEqual(json.loads(row['result'])['body'], 'return 7;')

    def test_foreign_receipt_edit_is_protected(self):
        folder = self.root/'results/attempts'; folder.mkdir(parents=True)
        (folder/'foreign.json').write_text('{"result": "foreign"}')
        with self.assertRaisesRegex(ReconError, 'foreign.json'):
            journal.refuse_dirty(self.root)

    def test_generated_output_does_not_hide_foreign_staged_edit(self):
        journal.generated(self.root, 'targets/generated', b'generated')
        (self.root/'targets/generated').write_bytes(b'foreign staged')
        git(self.root, 'add', 'targets')
        (self.root/'targets/generated').write_bytes(b'generated')
        with self.assertRaisesRegex(ReconError, 'foreign'):
            journal.refuse_dirty(self.root)

    def test_recovery_validates_all_files_before_restoring_any(self):
        (self.root/'src').mkdir()
        for name in ('a', 'b'): (self.root/'src'/name).write_bytes(b'original')
        git(self.root, 'add', 'src'); git(self.root, 'commit', '-qm', 'source')
        journal.begin(self.root, ['src/a', 'src/b'])
        for name in ('a', 'b'): journal.write(self.root, 'src/'+name, b'generated')
        (self.root/'src/b').write_bytes(b'foreign')
        with self.assertRaisesRegex(ReconError, 'content.*src/b'): journal.recover(self.root)
        self.assertEqual((self.root/'src/a').read_bytes(), b'generated')

    def test_generated_crash_between_manifest_and_file_is_resumable(self):
        journal.generated(self.root, 'targets/generated', b'old')
        real_write = journal.atomic_bytes
        def crash(path, data):
            if Path(path).name == 'generated': raise RuntimeError('crash before replacement')
            real_write(path, data)
        with patch('recon.journal.atomic_bytes', side_effect=crash):
            with self.assertRaises(RuntimeError): journal.generated(self.root, 'targets/generated', b'new')
        journal.refuse_dirty(self.root)
        journal.generated(self.root, 'targets/generated', b'new')
        self.assertEqual((self.root/'targets/generated').read_bytes(), b'new')
