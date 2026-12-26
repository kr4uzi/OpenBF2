"""Synthetic editor assertions and independent corruption checks."""
import unittest
from unittest.mock import patch

from match.pe import PE
from match_fixtures import u32
from recon.retail_event import Cursor
from recon import serialization_debug_sites as sites
from test_retail_event import windows_fixture


def fixture(*, line=36, kind=3, skip=0, wrong_arg=False, expression='urlLen < 256',
            filename='DemoAvailableInfo.cpp', wrong_dtor=False, receiver=-352, message_text=None):
    """Build an independent assertion sequence with file, expression and stream message."""
    pe = windows_fixture(label='Game\\'+filename, helper=('c3',))
    data = bytearray(pe.data)
    entry, path, predicate, message = 0x1160, 0x2180, 0x2140, 0x21a0
    code, fixups = bytearray(), set()

    def op(raw):
        code.extend(bytes.fromhex(raw))

    def pointer(rva):
        fixups.add(entry+len(code))
        code.extend(u32(pe.base+rva))

    def call(rva):
        op('e8')
        code.extend(u32(rva-entry-len(code)-4))

    if line == 28:
        op('8b 45 84 85 c0 8b 35')
        pointer(0x2058)
        op('c7 45 84 00 00 00 00 c6 45 80 00 74 00')
    elif line == 52:
        op('8b 45 80 33 f6 3b c6 89 75 80 c6 85 7c ff ff ff 00 74 00')
    elif line == 89:
        op('8b 1d')
        pointer(0x2058)
        op('c7 45 80 00 00 00 00 c6 85 7c ff ff ff 00 74 00')
    elif line in (36, 43):
        op('8b d8 81 fb 00 01 00 00 72 00')
    else:
        op('85 c0 74 00')
    branch = len(code)-1
    op('68')
    pointer(predicate)
    op('8d 4d e0 ff 15')
    pointer(0x2050)
    op('68')
    field = entry+len(code)
    pointer(path)
    op('8d 4d c4 ff 15')
    pointer(0x2050)
    if line == 56:
        op('8b 43 04 3b c6 74 05 8b 73 08 2b f0')
    op('8d 55 e0 50 6a' if wrong_arg else '8d 55 e0 52 6a')
    code.append(line)
    op('8d 45 c4 50 6a')
    code.append(kind)
    op('8d 8d')
    code.extend(u32(-352))
    call(0x1050)
    if line in (29, 56):
        op('57' if line == 29 else '56')
    op('83 c0 40 68')
    pointer(message)
    op('50')
    if line in (28, 29):
        op('ff d6')
    elif line == 89:
        op('ff d3')
    else:
        op('ff 15')
        pointer(0x2058)
    op('83 c4 08 8d 8d')
    code.extend(u32(receiver))
    call(0x1060)
    for pos in ('c4', 'e0'):
        op('8d 4d '+pos+' ff 15')
        pointer(0x2050 if wrong_dtor else 0x2054)
    code[branch] = len(code)-branch-1+skip
    if message_text is not None:
        description = message_text
    elif line in (28, 52):
        description = 'dep: stream write size mismatch, check data size members of ClientInfo'
    elif line in (89, 79):
        description = 'dep: stream write size mismatch, check data size for members of '+filename[:-4]
    elif line in (55, 49):
        description = 'deserialize of '+filename[:-4]+' failed'
    else:
        description = 'mapname length too long' if line == 43 else 'url length too long'
    for rva, raw in ((entry, code), (predicate, expression.encode()+b'\0'),
                     (message, description.encode()+b'\0')):
        offset, _ = pe._location(rva, len(raw))
        data[offset:offset+len(raw)] = raw
    pe = PE(bytes(data))
    pe.imports[0x2058] = ('fixture', 'stream')
    return Cursor(pe, fixups), filename, sites._filename(pe, filename), field


class SerializationTests(unittest.TestCase):
    def test_eight_expected_calls_and_message_dispatch_patterns(self):
        self.assertEqual(sum(map(len, sites.SITES.values())), 8)
        for file, lines in sites.SITES.items():
            for line, expression in lines.items():
                with self.subTest(file=file, line=line):
                    row = sites._site(*fixture(line=line, filename=file, expression=expression))
                    self.assertEqual((row['file'], row['line'], row['expression'], row['kind']),
                                     (file, line, expression, 3))
                    self.assertEqual(row['call_rvas'], [0x1050, 0x1060])

    def test_client_info_rejects_missing_indirect_import_and_wrong_text(self):
        args = dict(filename='ClientInfo.cpp', expression=sites.STATUS, line=28)
        cursor, file, path, field = fixture(**args)
        cursor.fixups.remove(field-32)
        with self.assertRaises(ValueError):
            sites._site(cursor, file, path, field)
        with self.assertRaisesRegex(ValueError, 'diagnostic text'):
            sites._site(*fixture(**args, message_text='deserialize of ClientInfo failed'))

    def test_client_size_logs_are_distinct_from_assertions(self):
        for line, message in ((29, 'dep: read clientinfo from datablock of size '),
                              (56, 'dep: created clientinfo marshalling buffer of size ')):
            args = dict(filename='ClientInfo.cpp', line=line, expression='', message_text=message)
            self.assertEqual(sites._site(*fixture(**args, kind=0)), dict(line=line, kind=0))
            with self.assertRaisesRegex(ValueError, 'non-assertion'):
                sites._site(*fixture(**args, kind=3))
            with self.assertRaisesRegex(ValueError, 'diagnostic text'):
                sites._site(*fixture(**dict(args, message_text='changed'), kind=0))

    def test_client_status_paths_must_reach_their_own_logs(self):
        pe = windows_fixture()
        start = 0x1160
        cursor = Cursor(pe, set())
        cursor.pc = start
        sites._client_log(cursor, 29, start+15)
        with self.assertRaises(ValueError):
            sites._client_log(cursor, 29, start+16)
        shrink = bytes.fromhex('83 7d 94 01 8b 85 70 ff ff ff 74 06 8b 85 74 ff ff ff '
                               '83 c0 07 56 c1 e8 03 50 8b cb e8 00 00 00 00')
        offset, _ = pe._location(start, len(shrink))
        raw = pe.data[:offset]+shrink+pe.data[offset+len(shrink):]
        cursor = Cursor(PE(raw), set())
        cursor.pc = start
        sites._client_log(cursor, 56, start+len(shrink)+15)
        cursor.pc = start
        cursor.fixups.add(start+5)
        with self.assertRaises(ValueError):
            sites._client_log(cursor, 56, start+len(shrink)+15)

    def test_required_relocations_and_order(self):
        for delta in (-14, -5, 0, 9):
            cursor, file, path, field = fixture()
            cursor.fixups.remove(field+delta)
            with self.subTest(delta=delta), self.assertRaises(ValueError):
                sites._site(cursor, file, path, field)
        cursor, file, path, field = fixture()
        with self.assertRaises(ValueError):
            sites._site(cursor, file, path+1, field)
        cursor.fixups.add(field+16)
        with self.assertRaises(ValueError):
            sites._site(cursor, file, path, field)

    def test_wrong_expression_file_line_kind_and_instruction_flow(self):
        for edit in (dict(line=39), dict(kind=0), dict(wrong_arg=True), dict(wrong_dtor=True),
                     dict(receiver=-340), dict(skip=1), dict(filename='MapInfo.cpp'),
                     dict(expression='urlLen <= 256')):
            with self.subTest(edit=edit), self.assertRaises(ValueError):
                sites._site(*fixture(**edit))

    def test_ambiguous_or_incomplete_file_cannot_supply_evidence(self):
        pe = windows_fixture(label='Game\\MapInfo.cpp', duplicate_name=True)
        with self.assertRaisesRegex(ValueError, 'ambiguous'):
            sites._filename(pe, 'MapInfo.cpp')
        cursor, _, path, _ = fixture()
        with patch.object(sites, '_filename', return_value=path), self.assertRaisesRegex(ValueError, 'count'):
            sites._sites(cursor)
