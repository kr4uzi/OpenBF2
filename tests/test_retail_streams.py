"""Synthetic PE stream discovery with independently withheld capability targets."""
from contextlib import redirect_stderr
from io import StringIO
import unittest
from unittest.mock import patch

from match.pe import PE
from match_fixtures import u32
from recon import retail_streams as stream
from recon.__main__ import parser
from test_match_pe import image
from test_retail_stream_interface import fixture


def windows(*, branch=16, second=97, parameter=8, duplicate=False, stub=True, swapped=False):
    data = image()
    code = (bytes.fromhex('55 8b ec 8b c1 8b 4d')+bytes([parameter])+b'\x3b\x0d'+u32(0x402240)+
            bytes([0x74, branch])+bytes.fromhex('33 d2 3b 0d')+u32(0x402244)+
            bytes.fromhex('0f 95 c2 83 ea 01 23 c2 5d c2 04 00'))
    data[0x200:0x200+len(code)] = code
    data[0x240:0x244] = bytes.fromhex('8b 41 04 c3')
    data[0x250:0x255] = bytes.fromhex('33 c0 c2 08 00' if stub else '40 90 c2 08 00')
    data[0x260:0x268] = bytes.fromhex('b0 01 c3 90 32 c0 c3 c3')
    data[0x640:0x648] = u32(13)+u32(second)
    entries = [0x1067]*12
    entries[1], entries[3], entries[5] = 0x1040, 0x1000, 0x1050
    entries[9:11] = [0x1064, 0x1060] if swapped else [0x1060, 0x1064]
    fixups = {0x100a, 0x1014}
    for table in ([0x2280, 0x22c0] if duplicate else [0x2280]):
        pos = 0x400+table-0x2000
        data[pos:pos+48] = b''.join(u32(0x400000+rva) for rva in entries)
        fixups.update(range(table, table+48, 4))
    return PE(bytes(data)), fixups


def predict(*, zero=False, **opts):
    pe, fixups = windows(**opts)
    tables = list(stream.prefixes(pe, fixups))
    candidates, gaps = stream.identify(pe, fixups, tables, 97)
    shape = stream.interface.interface(fixture()[0], 'Probe')
    return stream.propose(pe, fixups, candidates, shape, [13, 97], zero), gaps


class StreamDiscoveryTests(unittest.TestCase):
    def test_cli_is_exclusive(self):
        cmd = ['retail', 'bf2-w32ded', '--stream-holdout']
        self.assertTrue(parser().parse_args(cmd).stream_holdout)
        with redirect_stderr(StringIO()), self.assertRaises(SystemExit):
            parser().parse_args(cmd+['--event-holdout'])

    def test_uses_only_ids_and_eligible_primary_prefix(self):
        row, gaps = predict()
        self.assertEqual(row['state'], 'proposed', gaps)
        self.assertEqual(row['table_rva'], 0x2280)
        self.assertEqual([m['windows_slot'] for m in row['methods']], list(range(12)))
        changed, _ = predict(swapped=True)
        self.assertEqual(row['candidates'], changed['candidates'])
        self.assertNotEqual(row['targets'][9], changed['targets'][9])
        self.assertEqual(predict(second=98)[0]['state'], 'unresolved')
        tied, _ = predict(duplicate=True)
        self.assertEqual((tied['state'], len(tied['candidates'])), ('unresolved', 2))

    def test_require_real_argument_legal_flow_and_unique_ids(self):
        for change in (dict(branch=255), dict(branch=253), dict(branch=254), dict(parameter=12), dict(second=13)):
            with self.subTest(**change):
                row, gaps = predict(**change)
                self.assertEqual(row['state'], 'unresolved')
                self.assertTrue(gaps)

    def test_relocations_required_only_at_expected_fields(self):
        pe, fixups = windows()
        for field in (0x100a, 0x1014, 0x101f, 0x2240, 0x2284, 0x1041):
            altered = fixups ^ {field}
            with self.subTest(field=field):
                tables = stream.prefixes(pe, altered)
                self.assertFalse(stream.identify(pe, altered, tables, 97)[0])

    def test_review_follows_receiver_null_guard_without_inventing_an_id(self):
        pe, fixups = windows()
        data = bytearray(pe.data)
        # JE from the first comparison and JNE from the second reach
        # separate returns. Only EAX still carries the ECX receiver.
        tail = bytes.fromhex('75 0b 85 c0 74 07 83 c0 04 5d c2 04 00 33 c0 5d c2 04 00')
        data[0x218:0x218+len(tail)] = tail
        data[0x20f] = 17
        updated = PE(bytes(data))
        with self.assertRaises(ValueError):
            stream.windows_ids(updated, fixups, 0x1000)
        self.assertEqual(stream.windows_ids(updated, fixups, 0x1000, review=True), [13, 97])
        data[0x21b] = 0xc9  # test ecx,ecx after ECX has become the requested IID
        with self.assertRaises(ValueError):
            stream.windows_ids(PE(bytes(data)), fixups, 0x1000, review=True)

    def test_only_require_stub_for_supported_linux_noop_write(self):
        self.assertEqual(predict(zero=True)[0]['state'], 'proposed')
        self.assertEqual(predict(zero=True, stub=False)[0]['state'], 'unresolved')
        self.assertEqual(predict(zero=False, stub=False)[0]['state'], 'proposed')

    def test_collisions_fail_closed_even_for_development_sample(self):
        evidence, _ = fixture()
        shape = stream.interface.interface(evidence, 'Probe')
        pe, fixups = windows()
        tables = list(stream.prefixes(pe, fixups))
        with (patch.object(stream.interface, 'interface', return_value=shape),
              patch.object(stream.interface, 'identifiers', return_value=[13, 97])):
            snapshot = stream.predictions(evidence, object(), pe, fixups, tables)
        self.assertEqual(snapshot['development']['state'], 'conflict')
        self.assertTrue(all(r['state'] == 'conflict' for r in snapshot['classes'].values()))
        summary = stream.score(evidence, pe, fixups, tables, snapshot)['summary']
        self.assertEqual((summary['slots'], summary['capabilities']['unresolved']), (0, 6))
