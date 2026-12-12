import struct
import unittest
from recon.config import ReconError
from recon.dwarf import compilation_units


class DwarfTests(unittest.TestCase):
    def test_root_producer_and_name(self):
        # DW_TAG_compile_unit, name/string, producer/strp, low_pc/addr, high_pc/addr.
        abbrev=bytes([1,0x11,0,3,8,0x25,14,0x11,1,0x12,1,0,0,0])
        root=bytes([1])+b'unit.c\0'+struct.pack('<III',0,0x1000,0x1010)
        content=struct.pack('<HIB',2,0,4)+root
        info=struct.pack('<I',len(content))+content
        units=compilation_units(info,abbrev,b'Fixture compiler\0','<')
        self.assertEqual(units,[{'offset':0,'version':2,'name':'unit.c','producer':'Fixture compiler','low_pc':0x1000,'high_pc':0x1010}])
        with self.assertRaises(ReconError):compilation_units(info[:-2],abbrev,b'Fixture compiler\0','<')

    def test_unsupported_version_is_explicit(self):
        info=struct.pack('<IH',2,5)
        with self.assertRaisesRegex(ReconError,'version 5 unsupported'):
            compilation_units(info,b'',b'','<')
