"""Claim spelling, evidence boundaries and installed proof outcomes."""
import contextlib
import io
import json
from pathlib import Path
import shutil
from unittest.mock import patch

from recon import toolchains
from recon.config import ReconError
from recon.identify import ELFFile
from recon.state import Holder, State
from recon.util import file_hash
from support import RootCase
import test_proof_guards
import test_toolchains
from test_toolchain_safety import function, BODY


COMPILER = test_proof_guards.COMPILER
DECLARATION = test_proof_guards.DECLARATION


class ClaimTests(RootCase):
    measure = test_proof_guards.ClaimTests.measure

    def test_dot_absence_refused_with_declaration(self):
        with self.assertRaisesRegex(ReconError, 'proof:.*canonical'):
            self.measure([dict(name='fixture', absent={'./'+COMPILER: 'No linked code.'})],
                         declaration=DECLARATION)

    def test_dot_absence_refused_without_declaration(self):
        with self.assertRaisesRegex(ReconError, 'proof:.*canonical'):
            self.measure([dict(name='fixture', absent={'./'+COMPILER: 'No linked code.'})])

    def test_all_claim_paths_require_canonical_spelling(self):
        invalid = ('./usr/lib/a.o', '/usr/lib/a.o', 'usr//lib/a.o', 'usr/./lib/a.o',
                   'usr/../lib/a.o', 'usr/lib/a.o/', '', '.', 'usr/lib/\0a.o')
        for label in ('pieces', 'optional', 'absent'):
            for path in invalid:
                spec = {label: [path] if label == 'pieces' else {path: 'Reason.'}}
                if label == 'optional': spec['pieces'] = ['usr/lib/a.o']
                with self.subTest(label=label, path=path), self.assertRaisesRegex(ReconError, 'proof:.*canonical'):
                    toolchains.selected_pieces(spec, False)

    def test_case_alias_refused_under_declaration(self):
        with self.assertRaisesRegex(ReconError, 'compiler.*presence'):
            self.measure([dict(name='fixture', pieces=[COMPILER.replace('/gcc/', '/GCC/')])],
                         declaration=DECLARATION)

    def test_compiler_library_classification_ignores_case(self):
        for path in ('USR/LIB/GCC/fixture/owned.o', 'usr/lib/GCC-LIB/fixture/owned.o'):
            self.assertTrue(toolchains.compiler_library(path))

    def test_presence_and_absence_case_aliases_are_exclusive(self):
        with self.assertRaisesRegex(ReconError, 'present and absent'):
            toolchains.selected_pieces(dict(pieces=[COMPILER], absent={COMPILER.upper(): 'No code.'}), False)

    def test_case_alias_keys_are_refused(self):
        for spec in (dict(pieces=[COMPILER, COMPILER.upper()]),
                     dict(absent={COMPILER: 'Reason.', COMPILER.upper(): 'Reason.'}),
                     dict(pieces=[COMPILER], optional={COMPILER: 'Reason.', COMPILER.upper(): 'Reason.'}),
                     dict(pieces=[COMPILER], optional={COMPILER.upper(): 'Reason.'}),
                     dict(pieces=[COMPILER], optional={COMPILER:'Reason.'}, absent={COMPILER.upper():'Reason.'})):
            with self.subTest(spec=spec), self.assertRaises(ReconError):
                toolchains.selected_pieces(spec, False)

    def test_case_alias_keys_across_originals_are_refused(self):
        with self.assertRaisesRegex(ReconError, 'differ only in case'):
            toolchains.owned_declaration({'original': [dict(pieces=[COMPILER]),
                                                       dict(absent={COMPILER.upper():'No linked code.'})]})

    def test_duplicate_local_names_fail_absence(self):
        reports, passed = self.measure([dict(name='fixture', absent={COMPILER:'No linked code.'})],
                                      [function(binding=0)], [function(binding=0), function(binding=0)],
                                      DECLARATION)
        result = reports[0]['pieces'][COMPILER]
        self.assertEqual(result['ambiguous'], ['owned'])
        self.assertFalse(result['passed'])
        self.assertFalse(passed)

    def test_operand_padding_bytes_are_substance(self):
        for code in (bytes.fromhex('55 89 e5 8b 55 0c 8b 45 08 5d 8b 04 90 8b 00 c3'),
                     b''.join(bytes([0xb8+r])+b'\x90'*4 for r in range(4))+b'\xc3'):
            f = function(code)
            with self.subTest(code=code):
                self.assertFalse(toolchains.trivial_function(f))
                equal = toolchains.compare_piece([f], {'owned':[f]})
                self.assertEqual(equal['evidence'], ['owned'])
                self.assertEqual(toolchains.compare_piece([f], {})['nontrivial_missing'], ['owned'])

    def test_operand_padding_bytes_fail_absence(self):
        code = bytes.fromhex('55 89 e5 8b 55 0c 8b 45 08 5d 8b 04 90 8b 00 c3')
        reports, passed = self.measure([dict(name='fixture', absent={COMPILER:'No linked code.'})],
                                      [function(code)], [function(code)], DECLARATION)
        self.assertFalse(reports[0]['pieces'][COMPILER]['passed'])
        self.assertFalse(passed)

    def test_trailing_padding_remains_trivial(self):
        for tail in (b'\x90'*40, b'\x8d\x74\x26\0'*8, b'\x0f\x1f\0'*8,
                     b'\xeb\x04'+b'\x90'*4+b'\x66\x90', b'\x90'*10+bytes(4)):
            f = function(b'\x40'*15+tail)
            with self.subTest(tail=tail):
                self.assertTrue(toolchains.trivial_function(f))
                self.assertEqual(toolchains.compare_piece([f], {'owned':[f]})['evidence'], [])
                self.assertFalse(toolchains.trivial_function(function(b'\x40'*16+tail)))

    def test_evidence_requires_equality_using_both_masks(self):
        candidate = function(BODY, masks={4,5})
        changed = bytearray(BODY); changed[4:8] = b'\xcc'*4
        original = function(bytes(changed), masks={6,7})
        result = toolchains.compare_piece([candidate], {'owned':[original]})
        self.assertEqual(result['evidence'], ['owned'])
        self.assertEqual(result['nontrivial_missing'], [])
        changed[8] = 0xcc
        result = toolchains.compare_piece([candidate], {'owned':[dict(original, code=bytes(changed))]})
        self.assertEqual(result['evidence'], [])
        self.assertEqual(result['different'], ['owned'])
        self.assertEqual(result['nontrivial_missing'], ['owned'])

    def test_original_relocations_alone_can_establish_evidence(self):
        c = test_toolchains.ToolchainTests.kit(self)
        code = b'\xb8'+bytes(4)+b'\x40'*16+b'\xc3'
        root = self.root/'rootfs'; (root/COMPILER).parent.mkdir(parents=True)
        (root/COMPILER).write_bytes(test_toolchains.object_elf(code, relocation=False))
        changed = bytearray(code); changed[1:5] = b'\xcc'*4
        spec = {'original':[dict(name='fixture', pieces=[COMPILER])]}
        for outside_mask in (False, True):
            if outside_mask: changed[5] = 0xcc
            (self.root/'original').write_bytes(test_toolchains.object_elf(bytes(changed), linked=True))
            reports, passed = toolchains.compiler_owned(root, spec, c)
            result = reports[0]['pieces'][COMPILER]
            self.assertEqual(passed, not outside_mask)
            self.assertEqual(result['evidence'], [] if outside_mask else ['__cxa_throw'])

    def test_optional_archive_local_difference_fails(self):
        c = test_toolchains.ToolchainTests.kit(self)
        piece = 'usr/lib/gcc/fixture/owned.a'
        root = self.root/'rootfs'; (root/piece).parent.mkdir(parents=True)
        (root/piece).write_bytes(b'!<arch>\n')
        spec = {'original':[dict(name='fixture', pieces=[piece], optional={piece:'May have no evidence.'})]}
        for other_evidence in (False, True):
            candidates = [function(binding=0)]
            originals = [function(b'\xcc'+BODY[1:], binding=0)]
            if other_evidence:
                candidates.append(function(name='equal'))
                originals.append(function(name='equal'))
            with self.subTest(other_evidence=other_evidence), \
                 patch('recon.toolchains.piece_functions', return_value=candidates), \
                 patch.object(ELFFile, 'functions', return_value=originals):
                reports, passed = toolchains.compiler_owned(root, spec, c)
            result = reports[0]['pieces'][piece]
            self.assertEqual(result['local_different'], ['owned'])
            self.assertFalse(result['passed'])
            self.assertFalse(passed)

    def test_unsigned_divmod_helper_is_imported(self):
        class Image:
            def symbols(self, *, dynamic):
                return [dict(name='__udivmoddi4', section=0, binding=1)]
        self.assertEqual(toolchains.imported_helpers(Image()), ['__udivmoddi4'])


class OutcomeTests(RootCase):
    def test_installed_rootfs_marker_survives_previous_removal_failure(self):
        c = test_toolchains.ToolchainTests.kit(self); toolchains.setup_one(c, 'fixture')
        cache = self.root/'cache/toolchains/fixture'; root = cache/'rootfs'
        (root/'old-only').write_bytes(b'old')
        (cache/'built.json').write_text('{}')
        actual = shutil.rmtree
        def denied(path, *args, **kwargs):
            if Path(path).name.startswith('previous-rootfs-'):
                raise PermissionError('cannot remove old tree')
            return actual(path, *args, **kwargs)
        with patch('recon.toolchains.shutil.rmtree', side_effect=denied):
            with self.assertRaisesRegex(ReconError, 'previous-rootfs-') as caught:
                toolchains.setup_one(c, 'fixture')
        previous, = cache.glob('previous-rootfs-*')
        self.assertIn(str(previous), str(caught.exception))
        self.assertTrue((previous/'old-only').exists())
        self.assertFalse((root/'old-only').exists())
        self.assertEqual(json.loads((cache/'built.json').read_text()),
                         dict(lock=file_hash(self.root/'toolchains/fixture/lock'), rootfs=toolchains.root_hash(root)))
        state = State(self.root)
        try:
            self.assertEqual(state.status()['stages'][0]['state'], 'failed')
        finally:
            state.close()
        # An unchanged-input setup also collects the previous installation.
        toolchains.setup_one(c, 'fixture')
        self.assertFalse(previous.exists())

    def test_successful_rebuild_collects_only_this_kits_previous_trees(self):
        c = test_toolchains.ToolchainTests.kit(self)
        cache = self.root/'cache/toolchains/fixture'; cache.mkdir(parents=True)
        previous = cache/'previous-rootfs-stale'; previous.mkdir(); (previous/'old').touch()
        other = self.root/'cache/toolchains/other/previous-rootfs-stale'; other.mkdir(parents=True)
        toolchains.setup_one(c, 'fixture')
        self.assertFalse(previous.exists())
        self.assertTrue(other.exists())

    def test_owner_release_preserves_proof_outcomes(self):
        c = test_toolchains.ToolchainTests.kit(self); toolchains.setup_one(c, 'fixture')
        actual = Holder.close
        def denied(owner):
            actual(owner)
            raise OSError('owner release failed')
        for outcome in (0, 1, ReconError('proof failed')):
            with self.subTest(outcome=outcome), patch.object(Holder, 'close', denied), \
                 patch('recon.toolchains.prove_owned', side_effect=outcome if isinstance(outcome, Exception) else None,
                       return_value=outcome), contextlib.redirect_stderr(io.StringIO()) as notes:
                if isinstance(outcome, Exception):
                    with self.assertRaisesRegex(ReconError, 'proof failed'):
                        toolchains.prove(c, 'fixture')
                else:
                    self.assertEqual(toolchains.prove(c, 'fixture'), outcome)
            self.assertIn('owner release failed', notes.getvalue())

    def test_invalid_expectations_refused_before_setup_checks(self):
        c = test_toolchains.ToolchainTests.kit(self)
        expect = self.root/'toolchains/fixture/expect.toml'
        expect.write_text(expect.read_text().replace('"usr/lib/crt1.o"', '"./usr/lib/crt1.o"'))
        with self.assertRaisesRegex(ReconError, 'proof:.*canonical'):
            toolchains.prove(c, 'fixture')

    def test_expectation_claims_are_validated_once(self):
        c = test_toolchains.ToolchainTests.kit(self); toolchains.setup_one(c, 'fixture')
        with patch('recon.toolchains.validate_claims', wraps=toolchains.validate_claims) as validate:
            self.assertEqual(toolchains.prove(c, 'fixture'), 0)
        self.assertEqual(validate.call_count, 1)

    def test_optional_report_sentence_requires_rule_to_pass(self):
        c = test_toolchains.ToolchainTests.kit(self); toolchains.setup_one(c, 'fixture')
        expect = self.root/'toolchains/fixture/expect.toml'
        expect.write_text(expect.read_text()+'optional={"usr/lib/crt1.o"="Small contribution."}\n')
        original_compare = toolchains.compare_piece
        for differs in (False, True):
            def compare(candidates, originals):
                result = original_compare(candidates, originals)
                if candidates[0]['member'] == 'crt1.o':
                    result['evidence'] = []
                    if differs: result['different'] = ['mismatch']
                return result
            with patch('recon.toolchains.compare_piece', side_effect=compare):
                self.assertEqual(toolchains.prove(c, 'fixture'), 1 if differs else 0)
            report = (expect.parent/'proof.md').read_text()
            self.assertEqual('Optional without non-trivial evidence: Small contribution.' in report, not differs)
        self.assertIn('Only trailing padding', report)
        self.assertIn('padding inside a function counts as ordinary bytes', report)
