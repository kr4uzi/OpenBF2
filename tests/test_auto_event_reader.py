"""Synthetic linked calls, scalar conversions and fresh unit report checks."""
from hashlib import sha256
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_type_events as events


ADDRESS, TARGET = 0x4000, 0x2000
PATH = 'src/Game/GameEvents/CountEvent.cpp'
METHOD = '_ZN4dice3hfe10CountEvent11deSerializeEPNS0_2io9BitStreamE'
BODY = '''{
    int count = 0;
    stream->readBits(&count, 8);
    m_count = static_cast<unsigned char>(count);

    int active = 0;
    stream->readBits(&active, 1);
    m_active = (active == 1);

'''+events._SUCCESS+'\n}'
TEXT = ('namespace dice {\nnamespace hfe {\nbool CountEvent::deSerialize(io::BitStream* stream)\n'
        '/* recon:slot_33_7 */ '+BODY+' /* end:slot_33_7 */\n}\n}\n')


def listing(size=135, sites=(44, 81), widths=(8, 1)):
    code = bytearray(size)
    stores = {8: '8843', 16: '668943', 32: '8943', 1: '0f9443'}
    for n, (site, bits) in enumerate(zip(sites, widths, strict=True)):
        slot = bytes([0xf4-4*n])
        args = (b'\xb8'+bits.to_bytes(4, 'little')+bytes.fromhex('89442408 8d45')+slot
                +b'\xc7\x45'+slot+bytes(4)+bytes.fromhex('89442404 893424'))
        code[site-len(args):site] = args
        code[site:site+5] = b'\xe8'+(TARGET-ADDRESS-site-5).to_bytes(4, 'little', signed=True)
        read = b'\x83\x7d'+slot+b'\x01' if bits == 1 else b'\x8b\x45'+slot
        store = read+bytes.fromhex(stores[bits])+bytes([12+n*4])
        end = site+5+len(store)
        code[site+5:end] = store
    code[end:end+5] = bytes.fromhex('807e1c00 74')
    return code, [(ADDRESS+site, TARGET) for site in sites]


class EventReaderTests(unittest.TestCase):
    def test_slot_and_neighbours_preserved_only_for_differing_owner(self):
        code, _ = listing()
        unit = dict(table=33, index=5, name='CountEvent.cpp')
        owner = SimpleNamespace(**unit)
        reader = SimpleNamespace(table=33, index=7, value=ADDRESS, kind=2, size=135, binding=1, section=1)
        symbols = {METHOD: reader, '_ZN4dice3hfe2io9BitStream8readBitsEPvj': SimpleNamespace(value=TARGET)}
        image = SimpleNamespace(data=b'linked', file_record=lambda _: owner, function=symbols.__getitem__,
                                section=lambda _: SimpleNamespace(flags=6, address=ADDRESS),
                                relocated=lambda *args: False, bytes=lambda *args: code)
        fn = dict(original=dict(table=33, index=7, address=ADDRESS), original_size=135,
                  name=METHOD, state='different')
        row = dict(check='functions', name=METHOD, state='different', function=fn)
        pin = sha256(image.data).hexdigest()

        def trial(text=TEXT, rows=(row,), **updates):
            report = dict(unit=unit, program_sha256=pin, checks=rows)
            return events.repair_reader(image, PATH, text, report | updates)

        with patch.object(events.serial, 'PROGRAM_SHA', pin):
            sid, result = trial()
            self.assertEqual(sid, '33:7')
            before, after = TEXT.split(BODY)
            self.assertTrue(result.startswith(before) and result.endswith(after))
            self.assertIn('unsigned int count = countBits;', result)
            self.assertIn('m_count = static_cast<unsigned char>(count);', result)
            self.assertIn('m_active = (active == 1);', result)
            self.assertIsNone(trial(result))
            self.assertIsNone(trial(TEXT+TEXT))
            self.assertIsNone(trial(TEXT.replace('slot_33_7', 'slot_33_9')))
            self.assertIsNone(trial(TEXT.replace('namespace dice', 'namespace other')))
            self.assertIsNone(trial(program_sha256='0'*64))
            self.assertIsNone(trial(unit=dict(unit, index=77)))
            self.assertIsNone(trial(rows=[row, row]))
            self.assertIsNone(trial(rows=[dict(row, state='exact')]))
            self.assertIsNone(trial(rows=[dict(row, function=dict(fn, state='exact'))]))
            self.assertIsNone(trial(rows=[dict(row, function=dict(fn, original_size=167))]))
            self.assertIsNone(trial(rows=[dict(row, function=dict(fn, original=dict(fn['original'], index=9)))]))
            code[82] ^= 1
            self.assertIsNone(trial())

    def test_incomplete_calls_different_stores_and_mixed_operations_abstain(self):
        code, calls = listing()
        for invalid in (calls[:1], list(reversed(calls)), calls+[(ADDRESS+100, TARGET)]):
            self.assertIsNone(events.scalar_reader(BODY, code, invalid, ADDRESS, TARGET))
        for offset in (19, 24, 29, 32, 44, 45, 51, 52, 81, 84, 89, 90, 94):
            with self.subTest(offset=offset):
                changed = code.copy()
                changed[offset] ^= 1
                self.assertIsNone(events.scalar_reader(BODY, changed, calls, ADDRESS, TARGET))
        for text in (BODY.replace('&active', '&count'), BODY.replace('active', 'countBits'),
                     BODY.replace('unsigned char', 'unsigned short'), BODY.replace('== 1', '!= 0'),
                     BODY.replace('int active', 'reset(); int active'), BODY.replace('8);', '16);'),
                     BODY.replace('return false;', 'return true;')):
            self.assertIsNone(events.scalar_reader(text, code, calls, ADDRESS, TARGET))

    def test_wider_reads_and_four_fields_keep_order_and_conversions(self):
        word = ('    int key = 0;\n    stream->readBits(&key, 16);\n'
                '    m_key = static_cast<unsigned short>(key);\n')
        body = BODY.replace('    int active', word+'\n    int active')
        code, calls = listing(167, (40, 77, 115), (8, 16, 1))
        self.assertIn('m_key = static_cast<unsigned short>(key);',
                      events.scalar_reader(body, code, calls, ADDRESS, TARGET))
        word = '    int key = 0;\n    stream->readBits(&key, 32);\n    m_key = key;\n'
        body = BODY.replace('    int active', word+word.replace('key', 'value')+'\n    int active')
        code, calls = listing(199, (40, 77, 114, 151), (8, 32, 32, 1))
        result = events.scalar_reader(body, code, calls, ADDRESS, TARGET)
        self.assertIn('    int key = keyBits;', result)
        self.assertLess(result.index('m_key'), result.index('m_value'))
        self.assertEqual(result.count('readBits('), 4)
