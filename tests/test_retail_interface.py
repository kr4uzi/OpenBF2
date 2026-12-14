"""Synthetic linked tables and event words, without any registration or PE."""
import struct
import unittest

from match import ELF
from match_fixtures import Writer
from recon.retail_interface import interface, number
from recon.type_evidence import TypeEvidence


CLASS = '4dice3hfe5Probe'
BASE = '4dice3hfe4Base'
GETTER = '_ZNK'+CLASS+'7getTypeEv'
OWN = '_ZN'+CLASS+'3actEi'
PARENT = '_ZN'+BASE+'4saveEv'
D1, D0 = ('_ZN'+CLASS+d+'Ev' for d in ('D1', 'D0'))
DEFAULT = (PARENT, D1, D0, GETTER, OWN)


def fixture(slots=DEFAULT, *, alias=None, word='_ZN4dice3hfe7GEValueE', bad_load=False, base=True):
    obj = Writer(2)
    code, data = bytearray(256), bytearray(384)
    obj.section('.text', code, flags=6, address=0x1000)
    obj.section('.rodata', data, address=0x2000)

    def put(offset, name, raw):
        data[offset:offset+len(raw)] = raw
        obj.symbol(name, 0x2000+offset, len(raw), kind=1, section=2)

    def words(*xs):
        return struct.pack('<%dI' % len(xs), *xs)

    put(0, '_ZTVN10__cxxabiv117__class_type_infoE', bytes(16))
    put(16, '_ZTVN10__cxxabiv120__si_class_type_infoE', bytes(16))
    put(32, '_ZTSN'+BASE+'E', ('N'+BASE+'E\0').encode())
    put(64, '_ZTSN'+CLASS+'E', ('N'+CLASS+'E\0').encode())
    put(96, '_ZTIN'+BASE+'E', words(0x2008, 0x2020))
    put(112, '_ZTIN'+CLASS+'E', words(0x2018, 0x2040, 0x2060) if base else words(0x2008, 0x2040))
    targets = {}
    for name in dict.fromkeys(slots):
        offset = len(targets)*16
        targets[name] = 0x1000+offset
        raw = bytes.fromhex('55 a1 00210000 89e5 5d c3') if name == GETTER else b'\xc3'
        code[offset:offset+len(raw)] = raw
        if name == GETTER and bad_load:
            code[offset+1] = 0xb8
        obj.symbol(name, targets[name], len(raw))
        if name == alias:
            obj.symbol('function_alias', targets[name], len(raw))
    put(128, '_ZTVN'+CLASS+'E', words(0, 0x2070, *(targets[name] for name in slots)))
    put(256, word, words(123))
    if alias == 'data':
        put(256, 'alias', words(123))
    return TypeEvidence(ELF(obj.build()))


class InterfaceTests(unittest.TestCase):
    def test_owned_and_inherited_slots(self):
        evidence = fixture()
        row = interface(evidence, 'Probe')
        self.assertEqual(row['base'], '_ZTIN'+BASE+'E')
        self.assertEqual(row['windows_slots'], 4)
        self.assertEqual((row['getter_slot'], row['getter']), (2, GETTER))
        self.assertEqual(row['slots'], [dict(name=GETTER, linux_slot=3, windows_slot=2),
                                        dict(name=OWN, linux_slot=4, windows_slot=3)])
        self.assertEqual(row['inherited'], [dict(name=PARENT, linux_slot=0, windows_slot=0)])
        self.assertEqual(number(evidence, 'Probe'), 123)

    def test_getter_before_destructor_and_no_base(self):
        row = interface(fixture((GETTER, D1, D0, OWN), base=False), 'Probe')
        self.assertEqual((row['getter_slot'], row['windows_slots']), (0, 3))
        self.assertIsNone(row['base'])
        self.assertEqual(row['inherited'], [])

    def test_rejects_ambiguous_incompatible_or_missing_entries(self):
        for slots in ((D0, D1, GETTER), (D1, OWN, D0, GETTER), (D1, D0, OWN), (D1, D0, GETTER, GETTER),
                      (D1, D0, GETTER, '_ZThn4_'+OWN[2:]), (D1, D0, GETTER, '_ZN1A1fEv'),
                      (D1, D0, GETTER, OWN, OWN[:-1]+'f')):
            with self.subTest(slots=slots), self.assertRaises(ValueError):
                interface(fixture(slots), 'Probe')
        for name in (GETTER, PARENT, OWN, D1):
            with self.subTest(alias=name), self.assertRaises(ValueError):
                interface(fixture(alias=name), 'Probe')

    def test_data_checks_are_separate(self):
        for args in (dict(alias='data'), dict(bad_load=True), dict(word='_ZN4dice3hfe6GEValueE'),
                     dict(word='_ZN4dice3hfe7ZZValueE'), dict(word='_ZN4else3hfe7GEValueE')):
            with self.subTest(args=args):
                evidence = fixture(**args)
                self.assertEqual(interface(evidence, 'Probe')['getter'], GETTER)
                with self.assertRaises(ValueError):
                    number(evidence, 'Probe')
