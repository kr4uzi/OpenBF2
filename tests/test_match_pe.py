"""Synthetic linked i386 images for the independent PE reader."""
from pathlib import Path
import struct
import tempfile
import unittest

from match.elf import Unusable
from match.pe import PE


OPT = 0x98
TABLE = OPT+224
DIR = OPT+96


def image():
    data = bytearray(0x800)

    def put(offset, fmt, *values):
        struct.pack_into('<'+fmt, data, offset, *values)

    put(0, '2s', b'MZ')
    put(60, 'I', 0x80)
    put(0x80, '4sHHIIIHH', b'PE\0\0', 0x14c, 3, 0, 0, 0, 224, 2)
    put(OPT, 'H', 0x10b)
    put(OPT+16, 'I', 0x1000)
    put(OPT+28, 'III', 0x400000, 0x1000, 0x200)
    put(OPT+56, 'II', 0x4000, 0x200)
    put(OPT+92, 'I', 16)
    put(TABLE, '8sIIII12xI', b'.data', 0x500, 0x2000, 0x400, 0x400, 0x40000040)
    put(TABLE+40, '8sIIII12xI', b'.text', 0x80, 0x1000, 0x200, 0x200, 0x60000020)
    put(TABLE+80, '8sIIII12xI', b'.bss', 0x180, 0x3000, 0, 0, 0xc0000080)
    data[0x200:0x400] = b'A'*0x80+b'B'*0x180

    put(DIR+8, 'II', 0x2000, 40)
    put(DIR+12*8, 'II', 0x2050, 12)
    put(0x400, '5I', 0x2040, 0, 0, 0x2060, 0x2050)
    for start in (0x440, 0x450):
        put(start, '3I', 0x2080, 0x80000001, 0)
    put(0x460, '12s', b'Fixture.dll')
    put(0x480, 'H7s', 7, b'Import')

    put(DIR, 'II', 0x2100, 0x80)
    put(0x510, '6I', 1, 2, 2, 0x2130, 0x2140, 0x2148)
    put(0x530, 'II', 0x1008, 0x2168)
    put(0x540, 'IIHH', 0x2150, 0x2158, 0, 1)
    put(0x550, '8s8s', b'Export', b'Forward')
    put(0x568, '12s', b'Else.Remote')

    put(DIR+6*8, 'II', 0x2200, 28)
    record = b'RSDS'+bytes(range(16))+struct.pack('<I', 3)+b'private.pdb\0'
    put(0x600, '12x4I', 2, len(record), 0x2240, 0x640)
    data[0x640:0x640+len(record)] = record
    return data


class PEReaderTests(unittest.TestCase):
    def test_identity_code_and_section_order(self):
        data = image()
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp)/'sample.exe'
            path.write_bytes(data)
            pe = PE.read(path)
        self.assertEqual(pe.data, data)
        self.assertEqual((pe.base, pe.entry), (0x400000, 0x1000))
        self.assertEqual(pe.section_rvas, (0x2000, 0x1000, 0x3000))
        self.assertEqual(pe.section_sizes, (0x400, 0x80, 0))
        self.assertEqual(pe.code, [(0x1000, b'A'*0x80)])
        self.assertEqual(pe.read_range(0x107f, 1, executable=True), b'A')
        self.assertEqual(pe.imports, {0x2050: ('Fixture.dll', 'Import')})
        self.assertEqual(pe.exports, {'Export': 0x1008})
        self.assertEqual(pe.codeview, (bytes(range(16)), 3))

    def test_header_padding_virtual_tail_and_non_code(self):
        pe = PE(image())
        self.assertEqual(pe.read_range(0x23ff, 1), b'\0')
        for rva, size in [(0, 1), (128, 3), (-1, 1), (0x1000, 0), (0x1000, -1),
                          (0x107f, 2), (0x1080, 1), (0x23ff, 2), (0x3000, 1), (2**32, 1)]:
            with self.subTest(rva=rva, size=size), self.assertRaises(Unusable):
                pe.read_range(rva, size)
        with self.assertRaises(Unusable):
            pe.read_range(0x2000, 1, executable=True)

    def invalid(self, edits):
        for offset, fmt, value in edits:
            data = image()
            struct.pack_into('<'+fmt, data, offset, value)
            with self.subTest(offset=offset, value=value), self.assertRaises(Unusable):
                PE(data)

    def test_reject_wrong_target_truncation_and_overlap(self):
        for length in (0, 3, 63, 127, OPT, TABLE+119, 0x7ff):
            with self.subTest(length=length), self.assertRaises(Unusable):
                PE(image()[:length])
        self.invalid([(60, 'I', 0xffffffff), (0x84, 'H', 0x8664), (0x86, 'H', 97),
                      (OPT, 'H', 0x20b), (OPT+92, 'I', 17), (OPT+60, 'I', TABLE),
                      (OPT+16, 'I', 0x2000), (TABLE+20, 'I', 0x3ff),
                      (TABLE+60, 'I', 0x1ff), (TABLE+92, 'I', 0x2480),
                      (TABLE+92, 'I', 0xffffffff)])

    def test_import_fallback_and_rejections(self):
        data = image()
        struct.pack_into('<I', data, 0x400, 0)
        self.assertEqual(PE(data).imports, {0x2050: ('Fixture.dll', 'Import')})
        self.invalid([(DIR+12, 'I', 20), (DIR+100, 'I', 4), (0x400, 'I', 0x2054),
                      (0x410, 'I', 0), (0x440, 'I', 0x2060), (0x40c, 'I', 0x23ff),
                      (0x40c, 'I', 0x2240),  # CodeView signature cannot also be a DLL name.
                      (0x458, 'I', 1), (0x482, 'B', 0)])

    def test_ambiguous_and_out_of_range_exports(self):
        self.invalid([(0x514, 'I', 0xffffffff), (0x544, 'I', 0x2150),
                      (0x548, 'H', 2), (0x530, 'I', 0x1080), (0x534, 'I', 0x217f)])

    def test_no_codeview_and_reject_inconsistent_paths_and_pointers(self):
        data = image()
        struct.pack_into('<II', data, DIR+48, 0, 0)
        self.assertIsNone(PE(data).codeview)
        self.invalid([(DIR+52, 'I', 27), (0x610, 'I', 20), (0x610, 'I', 37),
                      (0x618, 'I', 0x641), (0x663, 'B', 1), (0x654, 'I', 0)])
        data = image()
        struct.pack_into('<I', data, DIR+52, 56)
        data[0x61c:0x638] = data[0x600:0x61c]
        with self.assertRaises(Unusable):
            PE(data)
