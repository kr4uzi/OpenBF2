"""Regressions for extraction, lifecycle, durable receipts and compiler evidence."""
import contextlib
import gzip
import hashlib
import io
import json
import os
from pathlib import Path
import signal
import struct
import subprocess
import sys
import tarfile
import time
from unittest.mock import patch

from recon import journal, toolchains
from recon.config import Config, ReconError
from recon.identify import ELFFile, identify
from recon.packages import unpack_deb
from recon.runner import Runner
from recon.stages import Stage
from recon.state import State, Holder
from support import RootCase, PACKAGE_ROOT, make_pe, git
import test_toolchains
from test_toolchains import archive


def package_members(entries):
    stream = io.BytesIO()
    with tarfile.open(fileobj=stream, mode='w:gz') as tar:
        for name, kind, value in entries:
            member = tarfile.TarInfo(name)
            member.type = kind
            member.mode = 0o755 if kind == tarfile.DIRTYPE else 0o644
            if kind == tarfile.REGTYPE:
                member.size = len(value)
                tar.addfile(member, io.BytesIO(value))
            else:
                member.linkname = value
                tar.addfile(member)
    return archive([('debian-binary', b'2.0\n'), ('data.tar.gz', stream.getvalue())])


class ExtractionReviewTests(RootCase):
    def test_deferred_hardlink_parent_cannot_be_retargeted(self):
        root = self.root/'nested/rootfs'
        victim = self.root/'victim'; victim.write_bytes(b'untouched')
        members = [('payload', tarfile.REGTYPE, b'payload'), ('sub', tarfile.DIRTYPE, ''),
                   ('d', tarfile.SYMTYPE, 'sub'), ('d/victim', tarfile.LNKTYPE, 'payload'),
                   ('q', tarfile.SYMTYPE, '.'), ('q/q/d', tarfile.SYMTYPE, '../..')]
        with self.assertRaises(ReconError): unpack_deb(package_members(members), root)
        self.assertEqual(victim.read_bytes(), b'untouched')

    def test_alias_symlink_is_refused_before_any_parent_creation(self):
        for absolute in (False, True):
            root = self.root/str(absolute)/'rootfs'
            members = [('x', tarfile.SYMTYPE, '/' if absolute else '.'),
                       ('x/x/l', tarfile.SYMTYPE, '../..'),
                       ('l/newdir/evil', tarfile.REGTYPE, b'bad')]
            with self.assertRaises(ReconError): unpack_deb(package_members(members[:2]), root)
            self.assertFalse((root/'l').is_symlink())
            with self.assertRaises(ReconError): unpack_deb(package_members(members), root)
            self.assertFalse((self.root/'newdir').exists())

    def test_root_relative_links_preserve_text_and_resolve_on_disk(self):
        root = self.root/'rootfs'
        entries = [('usr/lib/payload', tarfile.REGTYPE, b'ok'),
                   ('absolute', tarfile.SYMTYPE, '/usr/lib'),
                   ('relative', tarfile.SYMTYPE, 'absolute'),
                   ('relative/new', tarfile.REGTYPE, b'new'),
                   ('hard', tarfile.LNKTYPE, 'absolute/payload')]
        unpack_deb(package_members(entries), root)
        self.assertEqual(os.readlink(root/'absolute'), '/usr/lib')
        self.assertEqual(os.readlink(root/'relative'), 'absolute')
        self.assertEqual((root/'usr/lib/new').read_bytes(), b'new')
        self.assertEqual((root/'hard').stat().st_ino, (root/'usr/lib/payload').stat().st_ino)


class ResolutionReviewTests(RootCase):
    kit = test_toolchains.ToolchainTests.kit
    def test_resolution_stops_before_download_or_build(self):
        c = self.kit(); lock = self.root/'toolchains/fixture/lock'
        lock.write_text('TODO-sha256 - TODO-url fixture 1 hardy main\n')
        index = b'Package: fixture\nVersion: 1\nArchitecture: i386\nSHA256: '+b'a'*64+b'\nSize: 12\nFilename: pool/main/f/fixture.deb\n'
        with patch('recon.packages.retrieve', return_value=gzip.compress(index)), \
             patch('recon.toolchains.download', side_effect=AssertionError('package download')), \
             contextlib.redirect_stdout(io.StringIO()) as output:
            toolchains.setup(c, 'fixture', resolve_pending=True)
        self.assertIn('review and commit the lock, then run setup', output.getvalue())
        self.assertIn('https://', lock.read_text())
        self.assertFalse((self.root/'engine.calls').exists())


class EngineReviewTests(RootCase):
    def test_signal_and_status_output_tolerate_lost_terminal(self):
        runner = Runner(Config(self.root), test_mode=True, stages=[])
        with patch('recon.runner.os.write', side_effect=OSError('terminal hung up')):
            runner.interrupted(signal.SIGHUP, None)
        self.assertEqual(runner.signals, 1)

    def test_reaped_stage_failure_is_never_signalled(self):
        runner = Runner(Config(self.root), test_mode=True,
                        stages=[Stage('failure', lambda c: 0, lambda c,s: 1/0)])
        with patch.object(runner, 'kill_stage') as kill:
            with self.assertRaises(ZeroDivisionError): runner.run()
        kill.assert_not_called()

    def test_delay_import_bounded_without_null_entry(self):
        for size in (0, 32, 33, 64):
            data = bytearray(make_pe())
            struct.pack_into('<II', data, 0x118+96+13*8, 0x1100, size)
            struct.pack_into('<8I', data, 0x500, 1, 0x1180, 0, 0, 0, 0, 0, 0)
            data[0x580:0x589] = b'LATE.dll\0'
            path = self.root/'pe'; path.write_bytes(data)
            self.assertEqual(identify(path)['delay_imported_dlls'], [] if size == 0 else ['LATE.dll'])
        # Reserved attribute bits are invalid even when the name pointer is valid.
        struct.pack_into('<I', data, 0x500, 3)
        path.write_bytes(data)
        with self.assertRaisesRegex(ReconError, 'attributes'): identify(path)
        struct.pack_into('<I', data, 0x500, 1)
        struct.pack_into('<I', data, 0x504, 0x999999)
        path.write_bytes(data)
        with self.assertRaises(ReconError): identify(path)

    def test_accept_cost_and_startup_git_calls_are_bounded(self):
        s = State(self.root); self.addCleanup(s.close)
        h = Holder(self.root); self.addCleanup(h.close)
        # Thousands of owned receipts must not enlarge an individual publication.
        from recon.util import atomic_json
        legacy = {}
        for i in range(2500):
            name = f'results/attempts/synthetic-{i}.json'
            p = self.root/name; p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(b'{}')
            legacy[name] = hashlib.sha256(b'{}').hexdigest()
        atomic_json(self.root/'state/generated.json',legacy)
        s.enqueue('work', 'bounded'); job = s.lease(h.id, 10)
        calls = []
        real_run = subprocess.run
        def measured(*args, **kwargs):
            if Path(args[0][0]).name == 'git':
                self.assertFalse(s.db.in_transaction, 'git held the write transaction')
                calls.append(args[0])
            return real_run(*args, **kwargs)
        writes = []
        real_write = journal.atomic_json
        def measured_write(path, value):
            writes.append(len(json.dumps(value)))
            return real_write(path, value)
        with patch('recon.journal.subprocess.run', side_effect=measured), \
             patch('recon.journal.atomic_json', side_effect=measured_write):
            s.accept(job, {'ok': True})
        self.assertLessEqual(len(calls), 3)
        self.assertLess(max(writes), 1500)
        accept_calls = len(calls)
        git(self.root, 'add', 'results')
        calls.clear()
        with patch('recon.journal.subprocess.run', side_effect=measured), \
             contextlib.redirect_stderr(io.StringIO()):
            journal.refuse_dirty(self.root)
        self.assertEqual(len(calls), 3)
        self.assertFalse((self.root/'state/generated.json').exists())
        print(f'receipt cost: 2500 earlier receipts; accept {accept_calls} Git calls; startup {len(calls)} Git calls; largest ownership write {max(writes)} bytes')
        git(self.root, 'commit', '-qm', 'receipts')
        journal.refuse_dirty(self.root)
        self.assertFalse(list((self.root/'state/generated').glob('*.json')))

    def test_attempt_counts_unchanged_after_rebuild(self):
        s = State(self.root); self.addCleanup(s.close)
        h = Holder(self.root); self.addCleanup(h.close)
        s.enqueue('work', 'attempt-count')
        for result in ({'ok': False}, {'ok': True}):
            s.accept(s.lease(h.id, 10), result)
        before = [tuple(r) for r in s.db.execute('SELECT attempts,state FROM jobs')]
        self.assertEqual(before, [(1, 'done')])
        s.rebuild(); self.assertEqual(before, [tuple(r) for r in s.db.execute('SELECT attempts,state FROM jobs')])
        clean = State(self.root/'clean'); self.addCleanup(clean.close)
        import shutil
        shutil.copytree(self.root/'results', self.root/'clean/results')
        clean.rebuild()
        self.assertEqual(before, [tuple(r) for r in clean.db.execute('SELECT attempts,state FROM jobs')])

    def test_cleanup_removes_only_dead_owned_containers_and_proofs(self):
        c = Config(self.root)
        h = Holder(self.root); self.addCleanup(h.close)
        from recon.util import digest
        token = digest(h.id)
        kit = self.root/'toolchains/fixture'; kit.mkdir(parents=True); (kit/'lock').write_text('fixture')
        live = toolchains.container_prefix(c)+token+'-live'
        dead = toolchains.container_prefix(c)+'0'*64+'-dead'
        live_dir = self.root/'cache/toolchains/fixture'/('proof-'+token+'-live')
        dead_dir = live_dir.with_name('proof-'+'0'*64+'-dead')
        live_dir.mkdir(parents=True); dead_dir.mkdir()
        with patch('recon.toolchains.engine', return_value=subprocess.CompletedProcess([],0,live+'\n'+dead+'\n','')) as engine:
            toolchains.cleanup(c)
        self.assertIn(['rm', '--force', dead], [a.args[1] for a in engine.call_args_list])
        self.assertNotIn(['rm', '--force', live], [a.args[1] for a in engine.call_args_list])
        self.assertTrue(live_dir.exists()); self.assertFalse(dead_dir.exists())


    def test_crashing_workers_are_parked_at_attempt_limit(self):
        self.configure(workers=2, attempts=2)
        p = self.root/'recon.toml'; p.write_text(p.read_text().replace('executor = "fake"','executor = "crasher:execute"'))
        (self.root/'crasher.py').write_text('import os, resource\ndef execute(job):\n    resource.setrlimit(resource.RLIMIT_CORE, (0,0))\n    os.kill(os.getpid(), job["payload"]["signal"])\n')
        s = State(self.root)
        for sig in (signal.SIGSEGV, signal.SIGABRT, signal.SIGKILL, signal.SIGXCPU):
            s.enqueue('crash', str(sig), payload={'signal': int(sig)})
        s.close()
        script = 'from recon.runner import Runner; from recon.config import Config; raise SystemExit(Runner(Config('+repr(str(self.root))+'), stages=[]).run())'
        r = subprocess.run([sys.executable,'-c',script], capture_output=True, text=True,
                           env=dict(os.environ, PYTHONPATH=str(PACKAGE_ROOT)), timeout=10)
        self.assertEqual(r.returncode, 2, r.stdout+r.stderr)
        s = State(self.root); self.addCleanup(s.close)
        self.assertEqual([tuple(r) for r in s.db.execute('SELECT attempts,state FROM jobs')], [(2,'parked')]*4)

    def test_closed_pipes_still_drain_first_signal(self):
        self.configure(sleep=.5, jobs=2)
        proc = self.start(); self.wait_executions(2)
        proc.stdout.close(); proc.stderr.close()
        proc.send_signal(signal.SIGHUP)
        self.assertEqual(proc.wait(timeout=5),130)
        s = State(self.root); self.addCleanup(s.close)
        self.assertEqual(s.db.execute("SELECT COUNT(*) FROM jobs WHERE state='done'").fetchone()[0],2)

    def test_second_signal_during_proof_removes_container_and_folder(self):
        c = test_toolchains.ToolchainTests.kit(self)
        toolchains.setup(c, 'fixture')
        git(self.root, 'add', 'toolchains'); git(self.root, 'commit', '-qm', 'fixture kit')
        (self.root/'block-engine').touch()
        script = ('from recon.runner import Runner; from recon.config import Config; from recon.stages import Stage; '
                  'from recon.toolchains import prove; raise SystemExit(Runner(Config('+repr(str(self.root))+'), '
                  'test_mode=True, stages=[Stage("proof",lambda c:0,lambda c,s:prove(c,"fixture"))]).run())')
        proc = subprocess.Popen([sys.executable,'-c',script], stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                env=dict(os.environ, PYTHONPATH=str(PACKAGE_ROOT)))
        try:
            deadline = time.monotonic()+8
            while not list((self.root/'fake-containers').glob('*')) and time.monotonic() < deadline:
                time.sleep(.02)
            self.assertTrue(list((self.root/'fake-containers').glob('*')))
            self.assertTrue(list((self.root/'cache/work').glob('proof-*')))
            proc.send_signal(signal.SIGTERM); time.sleep(.1)
            self.assertIsNone(proc.poll())
            proc.send_signal(signal.SIGTERM)
            out, err = proc.communicate(timeout=5)
            self.assertEqual(proc.returncode,130,out+err)
            self.assertFalse(list((self.root/'fake-containers').glob('*')))
            self.assertFalse(list((self.root/'cache/work').glob('proof-*')))
        finally:
            if proc.poll() is None: proc.kill()
            proc.communicate(timeout=5)

    def test_explicit_work_folder_is_the_only_writable_mount(self):
        c = test_toolchains.ToolchainTests.kit(self)
        r = self.cli('toolchain','run','--work','cache/work/explicit','fixture','--','exit-seven')
        self.assertEqual(r.returncode,7,r.stdout+r.stderr)
        calls = test_toolchains.ToolchainTests.calls(self)
        args = next(a for a in calls if a[0]=='run')
        mounts = [args[i+1] for i,a in enumerate(args) if a=='--volume']
        self.assertEqual(mounts,[str(self.root)+':/checkout:ro', str(self.root/'cache/work/explicit')+':/work:rw'])
        for work in (self.root, self.root/'.git', self.root/'state', self.root/'src',self.root/'cache'):
            with self.assertRaises(ReconError): toolchains.run(c,'fixture',['true'],work=work)

    def test_completed_crash_is_not_exempted_by_shutdown(self):
        import tempfile
        s = State(self.root); self.addCleanup(s.close)
        h = Holder(self.root); self.addCleanup(h.close)
        s.enqueue('work','already-crashed'); job = s.lease(h.id,10)
        runner = Runner(Config(self.root),test_mode=True,stages=[])
        runner.state = s
        out = tempfile.TemporaryFile(); err = tempfile.TemporaryFile()
        from unittest.mock import Mock
        proc = Mock(pid=123, returncode=-signal.SIGSEGV)
        proc.poll.return_value = proc.returncode
        runner.active[proc.pid] = (proc,job,out,err)
        runner.end_workers()
        self.assertEqual(s.db.execute('SELECT attempts FROM jobs').fetchone()[0],1)



def small_elf(code, symbols, *, kind=1, needed=()):
    """symbols: (name, offset, size, binding), all in one executable section."""
    base = 0 if kind == 1 else 0x1000
    strings = b'\0'
    table = bytes(16)
    for name, offset, size, binding in symbols:
        index = len(strings); strings += name.encode()+b'\0'
        table += struct.pack('<IIIBBH', index, base+offset, size, (binding<<4)|2, 0, 2)
    names = b'\0.shstrtab\0.text\0.strtab\0.symtab\0'
    if needed: names += b'.dynstr\0.dynamic\0'
    blobs = [b'', names, code, strings, table]
    if needed:
        dynstr = b'\0'; dynamic = b''
        for library in needed:
            dynamic += struct.pack('<II',1,len(dynstr))
            dynstr += library.encode()+b'\0'
        blobs += [dynstr, dynamic+bytes(8)]
    positions = []; payload = b''
    for blob in blobs:
        positions.append(52+len(payload)); payload += blob
    headers = bytes(40)
    section_names = ['.shstrtab', '.text', '.strtab', '.symtab']+(['.dynstr','.dynamic'] if needed else [])
    for i, name in enumerate(section_names, 1):
        headers += struct.pack('<10I', names.index(name.encode()), {2:1,4:2,6:6}.get(i,3),
                               6 if i == 2 else 0, base if i == 2 else 0, positions[i], len(blobs[i]),
                               3 if i == 4 else 5 if i == 6 else 0, 1 if i == 4 else 0, 1, 16 if i == 4 else 8 if i == 6 else 0)
    return b'\x7fELF'+bytes([1,1,1])+bytes(9)+struct.pack('<HHIIIIIHHHHHH',kind,3,1,0,0,52+len(payload),0,52,0,0,40,len(blobs),1)+payload+headers


class CompilerEvidenceReviewTests(RootCase):
    def function(self, code, *, size=None, binding=1, kind=1, name='owned'):
        return ELFFile(small_elf(code, [(name,0,len(code) if size is None else size,binding)], kind=kind)).functions()[0]

    def test_inferred_original_extent_accepts_only_padding(self):
        piece = self.function(b'\x55\xc3')
        for tail in (b'\x90', b'\x8d\x76\x00', b'\x8d\x74\x26\x00', b'\x8d\xb6\0\0\0\0',
                     b'\x8d\xb4\x26\0\0\0\0', b'\x8d\xbc\x27\0\0\0\0', b'\x66\x90', b'\0\0',
                     b'\x90\x66\x90\0'):
            original = ELFFile(small_elf(b'\x55\xc3'+tail+b'\xcc',
                               [('owned',0,0,1), ('next',2+len(tail),1,1)],kind=2)).functions()[0]
            r = toolchains.compare_piece([piece], {'owned':[original]})
            self.assertEqual(r['equal'], ['owned'])
            self.assertEqual(r['padded'], ['owned'])
        other = self.function(b'\x55\xc3\x41', size=0, kind=2)
        self.assertFalse(toolchains.masked_equal(piece, other))
        sized = self.function(b'\x55\xc3\x90', kind=2)
        self.assertFalse(toolchains.masked_equal(piece, sized))

    def test_local_duplicates_are_ignored_and_any_global_member_can_match(self):
        local = self.function(b'\xc3', binding=0)
        global_function = self.function(b'\xc3')
        r = toolchains.compare_piece([local], {'owned':[local, local]})
        self.assertEqual(r['found'], [])
        r = toolchains.compare_piece([self.function(b'\xcc'), global_function], {'owned':[local,global_function]})
        self.assertEqual(r['equal'], ['owned'])
        self.assertEqual(r['ambiguous'], [])

    def fixture(self, *, kind=2):
        root = self.root/'rootfs'
        (root/'usr/lib').mkdir(parents=True)
        (self.root/'original').write_bytes(small_elf(b'\x40'*20+b'\xc3', [('owned',0,21,1)],kind=kind))
        (self.root/'recon.local.toml').write_text('[originals]\nf="."\n[programs.fixture]\nroot="f"\nfile="original"\n')
        return root, Config(self.root)

    def test_each_claimed_piece_requires_evidence_and_exact_path(self):
        root, c = self.fixture()
        good = small_elf(b'\x40'*20+b'\xc3', [('owned',0,21,1)])
        absent = small_elf(b'\xc3', [('absent',0,1,1)])
        (root/'usr/lib/good.o').write_bytes(good)
        (root/'usr/lib/empty.o').write_bytes(absent)
        (root/'usr/lib/xen').mkdir(); (root/'usr/lib/xen/good.o').write_bytes(b'wrong candidate')
        spec = {'original':[{'name':'fixture', 'pieces':['usr/lib/good.o','usr/lib/empty.o']}]}
        reports, passed = toolchains.compiler_owned(root, spec, c)
        self.assertFalse(passed)
        spec['original'][0]['optional'] = {'usr/lib/empty.o':'No linked definition is expected.'}
        spec['compiler_owned'] = {'result':'not applicable', 'reason':'Only system pieces are checked.'}
        reports, passed = toolchains.compiler_owned(root, spec, c)
        self.assertTrue(passed)
        spec['original'][0]['pieces'] = ['usr/lib/empty.o']
        del spec['compiler_owned']
        self.assertFalse(toolchains.compiler_owned(root,spec,c)[1])

    def test_shared_original_uses_s_objects_and_no_crt1(self):
        root, c = self.fixture(kind=3)
        for name in ('crtbeginS.o','crtendS.o'):
            (root/'usr/lib'/name).write_bytes(small_elf(b'\x40'*20+b'\xc3', [('owned',0,21,1)]))
        spec = {'original':[{'name':'fixture', 'pieces':['usr/lib/crt1.o','usr/lib/crtbegin.o','usr/lib/crtend.o']}]}
        spec['compiler_owned'] = {'result':'not applicable', 'reason':'Only system pieces are checked.'}
        reports, passed = toolchains.compiler_owned(root,spec,c)
        self.assertTrue(passed)
        self.assertEqual(set(reports[0]['pieces']), {'usr/lib/crtbeginS.o','usr/lib/crtendS.o'})

    def test_per_original_claims_and_startup_ownership(self):
        import tomllib
        def specs(name):
            return tomllib.loads((PACKAGE_ROOT/'toolchains'/name/'expect.toml').read_text())['original']
        old = {p['name']:p['pieces'] for p in specs('gcc336-i386')}
        new = {p['name']:p['pieces'] for p in specs('gcc424-i386')}
        self.assertIn('usr/lib/gcc-lib/i486-linux-gnu/3.3.6/crtbegin.o', old['bf2-linux-ia32'])
        self.assertIn('usr/lib/gcc-lib/i486-linux-gnu/3.3.6/crtbeginS.o', old['aidll-linux-ia32'])
        self.assertIn('usr/lib/crt1.o', new['bf2-linux-ia32'])
        self.assertFalse(any('crtbegin' in p or 'crtend' in p for p in new['bf2-linux-ia32']))
        self.assertNotIn('usr/lib/gcc/i486-linux-gnu/4.2/crtbeginS.o', new['dice-py-linux-ia32'])
        self.assertIn('usr/lib/gcc-lib/i486-linux-gnu/3.3.6/crtbeginS.o', old['dice-py-linux-ia32'])
        for pieces in [*old.values(), *new.values()]:
            self.assertTrue(all(p.startswith('usr/lib/') for p in pieces))
            self.assertFalse(any(Path(p).name in ('libstdc++.a','libsupc++.a') for p in pieces))


    def test_dynamic_cpp_dependency_excludes_header_code_archives(self):
        root, c = self.fixture()
        (self.root/'original').write_bytes(small_elf(b'\x40'*20+b'\xc3', [('owned',0,21,1),('_Z6inlinev',0,21,1)],
                                                    kind=2,needed=['libstdc++.so.5']))
        (root/'usr/lib/good.o').write_bytes(small_elf(b'\x40'*20+b'\xc3',[('owned',0,21,1)]))
        for name in ('libstdc++.a','libsupc++.a'):
            (root/'usr/lib'/name).write_bytes(archive([('inline.o',small_elf(b'\xcc',[('_Z6inlinev',0,1,1)]))]))
        spec = {'original':[{'name':'fixture','pieces':['usr/lib/good.o','usr/lib/libstdc++.a','usr/lib/libsupc++.a']}]}
        spec['compiler_owned'] = {'result':'not applicable', 'reason':'Only system pieces are checked.'}
        reports, passed = toolchains.compiler_owned(root,spec,c)
        self.assertTrue(passed)
        self.assertEqual(reports[0]['cpp_linkage'],'dynamic')
        self.assertEqual(reports[0]['cpp_needed'],['libstdc++.so.5'])
        self.assertEqual(set(reports[0]['pieces']),{'usr/lib/good.o'})
