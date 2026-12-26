"""Alternative reference spellings must never change an ELF prototype or an earlier claim."""
from copy import deepcopy
from types import SimpleNamespace
import unittest

from recon import auto_discover, auto_spelling


class Spelling(unittest.TestCase):
    def setUp(self):
        self.expanded = 'std::basic_string<char, std::char_traits<char>, std::allocator<char> >'
        self.long = 'Test::parse('+self.expanded+' const&) const'
        self.short = 'Test::parse(std::string const&) const'
        self.rows = {(12, self.short): {'Code/BF2/Test.cpp'}}
        self.item = dict(symbol='3:8', unit='3:7', address=12, size=6, prototype=self.long)
        self.population = {'3:7': {'3:8': self.item}}

    def test_exact_string_specialization_and_adjacent_closing_brackets(self):
        self.assertEqual(auto_spelling.canonical(self.long), self.short)
        self.assertEqual(auto_spelling.canonical('vector<list<A> >'), 'vector<list<A>>')
        self.assertEqual(auto_spelling.canonical(self.expanded.replace('char', 'wchar_t', 1)),
                         'std::basic_string<wchar_t, std::char_traits<char>, std::allocator<char>>')
        for text in (self.long.replace('const&', '&'), self.long.replace(' const&', '*'),
                     self.long.replace('std::allocator', 'pool'), self.long.replace('std::', 'other::'),
                     'n::'+self.long, self.long[:-6]):
            self.assertNotEqual(auto_spelling.canonical(text), self.short)

    def test_ambiguous_path_address_or_distinct_parameter_is_ineligible(self):
        before = deepcopy(self.rows)
        expected = {(12, self.long): {'Code/BF2/Test.cpp'}}
        self.assertEqual(auto_spelling.alternatives(self.rows, self.population, {}), expected)
        self.assertEqual(auto_spelling.alternatives(self.rows, {}, {'3:8': (self.item, self.long)}), expected)
        for rows in ({(13, self.short): {'Code/BF2/Test.cpp'}},
                     {(12, self.short): {'Code/BF2/Test.cpp', 'Code/BF2/X.cpp'}},
                     self.rows | {(12, 'other()'): {'Code/BF2/Test.cpp'}},
                     self.rows | expected, {(12, self.short.replace('&', '*')): {'Code/BF2/Test.cpp'}}):
            self.assertFalse(auto_spelling.alternatives(rows, self.population, {}))
        self.assertEqual(self.rows, before)

    def test_projection_preserves_earlier_slots_and_checks_overlaps(self):
        spec = dict(kit='gcc336-i386', compiler='g++-3.3', options=['-O2', '-DDEDICATED=1'], includes=['src'])
        parent = dict(profile=dict(program='bf2-linux-ia32', spec=spec), pilot=[], remainder=[])
        records, units = {'3:7': 'Test.cpp'}, {'3:7': 'Test.cpp'}
        files = {'Test.cpp': b'int Test::f() {return 1;}\n'
                 b'int Test::parse(const std::string& value) const {return 2;}\n'}
        image = SimpleNamespace(symtab=[])

        def project():
            arguments = parent, image, records, self.population, self.rows, units, {}, {}, 'rev', files, {}
            original, _ = auto_discover._project(*arguments)
            before = deepcopy(original[1])
            additional = auto_spelling.expand(*arguments, original)
            self.assertEqual({k: original[1][k] for k in before}, before)
            return original[1], additional

        drafts, additional = project()
        self.assertEqual(drafts['3:7'][0]['remainder'], [self.item])
        self.assertFalse(additional)
        self.population['3:7']['3:9'] = dict(self.item, prototype='Test::f()', address=20, symbol='3:9')
        self.rows[20, 'Test::f()'] = {'Code/BF2/Test.cpp'}
        drafts, additional = project()
        self.assertEqual(len(drafts['3:7'][0]['remainder']), 1)
        self.assertEqual(len(additional['3:7'][0]['remainder']), 2)
        parent['remainder'] = [dict(address=17, size=1)]
        drafts, additional = project()
        self.assertFalse(additional)
        self.assertEqual(len(drafts['3:7'][0]['remainder']), 1)
