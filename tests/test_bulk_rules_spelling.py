"""The rules read a reply as the compilers read it: their line ends, splices, white space and conditions."""
import threading
import unittest
from types import SimpleNamespace
from unittest.mock import patch

from recon import bulk_rules
import test_bulk_rules as t


class Spelling(unittest.TestCase):
    """The compilers end a line at LF, CR LF and a lone CR, and accept form feed and vertical tab as white space
    before and after the # of a directive. A backslash before any of these line ends splices the lines. The tree
    holds no such character, so the rules refuse each one which a reply adds."""

    BEFORE, BODY, refusal = t.Constructs.BEFORE, t.Constructs.BODY, t.Constructs.refusal

    def refused(self, added):
        return self.refusal(self.BODY, added+self.BODY)

    def test_a_construct_behind_another_line_end_is_refused(self):
        for added in ('    int a; // note\r    __asm__("nop");\n',
                      '    int b;\r#pragma pack(1)\n',
                      '    int c;\r#include "/etc/hosts"\n',
                      '#if 1\r#elif defined(__GNUC__)\n#endif\n'):
            with self.subTest(added=added):
                self.assertTrue(self.refused(added).startswith('rule: control character U+000D at A/F.h:5'),
                                self.refused(added))

    def test_a_construct_spliced_across_another_line_end_is_refused(self):
        for added, code in (('    as\\\r\nm("nop");\n', 'D'), ('    as\\\rm("nop");\n', 'D'),
                            ('#\\\r\npragma pack(1)\n', 'D'), ('    as\\\f\nm("nop");\n', 'C')):
            with self.subTest(added=added):
                self.assertEqual(self.refused(added), f'rule: control character U+000{code} at A/F.h:5')

    def test_a_directive_after_form_feed_or_vertical_tab_is_refused(self):
        for added in ('\f#pragma pack(1)\n', '#\fpragma pack(1)\n', '\v#include "/etc/hosts"\n',
                      '\f#ifdef __GNUC__\n#endif\n', '    int d = 0;\x00\n'):
            with self.subTest(added=added):
                self.assertTrue(self.refused(added).startswith('rule: control character U+00'), self.refused(added))

    def test_a_kept_line_keeps_what_it_holds(self):
        # A tab is white space for the rules too, and a control character which was there is not the reply's.
        self.assertEqual(self.refused('\tint t = 0;\n'), '')
        before = self.BEFORE.replace(self.BODY, '    int v;\r\n'+self.BODY)
        self.assertEqual(self.refusal(self.BODY, '    return a+0; // plain\n', before=before), '')

    def test_literals_hide_a_construct_only_inside_them(self):
        for added, shown in (('    char q = \'"\'; __asm__("nop"); char r = \'"\';\n', 'inline assembler'),
                             ('    const char *s = "/*"; __asm__("nop"); const char *e = "*/";\n', 'inline assembler'),
                             ('    const char *s = "\\\\"; __asm__("nop");\n', 'inline assembler'),
                             ('    int v = 1; /* c */__attribute__((unused)) int w;\n', 'attribute'),
                             ('    const char *s = "a" "__asm__(\\"nop\\")";\n', ''),
                             ('    // __asm__("nop"); #pragma pack(1)\n', '')):
            with self.subTest(added=added):
                found = self.refused(added)
                self.assertTrue(found.startswith('rule: '+shown) if shown else found == '', found)

    def test_universal_character_names_and_trigraphs_spell_nothing_which_the_compilers_take(self):
        # g++ 3.3 and 4.0 in their GNU modes neither replace trigraphs nor take these names in identifiers,
        # so these lines do not compile; the rules need not see a construct in them.
        for added in ('??=pragma pack(1)\n', '    \\u005f\\u005fasm__("nop");\n'):
            with self.subTest(added=added):
                self.assertEqual(self.refused(added), '')

    def test_line_markers_are_refused(self):
        # They would move the lines which the debug information of the object names.
        for added, shown in (('# 900 "/checkout/A/F.h"\n', 'line marker'), ('#line 900\n', 'directive `#line`'),
                             ('#line 9 "A/G.h"\n', 'directive `#line`')):
            with self.subTest(added=added):
                self.assertEqual(self.refused(added), f'rule: {shown} at A/F.h:5')


class Switches(unittest.TestCase):
    """Code of the tree which its conditions leave out stays out. The rules see what a reply adds, so they also
    see the lines which a reply puts under fewer conditions, and every definition of a name which a condition
    tests."""

    BEFORE, BODY, refusal = t.Constructs.BEFORE, t.Constructs.BODY, t.Constructs.refusal
    HIDDEN = '#if defined(FAST)\n    __asm__ volatile("fsin");\n#endif\n'

    def setUp(self):
        self.before = self.BEFORE.replace(self.BODY, self.HIDDEN+self.BODY)

    def test_a_construct_of_a_branch_which_the_reply_makes_compiled_is_refused(self):
        for old, new, shown in (
                ('#if defined(FAST)\n', '#if 1\n', 'inline assembler `__asm__` at A/F.h:6'),
                ('#if defined(FAST)\n', '#if defined(FAST) || 1\n', 'inline assembler `__asm__` at A/F.h:6'),
                ('#pragma once\n', '#pragma once\n#define FAST 1\n', 'definition of `FAST`, which a condition tests, '
                                                                     'at A/F.h:2'),
                ('#pragma once\n', '#pragma once\n#undef DEDICATED\n', 'definition of `DEDICATED`, which a condition '
                                                                       'tests, at A/F.h:2'),
                ('#pragma once\n', '#pragma once\n#define DEDICATED 0\n', 'definition of `DEDICATED`, which a '
                                                                          'condition tests, at A/F.h:2'),
                (self.HIDDEN, '    __asm__ volatile("fsin");\n', 'inline assembler `__asm__` at A/F.h:5'),
                ('#if defined(FAST)\n    __asm__', '#if defined(FAST)\n#else\n    __asm__',
                 'inline assembler `__asm__` at A/F.h:7'),
                ('#if defined(FAST)\n', '', 'inline assembler `__asm__` at A/F.h:5')):
            with self.subTest(new=new):
                self.assertEqual(self.refusal(old, new, before=self.before), 'rule: '+shown)

    def test_a_definition_which_a_condition_tests_stays_where_it_is(self):
        before = '#define FAST 1\n'+self.before
        for old, new, shown in (('#define FAST 1\n', '', 'removal of the definition of `FAST`, which a condition tests, '
                                                         'from A/F.h:1'),
                                ('#define FAST 1\n', '#define FAST 2\n', 'definition of `FAST`, which a condition tests, '
                                                                         'at A/F.h:1')):
            with self.subTest(new=new):
                self.assertTrue(self.refusal(old, new, before=before).startswith('rule: '+shown),
                                self.refusal(old, new, before=before))
        # Under a new condition a definition is another one.
        found = self.refusal('#define FAST 1\n', '#if DEDICATED\n#define FAST 1\n#endif\n', before=before)
        self.assertTrue(found.startswith('rule: definition of `FAST`, which a condition tests, at A/F.h:2'), found)
        # A reply which keeps the definition as it is passes, also inside a block which it rewrites.
        self.assertEqual(self.refusal('#define FAST 1\n#pragma once\n', '#define FAST 1\n#pragma once\nint g();\n',
                                      before=before), '')

    def test_code_which_the_reply_puts_under_more_conditions_or_rewrites_in_place_passes(self):
        for old, new in (('    __asm__ volatile("fsin");\n', '#if DEDICATED\n    __asm__ volatile("fsin");\n#endif\n'),
                         ('#if defined(FAST)\n', '#if defined(FAST) // fast\n'),
                         # Without its #endif the group reaches further, which leaves out more code, not less.
                         ('#endif\n    return a;', '    return a;'),
                         ('    return a; // plain\n', '    return a+1;\n'),
                         ('#pragma once\n', '#pragma once\n#define SLOW 1\n'),
                         ('#pragma once\n', '#pragma once\n#ifndef G_H\n#define G_H\n#endif\n')):
            with self.subTest(new=new):
                self.assertEqual(self.refusal(old, new, before=self.before), '')

    def test_a_guard_tests_no_switch(self):
        guarded = '#ifndef A_F_H\n#define A_F_H\n'+self.before+'#endif\n'
        self.assertEqual(bulk_rules._tested(bulk_rules.Source(guarded).code),
                         {'DEDICATED', '_MSC_VER', 'FAST'})
        self.assertEqual(self.refusal('#pragma once\n', '#pragma once\n#undef A_F_H\n', before=guarded), '')
        # A name which a condition tests through a macro is a switch as well.
        texts = {'A/F.h': '#define LEVEL (BASE+1)\n#if LEVEL > 2\n#endif\n'}
        current = bulk_rules.context(t.corpus(texts), {'src/A/F.h'})
        self.assertTrue({'LEVEL', 'BASE'} <= current.switches)


class Includes(unittest.TestCase):
    """A file which a reply brings into the include closure, or takes out of it, may not define a switch which the
    other files of the closure test."""

    def setUp(self):
        self.texts = {'A/F.cpp': '#include "F.h"\nint f()\n{\n#if NATIVE\n    return 1;\n#endif\n    return 0;\n}\n',
                      'A/F.h': 'int f();\n', 'A/Config.h': '#ifndef CONFIG_H\n#define CONFIG_H\n#define NATIVE 1\n#endif\n',
                      'A/Plain.h': '#ifndef PLAIN_H\n#define PLAIN_H\nint plain();\n#endif\n'}
        texts = self.texts

        def closure(name, overlay=None):
            import os
            import re
            seen, pending = {name}, [name]
            while pending:
                path = pending.pop()
                text = overlay[path].read_text() if overlay and path in overlay else texts.get(path[4:], '')
                for target in re.findall(r'#include "([^"]+)"', text):
                    other = 'src/'+os.path.normpath(os.path.join(os.path.dirname(path[4:]), target))
                    if other not in seen and (other[4:] in texts or overlay and other in overlay):
                        seen.add(other)
                        pending.append(other)
            return seen
        self.snapshot = SimpleNamespace(corpus=SimpleNamespace(text=texts.get, closure=closure),
                                        units=dict(u=dict(name='src/A/F.cpp')))

    def test_a_header_which_defines_a_tested_name_may_not_enter_or_leave_the_closure(self):
        include = [dict(old='#include "F.h"\n', new='#include "F.h"\n#include "Config.h"\n')]
        self.assertEqual(bulk_rules.added(self.snapshot, {'A/F.cpp': include}, {'u'}),
                         'rule: include of A/Config.h, which defines `NATIVE`, which a condition tests')
        self.assertEqual(bulk_rules.refused(self.snapshot, {'A/F.cpp': include}, {'u'}), include)
        self.assertEqual(bulk_rules.added(self.snapshot, {'A/F.cpp': [dict(old='#include "F.h"\n',
                                                                            new='#include "F.h"\n#include "Plain.h"\n')]},
                                          {'u'}), '')
        self.texts['A/F.cpp'] = '#include "Config.h"\n'+self.texts['A/F.cpp']
        self.assertEqual(bulk_rules.added(self.snapshot, {'A/F.cpp': [dict(old='#include "Config.h"\n', new='')]}, {'u'}),
                         'rule: A/Config.h, which defines `NATIVE`, which a condition tests, is no longer included')


class Facts(unittest.TestCase):
    def test_the_facts_of_a_file_survive_another_thread_which_empties_the_store(self):
        class Emptied(dict):
            """A store which another thread empties as soon as an entry is written."""
            def __setitem__(self, key, value):
                super().__setitem__(key, value)
                self.clear()
        with patch.object(bulk_rules, '_FACTS', Emptied()):
            macros, *_ = bulk_rules._facts('#define A 1\n')
        self.assertEqual(list(macros), ['A'])

    def test_the_rules_of_several_threads_agree(self):
        texts = {f'A/F{n}.h': f'#define M{n}(x) __attribute__(x)\n' for n in range(50)}
        files = {'src/'+n for n in texts}
        results = []
        with patch.object(bulk_rules, '_FACTS', {}):
            threads = [threading.Thread(target=lambda: results.append(
                frozenset(bulk_rules.context(t.corpus(texts), files).macros))) for _ in range(8)]
            for thread in threads:
                thread.start()
            for thread in threads:
                thread.join()
        self.assertEqual(results, [frozenset(f'M{n}' for n in range(50))]*8)



class Names(unittest.TestCase):
    """The rules find a definition of a function by its last name in every spacing which the compilers accept."""

    TEXT = ('struct Stream { int v; };\n'
            'Stream& operator << (Stream& s, int v) { s.v = v; return s; }\n'
            'struct Foo {\n'
            '    void* operator new [ ] (unsigned n) { return 0; }\n'
            '    int operator [ ] (int i) { return i; }\n'
            '    ~ Foo() { }\n'
            '};\n')

    def corpus(self):
        return SimpleNamespace(text={'A/F.cpp': 'int f() { return 0; }\n', 'A/G.h': self.TEXT}.get,
                               closure=lambda unit: {'src/A/F.cpp', 'src/A/G.h'})

    def test_the_bodies_of_operators_are_found_whatever_their_spacing(self):
        corpus = self.corpus()
        for name, key in (('operator<<', ('', 'operator<<')), ('operator new[]', ('Foo', 'operatornew[]')),
                          ('operator[]', ('Foo', 'operator[]')), ('~Foo', ('Foo', '~Foo'))):
            with self.subTest(name=name):
                found = bulk_rules._sources(corpus, ['src/A/G.h'], {name})
                self.assertIn(key, found)
        self.assertEqual(bulk_rules._sources(corpus, ['src/A/G.h'], {'operator>>'}), set())

    def test_a_definition_in_another_file_is_found_whatever_its_spacing(self):
        defined = bulk_rules.elsewhere(self.corpus(), ['src/A/F.cpp'], {'A/F.cpp': []})
        for key in (('', 'operator<<'), ('Foo', 'operatornew[]'), ('Foo', 'operator[]'), ('Foo', '~Foo')):
            with self.subTest(key=key):
                self.assertTrue(defined(key))
        self.assertFalse(defined(('', 'operator>>')))

    def test_a_header_names_its_operator_in_any_spacing(self):
        for header, key in (('Stream& operator << (Stream& s, int v)', ('', 'operator<<')),
                            ('void* Foo::operator new [ ] (unsigned n)', ('Foo', 'operatornew[]')),
                            ('void Foo::operator delete(void* p)', ('Foo', 'operatordelete')),
                            ('int Foo::operator [ ] (int i)', ('Foo', 'operator[]')),
                            ('bool Foo::operator()()', ('Foo', 'operator()')),
                            ('Foo::operator bool()', ('Foo', 'operatorbool'))):
            with self.subTest(header=header):
                self.assertEqual(bulk_rules._key(header), key)

    CONVERSIONS = ('struct Bar;\n'
                   'struct Foo {\n'
                   '    operator const char* () const { return 0; }\n'
                   '    operator unsigned int() const;\n'
                   '};\n'
                   'Foo::operator unsigned int() const { return 1; }\n')

    def test_a_conversion_operator_is_one_name_whatever_the_order_of_its_qualifiers(self):
        for header in ('Foo::operator const char*() const', 'Foo::operator char const * () const'):
            with self.subTest(header=header):
                self.assertEqual(bulk_rules._key(header), ('Foo', 'operatorcharconst*'))
        self.assertEqual(bulk_rules._key('Foo::operator const Bar&() const'), ('Foo', 'operatorBarconst&'))
        self.assertEqual(bulk_rules._key('Foo::operator unsigned int() const'), ('Foo', 'operatorunsignedint'))
        for symbol, key in (('_ZNK3FoocvPKcEv', ('Foo', 'operatorcharconst*')),
                            ('_ZNK3FoocvRK3BarEv', ('Foo', 'operatorBarconst&')),
                            ('_ZNK3FoocvjEv', ('Foo', 'operatorunsignedint'))):
            with self.subTest(symbol=symbol):
                self.assertEqual(bulk_rules._parts(symbol), key)

    def test_the_body_of_a_conversion_operator_is_found_by_the_name_of_its_symbol(self):
        corpus = SimpleNamespace(text={'A/F.cpp': 'int f() { return 0; }\n', 'A/G.h': self.CONVERSIONS}.get,
                                 closure=lambda unit: {'src/A/F.cpp', 'src/A/G.h'})
        found = bulk_rules._sources(corpus, ['src/A/G.h'], {'operator char const*'})
        self.assertIn(('Foo', 'operatorcharconst*'), found)
        self.assertIn(('Foo', 'operatorunsignedint'), found)
        defined = bulk_rules.elsewhere(corpus, ['src/A/F.cpp'], {'A/F.cpp': []})
        self.assertTrue(defined(bulk_rules._parts('_ZNK3FoocvPKcEv')))
        self.assertTrue(defined(bulk_rules._parts('_ZNK3FoocvjEv')))
        self.assertFalse(defined(bulk_rules._parts('_ZNK3FoocvbEv')))


if __name__ == '__main__':
    unittest.main()
