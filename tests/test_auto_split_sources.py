"""Owner-preserving projection of alternate reference files."""
from hashlib import sha256
import unittest

from match.ownership import Ownership
from recon import auto_split_sources as split, type_inventory


class SplitSources(unittest.TestCase):
    def setUp(self):
        self.ownership = object.__new__(Ownership)
        self.ownership.certain = {(3, 8): (3, 6)}
        self.ownership.gaps = []
        self.profile = dict(program='bf2-linux-ia32', spec=dict(
            kit='gcc336-i386', compiler='g++-3.3', options=['-O2', '-DDEDICATED=1'], includes=['src']))
        self.units = {'3:6': 'Old/Demo.cpp'}
        self.files = {'Old/Demo.cpp': b'// original\n',
                      'New/Side.cpp': b'#include "Side.h"\n\nnamespace test {\nint Side::first() { return 7; }\n}\n',
                      'New/Side.h': b'namespace test { class Side { public: int first(); }; }\n'}
        self.item = dict(unit='3:6', symbol='3:8', prototype='test::Side::first()', address=600, size=5)
        self.rows = {(600, 'test::Side::first()'): {'Code/BF2/New/Side.cpp'}}
        self.catalog = dict(skipped={'3:6': {}}, revision='rev', parent='parent', units={}, methods={})
        self.spans = []

    def recover(self):
        drafts = {}
        population = {'3:6': {'3:8': self.item}}
        options = split.groups(self.units, population, self.rows, 'Code/BF2/')
        split.recover(self.catalog, drafts, self.spans, self.ownership, self.profile, self.units,
                      population, options, self.files, type_inventory.graph(self.files), {}, {})
        return drafts

    def test_strong_owner_keeps_elf_filename_both_fingerprints_and_source_lines(self):
        plan, values = self.recover()['3:6']
        self.assertEqual(plan['units']['3:6'], 'src/Old/Demo.cpp')
        self.assertEqual(plan['reference'], sha256(self.files['Old/Demo.cpp']).hexdigest())
        self.assertEqual(plan['split_source']['sha256'], sha256(self.files['New/Side.cpp']).hexdigest())
        lines = values['src/Old/Demo.cpp'].splitlines()
        self.assertEqual(lines[0], b'#include "New/Side.h"')
        self.assertIn(b'Side::first()', lines[3])
        self.assertEqual(self.spans, [(600, 5)])
        self.assertFalse(self.catalog['skipped'])
        self.assertFalse(self.recover())

    def test_aggregate_requires_a_unique_direct_header_for_the_class(self):
        self.files['New/Methods.cpp'] = self.files.pop('New/Side.cpp')
        self.rows = {(600, 'test::Side::first()'): {'Code/BF2/New/Methods.cpp'}}
        self.files['Other/Side.h'] = self.files['New/Side.h']
        raw = self.files['New/Methods.cpp']
        self.files['New/Methods.cpp'] = b'#include "Other/Side.h"\n' + raw
        self.assertFalse(self.recover())
        del self.files['Other/Side.h']
        self.files['New/Methods.cpp'] = raw
        self.assertIn('3:6', self.recover())

    def test_rejects_ambiguous_mismatched_and_already_owned_sites(self):
        self.rows[600, 'test::Side::first()'].add('Code/BF2/Other.cpp')
        self.assertFalse(self.recover())
        self.rows[600, 'test::Side::first()'].clear()
        self.rows[601, 'test::Side::first()'] = {'Code/BF2/New/Side.cpp'}
        self.assertFalse(self.recover())
        self.item['address'] = 601
        self.units['3:7'] = 'New/SIDE.cpp'
        self.assertFalse(self.recover())

    def test_rejects_overlaps_and_wrong_owner(self):
        self.spans.append((603, 2))
        self.assertFalse(self.recover())
        self.spans.clear()
        self.ownership.certain[(3, 8)] = (3, 7)
        self.assertFalse(self.recover())

    def test_both_arms_of_a_known_platform_guard_are_checked(self):
        self.files['New/Side.cpp'] = self.files['New/Side.cpp'].replace(
            b'namespace test', b'#if defined(_MSC_VER) && defined(_M_IX86)\n__asm__("");\n#else\nnamespace test') + b'#endif\n'
        self.assertFalse(self.recover())
        self.files['New/Side.cpp'] = self.files['New/Side.cpp'].replace(b'__asm__("");', b'int foo;')
        plan, values = self.recover()['3:6']
        self.assertEqual(plan['fragments']['3:8'][0], 7)
        self.assertNotIn(b'int foo;', values['src/Old/Demo.cpp'])
