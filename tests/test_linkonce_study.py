"""Offline checks for the isolated link study. No compiler kit is needed."""
import unittest

from linkonce_study import MARKER, getenv_sites, map_entry, objects, pointer, string_use
from match import ELF
from match_fixtures import Writer, u32


def executable(code):
    w = Writer(2)
    text = w.section('.text', code, flags=6, address=0x1000)
    w.symbol('f', 0x1000, len(code), section=text)
    return ELF(w.build())


class LinkStudy(unittest.TestCase):
    def test_zero_map_address_does_not_distinguish_discarding_from_pooling(self):
        name = '.rodata.str1.1'
        header = 'Discarded input sections\n'
        discarded = ' .rodata.str1.1\n  0x00000000 0x0 /checkout/demo.o\n'
        active = 'Linker script and memory map\n'
        pooled = ' .rodata.str1.1\n  0x00000000 0x12 /checkout/client.o\n'
        text = header+discarded+active+pooled
        self.assertEqual(map_entry(text, name, 'demo'), dict(discarded=True, address=0, size=0))
        self.assertEqual(map_entry(text, name, 'client'), dict(discarded=False, address=0, size=18))
        for invalid in (text+pooled, header+active, active+pooled, header+pooled):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                map_entry(invalid, name, 'client')

    def test_pointer_and_backwards_call(self):
        image = executable(u32(0x3000)+b'\xe8'+u32(-9))
        self.assertEqual(pointer(image, 'f', 0), 0x3000)
        self.assertEqual(pointer(image, 'f', 5, relative=True), 0x1000)
        for offset in (-1, 0, 4, 6):
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                pointer(image, 'f', offset, relative=True)

    def test_only_one_reference_within_the_expected_function(self):
        def sample(offsets):
            w = Writer(1)
            text = w.section('.text', b'\xb8'+u32(0)+u32(0), flags=6)
            data = w.section('.rodata.str1.1', MARKER, flags=50, entry=1)
            anchor = w.symbol('', kind=3, binding=0, section=data)
            w.symbol('use', 0, 5, section=text)
            w.relocation(text, [(pos, anchor, 1) for pos in offsets])
            return ELF(w.build())

        self.assertEqual(string_use(sample([1]), 'use'), dict(function='use', offset=1, size=5))
        for offsets in ([], [5], [1, 5]):
            with self.subTest(offsets=offsets), self.assertRaises(ValueError):
                string_use(sample(offsets), 'use')

    def test_match_the_argument_and_resolve_the_call(self):
        arg = b'\xc7\x04\x24'+u32(0x3000)+b'\xe8'
        code = arg+u32(0x1900-0x100c)
        image = executable(code)
        image.plt[0x1900] = 'getenv'
        self.assertEqual(getenv_sites(image, 0x3000), 1)
        for data, name in [(code, 'other'), (code+u32(0x3000), 'getenv'), (arg, 'getenv')]:
            bad = executable(data)
            bad.plt[0x1900] = name
            with self.subTest(data=data, name=name), self.assertRaises(ValueError):
                getenv_sites(bad, 0x3000)

    def test_reject_arbitrary_trial_paths(self):
        for value in ('../trial', '0'*63, 'a'*64+'/other'):
            with self.subTest(value=value), self.assertRaises(ValueError):
                objects(None, value)
