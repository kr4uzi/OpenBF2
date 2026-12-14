"""Synthetic primary-table predictions and bit-stream call counts."""
import json
import unittest
from unittest.mock import patch

from match import ELF
from match.pe import PE
from match_fixtures import Writer, u32
from recon import disasm, retail_serialization as ser
from recon.retail_calls import trace
from test_match_pe import TABLE, image


def fixture(linux=('RR', 'WWW', 'R', 'WW'), windows=None, unsupported=False):
    writer = Writer(2)
    code = bytearray(512)
    data = image()
    data[TABLE+48:TABLE+52] = u32(512)
    helper = {'R': 0x1180, 'W': 0x11a0}
    for name, addr in zip(ser.HELPERS.values(), helper.values()):
        writer.symbol(name, addr, 1)
        code[addr-0x1000] = data[addr-0xe00] = 0xc3
    methods, listings = [], {}
    for i, calls in enumerate(linux):
        offset = i*64
        owner = '9VoteEvent' if i < 2 else '7Fixture'
        role = '9serialize' if i % 2 else '11deSerialize'
        name = f'_ZN4dice3hfe{owner}{role}EPNS0_2io9BitStreamE'
        start = 0x1000+offset
        methods.append(dict(name=name, windows_rva=start, windows_slot=(i % 2)+3))
        instructions = []
        for index, label in enumerate(calls):
            ins = b'\xe8'+u32(helper[label]-start-5*index-5)
            instructions.append(dict(offset=5*index, bytes=ins.hex()))
        instructions.append(dict(offset=len(calls)*5, bytes='c3'))
        raw = b''.join(bytes.fromhex(ins['bytes']) for ins in instructions)
        code[offset:offset+len(raw)] = raw
        writer.symbol(name, start, len(raw))
        listings[name] = dict(inside_instruction_jumps=[], instructions=instructions)
        win = bytearray.fromhex('d3e2' if i % 2 else '385e1c')
        for label in (windows or linux)[i]:
            win += b'\xe8'+u32(helper[label]-start-len(win)-5)
        win += b'\xc2\x04\x00'
        if i == 2 and unsupported:
            win[0] = 0xf4
        data[0x200+offset:0x200+offset+len(win)] = win
    writer.section('.text', bytes(code), address=0x1000, flags=6)
    elf = ELF(writer.build())

    def read(db, name):
        symbol = elf.function(name)
        return dict(symbol_table=symbol.table, symbol_index=symbol.index, address=symbol.value,
                    size=symbol.size, coverage=True, listing=listings[name])

    return elf, PE(data), methods, read


class Serialization(unittest.TestCase):
    def prepare(self, *, fixups=(), **kwargs):
        elf, pe, methods, read = fixture(**kwargs)
        self.enterContext(patch.object(disasm, 'read_function', read))
        args = elf, object(), pe, fixups
        calibration = ser.train(*args, methods[:2])
        return args, methods[2:], json.loads(json.dumps(calibration))

    def test_positive_calls_to_calibrated_targets(self):
        args, methods, cal = self.prepare()
        self.assertEqual(cal['windows_helpers'], dict(readBits=0x1180, writeBits=0x11a0))
        rows = ser.check(*args, methods+[dict(name='unrelated')], cal)
        self.assertEqual([r['state'] for r in rows], ['agree', 'agree'])
        self.assertEqual(rows[0]['windows_counts'], dict(readBits=1, writeBits=0))
        self.assertEqual(rows[1]['linux_counts'], dict(readBits=0, writeBits=2))

    def test_swapped_predictions_fail_without_remapping(self):
        args, methods, cal = self.prepare()
        a, b = methods
        a['windows_rva'], b['windows_rva'] = b['windows_rva'], a['windows_rva']
        rows = ser.check(*args, methods, cal)
        self.assertEqual([r['state'] for r in rows], ['different', 'different'])
        self.assertTrue(all('opposing' in r['reason'] for r in rows))

    def test_missing_mixed_or_wrong_calls(self):
        args, methods, cal = self.prepare(windows=('RR', 'WWW', 'RW', 'W'))
        rows = ser.check(*args, methods, cal)
        self.assertEqual([r['state'] for r in rows], ['different', 'different'])
        args, methods, cal = self.prepare(linux=('RR', 'WWW', '', 'WW'))
        self.assertEqual(ser.check(*args, methods, cal)[0]['state'], 'unresolved')

    def test_bad_instructions_and_relocated_calls_are_inconclusive(self):
        for options in (dict(unsupported=True), dict(fixups={0x1084})):
            with self.subTest(options):
                args, methods, cal = self.prepare(**options)
                rows = ser.check(*args, methods, cal)
                self.assertEqual([r['state'] for r in rows], ['unresolved', 'agree'])

    def test_ambiguous_or_disagreeing_training_pair(self):
        for windows in (('RR', 'RRR', '', ''), ('RR', 'WW', '', ''), ('RR', 'WRW', '', '')):
            with self.subTest(windows), self.assertRaises(ValueError):
                self.prepare(windows=windows)
        args, methods, cal = self.prepare()
        with self.assertRaises(ValueError):
            ser.train(*args, methods)
        cal['images']['linux'] = 'invalid'
        with self.assertRaises(ValueError):
            ser.check(*args, methods, cal)

    def test_only_supported_shift_and_complete_compare_operands(self):
        data = image()
        data[0x200:0x20b] = bytes.fromhex('38 84 24 e8 00 00 00 d3 e2 c3 90')
        self.assertEqual(trace(PE(data), 0x1000)['calls'], [])
        data[0x208] = 0xd2
        with self.assertRaises(ValueError):
            trace(PE(data), 0x1000)
        data[0x27f] = 0x38
        with self.assertRaises(ValueError):
            trace(PE(data), 0x107f)
