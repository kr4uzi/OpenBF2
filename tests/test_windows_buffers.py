"""Synthetic paired getters, receiver offsets, sparse callers and writer flow."""
import struct
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.pe import PE
from recon import windows_buffers as buffers
from test_match_pe import image, TABLE


def call(at, target):
    return b'\xe8'+struct.pack('<i', target-at-5)


def fixture():
    raw = image()
    struct.pack_into('<I', raw, TABLE+40+8, 0x200)
    for i in range(2):
        entry = 0x1000+i*0x100
        flag = 0x14-i
        code = (bytes.fromhex('55 8b ec 83 ec 10 53 56 57 8b f1 6a 00 8d 7e 18 68')
                + struct.pack('<I', 300+i) + b'\x8b\xcf')
        for target in [0x11d0, 0x11e0]+[0x11f0]*4:
            code += call(entry+len(code), target)
        code += bytes([0xc6, 0x46, flag, 0, 0xc3])
        offset = 0x200+i*0x100
        raw[offset:offset+len(code)] = code
        for where, tail in [(0x60, '8b 46 1c 5e c3'),
                            (0x80, '8b 4e 1c 85 c9 75 04 33 c0 5e c3 8b 46 20 2b c1 5e c3')]:
            getter = bytes([0x56, 0x8b, 0xf1, 0x80, 0x7e, flag, 0, 0x74, 5])
            getter += call(entry+where+len(getter), entry)+bytes.fromhex(tail)
            raw[offset+where:offset+where+len(getter)] = getter
    return raw


def linux(_elf, _db, owner):
    index = buffers.CLASSES.index(owner)
    return (300+index, 4+index), [SimpleNamespace(index=index*3+i, table=1, name=role)
                                   for i, role in enumerate(buffers.ROLES)]


class BufferTests(unittest.TestCase):
    def setUp(self):
        self.headers = {'Game/'+name+'.h': (
            'namespace dice { namespace hfe { class '+name+' { public: const void* getNetBuffer(); '
            'int getNetBufferSize(); private: void updateNetBuffer(); }; }}').encode()
                        for name in buffers.CLASSES}

    def discover(self, raw):
        with patch.object(buffers, '_linux', side_effect=linux):
            return buffers.discover(None, None, PE(raw), self.headers)

    def test_two_families_uniquely_cross_checked(self):
        found = self.discover(fixture())
        self.assertEqual(len(found), 6)
        self.assertEqual(found['1:0']['size'], 19)
        self.assertEqual(found['1:1']['size'], 32)
        self.assertEqual(found['1:2']['name'], '?updateNetBuffer@MapInfo@hfe@dice@@AAEXXZ')
        self.assertEqual(found['1:5']['rva'], 0x1100)
        self.assertNotIn('state', found['1:5'])

    def test_disagreeing_or_ambiguous_anchors_reject_both(self):
        for pos in (0x211, 0x218, 0x237, 0x265, 0x281, 0x29b):
            raw = fixture()
            raw[pos] ^= 1
            with self.subTest(pos=pos), self.assertRaises(ValueError):
                self.discover(raw)
        # A second address with the same getter role is not a tie-breaker.
        raw = fixture()
        raw[0x2a0:0x2a0+19] = raw[0x260:0x260+19]
        raw[0x2a9:0x2ae] = call(0x10a9, 0x1000)
        with self.assertRaisesRegex(ValueError, 'ambiguous'):
            self.discover(raw)

    def test_wrong_declaration_or_unsupported_writer_blocks(self):
        raw = fixture()
        raw[0x235:0x237] = bytes.fromhex('eb ff')
        with self.assertRaisesRegex(ValueError, 'overlapping'):
            self.discover(raw)
        path = 'Game/MapInfo.h'
        self.headers[path] = self.headers[path].replace(b'int ', b'long ')
        with self.assertRaisesRegex(ValueError, 'signature'):
            self.discover(fixture())

    def test_linux_proof_rejects_unknown_or_inconsistent_resize(self):
        methods = [SimpleNamespace(binding=1, kind=2, section=1, value=i)
                   for i in (0x1000, 0x1100, 0x1200)]
        elf = SimpleNamespace(symtab=methods)
        # Even with non-aliased globals and two plausible constants the
        # instructions must be indexed and agree before reading getter flow.
        def indexed(_elf, _db, name):
            index = next(i for i, role in enumerate(buffers.ROLES) if role+'Ev' in name)
            code = bytes.fromhex('55 ba 44 01 00 00 81 c1 45 01 00 00')+bytes(40)
            return methods[index], code, {1, 6, 12}
        with patch.object(buffers.retail_dispatch, '_indexed', side_effect=indexed):
            with self.assertRaisesRegex(ValueError, 'resize constant'):
                buffers._linux(elf, None, 'Example')
            elf.symtab = methods+[methods[-1]]
            with self.assertRaisesRegex(ValueError, 'ambiguous'):
                buffers._linux(elf, None, 'Example')
