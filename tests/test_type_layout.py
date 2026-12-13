"""Small linked-code examples for class storage observations, with no compiler."""
import json
import struct
from types import SimpleNamespace
import unittest

from match.elf import Symbol
from recon.type_evidence import TypeEvidence
from recon.type_layout import infer


def word(value):
    return struct.pack('<I', value)


ENTRY = bytes.fromhex('55 89 e5 8b 45 08')
POINTERS = b'\xc7\x00'+word(208)+b'\xc7\x40\x04'+word(220)
STORE = b'\xc7\x40\x08'+word(1)
CTOR = ENTRY+POINTERS+STORE+b'\x5d\xc3'
GETTER = ENTRY+bytes.fromhex('5d 8b 40 08 c3')


class LayoutTests(unittest.TestCase):
    def setUp(self):
        sections = [None, SimpleNamespace(address=0, kind=1, flags=2),
                    SimpleNamespace(address=0, kind=1, flags=6)]
        self.image = bytearray(2048)
        self.program = SimpleNamespace(kind=2, symtab=[], sections=sections,
                                       section=sections.__getitem__,
                                       bytes=lambda i, p, n: bytes(self.image[p:p+n]))
        self.add('_ZTVN10__cxxabiv117__class_type_infoE', 16, bytes(16), 1)
        self.add('_ZTVN10__cxxabiv121__vmi_class_type_infoE', 48, bytes(16), 1)
        self.add('_ZTS1A', 80, b'1A\0', 1)
        self.add('_ZTS1B', 84, b'1B\0', 1)
        self.add('_ZTS1C', 88, b'1C\0', 1)
        self.add('_ZTI1A', 100, struct.pack('<II', 24, 80), 1)
        self.add('_ZTI1B', 120, struct.pack('<II', 24, 84), 1)
        self.add('_ZTI1C', 140, struct.pack('<8I', 56, 88, 0, 2, 100, 2, 120, 0x402), 1)
        self.add('_ZTV1C', 200, struct.pack('<6I', 0, 140, 400, 0xfffffffc, 140, 500), 1)

    def add(self, name, address, data, kind=2):
        self.image[address:address+len(data)] = data
        symbols = self.program.symtab
        symbols.append(Symbol(name, address, len(data), 1, kind, kind, 3, len(symbols)+1))

    def report(self):
        return infer(self.program, TypeEvidence(self.program).describe('_ZTV1C'))

    def test_independent_getter_and_lifetime_writes(self):
        self.add('_ZN1CC1Ev', 300, CTOR)
        self.add('_ZNK1C6getRefEv', 400, GETTER)
        self.add('_ZN1CD1Ev', 500, ENTRY+POINTERS+bytes.fromhex('8b 40 08 85 c0 c9 c3'))
        self.add('_ZN1CD0Ev', 600, bytes.fromhex('55 89 e5 83 ec 08 89 5d fc 8b 5d 08 8b 43 08 c7 03')
                 +word(208)+b'\xc7\x43\x04'+word(220)+bytes.fromhex('85 c0 c9 c3'))
        report = self.report()
        self.assertEqual(json.loads(json.dumps(report)), report)
        self.assertEqual(report['minimum_size'], 12)
        self.assertEqual(report['ambiguities'], [])
        self.assertEqual([(r['variant'], r['offset'], r['address_point']) for r in report['vptr_writes']],
                         [(v, x, a) for v in ('C1', 'D1', 'D0') for x, a in ((0, 208), (4, 220))])
        field, = report['fields']
        self.assertEqual((field['offset'], field['size'], field['initial_values'], field['getters']),
                         (8, 4, [1], ['getRef']))
        self.assertEqual([(r['symbol'], r['instruction_offset'], r['access']) for r in field['evidence']],
                         [('3:10', 19, 'write'), ('3:11', 7, 'read'),
                          ('3:12', 19, 'read'), ('3:13', 12, 'read')])

    def test_no_constructor_proof_from_data_or_embedded_sequences(self):
        self.add('_ZN1C6getRefEv', 400, GETTER)
        self.add('_ZN1CC1Ev', 300, CTOR)
        for code in (b'\xc3'+CTOR, ENTRY+b'\xeb\x00'+CTOR[6:], CTOR[:-1],
                     CTOR.replace(word(220), word(208)), CTOR.replace(b'\x40\x08', b'\x40\xff')):
            self.image[300:300+len(code)] = code
            self.program.symtab[-1].size = len(code)
            with self.subTest(code=code):
                report = self.report()
                self.assertFalse(report['vptr_writes'])
                self.assertFalse(report['fields'])
        self.image[300:300+len(CTOR)] = CTOR
        self.program.symtab[-1].section = 1
        self.assertFalse(self.report()['fields'])

    def test_no_field_from_unrelated_or_ambiguous_read(self):
        self.add('_ZN1CC1Ev', 300, CTOR)
        self.add('_ZN1B6getRefEv', 400, GETTER)
        self.add('_ZN1C6getRefEi', 500, GETTER)
        self.add('_ZN1C4getXEv', 600, GETTER[:-1]+b'\x40\xc3')
        self.add('_ZN1C4getYEv', 700, GETTER)
        self.add('alias', 700, GETTER)
        self.add('_ZN1C4getZEv', 800, GETTER.replace(b'\x45\x08', b'\x45\x0c'))
        report = self.report()
        self.assertEqual(len(report['vptr_writes']), 2)
        self.assertEqual(report['fields'], [])
        self.assertEqual(report['minimum_size'], 8)

    def test_conflicting_or_overlapping_writes_stay_open(self):
        self.add('_ZN1CC1Ev', 300, CTOR)
        self.add('_ZN1C6getRefEv', 400, GETTER)
        self.add('_ZN1CC2Ev', 500, CTOR.replace(STORE, b'\xc7\x40\x08'+word(0)))
        report = self.report()
        self.assertEqual(report['fields'], [])
        self.assertEqual(report['ambiguities'][0]['initial_values'], [0, 1])
        self.image[500:500+len(CTOR)] = CTOR.replace(STORE, b'\xc7\x40\x0a'+word(0))
        self.assertEqual(self.report()['fields'], [])

    def test_stale_table(self):
        table = TypeEvidence(self.program).describe('_ZTV1C')
        table['groups'][0]['address_point'] += 4
        with self.assertRaises(ValueError):
            infer(self.program, table)
