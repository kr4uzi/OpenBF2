"""Synthetic PE and MSF 7.0 procedure evidence for the independent judge."""
import struct
import unittest

from match.elf import Unusable
from match.pdb import procedures
from match.pe import PE
from test_match_pe import DIR, TABLE, image


BLOCK = 512
GUID = bytes(range(16))
ENTRIES = (('_alpha', 0, 8), ('?foo@@YAXXZ', 16, 12))


def pack(fmt, *values):
    return struct.pack('<'+fmt, *values)


def msf(streams):
    """One directory block, with separate free maps and directory map."""
    pages = [b'']*5
    sizes = [len(s) if s is not None else 0xffffffff for s in streams]
    directory = pack('I', len(streams))+pack(f'{len(sizes)}I', *sizes)
    for stream in streams:
        if stream:
            for pos in range(0, len(stream), BLOCK):
                directory += pack('I', len(pages))
                pages.append(stream[pos:pos+BLOCK])
    assert len(directory) <= BLOCK
    pages[0] = (b'Microsoft C/C++ MSF 7.00\r\n\x1aDS\0\0\0'
                +pack('6I', BLOCK, 1, len(pages), len(directory), 0, 3))
    pages[3] = pack('I', 4)
    pages[4] = directory
    return b''.join(page.ljust(BLOCK, b'\0') for page in pages)


def record(tag, data):
    data += bytes(-len(data) % 4)
    return pack('HH', len(data)+2, tag)+data


def pdb_image(entries=ENTRIES, *, publics=None, section=2, guid=GUID, age=3, dbi_age=3,
              version=19990903, machine=0x14c, omap=None, symbol_stream=7,
              module_stream=11, section_headers=None, symbol_size=None):
    """Join decorated S_PUB32 names and separate module S_GPROC32 extents."""
    symbols = b''
    for name, offset, _ in (entries if publics is None else publics):
        symbols += record(0x110e, pack('IIH', 2, offset, section)+name.encode()+b'\0')
    module = pack('I', 4)
    for i, (_, offset, size) in enumerate(entries):
        body = (pack('8IHB', 0, 0, 0, size, 0, size, 0x1001, offset, section, 1)
                +f'function{i}'.encode()+b'\0')
        proc = bytearray(record(0x1110, body))
        struct.pack_into('<I', proc, 8, len(module)+len(proc))
        module += proc+record(6, b'')  # S_END

    info = bytearray(64)
    struct.pack_into('<HI', info, 34, module_stream, len(module) if symbol_size is None else symbol_size)
    info += b'unit.obj\0unit.obj\0'
    info += bytes(-len(info) % 4)
    debug = [0xffff]*11
    debug[5] = 9
    if omap is not None:
        debug[omap] = 10
    header = pack('iII6H5iIiiHHI', -1, version, dbi_age, 0xffff, 14496, 0xffff, 3077,
                  symbol_stream, 0, len(info), 0, 0, 0, 0, 0, 22, 0, 0, machine, 0)
    streams = [None]*12
    streams[1] = pack('III16s', 20000404, 0, age, guid)
    streams[3] = header+info+pack('11H', *debug)
    streams[7] = symbols
    streams[9] = image()[TABLE:TABLE+120] if section_headers is None else section_headers
    streams[10] = bytes(8)
    streams[11] = module+pack('I', 0)
    return msf(streams)


def pair(entries=ENTRIES, **options):
    """Offsets are relative to section 2, the 128 code bytes at RVA 0x1000."""
    return PE(image()), pdb_image(entries, **options)


class ProcedureTests(unittest.TestCase):
    def test_join_public_names_to_full_procedure_extents(self):
        self.assertEqual(procedures(*pair()), {'_alpha': (0x1000, 8), '?foo@@YAXXZ': (0x1010, 12)})
        # Both record streams cross an MSF block boundary.
        entries = [(f'_long_public_name_{i}', 4*i, 4) for i in range(30)]
        self.assertEqual(procedures(*pair(entries)),
                         {name: (0x1000+offset, size) for name, offset, size in entries})

    def test_require_matching_pe_guid_and_age_and_valid_dbi(self):
        data = image()
        struct.pack_into('<II', data, DIR+6*8, 0, 0)
        with self.assertRaises(Unusable):
            procedures(PE(data), pdb_image())
        for options in (dict(guid=b'x'*16), dict(age=2), dict(dbi_age=2), dict(version=0),
                        dict(machine=0x8664), dict(omap=3), dict(omap=4)):
            with self.subTest(options=options), self.assertRaises(Unusable):
                procedures(*pair(**options))

    def test_malformed_msf_and_invalid_stream_indices(self):
        pe, data = pair()
        for short in (b'', data[:BLOCK], data[:-1]):
            with self.assertRaises(Unusable):
                procedures(pe, short)
        for offset, value in [(0, 42), (32, 0), (40, 0xffffffff), (44, 0xffffffff),
                              (52, 0xffffffff), (3*BLOCK, 0xffffffff), (4*BLOCK, 0xffffffff),
                              (4*BLOCK+13*4, 0xffffffff), (4*BLOCK+14*4, 5)]:
            changed = bytearray(data)
            struct.pack_into('<I', changed, offset, value)
            with self.subTest(offset=offset), self.assertRaises(Unusable):
                procedures(pe, bytes(changed))
        for options in (dict(symbol_stream=99), dict(module_stream=99), dict(symbol_size=0xffffffff)):
            with self.subTest(options=options), self.assertRaises(Unusable):
                procedures(*pair(**options))

    def test_malformed_public_and_missing_procedure_end(self):
        pe, data = pair()
        # Single-block streams in the small fixture. The MSF directory maps
        # the public stream to page 7 and the procedure stream to page 10.
        for page, offset, fmt, value in [(7, 0, 'H', 0xffff), (10, 0, 'I', 0), (10, 12, 'I', 4)]:
            changed = bytearray(data)
            struct.pack_into('<'+fmt, changed, BLOCK*page+offset, value)
            with self.subTest(page=page, offset=offset), self.assertRaises(Unusable):
                procedures(pe, bytes(changed))

    def test_noncode_and_invalid_ranges(self):
        for section, offset, size in [(0, 0, 4), (1, 0, 4), (3, 0, 4), (4, 0, 4),
                                      (2, 127, 2), (2, 0xffffffff, 1), (2, 8, 0)]:
            with self.subTest(section=section, offset=offset, size=size), self.assertRaises(Unusable):
                procedures(*pair([('_bad', offset, size)], section=section))
        headers = image()[TABLE:TABLE+120]
        struct.pack_into('<I', headers, 40+12, 0x5000)
        with self.assertRaises(Unusable):
            procedures(*pair(section_headers=headers))

    def test_public_aliases_interior_names_and_orphan_procedures(self):
        for publics in [ENTRIES[1:], (*ENTRIES, ('_alias', 0, 1)), (*ENTRIES, ('_interior', 1, 1))]:
            with self.subTest(publics=publics):
                self.assertEqual(procedures(*pair(publics=publics)), {'?foo@@YAXXZ': (0x1010, 12)})

    def test_ambiguous_names_aliases_and_overlaps_do_not_receive_extents(self):
        valid = ('_ok', 100, 10)
        for entries in [(('_a', 0, 8), ('_a', 8, 8)),
                        (('_a', 0, 8), ('_b', 0, 8)),
                        (('_a', 0, 8), ('_b', 7, 4)),
                        (('_a', 0, 24), ('_b', 4, 4), ('_c', 12, 4))]:
            with self.subTest(entries=entries):
                self.assertEqual(procedures(*pair((*entries, valid))), {'_ok': (0x1064, 10)})
