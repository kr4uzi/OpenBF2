"""Regression checks for proof evidence, cleanup, extraction and command lifetime."""
import contextlib
import io
import os
from pathlib import Path
import signal
import struct
import subprocess
import sys
import tarfile
import time
import tomllib
from unittest.mock import patch

from recon import journal, toolchains
from recon import programs
from recon.config import Config, ReconError
from recon.identify import ELFFile
from recon.packages import unpack_deb
from recon.runner import Runner
from recon.stages import Stage
from recon.state import Holder
from recon.util import digest
from support import RootCase, PACKAGE_ROOT, git, make_pe
from test_extraction_runner_evidence import small_elf, package_members
import test_toolchains


def function(code=b'\xc3', binding=0, size=None):
    return ELFFile(small_elf(code, [('owned', 0, len(code) if size is None else size, binding)])).functions()[0]


class EvidenceTests(RootCase):
    kit = test_toolchains.ToolchainTests.kit

    def test_unique_local_matches_any_member_and_binding(self):
        original = function()
        for binding in (0, 1, 2):
            with self.subTest(binding=binding):
                r = toolchains.compare_piece([function(b'\xcc', binding), function(binding=binding)], {'owned': [original]})
                self.assertEqual(r['equal'], ['owned'])
        for witnesses in ([original, original], [original, function(b'\xcc')]):
            self.assertEqual(toolchains.compare_piece([original], {'owned': witnesses})['found'], [])

    def test_local_difference_fails_a_whole_object(self):
        c = self.kit()
        root = self.root/'rootfs'; (root/'usr/lib').mkdir(parents=True)
        code=b'\x40'*20+b'\xc3'
        (self.root/'original').write_bytes(small_elf(code*2, [('owned',0,len(code),0), ('other',len(code),len(code),0)], kind=2))
        piece = root/'usr/lib/owned.o'
        spec = {'original': [{'name': 'fixture', 'pieces': ['usr/lib/owned.o']}]}
        piece.write_bytes(small_elf(b'\xcc'+code[1:]+code, [('owned',0,len(code),0), ('other',len(code),len(code),1)]))
        reports, passed = toolchains.compiler_owned(root, spec, c)
        self.assertFalse(passed)
        r = reports[0]['pieces']['usr/lib/owned.o']
        self.assertEqual(r['local_different'], ['owned'])
        self.assertEqual(r['different'], [])
        piece.write_bytes(small_elf(b'\xcc', [('owned',0,1,0)]))
        self.assertFalse(toolchains.compiler_owned(root, spec, c)[1])

    def test_extra_padding_and_zero_runs(self):
        piece = function(b'\xc3')
        for tail in (b'\x89\xf6', b'\x8d\xbf\0\0\0\0', b'\x8d\xb6\0\0\0\0', b'\0\0', b'\x90\0\0'):
            with self.subTest(tail=tail):
                self.assertTrue(toolchains.masked_equal(piece, function(b'\xc3'+tail, size=0)))
        for tail in (b'\0\x90', b'\x90\0\0\x90', b'\0\x89\xf6'):
            with self.subTest(tail=tail):
                self.assertFalse(toolchains.masked_equal(piece, function(b'\xc3'+tail, size=0)))

    def test_startup_claims_are_required(self):
        for name in ('gcc336-i386', 'gcc424-i386'):
            spec = tomllib.loads((PACKAGE_ROOT/'toolchains'/name/'expect.toml').read_text())
            for original in spec['original']:
                optional=set(original.get('optional', {}))
                self.assertFalse(optional - {'usr/lib/crti.o','usr/lib/crtn.o','usr/lib/libc_nonshared.a'})
                if 'usr/lib/crtn.o' in original['pieces']:
                    self.assertIn('usr/lib/crtn.o', optional)

    def test_pie_selects_executable_startup_objects(self):
        c = self.kit()
        root = self.root/'rootfs'; (root/'usr/lib').mkdir(parents=True)
        code = b'\x40'*20+b'\xc3'
        blob = bytearray(small_elf(code, [('owned',0,len(code),0)], kind=3))
        # Append a valid PT_INTERP without moving any section offsets.
        phoff = len(blob); interp = b'/lib/fixture-ld.so\0'
        blob += struct.pack('<8I', 3, phoff+32, 0, 0, len(interp), len(interp), 4, 1)+interp
        struct.pack_into('<I', blob, 24, 0x1000)
        struct.pack_into('<I', blob, 28, phoff)
        struct.pack_into('<HH', blob, 42, 32, 1)
        (self.root/'original').write_bytes(blob)
        for name in ('crt1.o', 'crtbegin.o', 'crtend.o'):
            (root/'usr/lib'/name).write_bytes(small_elf(code, [('owned',0,len(code),1)]))
        spec = {'original': [{'name': 'fixture', 'pieces': ['usr/lib/crt1.o', 'usr/lib/crtbegin.o', 'usr/lib/crtend.o']}]}
        spec['compiler_owned'] = {'result':'not applicable', 'reason':'Only system selection is checked.'}
        reports, passed = toolchains.compiler_owned(root, spec, c)
        self.assertTrue(passed)
        self.assertEqual(set(reports[0]['pieces']), set(spec['original'][0]['pieces']))


class CleanupTests(RootCase):
    def lock(self):
        p = self.root/'toolchains/fixture/lock'; p.parent.mkdir(parents=True); p.write_text('fixture')
        git(self.root, 'add', 'toolchains'); git(self.root, 'commit', '-qm', 'cleanup lock')

    def test_engine_run_cleanup_failure_is_one_note(self):
        self.lock()
        for error in (FileNotFoundError('missing engine'), subprocess.CompletedProcess([], 9, '', 'engine failed')):
            with self.subTest(error=error), contextlib.redirect_stderr(io.StringIO()) as output:
                c = Config(self.root)
                runner = Runner(c, test_mode=True, stages=[])
                with patch('recon.toolchains.engine', side_effect=error if isinstance(error, Exception) else None,
                           return_value=error):
                    self.assertEqual(runner.run(), 0)
                self.assertEqual(output.getvalue().count('container cleanup note:'), 1)

    def test_shutdown_cleanup_does_not_replace_success_or_failure(self):
        self.lock()
        for fail in (False, True):
            c = Config(self.root)
            def action(c, s):
                if fail: raise ReconError('stage failure')
            runner = Runner(c, test_mode=True, stages=[Stage('check', lambda c: fail, action)])
            with patch('recon.toolchains.engine', side_effect=[subprocess.CompletedProcess([], 0, '', ''),
                                                            FileNotFoundError('engine disappeared')]):
                if fail:
                    with self.assertRaisesRegex(ReconError, 'stage failure'): runner.run()
                else:
                    self.assertEqual(runner.run(), 0)

    def test_required_engine_error_is_clear_and_removal_is_best_effort(self):
        c = test_toolchains.ToolchainTests.kit(self)
        with patch('recon.toolchains.subprocess.run', side_effect=FileNotFoundError('missing')):
            with self.assertRaisesRegex(ReconError, 'container engine.*unavailable'):
                toolchains.engine(c, ['run'])
        def engine(c, args, **kwargs):
            if args[0] == 'rm': raise OSError('removal failed')
            return subprocess.CompletedProcess([], 7 if args[0] == 'run' else 0, '', '')
        with patch('recon.toolchains.engine', side_effect=engine):
            self.assertEqual(toolchains.run(c, 'fixture', ['exit-seven']).returncode, 7)

    def test_work_isolation_and_owned_collection(self):
        c = test_toolchains.ToolchainTests.kit(self)
        for work in ('cache/toolchains/fixture', 'cache/downloads', 'cache/other', 'cache/work'):
            with self.subTest(work=work), self.assertRaisesRegex(ReconError, 'cache/work/'):
                toolchains.run(c, 'fixture', ['exit-seven'], work=work)
        holder = Holder(self.root); self.addCleanup(holder.close)
        parent = self.root/'cache/work'
        live = parent/('run-'+digest(holder.id)+'-live')
        dead = parent/('run-'+'0'*64+'-dead')
        foreign = parent/'run-personal'
        for p in (live, dead, foreign): p.mkdir(parents=True, exist_ok=True)
        toolchains.cleanup(c)
        self.assertTrue(live.exists()); self.assertTrue(foreign.exists()); self.assertFalse(dead.exists())
        toolchains.run(c, 'fixture', ['exit-seven'])
        args = next(a for a in reversed(test_toolchains.ToolchainTests.calls(self)) if a[0] == 'run')
        work = Path(next(a for a in args if a.endswith(':/work:rw')).removesuffix(':/work:rw'))
        self.assertRegex(work.name, r'^run-[0-9a-f]{64}-')


class ExtractionTests(RootCase):
    def test_symlinks_are_rechecked_after_all_packages(self):
        c = test_toolchains.ToolchainTests.kit(self)
        entries = [('sub', tarfile.DIRTYPE, ''), ('sub/l', tarfile.SYMTYPE, 'n/../../x'),
                   ('sub/n', tarfile.SYMTYPE, '..')]
        for split in (False, True):
            with self.subTest(split=split):
                packages = []
                for i, members in enumerate(([e] for e in entries) if split else [entries]):
                    p = self.root/f'package-{i}.deb'; p.write_bytes(package_members(members)); packages.append(p)
                with patch('recon.toolchains.download', side_effect=packages), \
                     patch('recon.toolchains.read_lock', return_value=[object() for p in packages]), \
                     patch('recon.toolchains.engine') as engine:
                    with self.assertRaisesRegex(ReconError, 'escapes rootfs'):
                        toolchains.setup_one(c, 'fixture')
                    self.assertFalse(any(a.args[1][0] == 'build' for a in engine.call_args_list))

    def test_directory_replaced_by_link_has_own_error(self):
        for kind in (tarfile.SYMTYPE, tarfile.LNKTYPE):
            root = self.root/str(kind)/'rootfs'
            entries = [('target', tarfile.REGTYPE, b'target'), ('dir', tarfile.DIRTYPE, ''),
                       ('dir', kind, 'target')]
            with self.subTest(kind=kind), self.assertRaisesRegex(ReconError, 'directory'):
                unpack_deb(package_members(entries), root)

    def test_hardlink_uses_member_time_destination_and_source(self):
        root = self.root/'rootfs'
        entries = [('a', tarfile.DIRTYPE, ''), ('b', tarfile.DIRTYPE, ''),
                   ('a/file', tarfile.REGTYPE, b'a'), ('b/file', tarfile.REGTYPE, b'b'),
                   ('alias', tarfile.SYMTYPE, 'a'), ('alias/hard', tarfile.LNKTYPE, 'alias/file'),
                   ('alias', tarfile.SYMTYPE, 'b')]
        unpack_deb(package_members(entries), root)
        self.assertTrue((root/'a/hard').exists())
        self.assertFalse((root/'b/hard').exists())
        self.assertEqual((root/'a/hard').stat().st_ino, (root/'a/file').stat().st_ino)


class IndexTests(RootCase):
    def test_unmerged_deletion_cannot_be_owned(self):
        # Build stages 1 and 2 directly, without branches or a merge command.
        journal.generated(self.root, 'targets/conflict', b'owned')
        git(self.root, 'add', 'targets'); git(self.root, 'commit', '-qm', 'owned')
        oid = git(self.root, 'rev-parse', 'HEAD:targets/conflict')
        subprocess.run([programs.path('git'), '-C', str(self.root), 'update-index', '--index-info'],
                       input=f'0 {"0"*40}\ttargets/conflict\n100644 {oid} 1\ttargets/conflict\n100644 {oid} 2\ttargets/conflict\n',
                       text=True, check=True)
        (self.root/'targets/conflict').unlink()
        from recon.util import atomic_json
        atomic_json(journal.ownership_path(self.root, 'targets/conflict'), {'name': 'targets/conflict', 'hashes': [None]})
        self.assertIs(journal.staged_contents(self.root)['targets/conflict'], False)
        with self.assertRaisesRegex(ReconError, 'foreign'): journal.refuse_dirty(self.root)

    def test_delay_import_rejects_reserved_attribute_bits(self):
        data = bytearray(make_pe())
        struct.pack_into('<II', data, 0x118+96+13*8, 0x1100, 32)
        struct.pack_into('<8I', data, 0x500, 3, 0x1180, 0, 0, 0, 0, 0, 0)
        data[0x580:0x589] = b'LATE.dll\0'
        from recon.identify import pe
        with self.assertRaisesRegex(ReconError, 'delay import.*attribute'): pe(bytes(data))


class SignalTests(RootCase):
    def test_signal_during_container_removal_retries_cleanup(self):
        from recon.lifetime import CommandInterrupted
        c = test_toolchains.ToolchainTests.kit(self)
        removals = []
        def engine(c, args, **kwargs):
            if args[0] == 'rm':
                removals.append(args[-1])
                if len(removals) == 1:
                    raise CommandInterrupted()
            return subprocess.CompletedProcess([], 0, '', '')
        with patch('recon.toolchains.engine', side_effect=engine):
            with self.assertRaises(CommandInterrupted):
                toolchains.run(c, 'fixture', ['exit-seven'])
        self.assertEqual(len(removals), 2)
        self.assertEqual(removals[0], removals[1])

    def test_standalone_commands_remove_container_on_signal(self):
        c = test_toolchains.ToolchainTests.kit(self)
        toolchains.setup(c, 'fixture')
        (self.root/'block-engine').touch()
        for action in ('run', 'prove'):
            for sig in (signal.SIGTERM, signal.SIGHUP):
                with self.subTest(action=action, sig=sig):
                    args = ['toolchain', action, 'fixture']+(['--', 'exit-seven'] if action == 'run' else [])
                    proc = subprocess.Popen([sys.executable, '-m', 'recon', '--root', str(self.root), *args],
                                            stdout=subprocess.PIPE, stderr=subprocess.PIPE, start_new_session=True,
                                            env=dict(os.environ, PYTHONPATH=str(PACKAGE_ROOT)))
                    try:
                        deadline = time.monotonic()+5
                        while not list((self.root/'fake-containers').glob('*')) and time.monotonic() < deadline:
                            time.sleep(.02)
                        self.assertTrue(list((self.root/'fake-containers').glob('*')))
                        proc.send_signal(sig)
                        out, err = proc.communicate(timeout=5)
                        self.assertEqual(proc.returncode, 130, out+err)
                        self.assertFalse(list((self.root/'fake-containers').glob('*')))
                        self.assertFalse(list((self.root/'cache/work').glob('run-*')))
                        self.assertFalse(list((self.root/'cache/work').glob('proof-*')))
                    finally:
                        try: os.killpg(proc.pid, signal.SIGKILL)
                        except ProcessLookupError: pass
                        proc.communicate(timeout=5)
                        # The deliberately broken implementation leaves its fake
                        # engine child alive; end only this fixture's process.
                        for p in (self.root/'fake-containers').glob('*'):
                            p.unlink()
