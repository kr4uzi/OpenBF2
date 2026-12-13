"""Synthetic linked call graphs independent of retail addresses and method hints."""
import struct
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match.pe import PE
from match_fixtures import Writer, u32
from recon import retail_event as event
from test_match_pe import image, DIR, TABLE


def linux_fixture():
    writer = Writer(2)
    text = bytearray(0x300)
    data = bytearray(0x200)
    names = event.ROLES
    addresses = dict(executeServer=0x1100, getInstance=0x1140, receiveVote=0x1180,
                     manager_ctor=0x11c0, vote_ctor=0x1200)
    calls = dict(executeServer=['getInstance', 'receiveVote'], getInstance=['manager_ctor'],
                 manager_ctor=['vote_ctor']*3)
    slots = [0x1010]*13
    for index, name in ((4, '_ZN4dice3hfe9VoteEventD1Ev'), (5, '_ZN4dice3hfe9VoteEventD0Ev'),
                        (6, '_ZNK4dice3hfe9VoteEvent7getTypeEv')):
        address = slots[index] = 0x1000+16*index
        raw = b'\x55\xa1'+u32(0x3000)+b'\x89\xe5\x5d\xc3' if index == 6 else b'\xc3'
        text[address-0x1000:address-0x1000+len(raw)] = raw
        writer.symbol(name, address, len(raw))
    slots[10] = addresses['executeServer']
    listings = {}
    for role, start in addresses.items():
        instructions = []
        for i, destination in enumerate(calls.get(role, [])):
            raw = b'\xe8'+u32(addresses[destination]-start-5*i-5)
            instructions.append(dict(bytes=raw.hex(), offset=5*i))
        instructions.append(dict(bytes='c3', offset=5*len(instructions)))
        code = b''.join(bytes.fromhex(row['bytes']) for row in instructions)
        text[start-0x1000:start-0x1000+len(code)] = code
        writer.symbol(names[role], start, len(code))
        listings[names[role]] = dict(instructions=instructions, inside_instruction_jumps=[])

    def record(name, start, raw):
        data[start:start+len(raw)] = raw
        writer.symbol(name, 0x3000+start, len(raw), section=2, kind=1)

    record('_ZN4dice3hfe6GEVoteE', 0, u32(42))
    record('_ZTVN10__cxxabiv117__class_type_infoE', 0x10, bytes(16))
    record('_ZTSN4dice3hfe9VoteEventE', 0x30, b'N4dice3hfe9VoteEventE\0')
    record('_ZTIN4dice3hfe9VoteEventE', 0x50, u32(0x3018)+u32(0x3030))
    record('_ZTVN4dice3hfe9VoteEventE', 0x80, u32(0)+u32(0x3050)+b''.join(map(u32, slots)))
    writer.section('.text', bytes(text), address=0x1000, flags=6)
    writer.section('.rodata', bytes(data), address=0x3000)
    elf = ELF(writer.build())

    def read(db, name):
        s = elf.function(name)
        return dict(coverage=True, symbol_table=s.table, symbol_index=s.index,
                    address=s.value, size=s.size, listing=listings[name])

    return elf, listings, read


def windows_fixture(*, missing=None, duplicate=False, number=42, loop_target=0x1180, stride=64):
    blob = image()
    blob[TABLE+48:TABLE+52] = u32(512)
    blob[DIR:DIR+8] = bytes(8)
    fields = []

    def write(rva, data):
        offset = rva-0x1000+0x200 if rva < 0x2000 else rva-0x2000+0x400
        blob[offset:offset+len(data)] = data

    def absolute(rva, target):
        if missing != rva:
            fields.append(rva)
        write(rva, u32(0x400000+target))

    def assemble(start, *pieces):
        for item in pieces:
            if type(item) is int:
                absolute(start, item)
                start += 4
            else:
                raw = b'\xe8'+u32(item[0]-start-5) if isinstance(item, tuple) else bytes.fromhex(item)
                write(start, raw)
                start += len(raw)

    write(0x2060, b'MSVCP71.dll\0')
    write(0x2082, event.STRING_CTOR.encode()+b'\0')
    write(0x2180, b'VoteEvent\0')
    write(0x2030, u32(number))
    for i in range(12):
        absolute(0x2100+i*4, {5: 0x1050, 9: 0x1060}.get(i, 0x1190))
    assemble(0x1000, '68', 0x2180, '8d 4d f0 ff 15', 0x2050, '8d 4d d0', (0x1190,), 'a1', 0x2030,
             '8b 0d', 0x21c0, '68', 0x21c4, '8d 55 f0 52 50 c7 45 d0', 0x2100, (0x1190,))
    assemble(0x1050, 'a1', 0x2030, 'c3')
    assemble(0x1060, '55 8b ec 8b 45 08 51 50', (0x10a0,), '8b c8', (0x1150,), 'b0 01 5d c2 04 00')
    assemble(0x10a0, 'a1', 0x21c8, '85 c0 75 25 68 00 02 00 00', (0x1190,),
             '83 c4 04 85 c0 74 0d 8b c8', (0x10e0,), 'a3', 0x21c8, 'c3 33 c0 a3', 0x21c8, 'c3')
    assemble(0x10e0, '53 56 57 8b f1', (0x1180,), '8d 7e 50 bb 03 00 00 00 8b cf', (0x1180,),
             '83 c7 40 83 eb 01 75 f1', '8d be 10 01 00 00 bb 03 00 00 00 8d 64 24 00 8b cf',
             (loop_target,), f'83 c7 {stride:02x} 83 eb 01 75 f1')
    assemble(0x1150, '55 8b ec 51 a1', 0x21d0, '85 c0 89 4d fc')
    if duplicate:
        assemble(0x11a0, '68', 0x2180)
    directory = b''
    for page in (0x1000, 0x2000):
        entries = [0x3000+(x-page) for x in fields if x & ~4095 == page]
        entries += [0]*(len(entries) % 2)
        directory += struct.pack('<II%dH' % len(entries), page, 8+2*len(entries), *entries)
    write(0x2300, directory)
    struct.pack_into('<II', blob, DIR+5*8, 0x2300, len(directory))
    return PE(bytes(blob))


class EventTests(unittest.TestCase):
    def setUp(self):
        self.elf, self.listings, read = linux_fixture()
        fake_db = SimpleNamespace(close=lambda: None)
        self.db = self.enterContext(patch.object(event.disasm, 'open_index', return_value=fake_db))
        self.enterContext(patch.object(event.disasm, 'read_function', read))

    def test_discovers_event_chain_via_abi_specific_slots(self):
        result = event.discover(None, self.elf, windows_fixture())
        self.assertEqual(result['state'], 'corroborated', result)
        self.assertEqual({r['role']: r['windows_rva'] for r in result['roots']},
                         dict(executeServer=0x1060, getInstance=0x10a0, receiveVote=0x1150,
                              manager_ctor=0x10e0, vote_ctor=0x1180))
        self.assertEqual(result['event_id'], 42)
        self.assertEqual(result['manager']['stride'], 64)
        self.assertEqual(len(result['manager']['vote_call_rvas']), 3)

    def unresolved(self, pe):
        result = event.discover(None, self.elf, pe)
        self.assertEqual(result['state'], 'unresolved', result)
        self.assertEqual(result['roots'], [])
        self.assertTrue(result['reason'])

    def test_reject_partial_or_conflicting_evidence(self):
        for changes in (dict(duplicate=True), dict(number=43), dict(loop_target=0x1190),
                        dict(stride=60), dict(missing=0x1001), dict(missing=0x2124), dict(missing=0x1051)):
            with self.subTest(**changes):
                self.unresolved(windows_fixture(**changes))

    def test_index_coverage_required_even_when_windows_evidence_agrees(self):
        self.listings[event.ROLES['executeServer']]['instructions'][0]['bytes'] = 'e800000000'
        self.unresolved(windows_fixture())
        self.db.return_value = None
        self.unresolved(windows_fixture())
