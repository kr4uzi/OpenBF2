"""Proof strength and host filesystem/lifetime regression checks."""
import contextlib
import io
import os
from pathlib import Path
import signal
import shutil
import stat
import struct
import subprocess
import sys
import tarfile
import time
import tomllib
from unittest.mock import patch

from recon import toolchains
from recon.config import ReconError
from recon.identify import ELFFile
from recon.lifetime import CommandInterrupted, command_signals
from recon.packages import unpack_deb, validate_symlinks
from support import RootCase, PACKAGE_ROOT
from test_extraction_runner_evidence import small_elf
import test_toolchains
from test_toolchains import archive


BODY = b'\x55\x89\xe5' + b'\x40'*17 + b'\xc3'


def function(code=BODY, name='owned', binding=1, **extra):
    result = ELFFile(small_elf(code, [(name, 0, len(code), binding)])).functions()[0]
    return dict(result, **extra)


class ProofTests(RootCase):
    def fixture(self, functions, originals=None, archive_piece=False, **claim):
        c = test_toolchains.ToolchainTests.kit(self)
        root = self.root/'rootfs'; (root/'usr/lib/gcc/fixture').mkdir(parents=True)
        piece = 'usr/lib/gcc/fixture/owned.a' if archive_piece else 'usr/lib/gcc/fixture/owned.o'
        (root/piece).write_bytes(b'!<arch>\n' if archive_piece else b'\x7fELF')
        spec = {'original': [dict(name='fixture', pieces=[] if claim.get('absent') else [piece], **claim)]}
        if claim.get('absent'): spec['compiler_owned'] = {'result':'not applicable', 'reason':'No linked compiler code.'}
        originals = functions if originals is None else originals
        with patch('recon.toolchains.piece_functions', return_value=functions), \
             patch.object(ELFFile, 'functions', return_value=originals):
            reports, passed = toolchains.compiler_owned(root, spec, c)
        return reports[0]['pieces'][piece], passed

    def test_trivial_equal_is_listed_but_never_evidence(self):
        for code in (b'\xc3', b'\x55\x89\xe5\x5d\xc3', b'\x40'*15,
                     *(bytes([0x8b, 4+8*r, 0x24, 0xc3]) for r in range(8))):
            with self.subTest(code=code):
                r = toolchains.compare_piece([function(code)], {'owned': [function(code)]})
                self.assertEqual(r['equal'], ['owned'])
                self.assertEqual(r['trivial'], ['owned'])
        r, passed = self.fixture([function(b'\xc3')])
        self.assertFalse(passed)

    def test_masked_fields_and_padding_do_not_reach_threshold(self):
        for f in (function(b'\x40'*19, masks={0,1,2,3}),
                  function(b'\xc3'+b'\x90'*40, inferred=True)):
            r = toolchains.compare_piece([f], {'owned': [f]})
            self.assertEqual(r['trivial'], ['owned'])
        r = toolchains.compare_piece([function(b'\x40'*16)], {'owned': [function(b'\x40'*16)]})
        self.assertEqual(r['evidence'], ['owned'])

    def test_whole_object_requires_every_nontrivial_function(self):
        functions = [function(), function(name='local', binding=0), function(name='missing')]
        r, passed = self.fixture(functions, [function(), function(BODY+b'\xcc', name='local', binding=0)])
        self.assertEqual(r['local_different'], ['local'])
        self.assertEqual(r['absent'], ['missing'])
        self.assertFalse(passed)

    def test_archive_allows_unselected_local_code(self):
        r, passed = self.fixture([function(), function(name='local', binding=0), function(name='missing')],
                                [function(), function(BODY+b'\xcc', name='local', binding=0)], True)
        self.assertTrue(passed)
        self.assertEqual(r['evidence'], ['owned'])

    def test_prefix_is_not_standalone_evidence(self):
        r, passed = self.fixture([function(fragment=True)])
        self.assertFalse(passed)
        self.assertFalse(r['passed'])
        self.assertEqual(r['fragments'], ['owned'])

    def test_absent_claim_ignores_trivial_matches(self):
        r, passed = self.fixture([function(b'\xc3')], absent={'usr/lib/gcc/fixture/owned.o': 'No linked code.'})
        self.assertTrue(passed)
        self.assertEqual(r['absence_reason'], 'No linked code.')

    def test_absent_claim_rejects_nontrivial_equality(self):
        r, passed = self.fixture([function()], absent={'usr/lib/gcc/fixture/owned.o': 'No linked code.'})
        self.assertFalse(passed)

    def test_archive_global_difference_fails_despite_other_evidence(self):
        r, passed = self.fixture([function(), function(name='other')],
                                [function(), function(BODY+b'\xcc', name='other')], True)
        self.assertFalse(passed)
        self.assertEqual(r['different'], ['other'])

    def test_optional_archive_with_only_trivial_matches(self):
        r, passed = self.fixture([function(), function(b'\xc3', name='small')],
                                [function(b'\xc3', name='small')], True,
                                optional={'usr/lib/gcc/fixture/owned.a': 'Only trivial equality is expected.'})
        self.assertTrue(r['passed'])
        # No claim in this original establishes ownership yet.
        self.assertFalse(passed)
        self.assertEqual(r['trivial'], ['small'])

    def test_static_symtab_does_not_hide_undefined_dynamic_helpers(self):
        # Add a separate dynsym to an ELF that already has a symtab.
        blob = bytearray(small_elf(BODY, [('owned',0,len(BODY),1)], kind=2))
        shoff = struct.unpack_from('<I', blob, 32)[0]
        headers = bytes(blob[shoff:]); del blob[shoff:]
        strings = b'\0__udivdi3\0__umoddi3\0__divdi3\0'
        str_offset = len(blob); blob += strings
        sym_offset = len(blob)
        blob += bytes(16)
        for offset, section in ((1,0),(11,0),(21,2)):
            blob += struct.pack('<IIIBBH', offset,0,0,0x12,0,section)
        struct.pack_into('<I', blob, 32, len(blob))
        struct.pack_into('<H', blob, 48, 7)
        blob += headers
        blob += struct.pack('<10I', 0,3,0,0,str_offset,len(strings),0,0,1,0)
        blob += struct.pack('<10I', 0,11,0,0,sym_offset,64,5,1,4,16)
        self.assertEqual(toolchains.imported_helpers(ELFFile(bytes(blob))), ['__udivdi3','__umoddi3'])

    def test_expectations_record_driver_and_absences(self):
        specs = {n: tomllib.loads((PACKAGE_ROOT/'toolchains'/n/'expect.toml').read_text())
                 for n in ('gcc336-i386','gcc424-i386')}
        self.assertEqual(specs['gcc424-i386']['compiler_owned']['result'], 'not applicable')
        self.assertEqual(len(specs['gcc336-i386']['original']), 3)
        for kit, spec in specs.items():
            for original in spec['original']:
                self.assertTrue(any(p.endswith('/libgcc.a') for p in original['absent']))
                if kit == 'gcc424-i386':
                    self.assertTrue(any(p.endswith('/'+('crtbegin.o' if original['name'] == 'bf2-linux-ia32' else 'crtbeginS.o')) for p in original['absent']))

    def test_jump_fill_and_multibyte_nops(self):
        for tail in (b'\xeb\x04'+b'\x90'*4, b'\x0f\x1f\x00', b'\x0f\x1f\x40\x00',
                     b'\x0f\x1f\x44\x00\x00', b'\x66\x0f\x1f\x84\x00'+bytes(4)):
            with self.subTest(tail=tail):
                self.assertTrue(toolchains.masked_equal(function(), function(BODY+tail, inferred=True)))
        for tail in (b'\xeb\x04'+b'\x90'*3, b'\xeb\x03\x90\xcc\x90', b'\x0f\x1f', b'\x0f\x1f\xc0'):
            self.assertFalse(toolchains.padding_only(tail))

    def test_not_applicable_still_checks_system_pieces(self):
        c = test_toolchains.ToolchainTests.kit(self); toolchains.setup(c, 'fixture')
        p = self.root/'toolchains/fixture/expect.toml'
        p.write_text('compiler_owned = { result="not applicable", reason="No compiler runtime code is linked." }\n'+p.read_text().replace(', "usr/lib/gcc/fixture/libstdc++.a"', ''))
        result = self.cli('toolchain', 'prove', 'fixture')
        self.assertEqual(result.returncode, 0, result.stdout+result.stderr)
        self.assertIn('compiler-owned code NOT APPLICABLE', result.stdout)
        self.assertNotIn('compiler-owned code PASS', result.stdout)
        report = (p.parent/'proof.md').read_text()
        self.assertIn('No compiler runtime code is linked.', report)
        self.assertIn('System pieces and absence claims: PASS', report)
        original = self.root/'original'
        original.write_bytes(original.read_bytes().replace(b'\x90\xaa\xbb\xcc\xdd', b'\x91\xaa\xbb\xcc\xdd'))
        result = self.cli('toolchain', 'prove', 'fixture')
        self.assertEqual(result.returncode, 1, result.stdout+result.stderr)
        self.assertIn('system pieces and absence claims FAIL', result.stdout)


class WorkTests(RootCase):
    def test_work_boundary_cannot_alias_checkout(self):
        c = test_toolchains.ToolchainTests.kit(self)
        (self.root/'cache/work').symlink_to(self.root, target_is_directory=True)
        with patch('recon.toolchains.cleanup'), patch('recon.toolchains.engine') as engine:
            with self.assertRaises(ReconError):
                toolchains.run(c, 'fixture', ['true'], work=self.root/'src/new')
            engine.assert_not_called()

    def test_aliases_of_protected_folders_and_allowed_work_boundary(self):
        c = test_toolchains.ToolchainTests.kit(self)
        for p in ('cache/toolchains','cache/work/child'):
            (self.root/p).mkdir(parents=True)
        alias = self.root.parent/(self.root.name+'-mount')
        real_stat = Path.stat
        for target in (self.root/'.git', self.root/'cache/toolchains', self.root/'cache/downloads',
                       self.root/'cache/work'):
            def aliased_stat(p, *args, **kwargs):
                if p.is_relative_to(alias): p = target/p.relative_to(alias)
                return real_stat(p, *args, **kwargs)
            with self.subTest(target=target), patch.object(Path, 'stat', aliased_stat):
                if target.name == 'work':
                    toolchains.validate_work(c, alias/'child')
                    with self.assertRaises(ReconError): toolchains.validate_work(c, alias)
                else:
                    with self.assertRaises(ReconError): toolchains.validate_work(c, alias/'child')

    def test_case_and_volume_aliases_are_checked_by_identity(self):
        c = test_toolchains.ToolchainTests.kit(self)
        # Emulate an alternate mount spelling on any filesystem, with the same
        # stat identities as the checkout. resolve deliberately retains it.
        alias = self.root.parent/(self.root.name+'-alias')
        self.addCleanup(shutil.rmtree, alias, ignore_errors=True)
        real_stat = Path.stat
        def aliased_stat(p, *args, **kwargs):
            if p.is_relative_to(alias):
                p = self.root/p.relative_to(alias)
            return real_stat(p, *args, **kwargs)
        with patch.object(Path, 'stat', aliased_stat), patch.object(Path, 'resolve', lambda p: p), \
             patch('recon.toolchains.cleanup'), patch('recon.toolchains.engine') as engine:
            for work in (alias, alias/'.git', alias/'cache/toolchains/new', alias/'cache/downloads/new', alias/'src/new'):
                with self.subTest(work=work), self.assertRaises(ReconError):
                    toolchains.run(c, 'fixture', ['true'], work=work)
            engine.assert_not_called()

    def test_source_exists_before_container_and_output_links_are_refused(self):
        c = test_toolchains.ToolchainTests.kit(self); toolchains.setup(c, 'fixture')
        victim = self.root/'victim'; victim.write_bytes(b'untouched')
        def run(c, name, command, *, work, capture):
            self.assertEqual((work/'probe.c').read_text(), '#include <stddef.h>\nint recon_probe(int x) { return x + 1; }\n')
            if '-c' in command:
                (work/'probe.o').symlink_to(victim)
            return subprocess.CompletedProcess([], 0, 'Fixture compiler' if '--version' in command else '', '')
        with patch('recon.toolchains.run', side_effect=run):
            with self.assertRaisesRegex(ReconError, 'regular file'):
                toolchains.prove(c, 'fixture')
        self.assertEqual(victim.read_bytes(), b'untouched')

    def test_temp_folder_removed_while_owner_is_live(self):
        c = test_toolchains.ToolchainTests.kit(self)
        from recon.state import Holder
        real_close = Holder.close
        def close(owner):
            self.assertFalse(list((self.root/'cache/work').glob('run-*')))
            real_close(owner)
        with patch.object(Holder, 'close', close):
            toolchains.run(c, 'fixture', ['exit-seven'])

    def test_host_file_io_refuses_links_and_special_files(self):
        victim = self.root/'victim'; victim.write_bytes(b'untouched')
        directory = os.open(self.root, os.O_RDONLY | os.O_DIRECTORY)
        self.addCleanup(os.close, directory)
        link = self.root/'source'; link.symlink_to(victim)
        with self.assertRaises(ReconError): toolchains.write_work_file(directory, 'source', b'overwrite')
        with self.assertRaises(ReconError): toolchains.read_work_file(directory, 'source')
        os.mkfifo(self.root/'fifo')
        with self.assertRaises(ReconError): toolchains.read_work_file(directory, 'fifo')
        self.assertEqual(victim.read_bytes(), b'untouched')
        toolchains.write_work_file(directory, 'fresh', b'body')
        self.assertEqual(toolchains.read_work_file(directory, 'fresh'), b'body')
        with self.assertRaises(ReconError): toolchains.write_work_file(directory, 'fresh', b'rewrite')

    def test_read_refuses_link_substituted_after_lstat(self):
        victim = self.root/'victim'; victim.write_bytes(b'untouched')
        output = self.root/'probe.o'; output.write_bytes(b'output')
        directory = os.open(self.root, os.O_RDONLY | os.O_DIRECTORY)
        self.addCleanup(os.close, directory)
        real_lstat = os.lstat
        def substitute(name, **kwargs):
            value = real_lstat(name, **kwargs)
            output.unlink(); output.symlink_to(victim)
            return value
        with patch('recon.toolchains.os.lstat', side_effect=substitute):
            with self.assertRaises(ReconError): toolchains.read_work_file(directory, 'probe.o')


def package(entries):
    stream = io.BytesIO()
    with tarfile.open(fileobj=stream, mode='w:gz') as tar:
        for name, kind, value, mode in entries:
            item = tarfile.TarInfo(name); item.type = kind; item.mode = mode
            if kind == tarfile.REGTYPE:
                item.size = len(value); tar.addfile(item, io.BytesIO(value))
            else:
                item.linkname = value; tar.addfile(item)
    return archive([('debian-binary', b'2.0\n'), ('data.tar.gz', stream.getvalue())])


class UnpackTests(RootCase):
    def test_directory_modes_are_deferred_until_graph_validation(self):
        for mode in (0o311, 0o644, 0o444):
            root = self.root/str(mode)
            blob = package([('d',tarfile.DIRTYPE,'',mode), ('d/child',tarfile.REGTYPE,b'ok',0o444)])
            observed = []
            def validate(p):
                observed.append(stat.S_IMODE((p/'d').stat().st_mode))
                validate_symlinks(p)
            with patch('recon.packages.validate_symlinks', side_effect=validate):
                unpack_deb(blob, root)
            try:
                self.assertTrue(observed)
                self.assertTrue(all(m & 0o700 == 0o700 for m in observed))
                self.assertEqual(stat.S_IMODE((root/'d').stat().st_mode), mode)
            finally:
                (root/'d').chmod(0o700)

    def test_entry_type_conflicts_are_package_errors(self):
        for first, second in ((tarfile.DIRTYPE,tarfile.REGTYPE), (tarfile.REGTYPE,tarfile.DIRTYPE)):
            entries = [('same',first,b'x' if first == tarfile.REGTYPE else '',0o755),
                       ('same',second,b'x' if second == tarfile.REGTYPE else '',0o755)]
            with self.assertRaisesRegex(ReconError, 'package:'):
                unpack_deb(package(entries), self.root/str(first))

    def test_walk_and_lstat_errors_are_never_silenced(self):
        def walk(*args, **kwargs):
            kwargs['onerror'](PermissionError('cannot list directory'))
            return iter(())
        with patch('recon.packages.os.walk', side_effect=walk):
            with self.assertRaisesRegex(ReconError, 'cannot list'):
                validate_symlinks(self.root)
        (self.root/'link').symlink_to('seed')
        real_lstat = os.lstat
        def denied(path, *args, **kwargs):
            if Path(path).name == 'link': raise PermissionError('cannot inspect link')
            return real_lstat(path, *args, **kwargs)
        with patch('recon.packages.os.lstat', side_effect=denied):
            with self.assertRaisesRegex(ReconError, 'cannot inspect link'):
                validate_symlinks(self.root)

    def test_late_escaping_link_under_restricted_directory_is_rejected(self):
        for mode in (0o311, 0o644):
            root = self.root/str(mode)
            blob = package([('d',tarfile.DIRTYPE,'',0o755), ('d/sub',tarfile.DIRTYPE,'',0o755),
                            ('d/alias',tarfile.SYMTYPE,'sub',0o777),
                            ('d/link',tarfile.SYMTYPE,'alias/../..',0o777),
                            ('d/alias',tarfile.SYMTYPE,'..',0o777), ('d',tarfile.DIRTYPE,'',mode)])
            try:
                with self.subTest(mode=mode), self.assertRaises(ReconError):
                    unpack_deb(blob, root)
                    validate_symlinks(root)
            finally:
                (root/'d').chmod(0o700)


class CleanupTests(RootCase):
    def test_second_signal_interrupts_cleanup_wait(self):
        with command_signals():
            with self.assertRaises(CommandInterrupted): os.kill(os.getpid(), signal.SIGTERM)
            with self.assertRaises(CommandInterrupted): os.kill(os.getpid(), signal.SIGTERM)

    def test_second_signal_ends_hanging_removal_and_returns_130(self):
        test_toolchains.ToolchainTests.kit(self)
        script = self.root/'fake-engine'
        script.write_text(script.read_text().replace("if args[0]=='rm':", "if args[0]=='rm':\n    import time\n    (root/'removing').touch()\n    time.sleep(30)"))
        (self.root/'block-engine').touch()
        proc = subprocess.Popen([sys.executable, '-m', 'recon', '--root', str(self.root),
                                 'toolchain','run','fixture','--','exit-seven'],
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE, start_new_session=True,
                                env=dict(os.environ, PYTHONPATH=str(PACKAGE_ROOT)))
        def wait_for(predicate):
            deadline = time.monotonic()+5
            while not predicate() and time.monotonic() < deadline:
                time.sleep(.02)
            self.assertTrue(predicate())
        try:
            wait_for(lambda: bool(list((self.root/'fake-containers').glob('*'))))
            proc.send_signal(signal.SIGTERM)
            wait_for(lambda: (self.root/'removing').exists())
            proc.send_signal(signal.SIGTERM)
            out, err = proc.communicate(timeout=3)
            self.assertEqual(proc.returncode, 130, out+err)
            self.assertFalse(list((self.root/'cache/work').glob('run-*')))
        finally:
            try: os.killpg(proc.pid, signal.SIGKILL)
            except ProcessLookupError: pass
            proc.communicate(timeout=5)

    def test_arbitrary_cleanup_errors_preserve_command_result(self):
        c = test_toolchains.ToolchainTests.kit(self)
        with patch('recon.toolchains.names', side_effect=ValueError('bad cleanup metadata')):
            toolchains.cleanup(c)
        def engine(c, args, **kwargs):
            if args[0] in ('ps','rm'): raise RuntimeError('cleanup engine error')
            return subprocess.CompletedProcess([],7,'','')
        with patch('recon.toolchains.engine', side_effect=engine), contextlib.redirect_stderr(io.StringIO()) as output:
            self.assertEqual(toolchains.run(c, 'fixture', ['exit-seven']).returncode, 7)
        self.assertIn('cannot remove', output.getvalue())
        self.assertIn(toolchains.container_prefix(c), output.getvalue())
