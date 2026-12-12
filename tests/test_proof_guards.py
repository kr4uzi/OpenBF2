"""Regression checks for proof claims and filesystem failure outcomes."""
import contextlib
import io
import os
from pathlib import Path
import stat
import tarfile
import tomllib
from unittest.mock import patch

from recon import toolchains
from recon.config import Config, ReconError
from recon.identify import ELFFile
from recon.packages import unpack_deb
from recon.state import Holder
from support import RootCase, PACKAGE_ROOT
import test_toolchains
from test_toolchain_safety import function, package, BODY


COMPILER = 'usr/lib/gcc/fixture/owned.o'
DECLARATION = {'result': 'not applicable', 'reason': 'No compiler library code is linked.'}


class ClaimTests(RootCase):
    def measure(self, claims, candidates=None, originals=None, declaration=None):
        c = test_toolchains.ToolchainTests.kit(self)
        root = self.root/'rootfs'
        for spec in claims:
            for path in [*spec.get('pieces', []), *spec.get('absent', {})]:
                p = root/path; p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(b'object')
        expected = {'original': claims}
        if declaration: expected['compiler_owned'] = declaration
        with patch('recon.toolchains.piece_functions', return_value=candidates or [function()]), \
             patch.object(ELFFile, 'functions', return_value=originals if originals is not None else [function()]):
            return toolchains.compiler_owned(root, expected, c)

    def test_object_prefix_needs_evidence_and_optional_uses_bad_only(self):
        claims = [dict(name='fixture', pieces=[COMPILER])]
        reports, passed = self.measure(claims, [function(fragment=True)])
        self.assertFalse(reports[0]['pieces'][COMPILER]['passed'])
        self.assertFalse(passed)
        # Repeat without constructing another fixture in the same folder.
        c = Config(self.root)
        claims[0]['optional'] = {COMPILER: 'Only prefix fragments.'}
        with patch('recon.toolchains.piece_functions', return_value=[function(fragment=True)]), \
             patch.object(ELFFile, 'functions', return_value=[function()]):
            reports, passed = toolchains.compiler_owned(self.root/'rootfs', {'original': claims}, c)
        self.assertTrue(reports[0]['pieces'][COMPILER]['passed'])
        self.assertFalse(passed)
        # Optional cannot excuse missing, ambiguous, or differing code.
        for candidates, originals in (([function(fragment=True)], []),
                                      ([function(fragment=True)], [function(), function()]),
                                      ([function(fragment=True)], [function(b'\xcc'+BODY[1:])])):
            with patch('recon.toolchains.piece_functions', return_value=candidates), \
                 patch.object(ELFFile, 'functions', return_value=originals):
                reports, _ = toolchains.compiler_owned(self.root/'rootfs', {'original': claims}, c)
            self.assertFalse(reports[0]['pieces'][COMPILER]['passed'])

    def test_absence_only_requires_declaration(self):
        reports, passed = self.measure([dict(name='fixture', absent={COMPILER: 'No linked code.'})],
                                       originals=[function(name='other')])
        self.assertTrue(reports[0]['pieces'][COMPILER]['passed'])
        self.assertFalse(passed)

    def test_system_evidence_cannot_prove_compiler(self):
        reports, passed = self.measure([dict(name='fixture', pieces=['usr/lib/crt1.o'])])
        self.assertTrue(reports[0]['pieces']['usr/lib/crt1.o']['passed'])
        self.assertFalse(passed)

    def test_every_original_requires_compiler_evidence(self):
        _, passed = self.measure([dict(name='fixture', pieces=[COMPILER]),
                                 dict(name='fixture', pieces=['usr/lib/crt1.o'])])
        self.assertFalse(passed)

    def test_declaration_refuses_compiler_presence(self):
        with self.assertRaisesRegex(ReconError, 'compiler.*presence'):
            self.measure([dict(name='fixture', pieces=[COMPILER])], declaration=DECLARATION)

    def test_absence_rejects_ambiguous_symbol_names(self):
        reports, _ = self.measure([dict(name='fixture', absent={COMPILER: 'No linked code.'})],
                                  originals=[function(), function()], declaration=DECLARATION)
        self.assertFalse(reports[0]['pieces'][COMPILER]['passed'])

    def test_presence_and_absence_are_exclusive(self):
        with self.assertRaisesRegex(ReconError, 'present and absent'):
            toolchains.selected_pieces(dict(pieces=[COMPILER], absent={COMPILER: 'No linked code.'}), False)

    def test_internal_alignment_counts_as_substance(self):
        for padding in (b'\x90'*40, b'\x8d\x74\x26\x00'*8, b'\x0f\x1f\x00'*8):
            f = function(b'\x40'*8+padding+b'\x40'*7)
            self.assertFalse(toolchains.trivial_function(f))
            self.assertEqual(toolchains.compare_piece([f], {'owned': [f]})['evidence'], ['owned'])

    def test_object_missing_uses_both_masks(self):
        candidate = function(b'\x40'*20)
        original = function(b'\xcc'+b'\x40'*19, masks=set(range(1, 6)))
        reports, _ = self.measure([dict(name='fixture', pieces=[COMPILER], optional={COMPILER:'No evidence expected.'})],
                                  [candidate], [original])
        self.assertEqual(reports[0]['pieces'][COMPILER]['nontrivial_missing'], [])

    def test_public_64_bit_helpers(self):
        names = ['__negdi2', '__floatdixf', '__fixxfdi', '__fixunsxfdi', '__floatundixf',
                 '__absvdi2', '__addvdi3', '__subvdi3', '__mulvdi3', '__negvdi2', '__ffsdi2',
                 '__clzdi2', '__ctzdi2', '__popcountdi2', '__paritydi2']
        class Image:
            def symbols(self, *, dynamic):
                return [dict(name=n, section=0, binding=1) for n in names]+[
                    dict(name='__negdi2', section=2, binding=1), dict(name='ordinary', section=0, binding=1)]
        self.assertEqual(toolchains.imported_helpers(Image()), sorted(names))

    def test_expectations_optional_prefix_and_executable_absence(self):
        for kit in ('gcc336-i386', 'gcc424-i386'):
            spec = tomllib.loads((PACKAGE_ROOT/'toolchains'/kit/'expect.toml').read_text())
            for original in spec['original']:
                self.assertIn('usr/lib/crti.o', original['pieces'])
                self.assertIn('usr/lib/crti.o', original.get('optional', {}))
                if kit == 'gcc424-i386':
                    for stem in ('crtbegin', 'crtend'):
                        suffix = stem+('.o' if original['name'] == 'bf2-linux-ia32' else 'S.o')
                        self.assertTrue(any(p.endswith('/'+suffix) for p in original['absent']))


class FilesystemTests(RootCase):
    def test_identity_errors_are_tool_errors(self):
        p = self.root/'file'; p.write_bytes(b'file')
        with self.assertRaisesRegex(ReconError, 'cannot inspect'):
            toolchains.file_identity(p/'child')
        with patch.object(Path, 'stat', side_effect=PermissionError('denied')):
            with self.assertRaisesRegex(ReconError, 'cannot inspect'):
                toolchains.file_identity(self.root)

    def test_read_limit_uses_open_descriptor(self):
        p = self.root/'probe.o'; p.write_bytes(b'small')
        directory = os.open(self.root, os.O_RDONLY | os.O_DIRECTORY)
        self.addCleanup(os.close, directory)
        actual = os.fstat
        def too_large(fd):
            values = list(actual(fd)); values[6] = 64*1024*1024+1
            return os.stat_result(values)
        with patch('recon.toolchains.os.fstat', side_effect=too_large):
            with self.assertRaisesRegex(ReconError, '64 MiB'):
                toolchains.read_work_file(directory, 'probe.o')

    def test_root_member_mode_is_ignored(self):
        for mode in (0o555, 0):
            root = self.root/str(mode); root.mkdir(mode=0o755)
            try:
                unpack_deb(package([('./',tarfile.DIRTYPE,'',mode), ('file',tarfile.REGTYPE,b'ok',0o644)]), root)
                self.assertEqual(stat.S_IMODE(root.stat().st_mode), 0o755)
            finally:
                root.chmod(0o755)

    def test_hash_refuses_unlistable_folder(self):
        child = self.root/'blocked'; child.mkdir(); (child/'file').write_bytes(b'content')
        actual = os.scandir
        def denied(path):
            if Path(path) == child: raise PermissionError('cannot list folder')
            return actual(path)
        with patch('os.scandir', side_effect=denied):
            with self.assertRaisesRegex(ReconError, 'cannot list folder'):
                toolchains.root_hash(self.root)

    def test_failed_install_rename_preserves_previous_rootfs(self):
        c = test_toolchains.ToolchainTests.kit(self); toolchains.setup(c, 'fixture')
        root = self.root/'cache/toolchains/fixture/rootfs'
        (root/'previous').write_bytes(b'previous')
        before = toolchains.root_hash(root)
        actual = Path.rename
        def denied(p, target):
            if p.name == 'rootfs' and p.parent.name.startswith('build-'):
                raise PermissionError('cannot install rootfs')
            return actual(p, target)
        with patch.object(Path, 'rename', denied):
            with self.assertRaisesRegex(ReconError, 'cannot install rootfs'):
                toolchains.setup_one(c, 'fixture')
        self.assertEqual(toolchains.root_hash(root), before)


class OutcomeTests(RootCase):
    def test_owner_release_preserves_run_outcomes(self):
        c = test_toolchains.ToolchainTests.kit(self)
        actual = Holder.close
        def denied(owner):
            actual(owner)
            raise OSError('owner release failed')
        with patch.object(Holder, 'close', denied), contextlib.redirect_stderr(io.StringIO()) as notes:
            self.assertEqual(toolchains.run(c, 'fixture', ['exit-seven']).returncode, 7)
            with patch('recon.toolchains.engine', side_effect=ReconError('command failed')):
                with self.assertRaisesRegex(ReconError, 'command failed'):
                    toolchains.run(c, 'fixture', ['exit-seven'])
        self.assertIn('owner release failed', notes.getvalue())

    def test_proof_report_precedes_cleanup_and_cleanup_preserves_outcomes(self):
        c = test_toolchains.ToolchainTests.kit(self); toolchains.setup(c, 'fixture')
        actual = toolchains.tempfile.TemporaryDirectory.cleanup
        proof = self.root/'toolchains/fixture/proof.md'
        def denied(temporary):
            if Path(temporary.name).name.startswith('proof-'):
                self.assertTrue(proof.exists())
                actual(temporary)
                raise OSError('proof cleanup failed')
            actual(temporary)
        with patch.object(toolchains.tempfile.TemporaryDirectory, 'cleanup', denied), \
             contextlib.redirect_stderr(io.StringIO()) as notes:
            self.assertEqual(toolchains.prove(c, 'fixture'), 0)
        self.assertIn('proof cleanup failed', notes.getvalue())
        with patch.object(toolchains.tempfile.TemporaryDirectory, 'cleanup', side_effect=OSError('cleanup failed')), \
             patch('recon.toolchains.run', side_effect=ReconError('probe failed')), \
             contextlib.redirect_stderr(io.StringIO()) as notes:
            with self.assertRaisesRegex(ReconError, 'probe failed'):
                toolchains.prove(c, 'fixture')
        self.assertIn('cleanup failed', notes.getvalue())

    def test_report_evidence_optional_missing_and_absence_labels(self):
        c = test_toolchains.ToolchainTests.kit(self); toolchains.setup(c, 'fixture')
        p = self.root/'toolchains/fixture/expect.toml'
        # The object has evidence; its optional rule must not be reported as used.
        p.write_text(p.read_text()+'optional={"usr/lib/crt1.o"="Empty contribution permitted."}\n')
        self.assertEqual(toolchains.prove(c, 'fixture'), 0)
        report = (p.parent/'proof.md').read_text()
        self.assertIn('usr/lib/crt1.o, evidence:', report)
        self.assertNotIn('Optional without', report)
        self.assertIn('absence is judged by symbol name', report)
        original_measure = toolchains.compiler_owned
        def measured(*args, **kwargs):
            reports, passed = original_measure(*args, **kwargs)
            for r in reports[0]['pieces'].values():
                r['nontrivial_missing'] = ['missing']
            next(iter(reports[0]['pieces'].values()))['absence_reason'] = 'No linked code.'
            return reports, passed
        with patch('recon.toolchains.compiler_owned', side_effect=measured):
            toolchains.prove(c, 'fixture')
        report = (p.parent/'proof.md').read_text()
        self.assertNotIn('nontrivial_missing', report)
        self.assertNotIn('usr/lib/crt1.o, non-trivial, not found:', report)
        self.assertIn('non-trivial, not found:', report)
