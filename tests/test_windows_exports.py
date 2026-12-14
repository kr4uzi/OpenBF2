"""Synthetic export addresses, bounded call evidence and provisional comparison."""
from hashlib import sha256
import json
import struct
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.coff import COFF
from match.pe import PE
from match.windows import compare
from recon import windows_exports as exports
from test_match_pe import image
from test_windows_pilot import object_data


def module(code, second=None):
    data = image()
    data[0x208:0x208+len(code)] = code
    if second is not None:
        struct.pack_into('<I', data, 0x534, second)
    return PE(data)


class ExportTests(unittest.TestCase):
    def test_matching_provisional_export_never_verifies(self):
        code = bytes.fromhex('90 33 c0 c3')
        pe = module(code)
        report = exports.inspect(pe, 'test')
        self.assertEqual(report['summary']['bounded'], 1)
        self.assertEqual(report['exports']['Export']['size'], 4)
        hints = exports.hints(report)
        obj = COFF(object_data(['Export']).replace(b'AAAA', code))
        (row,), status = compare(pe, obj, name='Export', hints=hints)
        self.assertEqual((status, row['percentage'], row['state']), (1, 100, 'unverified'))
        self.assertFalse(row['verified_boundary'])
        with self.assertRaisesRegex(ValueError, 'digest'):
            compare(module(b'\xc3'), obj, name='Export', hints=hints)

    def test_named_calls_exclude_operands_and_data(self):
        pe = module(bytes.fromhex('b8 e8 00 00 00 e8 0e 00 00 00 c2 04 00'), 0x2300)
        report = exports.inspect(pe, 'test')
        self.assertEqual(report['summary']['data'], 1)
        entry = report['exports']['Export']
        self.assertEqual(entry['calls'], [dict(site_rva=0x100d, target_rva=0x1020)])
        self.assertEqual(entry['stack_bytes'], 4)
        self.assertEqual(set(json.loads(exports.hints(report))['functions']), {'Export'})

    def test_aliases_anonymous_ordinals_and_interior_entries(self):
        code = bytes.fromhex('33 c0 c3')
        aliases = exports.inspect(module(code, 0x1008), 'test')
        self.assertEqual(aliases['summary']['ambiguous'], 2)
        for target, state in ((0x1008, 'ambiguous'), (0x100a, 'entry')):
            data = bytearray(module(code, target).data)
            struct.pack_into('<I', data, 0x518, 1)  # second ordinal has no name
            report = exports.inspect(PE(data), 'test')
            self.assertEqual(report['exports']['Export']['state'], state)
            with self.assertRaisesRegex(ValueError, 'no bounded'):
                exports.hints(report)

    def test_unsupported_or_interior_flow_retains_entry_only(self):
        for raw in ('cc c3', 'eb 7f', 'e8 fc ff ff ff c3', '74 04 c2 04 00 90 c3'):
            report = exports.inspect(module(bytes.fromhex(raw)), 'test')
            self.assertEqual(report['exports']['Export']['state'], 'entry', raw)

    def test_inventory_pin_required(self):
        import tempfile
        from pathlib import Path
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp)/'unit.dll'
            path.write_bytes(image())
            config = SimpleNamespace(data=dict(programs={'u': dict(root='windows', file='Unit.dll')}),
                                     original=lambda p: path)
            row = dict(format='PE', root='windows', file=path.name, bits='32', size=len(image()),
                       sha256=sha256(image()).hexdigest())
            with patch.object(exports.inventory, 'read_reference', return_value=[row]):
                self.assertEqual(exports.identify(config, 'u')['program_sha256'], row['sha256'])
                path.write_bytes(module(b'\xc3').data)
                with self.assertRaisesRegex(ValueError, 'changed'):
                    exports.identify(config, 'u')
