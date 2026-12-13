"""Synthetic evidence for a clock-dispatch diagnostic, without the original images."""
import struct
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from match.pe import PE
from recon import retail_dispatch as dispatch
from test_match_pe import DIR, TABLE, image


def fixture():
    data = image()
    struct.pack_into('<I', data, TABLE+40+8, 0x200)
    data[0x200:0x400] = bytes([0xcc])*0x200
    base = 0x400000
    def word(x):
        return struct.pack('<I', base+x).hex()

    global_ptr = word(0x3020)
    slot = '08'  # two earlier slots, unlike our synthetic ELF
    fixups = []

    def put(offset, code, *pointers):
        raw = bytes.fromhex(code)
        data[offset:offset+len(raw)] = raw
        fixups.extend(offset+field-0x200 for field in pointers)

    call = f'56 8bf1 8b0d {global_ptr} 8b01 ff50 {slot}'
    put(0x210, call+' d86e04 5e c3', 5)
    put(0x230, call+' d85e04 5e dfe0 f6c405 7a06 b801000000 c3 33c0 c3', 5)
    put(0x260, f'8b0d {global_ptr} 8b11 ff52 {slot} d84508 8b453c 8d4d10 d95e04', 2)
    put(0x290, '55 8bec 6a28 e8 96000000 83c404 85c0 740e 8bc8 e8 28000000 '
        f'a3 {global_ptr} eb0a c705 {global_ptr} 00000000', 25, 33)
    put(0x2d0, f'dd05 {word(0x22a0)} 8bc1 33c9 c700 {word(0x22b0)} '
        'c74004 01000000 dd580c c74008 64000000 894814 894818 88481c 894820 894824 c3', 2, 12)
    put(0x320, 'dd410c c3')
    put(0x330, 'c3')
    put(0x340, f'55 8bec f6450801 56 8bf1 c706 {word(0x22b0)} 7409 56 e8 d8ffffff '
        '83c404 8bc6 5e 5d c20400', 12)
    struct.pack_into('<III', data, 0x6b0, base+0x1130, base+0x1140, base+0x1120)
    entries = [0x3000+off for off in fixups]
    struct.pack_into('<II', data, DIR+40, 0x2300, 8+2*len(entries)+16)
    struct.pack_into('<II8H', data, 0x700, 0x1000, 24, *entries)
    struct.pack_into('<II4H', data, 0x718, 0x2000, 16, 0x32b0, 0x32b4, 0x32b8, 0)
    return data


class Dispatch(unittest.TestCase):
    def inspect(self, data, hints=None):
        sites = {name: dict(symbol=f'2:{i}', name=name, call_offset=3)
                 for i, name in enumerate(dispatch.METHODS)}
        linux = dict(slot=7, field_offset=16, sites=sites)
        with patch.object(dispatch.disasm, 'open_index', return_value=Mock()), \
                patch.object(dispatch, '_linux', return_value=linux):
            return dispatch.inspect(None, SimpleNamespace(data=b'ELF'), PE(data), hints or {})

    def test_independent_scan_different_slots_and_clock_layout(self):
        report = self.inspect(fixture())
        self.assertEqual(report['state'], 'corroborated', report)
        self.assertEqual({c['windows_rva'] for c in report['callers']}, {0x1010, 0x1030})
        self.assertTrue(all(not c['graph_range_supplied'] for c in report['callers']))
        windows = report['windows']
        self.assertEqual((windows['slot'], windows['target_rva'], windows['field_offset']),
                         (2, 0x1120, 12))
        self.assertEqual(windows['global_rva'], 0x3020)
        self.assertEqual(windows['constructor_rva'], 0x10d0)
        self.assertEqual(windows['conditional_cleanup'], [dict(slot=1, target_rva=0x1140)])
        self.assertEqual(windows['sites']['issueVote']['site_rva'], 0x1060)

    def test_outer_writer_extent_is_an_assumption(self):
        name = '?issueVote@Vote@hfe@dice@@'+dispatch.METHODS['issueVote'][1]
        graph = {name: dict(rva=0x1058, size=32)}
        report = self.inspect(fixture(), dict(functions=graph))
        self.assertEqual(len(report['callers']), 3, report)
        self.assertEqual(report['callers'][-1]['range_source'], 'graph assumption')
        for conflict in ({name: dict(rva=0x1061, size=32)}, {name: dict(rva=0x1040, size=64)},
                         {'?timeRemaining@Vote@hfe@dice@@QAEMXZ': dict(rva=0x1010, size=20)}):
            report = self.inspect(fixture(), dict(functions=conflict))
            self.assertEqual(report['state'], 'unresolved')
            self.assertFalse(report['callers'])

    def test_broken_evidence_chain_does_not_corroborate(self):
        for offset, why in ((0x215, 'global'), (0x23d, 'different slot'),
                            (0x260+10, 'writer slot'), (0x290+20, 'constructor'),
                            (0x6b8, 'slot target'), (0x322, 'getter field'),
                            (0x6a0, 'clock initializer'), (0x725, 'table fixup')):
            with self.subTest(why):
                data = fixture()
                data[offset] ^= 1
                report = self.inspect(data)
                self.assertEqual(report['state'], 'unresolved', report)
                self.assertFalse(report['callers'])

    def test_ambiguous_occurrence_is_not_disambiguated_by_graph(self):
        data = fixture()
        data[0x370:0x383] = data[0x210:0x223]
        graph = {'?timeRemaining@Vote@hfe@dice@@QAEMXZ': dict(rva=0x1010, size=19)}
        report = self.inspect(data, dict(functions=graph))
        self.assertIn('ambiguous', report['reason'])

    def test_malformed_or_overlapping_fixups(self):
        self.assertEqual(len(dispatch.highlow(PE(fixture()))), 11)
        with self.assertRaises(ValueError):
            dispatch.highlow(PE(image()))
        for at, value in ((0x704, 0), (0x704, 22), (0x70a, 0x3015),
                          (0x70a, 0x3018), (0x70a, 0x4010), (0x70a, 0x3900)):
            with self.subTest(at=at, value=value):
                data = fixture()
                struct.pack_into('<H', data, at, value)
                with self.assertRaises(ValueError):
                    dispatch.highlow(PE(data))

    def test_listings_rechecked_against_image(self):
        symbol = SimpleNamespace(value=10, size=2, table=3, index=50)
        elf = Mock()
        elf.function.return_value = symbol
        elf.at.return_value = (1, 0)
        elf.bytes.return_value = b'\x90\xc3'
        row = dict(coverage=True, address=10, size=2, symbol_table=3, symbol_index=50,
                   listing=dict(instructions=[dict(offset=0, bytes='90'), dict(offset=1, bytes='c3')]))
        with patch.object(dispatch.disasm, 'read_function', return_value=row):
            self.assertEqual(dispatch._indexed(elf, None, 'main')[2], {0, 1})
            elf.bytes.return_value = b'\x90\x90'
            with self.assertRaisesRegex(ValueError, 'disagrees'):
                dispatch._indexed(elf, None, 'main')
