"""Scratch targets need an unambiguous method and bytes from the pinned executable."""
from hashlib import sha256
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import retail, scratch_target
from test_match_pe import image


class ScratchTarget(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.config = SimpleNamespace(root=root, original=lambda name: root/name)
        self.program = root/retail.PROGRAM
        program = bytearray(image())
        program[0x27c:0x280] = b'ABCD'
        self.program.write_bytes(program)
        digest = sha256(program).hexdigest()
        folder = root/'targets'/retail.PROGRAM
        folder.mkdir(parents=True)
        (folder/'identify.json').write_text(json.dumps(dict(sha256=digest)))
        self.name = '?read@Test@@QBEHXZ'
        self.candidate = dict(symbol='33:42', prototype='Test::read() const')
        self.method = dict(header='Test.h', state='unique', kind='method', candidates=[self.candidate],
                           prototype=self.candidate['prototype'])
        self.claim = dict(state='corroborated', rva=0x107c, size=4, linux_symbol='33:42', sources=['calls'])
        declarations = dict(program=retail.LINUX, original='a'*64, methods={self.name: self.method})
        self.report = dict(program=retail.PROGRAM, program_sha256=digest,
                           linux_program=retail.LINUX, linux_sha256='a'*64, declarations=declarations,
                           summary=dict(conflicts=0), methods={self.name: self.claim})
        self.enterContext(patch.object(retail, 'discover', return_value=self.report))

    def test_reads_only_the_claimed_original_range(self):
        self.assertEqual(scratch_target.targets(self.config),
                         {'33:42': dict(name=self.name, rva=0x107c, size=4,
                                        code=b'ABCD', header='Test.h', prototype='Test::read() const')})

    def test_skips_unsupported_or_nonunique_declarations(self):
        for change in (dict(state='variants'), dict(state='ambiguous'), dict(kind='constructor'),
                       dict(candidates=[]), dict(candidates=[self.candidate, self.candidate])):
            with self.subTest(change=change), patch.dict(self.method, change):
                self.assertEqual(scratch_target.targets(self.config), {})
        self.claim['state'] = 'unresolved'
        self.assertEqual(scratch_target.targets(self.config), {})

    def test_rejects_conflicting_identity_and_duplicate_claims(self):
        for record, change in ((self.claim, dict(linux_symbol='33:45')),
                               (self.candidate, dict(prototype='Test::other() const')),
                               (self.report['summary'], dict(conflicts=1)),
                               (self.report, dict(program_sha256='b'*64)),
                               (self.report, dict(linux_sha256='b'*64))):
            with self.subTest(change=change), patch.dict(record, change), self.assertRaises(ValueError):
                scratch_target.targets(self.config)
        self.report['declarations']['methods']['other'] = self.method
        self.report['methods']['other'] = dict(self.claim, rva=0x1010)
        with self.assertRaisesRegex(ValueError, 'conflicting Linux'):
            scratch_target.targets(self.config)

    def test_rejects_data_sections_and_changed_program(self):
        with patch.dict(self.claim, rva=0x2000), self.assertRaisesRegex(ValueError, 'executable'):
            scratch_target.targets(self.config)
        self.program.write_bytes(image()+b'changed')
        with self.assertRaisesRegex(ValueError, 'identification'):
            scratch_target.targets(self.config)
