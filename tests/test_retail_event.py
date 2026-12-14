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


def windows_fixture(*, missing=None, duplicate=False, number=42, loop_target=0x1180, stride=64,
                    label='VoteEvent', duplicate_name=False, registration=None, getter='a1', helper=None):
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
    write(0x2180, label.encode('ascii')+b'\0')
    if duplicate_name:
        write(0x21a0, label.encode('ascii')+b'\0')
    write(0x2030, u32(number))
    for i in range(12):
        absolute(0x2100+i*4, {5: 0x1050, 9: 0x1060}.get(i, 0x1190))
    if registration is None:
        registration = ('8d 4d f0 ff 15', 0x2050, '8d 4d d0', (0x1190,), 'a1', 0x2030,
                        '8b 0d', 0x21c0, '68', 0x21c4, '8d 55 f0 52 50 c7 45 d0', 0x2100)
    assemble(0x1000, '68', 0x2180, *registration, (0x1190,))
    assemble(0x1050, getter, 0x2030, 'c3')
    assemble(0x1060, '55 8b ec 8b 45 08 51 50', (0x10a0,), '8b c8', (0x1150,), 'b0 01 5d c2 04 00')
    assemble(0x10a0, 'a1', 0x21c8, '85 c0 75 25 68 00 02 00 00', (0x1190,),
             '83 c4 04 85 c0 74 0d 8b c8', (0x10e0,), 'a3', 0x21c8, 'c3 33 c0 a3', 0x21c8, 'c3')
    assemble(0x10e0, '53 56 57 8b f1', (0x1180,), '8d 7e 50 bb 03 00 00 00 8b cf', (0x1180,),
             '83 c7 40 83 eb 01 75 f1', '8d be 10 01 00 00 bb 03 00 00 00 8d 64 24 00 8b cf',
             (loop_target,), f'83 c7 {stride:02x} 83 eb 01 75 f1')
    assemble(0x1150, '55 8b ec 51 a1', 0x21d0, '85 c0 89 4d fc')
    if helper is not None:
        write(0x2044, u32(0x2280))
        write(0x2054, u32(0x2280))
        write(0x2282, event.STRING_DTOR.encode()+b'\0')
        assemble(0x11a0, *helper)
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


class RegistrationTests(unittest.TestCase):
    expected = dict(table_rva=0x2100, push_rva=0x1000, number_rva=0x2030)
    prefix = ('8d 4d f0 ff 15', 0x2050, '8d 4d d0', (0x1190,))

    def cursor(self, **kwargs):
        pe = windows_fixture(**kwargs)
        return event.Cursor(pe, event.highlow(pe))

    def test_number_and_getter_are_separate_checks(self):
        for changes in (dict(number=0), dict(number=0xffffffff), dict(getter='c3'),
                        dict(missing=0x1051)):
            with self.subTest(**changes):
                cursor = self.cursor(**changes)
                self.assertEqual(event.registration_candidate(cursor, 'VoteEvent', 12), self.expected)
                with self.assertRaises(ValueError):
                    event.registration(cursor, 42)

    def test_named_registration_with_long_offsets_and_reordered_registers(self):
        # EDX holds the number and EAX the string. The vptr precedes the argument pushes.
        registration = ('8d 8d 00 ff ff ff ff 15', 0x2050, '8d 8d 00 fe ff ff', (0x1190,),
                        'c7 85 00 fe ff ff', 0x2100, '8b 0d', 0x21c0, '8b 15', 0x2030,
                        '8d 85 00 ff ff ff 68', 0x21c4, '50 52')
        cursor = self.cursor(registration=registration, label='Fixture')
        self.assertEqual(event.registration_start(cursor, 'Fixture'), (0x1000, -256))
        self.assertEqual(cursor.pc, 0x1011)
        self.assertEqual(event.registration_candidate(cursor, 'Fixture', 12), self.expected)
        with self.assertRaises(ValueError):
            event.registration_candidate(cursor, 'VoteEvent', 12)

    def test_direct_number_push(self):
        registration = self.prefix+('68', 0x21c4, '8d 45 f0 50 ff 35', 0x2030,
                                    '8b 0d', 0x21c0, 'c7 45 d0', 0x2100)
        cursor = self.cursor(registration=registration)
        self.assertEqual(event.registration_candidate(cursor, 'VoteEvent', 12), self.expected)

    def helper_cursor(self, *, argument='f0', destroy='f0', destructor=0x2054, save='8b f1',
                      frame='34', local='cc', pushes='56 50', store='cc', **kwargs):
        caller = ('8d 4d f0 ff 15', 0x2050, '8d 4d '+argument, (0x11a0,),
                  f'8d 4d {destroy} ff 15', destructor)
        helper = (f'55 8b ec 83 ec {frame} a1', 0x21d0, f'56 {save} 89 45 fc 8d 4d {local}', (0x1190,),
                  'a1', 0x2030, '8b 0d', 0x21c0, '68', 0x21c4, f'{pushes} c7 45 {store}', 0x2100,
                  (0x1190,))
        return self.cursor(registration=caller, helper=helper, label='Fixture', **kwargs)

    def test_helper_registration_is_separate_from_inline_and_getter_checks(self):
        c = self.helper_cursor(getter='c3', number=0)
        self.assertEqual(event.helper_registration(c, 'Fixture', 12),
                         dict(self.expected, constructor_rva=0x1190, helper_rva=0x11a0))
        with self.assertRaises(ValueError):
            event.registration_candidate(c, 'Fixture', 12)
        with self.assertRaises(ValueError):
            event.helper_registration(self.cursor(), 'VoteEvent', 12)

    def test_helper_requires_string_flow_frame_and_relocations(self):
        alternate = self.helper_cursor(frame='40', local='c0', store='c0')
        self.assertEqual(event.helper_registration(alternate, 'Fixture', 12)['table_rva'], 0x2100)
        for change in (dict(argument='ec'), dict(destroy='ec'), dict(destructor=0x2050),
                       dict(save='8b f2'), dict(local='d0', store='d0'), dict(store='d0'),
                       dict(frame='04', local='fc', store='fc'), dict(frame='32', local='ce', store='ce'),
                       dict(frame='80', local='80', store='80'), dict(frame='40'),
                       dict(pushes='57 50'), dict(pushes='50 56'), dict(pushes='8d 55 f0 52 50'),
                       dict(missing=0x101b), dict(missing=0x11a7), dict(missing=0x212c)):
            with self.subTest(**change), self.assertRaises(ValueError):
                event.helper_registration(self.helper_cursor(**change), 'Fixture', 12)

    def test_ambiguity_and_missing_relocations(self):
        for changes in (dict(duplicate=True), dict(duplicate_name=True), dict(missing=0x1001),
                        dict(missing=0x100a), dict(missing=0x1017), dict(missing=0x212c)):
            with self.subTest(**changes), self.assertRaises(ValueError):
                event.registration_candidate(self.cursor(**changes), 'VoteEvent', 12)

    def test_slot_count_and_name(self):
        cursor = self.cursor(missing=0x212c)
        self.assertEqual(event.registration_candidate(cursor, 'VoteEvent', 11), self.expected)
        for slots in (0, -1, True, 12, 13, 257):
            with self.subTest(slots=slots), self.assertRaises(ValueError):
                event.registration_candidate(cursor, 'VoteEvent', slots)
        for name in ('Event', '', 'VoteEvent\0', 'ns::VoteEvent', b'VoteEvent'):
            with self.subTest(name=name), self.assertRaises(ValueError):
                event.registration_candidate(cursor, name, 11)

    def test_wrong_local_register_order_or_argument(self):
        before = self.prefix+('a1', 0x2030, '8b 0d', 0x21c0, '68', 0x21c4)
        for ops in ('8d 55 f4 52 50 c7 45 d0',  # wrong string
                    '8d 55 f0 52 50 c7 45 d4',  # wrong event
                    '8d 45 f0 50 50 c7 45 d0',  # overwritten number
                    '8d 55 f0 50 52 c7 45 d0',  # swapped arguments
                    '8d 55 f0 52 51 c7 45 d0',  # pushes registry
                    '8d 55 f0 52 53 c7 45 d0'):  # unknown register
            with self.subTest(ops=ops), self.assertRaises(ValueError):
                cursor = self.cursor(registration=before+(ops, 0x2100))
                event.registration_candidate(cursor, 'VoteEvent', 12)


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
