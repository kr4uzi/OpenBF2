"""Raw linked file comparisons on generated ELF, PE and opaque byte sequences."""
from copy import deepcopy
from hashlib import sha256
import json
from pathlib import Path
import struct
import tempfile
import unittest

from recon.identify import ELFFile
from recon.progress_images import compare_image, validate
from support import make_pe
from test_inventory_symbols import elf_image


DAY = '2025-01-02'
OTHER = 'Other file bytes'


class ImageTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.original = Path(folder.name)/'private-original'
        self.rebuilt = Path(folder.name)/'private-rebuild'

    def compare(self, original, rebuilt):
        self.original.write_bytes(original)
        self.rebuilt.write_bytes(rebuilt)
        self.row = dict(size=len(original), sha256=sha256(original).hexdigest())
        item = compare_image(self.original, self.rebuilt, self.row, DAY)
        validate(self.row, json.loads(json.dumps(item)))
        self.assertEqual(item['sha256'], sha256(rebuilt).hexdigest())
        self.assertEqual(item['size'], len(rebuilt))
        self.assertEqual(item['equal'], sum(a == b for a, b in zip(original, rebuilt)))
        self.assertEqual(sum(s['total'] for s in item['sections']), len(original))
        self.assertEqual(sum(s['equal'] for s in item['sections']), item['equal'])
        self.assertNotIn('private', json.dumps(item))
        return item

    def test_opaque_files_and_unequal_lengths(self):
        for contents in (b'abcd', b'aXcd', b'ab', b'abcde'):
            with self.subTest(contents=contents):
                item = self.compare(b'abcd', contents)
                self.assertEqual(item['sections'], [dict(name=OTHER, total=4, equal=item['equal'])])
        with self.assertRaises(ValueError):
            compare_image(self.original, self.original, self.row, DAY)
        self.original.write_bytes(b'abXd')
        with self.assertRaises(ValueError):
            compare_image(self.original, self.rebuilt, self.row, DAY)
        with self.assertRaises(ValueError):
            self.compare(b'abcd', b'')

    def test_elf_uses_original_offsets_and_excludes_nobits(self):
        for bits in (32, 64):
            with self.subTest(bits=bits):
                code = b'example'
                data = bytearray(elf_image(bits=bits, code=code))
                image = ELFFile(data)
                # Convert .comment into a non-file-backed section. Its previous
                # payload is now an unassigned gap in the file.
                section = image.header[5] + 2*image.header[10]
                struct.pack_into('<I', data, section+4, 8)
                rebuilt = data.copy()
                rebuilt[0] ^= 1
                rebuilt[image.sections[2][4]] ^= 1
                rebuilt[image.sections[5][4]+2] ^= 1
                item = self.compare(data, rebuilt)
                parts = {s['name']: s for s in item['sections']}
                self.assertNotIn('.comment', parts)
                self.assertEqual(parts['.text'], dict(name='.text', total=len(code), equal=len(code)-1))
                self.assertEqual(parts[OTHER]['total']-parts[OTHER]['equal'], 2)

    def test_pe_raw_lengths_gaps_overlay_and_short_rebuild(self):
        for bits, optional in ((32, 224), (64, 240)):
            with self.subTest(bits=bits):
                data = bytearray(make_pe(bits))
                table = 0x118+optional
                struct.pack_into('<H', data, 0x106, 3)
                # Raw bytes and virtual lengths differ. The last section is memory only.
                struct.pack_into('<8sIIII', data, table, b'.text', 2, 0x1000, 8, 0x400)
                struct.pack_into('<8sIIII', data, table+40, b'.data', 200, 0x2000, 12, 0x500)
                struct.pack_into('<8sIIII', data, table+80, b'.bss', 200, 0x3000, 0, 0)
                rebuilt = data[:0x505]
                rebuilt[0x407] ^= 1
                rebuilt[0x480] ^= 1
                item = self.compare(data, rebuilt)
                self.assertEqual(item['sections'], [
                    dict(name='.text', total=8, equal=7),
                    dict(name='.data', total=12, equal=5),
                    dict(name=OTHER, total=len(data)-20, equal=0x500-8-1),
                ])

    def test_unknown_or_duplicate_section_names_and_ambiguous_extents(self):
        data = bytearray(make_pe())
        table = 0x118+224
        struct.pack_into('<H', data, 0x106, 3)
        for i, name in enumerate((b'.private', b'.text', b'.text')):
            struct.pack_into('<8sIIII', data, table+40*i, name, 20, 0x1000*i, 20, 0x400+20*i)
        item = self.compare(data, data)
        self.assertEqual([s['name'] for s in item['sections']], ['Section 1', '.text', 'Section 3', OTHER])
        for offset in (0x410, len(data)-1):
            struct.pack_into('<I', data, table+60, offset)
            with self.assertRaises(ValueError):
                self.compare(data, data)

    def test_inconsistent_public_counts_dates_labels_and_hashes_fail_closed(self):
        item = self.compare(make_pe(), make_pe()+b'x')
        for changes in (dict(day='bad'), dict(day=None), dict(size=True), dict(equal=False),
                        dict(original='f'*64), dict(sha256=item['original']), dict(sha256=[]),
                        dict(path='private'), dict(sections=[]), dict(sections=[None])):
            with self.subTest(changes=changes), self.assertRaises(ValueError):
                validate(self.row, item | changes)
        for changes in (dict(name='private'), dict(name=OTHER), dict(name='Section 2'),
                        dict(total=1), dict(equal=0), dict(equal=True), dict(offset=0)):
            with self.subTest(changes=changes), self.assertRaises(ValueError):
                changed = deepcopy(item)
                changed['sections'][0].update(changes)
                validate(self.row, changed)
