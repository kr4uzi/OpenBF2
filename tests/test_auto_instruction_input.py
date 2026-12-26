"""Local candidate listings are optional feedback tied to one measured ELF object."""
from hashlib import sha256
import json
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from match_fixtures import Writer, pair
from recon import auto_instruction_input as adapter, auto_plan


LLVM = """Disassembly of section .text:

00000000 <f>:
       0: b8 07 00 00 00               movl    $0x7, %eax
       5: e8 fc ff ff ff               calll   0x6 <f+0x6>
       a: a1 00 00 00 00               movl    0x0, %eax
       f: c3                           retl
"""

GNU = """Disassembly of section .gnu.linkonce.t.foo:

00000004 <foo>:
   4: 75 0a                   jne    10 <foo+0xc>
   6: c7 05 04 00 00 00 07    movl   $0x7,0x4
   d: 00 00 00
  10: 74 f2                   je     4 <foo>
  12: ff 50 10                call   *0x10(%eax)
  15: e9 fc ff ff ff          jmp    16 <foo+0x12>
"""


def branch_object():
    o = Writer(1)
    raw = bytes.fromhex('75 0a c7 05 04 00 00 00 07 00 00 00 74 f2 ff 50 10 e9 fc ff ff ff')
    text = o.section('.gnu.linkonce.t.foo', b'\x90'*4+raw+b'\xc3', flags=6)
    o.symbol('foo', 4, len(raw), section=text)
    data = o.symbol('storage', section=0, kind=0)
    tail = o.symbol('tail', section=0, kind=0)
    o.relocation(text, [(8, data, 1), (22, tail, 2)])
    return o.build()


class InstructionInput(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.base = self.root/'cache/comparison'/auto_plan.PROGRAM/'objects/33-5/trial'
        self.base.mkdir(parents=True)
        self.enterContext(patch.object(adapter.programs, 'path', lambda name: name))
        self.run = self.enterContext(patch.object(adapter.subprocess, 'run', side_effect=self.dump))
        self.output = LLVM
        self.save(pair(named_data=True)[1])

    def save(self, blob):
        self.blob = blob
        sha = sha256(blob).hexdigest()
        self.report = dict(object_sha256=sha, source_sha256='a'*64, dependencies={})
        receipt = dict(sha256=sha, source='a'*64, dependencies={})
        (self.base/'receipt.json').write_text(json.dumps(receipt))
        (self.base/'unit.o').write_bytes(blob)

    def dump(self, argv, **kwargs):
        self.path = Path(argv[-1])
        self.assertNotEqual(self.base, self.path.parent)
        self.assertFalse(self.path.parent.stat().st_mode & 0o077)
        self.assertEqual(self.path.read_bytes(), self.blob)
        self.assertTrue(kwargs['check'])
        self.assertGreater(kwargs['timeout'], 0)
        kwargs['stdout'].write(self.output.encode())

    def read(self, name='f'):
        return adapter.instructions(self.root, '33:5', self.report, name)

    def test_receipt_and_private_llvm_listing(self):
        rows = self.read()
        self.assertFalse(self.path.exists())
        self.assertEqual(rows[1], dict(offset=5, bytes='e8 fc ff ff ff', mnemonic='calll', operands='callee'))
        self.assertEqual(rows[0]['operands'], '$0x7, %eax')
        self.assertEqual(rows[2]['operands'], '0x0, %eax')
        self.assertEqual(rows[2]['inferred'], ['R_386_32: data'])
        self.assertEqual(rows[3]['operands'], '')

    def test_gnu_continuation_and_nonzero_start(self):
        self.save(branch_object())
        self.output = GNU
        rows = self.read('foo')
        self.assertEqual(self.run.call_args.args[0][:-1],
                         ['objdump', '-d', '-z', '--section=.gnu.linkonce.t.foo',
                          '--start-address=4', '--stop-address=26'])
        self.assertEqual([r['offset'] for r in rows], [0, 2, 12, 14, 17])
        self.assertEqual([r['operands'] for r in rows], ['L000c', '$0x7,0x4', 'L0000', '*0x10(%eax)', 'tail'])
        self.assertEqual(rows[1]['inferred'], ['R_386_32: storage+0x4'])

    def test_unsupported_destinations_are_unknown(self):
        for blob in (pair(callee='bad name')[1], pair(pic=1)[1]):
            self.save(blob)
            self.assertEqual(self.read()[1]['operands'], '?')
        self.save(pair()[1].replace(bytes.fromhex('e8 fc ff ff ff'), bytes.fromhex('e8 00 00 00 00')))
        self.output = LLVM.replace('e8 fc ff ff ff', 'e8 00 00 00 00')
        self.assertEqual(self.read()[1]['operands'], '?')

    def test_outside_and_mid_instruction_targets_do_not_gain_labels(self):
        obj = Writer(1)
        code = bytes.fromhex('e8 08 00 00 00 75 fa c3')
        section = obj.section('.text', code, flags=6)
        obj.symbol('f', 0, len(code), section=section)
        self.save(obj.build())
        self.output = """Disassembly of section .text:
  0: e8 08 00 00 00       call   d <untrusted>
  5: 75 fa                jne    1 <f+0x1>
  7: c3                   ret
"""
        self.assertEqual([r['operands'] for r in self.read()], ['?', '?', ''])

    def test_wrong_bytes_incomplete_or_wrong_section(self):
        for output in (LLVM.replace('b8 07', 'b8 08'), LLVM.replace('a:', 'b:'),
                       LLVM.split('f: c3')[0], LLVM.replace('.text', '.other'),
                       LLVM.replace('retl', '<unknown>')):
            with self.subTest(output=output):
                self.output = output
                self.assertEqual(self.read(), [])

    def test_wrong_unit_missing_symbol_or_changed_receipt(self):
        self.assertFalse(adapter.instructions(self.root, '../33:5', self.report, 'f'))
        self.assertFalse(self.read('other'))
        (self.base/'unit.o').write_bytes(b'changed')
        self.assertFalse(self.read())
        self.report['dependencies'] = {'extra': 'a'*64}
        self.assertFalse(self.read())
        self.run.assert_not_called()

    def test_tool_unavailable_or_excessive(self):
        for error in (FileNotFoundError(), subprocess.CalledProcessError(1, 'objdump'),
                      subprocess.TimeoutExpired('objdump', 5)):
            self.run.side_effect = error
            self.assertFalse(self.read())
        self.run.side_effect = self.dump
        with patch.object(adapter, '_MAX_OUTPUT', 10):
            self.assertFalse(self.read())
