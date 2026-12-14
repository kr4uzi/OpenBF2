"""Small invented Player tables and thiscall paths. No candidate inputs."""
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.pe import PE
from match_fixtures import u32
from recon import retail_buffer as buffer
from test_match_pe import image, DIR, TABLE


def fixture(*, duplicate=False, mismatch=False, tail=0x10e0, reset=0x10c0, threshold=4):
    raw = image()
    raw[TABLE+48:TABLE+52] = u32(512)
    raw[DIR:DIR+8] = raw[DIR+48:DIR+56] = bytes(8)
    fields = set()
    for base in ([0x2100, 0x2200] if duplicate else [0x2100]):
        for slot in range(39):
            target = {23: 0x1000, 24: 0x1060, 37: 0x1070, 38: 0x1078}.get(slot, 0x1100)
            index = base+4*slot
            fields.add(index)
            raw[index-0x1c00:index-0x1c00+4] = u32(0x400000+target)

    def emit(rva, *parts):
        for item in parts:
            op = b'\xe8'+u32(item-rva-5) if isinstance(item, int) else item
            raw[rva-0xe00:rva-0xe00+len(op)] = op
            rva += len(op)

    emit(0x1060, b'\x8a\x81'+u32(100)+b'\xc3')
    emit(0x1070, b'\x8b\x81'+u32(200)+b'\xc3')
    emit(0x1078, b'\x8b\x81'+u32(204)+b'\xc3')
    emit(0x1000, b'\x90'*5, b'\x8b\xf1\x8a\x86', u32(101 if mismatch else 100), b'\x90'*14,
         b'\x8b\xbe', u32(200), b'\x8b\xcf', 0x1080, 0x1100, 0x1104, 0x1104, b'\x8b\xc8', 0x10a0,
         b'\x8b\x8e', u32(204), b'\x51\x89\x86', u32(200), 0x1100, b'\xc2\x04\0')
    emit(0x1080, b'\x56\x6a\0\x8b\xf1', reset, b'\x8b\xce\x5e\xe9', u32(tail-0x1092))
    emit(0x10a0, 0x110c, 0x10c0, 0x1108, b'\xc3')
    emit(0x10c0, 0x1100, 0x1108, b'\xc2\x04\0')
    emit(0x10e0, 0x1100, 0x1100, b'\xc3')
    emit(0x1100, b'\xc3'*16)
    getter = b'\xff\x90'+u32(37*4)+b'\x8b\xc8'
    emit(0x111f, b'\xcc\x55\x8b\xec', *([getter, 0x11d0, bytes((0x83, 0xf8, threshold))]*3), b'\xc3')
    emit(0x115f, b'\xcc\x55\x8b\xec', 0x1108, 0x1104, getter, 0x11e0, 0x1100, b'\xc2\x04\0')
    emit(0x11d0, b'\x8b\x41\x08\xc3')
    emit(0x11e0, b'\xc2\x04\0')
    for rva in (0x11b0, 0x11c0):
        emit(rva, b'\xc7\x06', u32(0x402100), b'\xc7\x46\x08', u32(0x4020e0))
        fields.update([rva+2, rva+9, 0x20e0])
    return PE(bytes(raw)), fields


class CallerTests(unittest.TestCase):
    def test_getter_sites_require_threshold_and_shared_setup(self):
        names = ['_ZN4dice3hfe10GameServer18clearPlayerActionsEv',
                 '_ZN4dice3hfe10GameServer25processLocalPlayersInputsEi',
                 buffer.NAMES['size'], buffer.SET, '_ZN4dice3hfe9WorldPref12getTickCountEv', buffer.NAMES['pushBack']]
        functions = {n: SimpleNamespace(value=i, section=1) for i, n in enumerate(names)}
        calls = [[(32, 2), (64, 2)], [(12, 3), (30, 4), (56, 5)]]
        elf = SimpleNamespace(function=functions.__getitem__, section=lambda i: SimpleNamespace(address=0),
                              bytes=lambda s, o, n: b'\xff\x90'+u32(38*4) if n == 6 else b'\x83\xf8\x04')
        with patch.object(buffer, 'linux_calls', lambda elf, db, fn: calls[fn.value]):
            bodies, users = buffer._uses(elf, None, fixture()[0], 0x1108)
            self.assertEqual([bodies[k]['rva'] for k in ('size', 'pushBack')], [0x11d0, 0x11e0])
            self.assertEqual(len(users['size']), 3)
            for threshold, setup in ((5, 0x1108), (4, 0x1104)):
                with self.assertRaisesRegex(ValueError, 'threshold or action setup'):
                    buffer._uses(elf, None, fixture(threshold=threshold)[0], setup)


class BufferTests(unittest.TestCase):
    def setUp(self):
        self.methods = {}
        symbols = {}
        for i, role in enumerate(('ctor', 'dtor', 'clear')):
            symbols[buffer.NAMES[role]] = SimpleNamespace(table=1, index=i+1)
            kind = ('constructor', 'destructor', 'method')[i]
            self.methods[role] = dict(owner='dice::hfe::ActionBuffer', kind=kind, method=role,
                                      state='unique' if i == 2 else 'variants', stack_bytes=4 if i == 2 else 0,
                                      candidates=[dict(symbol=f'1:{i+1}')])
        self.elf = SimpleNamespace(function=symbols.__getitem__)
        self.enterContext(patch.object(buffer, '_linux', return_value={}))
        self.enterContext(patch.object(buffer, '_uses', side_effect=ValueError('no optional callers')))

    def check(self, *, missing=None, **options):
        pe, fields = fixture(**options)
        fields.discard(missing)
        with patch.object(buffer, 'highlow', return_value=fields):
            return buffer.discover(self.elf, None, pe, self.methods)

    def test_lifetime_graph_and_optional_gaps(self):
        result = self.check()
        self.assertEqual(result['state'], 'corroborated', result)
        self.assertEqual(result['candidate_tables'], [0x2100])
        self.assertEqual(result['gaps']['users'], 'no optional callers')
        self.assertEqual({n: r['body']['rva'] for n, r in result['associations'].items()},
                         dict(ctor=0x10a0, dtor=0x1080, clear=0x10c0))

    def test_no_tie_break_or_partial_lifetime_chain(self):
        for changes in (dict(duplicate=True), dict(missing=0x2100+23*4), dict(missing=0x11b9), dict(mismatch=True),
                        dict(tail=0x1100), dict(reset=0x1104)):
            with self.subTest(changes=changes):
                result = self.check(**changes)
                self.assertEqual(result['state'], 'unresolved')
                self.assertEqual(result['associations'], {})
                self.assertTrue(result['reason'])

    def test_variant_and_cleanup_must_agree(self):
        self.methods['dtor']['candidates'][0]['symbol'] = '7:9'
        self.methods['clear']['stack_bytes'] = 8
        result = self.check()
        self.assertEqual(set(result['associations']), {'ctor'})
        self.assertTrue({'dtor', 'clear'} <= result['gaps'].keys())
