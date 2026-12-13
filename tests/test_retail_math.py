"""Synthetic matrix families in opposite orders, without compiler inputs."""
import unittest
from unittest.mock import patch

from match import ELF
from match.pe import PE
from match_fixtures import Writer
from recon import disasm, retail_math as math
from test_match_pe import image


class RetailMathTests(unittest.TestCase):
    def setUp(self):
        obj = Writer(2)
        code = bytearray(256)
        obj.section('.text', code, address=0x1000, flags=6)
        self.pe = image()
        self.pe[0x200:0x280] = b'\xcc'*128
        self.pe[0x27f] = 0xc3  # helper for a returned object
        self.methods, self.listings = {}, {}
        for i, name in enumerate(('setInverse', 'mult', 'rotMult', 'fullMult', 'operator*')):
            # The last two share arithmetic and offsets. One stores to a local.
            slot = min(i, 3)*4
            ops = ['d900', 'd848%02x' % slot, 'd95dfc' if i == 4 else 'd918']
            instructions, raw = [], b''
            for op in ['55', '89e5', *ops, '5d', 'c3']:
                instructions.append(dict(offset=len(raw), bytes=op))
                raw += bytes.fromhex(op)
            pos = i*32
            code[pos:pos+len(raw)] = raw
            sym = obj.symbol(name, 0x1000+pos, len(raw))
            self.listings[name] = dict(coverage=True, address=0x1000+pos, size=len(raw), symbol_table=3,
                                       symbol_index=sym, listing=dict(instructions=instructions))
            ref = dict(symbol=f'3:{sym}', name=name, address=0x1000+pos, size=len(raw))
            self.methods[name] = dict(owner='dice::hfe::Mat3', method=name, state='unique', candidates=[ref],
                                      stack_bytes=None if i == 4 else 8 if i else 4)

            body = bytes.fromhex('55 8bec '+' '.join(ops))
            if i == 4:
                body += b'\xe8'+(127-len(body)-5).to_bytes(4, 'little')
            body += bytes.fromhex('5d c20800' if i else '5d c20400')
            start = 0x200 if i == 4 else 0x250-i*16
            self.pe[start:start+len(body)] = body
        self.elf = ELF(obj.build())

    def discover(self):
        with patch.object(disasm, 'read_function', side_effect=lambda db, name: self.listings[name]):
            return math.discover(self.elf, object(), PE(self.pe), self.methods)

    def test_no_positional_assignment_or_wider_stride(self):
        self.pe[0x260:0x270] = self.pe[0x220:0x230]
        self.pe[0x267] = 40  # same arithmetic, outside a nine-float object
        result = self.discover()
        self.assertEqual(result['state'], 'corroborated', result)
        self.assertEqual(result['counts']['arithmetic'], 6)
        self.assertEqual(result['associations']['fullMult']['candidates'], [0x1020])
        self.assertEqual(result['associations']['operator*']['body']['rva'], 0x1000)
        self.assertEqual(result['associations']['setInverse']['body']['stack_bytes'], 4)

    def test_duplicate_even_outside_cluster_blocks_all_ranges(self):
        self.pe[0x270:0x280] = self.pe[0x220:0x230]
        result = self.discover()
        self.assertEqual(result['state'], 'unresolved')
        self.assertEqual(result['associations']['fullMult']['state'], 'ambiguous')
        self.assertFalse(any('body' in row for row in result['associations'].values()))

    def test_changed_listing_bytes_or_boundaries(self):
        listing = self.listings['mult']['listing']['instructions']
        listing[0]['bytes'] = '56'
        self.assertEqual(self.discover()['state'], 'unresolved')
        listing[0]['bytes'] = '5589e5'
        del listing[1]
        self.assertEqual(self.discover()['state'], 'unresolved')

    def test_unsupported_operand_cleanup_or_broken_alignment(self):
        for pos, byte in ((0x225, 0xff), (0x25c, 8), (0x24f, 0x90), (0x220, 0xeb)):
            with self.subTest(pos=pos):
                old, self.pe[pos] = self.pe[pos], byte
                result = self.discover()
                self.pe[pos] = old
                self.assertEqual(result['state'], 'unresolved')
                self.assertFalse(any('body' in row for row in result['associations'].values()))
