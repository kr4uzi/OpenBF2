"""Offline, invented editor diagnostics with independent structural failures."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from match.pe import PE
from match_fixtures import u32
from recon.retail_event import Cursor
from recon import stream_debug_sites as debug
from test_retail_event import windows_fixture
from test_retail_stream_interface import fixture


def site(*, line=47, frame=128, receiver=-128, destroy=0x2054, skip=0, second=0x1100,
         transfer=None, edit=None):
    pe = windows_fixture(label='IO\\File\\MemStream.cpp', helper=('c3',))
    blob, code, fixups = bytearray(pe.data), bytearray(), set()
    entry, path, text = 0x1160, 0x2180, 0x21a0

    def op(value):
        code.extend(bytes.fromhex(value))

    def address(rva):
        fixups.add(entry+len(code))
        code.extend(u32(pe.base+rva))

    op('55 8b ec 81 ec')
    code.extend(u32(frame))
    if transfer in ('read', 'write'):
        read = transfer == 'read'
        op('53 56 8b 75 0c 85 f6' if read else '53 57 8b 7d 0c 85 ff')
        op('8b d9 75 0a')
        op('5e' if read else '5f')
        op('33 c0 5b 8b e5 5d c2 08 00')
        op('83 7b 0c 00')
        op('57 8b 7d 08 74 04 85 ff' if read else '56 8b 75 08 74 04 85 f6')
    elif transfer == 'setMaxSize':
        op('56 8b f1 83 7e 0c 00 57')
    elif transfer in ('endRead', 'endWrite'):
        op('56 8b 75 08 85 f6')
    elif transfer == 'beginRead':
        op('53 56 8b f1 83 7e 08 00 57 8b 7d 08 74 04 85 ff')
    elif transfer == 'beginWrite':
        op('53 56 8b 75 08 57 8b f9 83 7f 08 00 74 04 85 f6')
    else:
        op('85 c0')
    op('74 00' if transfer == 'setMaxSize' else '75 00')
    jump = len(code)-1
    op('68')
    address(text)
    op('8d 4d e4 ff 15')
    address(0x2050)
    op('68')
    field = entry+len(code)
    address(path)
    op('8d 4d c8 ff 15')
    address(0x2050)
    op('8d 45 e4 50')
    code.extend(bytes([0x6a, line]) if line < 128 else b'\x68'+u32(line))
    op('8d 4d c8 51 6a 07')
    for target in (0x1080, second):
        op('8d 8d')
        code.extend(u32(receiver))
        op('e8')
        code.extend(u32(target-entry-len(code)-4))
    for offset in ('c8', 'e4'):
        op('8d 4d '+offset+' ff 15')
        address(destroy)
    code[jump] = len(code)-jump-1+skip
    if transfer in ('beginRead', 'beginWrite'):
        op('8b 5d 10')
        op('8b 76 08 03 75 0c' if transfer == 'beginRead' else '8b 7f 08 03 7d 0c')
        op('8b cb 8b d1 c1 e9 02 f3 a5 8b ca 83 e1 03 6a 0c f3 a4')
    elif transfer in ('endRead', 'endWrite'):
        op('8b 46 08 5e 8b e5 5d c2 04 00')
    if edit:
        old, new = map(bytes.fromhex, edit)
        assert code.count(old) == 1
        code[:] = code.replace(old, new)
    for rva, data in ((entry, code), (text, b'fixture != 0\0')):
        start, _ = pe._location(rva, len(data))
        blob[start:start+len(data)] = data
    return Cursor(PE(bytes(blob)), fixups), field, path


class DebugSitesTests(unittest.TestCase):
    def test_zero_count_must_return_before_data_and_buffer_checks(self):
        for method in ('read', 'write'):
            c, field, path = site(transfer=method)
            debug._guard(c, debug._site(c, field, path), method)
            for edit in (('0c 85', '08 85'), ('75 0a', '74 0a'), ('75 0a', '75 0e'),
                         ('33 c0', '33 c9'), ('c2 08', 'c2 04'), ('74 04', '74 02')):
                with self.subTest(method=method, edit=edit):
                    c, field, path = site(transfer=method, edit=edit)
                    row = debug._site(c, field, path)
                    with self.assertRaises(ValueError):
                        debug._guard(c, row, method)

    def test_allocation_and_result_guards_with_projected_result_names(self):
        for method in ('setMaxSize', 'endRead', 'endWrite'):
            c, field, path = site(transfer=method)
            row = debug._site(c, field, path)
            debug._guard(c, row, method)
            if method.startswith('end'):
                self.assertIn('Linux slot projection', row['name_basis'])
            else:
                self.assertNotIn('name_basis', row)
        for method, edit in (('setMaxSize', ('0c 00 57', '10 00 57')),
                             ('setMaxSize', ('57 74', '57 75')),
                             ('endRead', ('75 08 85', '75 0c 85')),
                             ('endWrite', ('f6 75', 'f6 74')),
                             ('endRead', ('8b 46 08', '8b 46 04'))):
            with self.subTest(method=method, edit=edit):
                c, field, path = site(transfer=method, edit=edit)
                row = debug._site(c, field, path)
                with self.assertRaises(ValueError):
                    debug._guard(c, row, method)

    def test_begin_guard_and_copy_direction_must_agree(self):
        for method, opposite, reverse in (
                ('beginRead', 'beginWrite', ('8b 76 08 03 75', '8b 7f 08 03 7d')),
                ('beginWrite', 'beginRead', ('8b 7f 08 03 7d', '8b 76 08 03 75'))):
            c, field, path = site(transfer=method)
            row = debug._site(c, field, path)
            debug._guard(c, row, method)
            with self.assertRaises(ValueError):
                debug._guard(c, row, opposite)
            for edit in (reverse, ('74 04 85', '74 02 85'), ('8b 5d 10', '8b 5d 0c'),
                         ('f3 a5', 'f3 a4'), ('f3 a4', 'f3 a5')):
                with self.subTest(method=method, edit=edit):
                    c, field, path = site(transfer=method, edit=edit)
                    row = debug._site(c, field, path)
                    with self.assertRaises(ValueError):
                        debug._guard(c, row, method)

    def test_call_pair_filename_operands_and_both_line_widths(self):
        for line in (47, 301):
            c, field, path = site(line=line)
            self.assertEqual(debug._filename(c.pe), path)
            row = debug._site(c, field, path)
            self.assertEqual((row['expression'], row['line'], row['kind']), ('fixture != 0', line, 7))
            self.assertEqual((row['frame'], row['call_rvas']), (128, [0x1080, 0x1100]))
            with self.assertRaisesRegex(ValueError, 'number of filename references'):
                debug._sites(c)

    def test_reject_bad_frame_guard_import_call_pair_and_operands(self):
        for change in (dict(receiver=-124), dict(frame=32), dict(skip=-1), dict(line=0),
                       dict(destroy=0x2050), dict(second=0x1080), dict(second=0x2180)):
            with self.subTest(change=change), self.assertRaises(ValueError):
                debug._site(*site(**change))
        c, field, path = site()
        for fixup in c.fixups:
            with self.subTest(fixup=fixup), self.assertRaises(ValueError):
                debug._site(Cursor(c.pe, c.fixups-{fixup}), field, path)
        with self.assertRaises(ValueError):
            debug._site(c, field, path+1)
        with self.assertRaises(ValueError):
            debug._site(Cursor(c.pe, c.fixups | {field-17}), field, path)

    def test_inconsistent_source_line_or_callee_rejected(self):
        c, _, path = site()
        pe = c.pe
        fields = set(range(0x2300, 0x231c, 4))
        c.fixups = fields
        for mismatch in ('line', 'call_rvas', 'kind', 'frame'):
            rows = [dict(rva=i, line=20+i, call_rvas=[5, 8], kind=7, frame=128) for i in range(7)]
            rows[-1][mismatch] = [5, 9] if mismatch == 'call_rvas' else 20
            with self.subTest(mismatch=mismatch), patch.object(debug, '_filename', return_value=path), \
                    patch.object(pe, 'read_range', return_value=u32(pe.base+path)), \
                    patch.object(debug, '_site', side_effect=rows), self.assertRaises(ValueError):
                debug._sites(c)

    def test_installer_digest_precedes_cabinet_access(self):
        pins = dict(sources=dict(editor=dict(size=8, sha256='0'*64)))
        with TemporaryDirectory() as tmp, \
                patch.object(debug.editor_units, '_mapping', return_value=(pins, {})), \
                patch.object(debug.editor_units, 'read', return_value={'bf2-client': {'editor': {}}}):
            path = Path(tmp)/'fixture.exe'
            path.write_bytes(b'invented')
            with self.assertRaisesRegex(ValueError, 'unexpected editor installer'):
                debug._editor(None, path)

    def test_no_site_link_from_competing_primary_or_unconfirmed_secondary(self):
        evidence, _ = fixture()
        c, _, _ = site()
        stream = debug.streams
        shape = stream.interface.interface(evidence, 'Probe')
        primary = dict(ids=[13, 97], targets=list(range(12)), table_rva=0x2100)
        with patch.object(stream.interface, 'interface', return_value=shape), \
                patch.object(stream.interface, 'identifiers', return_value=primary['ids']), \
                patch.object(stream, 'prefixes', return_value=[]), \
                patch.object(stream, 'identify', return_value=([primary, primary], {})) as identify, \
                patch.object(stream.retail_stream_secondary, 'check', return_value=[dict(state='unresolved')]):
            with self.assertRaisesRegex(ValueError, 'ambiguous editor stream table'):
                debug._link(c, {}, evidence, None)
            identify.return_value = ([primary], {})
            with self.assertRaisesRegex(ValueError, 'secondary table unproved'):
                debug._link(c, {}, evidence, None)
