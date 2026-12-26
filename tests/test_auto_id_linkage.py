"""Only the matching namespace, immutable storage and exact value can support an ID import."""
from unittest.mock import patch
import unittest

from match import ELF
from match_fixtures import Writer, u32
from recon import auto_headers, auto_id_linkage as ids


HEADER = b'''#ifndef CORE_IDS_H
#define CORE_IDS_H
namespace dice {
namespace hfe {
namespace world {
  const unsigned int CID_A = 17u; // keep
  const unsigned int IID_B = 0x21;
  const unsigned int OTHER = 42;
}
}
}
#endif
'''
NAME = '_ZN4dice3hfe5world5CID_AE'
EXTERN = HEADER.replace(b'const unsigned int CID_A = 17u;', b'extern const unsigned int CID_A;')


def image(*, name=NAME, value=17, flags=2, binding=1, kind=1, size=4, duplicate=False, section_kind=1, visibility=0):
    writer = Writer(2)
    section = writer.section('.rodata', u32(value)+u32(33)+u32(42), flags=flags,
                             kind=section_kind, address=0x1000, align=4)
    for _ in range(1+duplicate):
        writer.symbol(name, 0x1000, size, kind=kind, section=section, binding=binding, visibility=visibility)
    writer.symbol('_ZN4dice3hfe5world5IID_BE', 0x1004, 4, kind=1, section=section)
    writer.symbol('_ZN4dice3hfe5world5OTHERE', 0x1008, 4, kind=1, section=section)
    return ELF(writer.build())


def parse(header):
    return auto_headers._constants(auto_headers._clean(header))


class Linkage(unittest.TestCase):
    def test_exact_value_in_unique_read_only_object(self):
        elf = image()
        self.assertEqual(ids.externalize(elf, HEADER, {'CID_A', 'OTHER'}), EXTERN)
        both = EXTERN.replace(b'const unsigned int IID_B = 0x21;', b'extern const unsigned int IID_B;')
        self.assertEqual(ids.externalize(elf, HEADER, {'CID_A', 'IID_B'}), both)
        self.assertEqual(ids.externalize(elf, both, {'CID_A', 'IID_B'}), both)
        self.assertEqual(ids.externalize(elf, HEADER, set()), HEADER)

    def test_different_name_type_bytes_or_storage(self):
        for args in (dict(name=NAME.replace('5world', '2io')), dict(value=18), dict(binding=2),
                     dict(binding=0), dict(kind=2), dict(visibility=2), dict(size=8), dict(duplicate=True),
                     dict(flags=3), dict(flags=6), dict(section_kind=8)):
            with self.subTest(**args):
                self.assertEqual(ids.externalize(image(**args), HEADER, {'CID_A'}), HEADER)
        elf = image()
        with patch.object(elf, 'relocated', return_value=True):
            self.assertEqual(ids.externalize(elf, HEADER, {'CID_A'}), HEADER)

    def test_unrelated_or_ambiguous_names_and_unrecognized_syntax(self):
        elf = image()
        for data in (HEADER.replace(b'unsigned int CID_A', b'int CID_A'),
                     HEADER.replace(b'#endif', b'#define OTHER_MODE 1\n#endif'),
                     HEADER.replace(b'namespace world', b'namespace io { const unsigned int CID_A = 17u; }\nnamespace world'),
                     HEADER.replace(b'17u;', b'18u;')):
            self.assertEqual(ids.externalize(elf, data, {'CID_A'}), data)
        self.assertEqual(ids.externalize(None, HEADER, {'CID_A'}), HEADER)

    def test_later_queue_aligns_only_the_existing_verified_external(self):
        registry = parse(HEADER)
        live = parse(EXTERN)
        self.assertEqual(ids.align(image(), registry, live), live)
        self.assertEqual(registry, parse(HEADER))
        self.assertEqual(ids.align(image(value=30), registry, live), registry)
        self.assertEqual(ids.align(image(), registry, parse(EXTERN.replace(b'world', b'other'))), registry)
        self.assertEqual(ids.align(image(), registry, parse(HEADER.replace(b'17u', b'19u'))), registry)
        self.assertEqual(ids.align(None, registry, live), registry)
