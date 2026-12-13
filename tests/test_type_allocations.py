"""Instruction boundaries and symbol identities in synthetic linked factories."""
import struct
from types import SimpleNamespace
import unittest

from match.elf import Symbol
from recon.type_allocations import observe
from recon.type_evidence import TypeEvidence
from recon.type_layout import infer


FRAME = bytes.fromhex('55 89 e5 83 ec 18')
GUARD = bytes.fromhex('8b 5d 0c 85 db 74 07 31 c0 89 ec 5d c3 90')


def body(prefix=FRAME, size=4, allocator=128, constructor=256, transfer=b'\x89\x04\x24\x89\xc3'):
    code = bytearray(prefix)

    def call(target):
        code.extend(b'\xe8'+struct.pack('<i', target-(512+len(code)+5)))

    code.extend(b'\xc7\x04\x24'+struct.pack('<I', size))
    call(allocator)
    code.extend(transfer)
    call(constructor)
    return bytes(code)+b'\xc9\xc3'


class AllocationTests(unittest.TestCase):
    def setUp(self):
        sections = [None, SimpleNamespace(address=0, kind=1, flags=2),
                    SimpleNamespace(address=0, kind=1, flags=6)]
        self.image = bytearray(1024)
        self.program = SimpleNamespace(kind=2, symtab=[], sections=sections, plt={128: '_Znwj'},
            section=sections.__getitem__, bytes=lambda i, p, n: bytes(self.image[p:p+n]))

        def add(name, address, data, kind=1):
            self.image[address:address+len(data)] = data
            symbols = self.program.symtab
            symbols.append(Symbol(name, address, len(data), 1, kind, kind, 3, len(symbols)+1))

        add('_ZTVN10__cxxabiv117__class_type_infoE', 16, bytes(16))
        add('_ZTS1A', 80, b'1A\0')
        add('_ZTI1A', 100, struct.pack('<II', 24, 80))
        add('_ZTV1A', 200, struct.pack('<III', 0, 100, 300))
        add('_ZN1AC1Ev', 256, bytes.fromhex('55 89 e5 8b 45 08 c7 00 d0 00 00 00 5d c3'), 2)
        add('_ZN1A6createEv', 512, body(), 2)
        self.table = TypeEvidence(self.program).describe('_ZTV1A')
        self.layout = infer(self.program, self.table)

    def read(self, code):
        self.image[512:512+len(code)] = code
        self.program.symtab[-1].size = len(code)
        return observe(self.program, self.table, self.layout)

    def test_direct_or_guarded_factory_preserves_actual_request(self):
        for prefix, size in ((FRAME, 4), (FRAME+GUARD, 20)):
            self.assertEqual(self.read(body(prefix, size)), [
                dict(symbol='3:6', name='_ZN1A6createEv', offset=len(prefix), size=size, constructor='3:5')])

    def test_no_scanning_past_unknown_instructions_or_into_immediates(self):
        for prefix in (FRAME+b'\xb8', FRAME+b'\xc3', b'\x90'+FRAME,
                       FRAME+GUARD.replace(b'\x74\x07', b'\x74\x08')):
            with self.subTest(prefix=prefix):
                self.assertEqual(self.read(body(prefix)), [])
        self.assertEqual(self.read(body()[:-3]), [])

    def test_wrong_target_or_register_transfer(self):
        for code in (body(allocator=129), body(constructor=257), body(transfer=b'\x89\x14\x24'),
                     body(transfer=b'\x89\x04\x24\x89\xdc')):
            with self.subTest(code=code):
                self.assertEqual(self.read(code), [])
        self.program.plt[128] = '_Znaj'
        self.assertEqual(self.read(body()), [])

    def test_scope_requires_class_factory_and_observed_complete_constructor(self):
        self.program.symtab[-1].name = '_ZN1B6createEv'
        self.assertEqual(self.read(body()), [])
        self.program.symtab[-1].name = '_ZN1A6createEv'
        self.program.symtab[-2].name = '_ZN1AC2Ev'
        with self.assertRaises(ValueError):
            self.read(body())
        self.layout = infer(self.program, self.table)
        self.assertEqual(self.read(body()), [])
        self.program.kind = 1
        with self.assertRaises(ValueError):
            self.read(body())
