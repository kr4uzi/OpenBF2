import os
from pathlib import Path
import re
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import bulk, bulk_context, bulk_rules, bulk_work, comparison
from recon.config import ReconError


def symbol(name, size=40, binding=1):
    return SimpleNamespace(name=name, kind=2, section=1, size=size, binding=binding, value=0)


class Image:
    """A program or object with a symbol table. Hashable like the one the reader returns."""
    def __init__(self, *symbols):
        self.symtab = list(symbols)


def change(old, new):
    return dict(old=old, new=new)


def corpus(texts):
    """A corpus whose units include every file of it, also the files which a reply writes."""
    return SimpleNamespace(text=texts.get, closure=lambda name, overlay=None: {'src/'+n for n in texts} | set(overlay or ()),
                           printed={})


class Changed(unittest.TestCase):
    def test_each_line_knows_the_line_it_was(self):
        text = 'a\nb\nc\n'
        self.assertEqual(bulk_rules.changed(text, [change('b\n', 'x\ny\n')]), ('a\nx\ny\nc\n', [0, None, None, 2, 3]))
        self.assertEqual(bulk_rules.changed(text, [change('b', 'x')])[1], [0, None, 2, 3])
        self.assertEqual(bulk_rules.changed(text, [change('b\n', '')])[1], [0, None, 3])
        self.assertEqual(bulk_rules.changed(text, [change('b', 'x'), change('nothing', 'y')])[0], 'a\nx\nc\n')
        self.assertEqual(bulk_rules.changed(None, [change('', 'new\n')]), ('new\n', [None, None]))
        self.assertEqual(bulk_rules.changed(None, [change('b', 'x')]), (None, []))

    def test_a_text_is_read_with_its_line_splices_joined(self):
        source = bulk_rules.Source('a\\\nb // c \\\nd\n\\\n\ne')
        self.assertEqual(source.raw, 'ab // c d\n\ne')
        self.assertEqual(source.rows(), ['a', 'b      ', ' ', '', '', 'e'])
        self.assertEqual([source.line(n) for n in (0, 1, 3, 9, 10, 11)], [0, 1, 1, 2, 4, 5])


class Constructs(unittest.TestCase):
    BEFORE = ('#pragma once\n#if DEDICATED && !defined(_MSC_VER)\nint f(int a)\n{\n'
              '    return a; // plain\n}\n#endif\n')
    BODY = '    return a; // plain\n'

    def refusal(self, old, new, name='A/F.h', before=BEFORE, others=None):
        texts = dict({'A/F.h': before}, **(others or {}))
        snapshot = SimpleNamespace(corpus=corpus(texts), units=dict(u=dict(name='src/A/F.cpp')))
        return bulk_rules.added(snapshot, {name: [change(old, new)]}, ['u'])

    def test_every_construct_which_the_rules_exclude_is_refused_where_it_is_added(self):
        for added, shown in (('    __asm__("nop");\n', 'inline assembler `__asm__`'),
                             ('    asm volatile("");\n', 'inline assembler `asm`'),
                             ('#pragma GCC optimize("O3")\n', '`#pragma`'),
                             ('#pragma pack(1)\n', '`#pragma`'),
                             ('    int x __attribute__((aligned(16)));\n', 'attribute `__attribute__`'),
                             ('    int x __attribute((aligned(16)));\n', 'attribute `__attribute`'),
                             ('    __declspec(noinline) int y;\n', 'attribute `__declspec`'),
                             ('    if (__builtin_expect(a, 0)) return 0;\n', 'built-in `__builtin_expect`'),
                             ('    return __sync_fetch_and_add(&a, 0);\n', 'built-in `__sync_fetch_and_add`'),
                             ('    return __atomic_load_n(&a, 0);\n', 'built-in `__atomic_load_n`'),
                             ('    return __GNUC__;\n', 'compiler check `__GNUC__`'),
                             ('#if defined(__GNUC__)\n#endif\n', 'compiler check `__GNUC__`'),
                             ('#ifdef _MSC_VER\n#endif\n', 'compiler check `_MSC_VER`'),
                             ('#if 1\n#elif __GNUC_MINOR__ > 3\n#endif\n', 'compiler check `__GNUC_MINOR__`'),
                             ('#ifndef __clang__\n#endif\n', 'compiler check `__clang__`'),
                             ('#if __cplusplus > 199711L\n#endif\n', 'compiler check `__cplusplus`'),
                             ('#ifdef __EXCEPTIONS\n#endif\n', 'compiler check `__EXCEPTIONS`'),
                             ('#ifdef __SSE__\n#endif\n', 'compiler check `__SSE__`'),
                             ('#if !defined(_MSC_VER)\n#endif\n', 'compiler check `_MSC_VER`'),
                             ('    typeof(a) b = a;\n', 'compiler extension `typeof`'),
                             ('    int *__restrict p = 0;\n', 'compiler extension `__restrict`'),
                             ('    return __alignof__(a);\n', 'compiler extension `__alignof__`'),
                             ('    static __thread int t;\n', 'compiler extension `__thread`'),
                             ('    return ({ int v = a; v; });\n', 'statement expression'),
                             ('#define GLUE(a, b) a##b\n', 'token pasting `##`'),
                             ('%:pragma pack(1)\n', 'digraph `%:`'),
                             ('    int v <% 1 %>;\n', 'digraph `%>`'),
                             ('    int __attri = 0;\n', 'reserved name `__attri`'),
                             ('#include_next <stdio.h>\n', 'directive `#include_next`'),
                             ('#include "/etc/hosts"\n', 'include of `/etc/hosts` outside the tree'),
                             ('#include </etc/hosts>\n', 'include of `/etc/hosts` outside the tree'),
                             ('#include "../../../../etc/hosts"\n', 'include of `../../../../etc/hosts` outside the tree'),
                             ('#include <../B.h>\n', 'include of `../B.h` outside the tree'),
                             ('#define WHERE "/etc/hosts"\n#include WHERE\n', 'include of a computed name'),
                             ('    int f() /* RECON: stub */;\n', 'a mark of the stage')):
            with self.subTest(added=added):
                found = self.refusal(self.BODY, added+self.BODY)
                self.assertTrue(found.startswith('rule: '+shown+' at A/F.h:'), found)

    def test_the_line_is_that_of_the_changed_file(self):
        self.assertEqual(self.refusal('{\n', '{\n    int x;\n    __asm__("nop");\n'),
                         'rule: inline assembler `__asm__` at A/F.h:6')

    def test_line_splices_are_joined_as_the_preprocessor_joins_them(self):
        for added, shown in (('    int x __attri\\\nbute__((noinline));\n', 'attribute `__attribute__` at A/F.h:5'),
                             ('#\\\npragma pack(1)\n', '`#pragma` at A/F.h:5'),
                             ('#if 1 && \\\n  defined(__GNUG__)\n#endif\n', 'compiler check `__GNUG__` at A/F.h:5'),
                             ('    // note \\\n    __asm__("nop");\n', '')):
            with self.subTest(added=added):
                found = self.refusal(self.BODY, added+self.BODY)
                self.assertEqual(found, 'rule: '+shown if shown else '')
        # A kept line which the reply joins to a directive counts as added.
        before = self.BEFORE.replace('int f(int a)', '#if 1\n  || defined(__GNUC__)\n#endif\nint f(int a)')
        self.assertTrue(self.refusal('#if 1\n', '#if 1 \\\n', before=before).startswith('rule: compiler check `__GNUC__`'))

    def test_near_misses_are_allowed(self):
        for added in ('    // asm and __attribute__ only in a comment, #pragma too\n',
                      '    const char *s = "__asm__ #pragma _MSC_VER %: ##";\n',
                      '    int plasma = 0, asmCount = 0, my_asm = 0, attribute__ = 0;\n',
                      '#if defined(_WIN32) || !DEDICATED\n#endif\n',
                      '#ifdef __linux__\n#elif defined(__APPLE__) || defined(_M_IX86)\n#endif\n',
                      '#if DEDICATED\n#endif\n',
                      '#if DEDICATED && !defined(_MSC_VER)\n#else\n#endif\n',
                      '#ifdef __cplusplus\nextern "C" {\n#endif\n',
                      '    __typeof__(a) b = a;\n',
                      '    log(__FILE__, __LINE__, __FUNCTION__);\n',
                      '#define TWICE(x) \\\n    ((x)+(x))\n',
                      '#include "B.h"\n#include <vector>\n#include "../A/F.h"\n'):
            with self.subTest(added=added):
                self.assertEqual(self.refusal(self.BODY, added+self.BODY), '')

    def test_what_was_there_before_is_not_the_reply_s(self):
        attribute = 'static int s_spare __attribute__((unused));\n'
        before = attribute+self.BEFORE
        # The changed line holds the construct as it was.
        self.assertEqual(self.refusal(attribute, attribute.replace('s_spare', 's_other'), before=before), '')
        self.assertEqual(self.refusal('#pragma once\n', '#pragma once\n#include "B.h"\n'), '')
        # A rewrite of the whole file keeps what it held.
        whole = before.replace('return a;', 'return a+1;')
        texts = corpus({'A/F.h': before})
        self.assertEqual(bulk_rules.added(SimpleNamespace(corpus=texts, units=dict(u=dict(name='src/A/F.h'))),
                                          {'A/F.h': [change(None, whole)]}, ['u']), '')
        # Other arguments are another construct.
        self.assertTrue(self.refusal(attribute, attribute.replace('unused', 'regparm(3)'), before=before)
                        .startswith('rule: attribute `__attribute__` at A/F.h:1'))
        # A construct which one block removes does not pay for one which another block adds.
        snapshot = SimpleNamespace(corpus=corpus({'A/F.h': before}), units=dict(u=dict(name='src/A/F.h')))
        moved = [change(attribute, 'static int s_spare;\n'), change('int f(int a)', 'int f(int a) __attribute__((unused))')]
        self.assertTrue(bulk_rules.added(snapshot, {'A/F.h': moved}, ['u']).startswith('rule: attribute'))
        # Code which the reply uncovers is added.
        hidden = '/*\n'+attribute+'*/\n'+self.BEFORE
        snapshot = SimpleNamespace(corpus=corpus({'A/F.h': hidden}), units=dict(u=dict(name='src/A/F.h')))
        self.assertEqual(bulk_rules.added(snapshot, {'A/F.h': [change('/*\n', ''), change('*/\n', '')]}, ['u']),
                         'rule: attribute `__attribute__` at A/F.h:1')
        # One more of the same construct is added.
        self.assertIn('compiler check `_MSC_VER` at A/F.h:3',
                      self.refusal('int f', '#if !defined(_MSC_VER)\n#endif\nint f'))

    def test_the_include_closure_of_the_units_lends_its_names_and_its_macros(self):
        header = ('#define Py_ATTRIBUTE(x) __attribute__(x)\n#define PyAPI(type) Py_ATTRIBUTE((visibility("default"))) type\n'
                  '#define PLAIN(x) (x)\n#define __cdecl\nint __cdecl g(int);\n')
        others = {'A/Base.h': header}
        for added, shown in (('    Py_ATTRIBUTE((noinline)) int y;\n',
                              'macro `Py_ATTRIBUTE` of a construct in A/Base.h at A/F.h:5'),
                             ('    PyAPI(int) y;\n', 'macro `PyAPI` of a construct in A/Base.h at A/F.h:5'),
                             ('    int __stdcall y;\n', 'reserved name `__stdcall` at A/F.h:5')):
            with self.subTest(added=added):
                self.assertEqual(self.refusal(self.BODY, added+self.BODY, others=others), 'rule: '+shown)
        self.assertEqual(self.refusal(self.BODY, '    int __cdecl y = PLAIN(1);\n'+self.BODY, others=others), '')
        # A macro which pastes fixed names, as the console objects do, and one which removes a comma.
        others['A/Base.h'] += ('#define CAT2(a, b) a##b\n#define CAT(a, b) CAT2(a, b)\n#define NAME CAT(object_, __LINE__)\n'
                               '#define LOG(format, ...) print(format, ##__VA_ARGS__)\n#define FIXED(x) x+prefix_##part\n')
        self.assertEqual(self.refusal(self.BODY, '    int NAME = LOG("%d", 1)+FIXED(2);\n'+self.BODY, others=others), '')
        # Pasted arguments can spell anything.
        for macro in ('CAT2', 'CAT'):
            with self.subTest(macro=macro):
                self.assertEqual(self.refusal(self.BODY, f'    {macro}(as, m)("nop");\n'+self.BODY, others=others),
                                 f'rule: macro `{macro}` which pastes its arguments in A/Base.h at A/F.h:5')

    def test_a_header_which_the_reply_includes_lends_its_macros(self):
        texts = {'A/F.cpp': '#include "F.h"\nint f()\n{\n    return 1;\n}\n', 'A/F.h': 'int f();\n',
                 'B/Port.h': '#define ATTR(x) __attribute__(x)\n'}

        def closure(name, overlay=None):
            seen, pending = {name}, [name]
            while pending:
                path = pending.pop()
                text = overlay[path].read_text() if overlay and path in overlay else texts.get(path[4:], '')
                for target in re.findall(r'#include "([^"]+)"', text):
                    other = 'src/'+os.path.normpath(os.path.join(os.path.dirname(path[4:]), target))
                    if other not in seen:
                        seen.add(other)
                        pending.append(other)
            return seen
        snapshot = SimpleNamespace(corpus=SimpleNamespace(text=texts.get, closure=closure),
                                   units=dict(u=dict(name='src/A/F.cpp')))
        reply = {'A/F.cpp': [change('int f()\n', '#include "../B/Port.h"\nATTR((noinline)) int f()\n')]}
        self.assertEqual(bulk_rules.added(snapshot, reply, ['u']),
                         'rule: macro `ATTR` of a construct in B/Port.h at A/F.cpp:3')

    def test_every_construct_of_the_function_route_is_refused_here_too(self):
        for added in ('__asm__("nop");', 'asm("nop");', 'int x __attribute__((unused));', 'int x __attribute_;',
                      '__declspec(noinline) int y;', '_Pragma("pack(1)")', '__pragma(pack(1))',
                      'return __builtin_trap();', 'return __GNUC__;', 'return __clang__;', 'return _MSC_VER;',
                      'int v <% 1 %>;', 'int a %: 1;', 'return x##y;'):
            with self.subTest(added=added):
                with self.assertRaises(ReconError):
                    comparison.style('{ '+added+' }')
                self.assertTrue(self.refusal(self.BODY, '    '+added+'\n'+self.BODY).startswith('rule: '))

    def test_a_new_header_may_have_its_guard(self):
        self.assertEqual(self.refusal('', '#pragma once\nint g();\n', name='A/G.h'), '')
        self.assertEqual(self.refusal('', '#ifndef A_G_H\n#define A_G_H\nint g();\n#endif\n', name='A/G.h'), '')
        self.assertTrue(self.refusal('', '#pragma pack(1)\n', name='A/G.h').startswith('rule: `#pragma` at A/G.h:1'))

    def test_changes_which_do_not_apply_are_left_to_the_trial(self):
        self.assertEqual(self.refusal('missing', '__asm__("nop");'), '')
        self.assertEqual(self.refusal('', '__asm__("nop");', name='../outside.h'), '')


ORIGINAL = Image(symbol('_ZN3Kit3getEv', 60), symbol('_ZN3Kit3putEi', 80), symbol('_ZN3Kit4tinyEv', 8),
                 symbol('_ZN3Kit3vecEv', 90), symbol('_Z4freei', 30), symbol('_ZN18_GLOBAL__N_A.cppab6helperEv', 50))


def table(rows):
    return {bulk_rules._normal(n): (size, weak, n) for n, size, weak in rows}


class Objects(unittest.TestCase):
    def findings(self, old, new):
        sizes = bulk_rules.originals(ORIGINAL)[0]
        return [rule for rule, _ in bulk_rules.object_findings(sizes, table(old), table(new), {})]

    def test_a_new_definition_must_be_a_function_of_the_original(self):
        base = [('_ZN3Kit3getEv', 50, False)]
        self.assertEqual(self.findings(base, base+[('_ZN3Kit6secretEv', 20, False)]), ['new'])
        self.assertEqual(self.findings(base, base+[('_ZN3Kit3putEi', 70, False)]), [])
        # An anonymous namespace has another name in every build.
        self.assertEqual(self.findings(base, base+[('_ZN19_GLOBAL__N_B.cppxyz6helperEv', 40, False)]), [])

    def test_a_definition_of_the_original_must_stay(self):
        base = [('_ZN3Kit3getEv', 50, False)]
        self.assertEqual(self.findings(base+[('_ZN3Kit3putEi', 70, False)], base), ['removed'])
        # A copy of an inline function, or a function the original does not have, may go.
        self.assertEqual(self.findings(base+[('_ZN3Kit3putEi', 70, True)], base), [])
        self.assertEqual(self.findings(base+[('_ZN3Kit6secretEv', 70, False)], base), [])

    def test_a_function_which_is_not_exact_is_not_cut_down_to_a_stub(self):
        self.assertEqual(self.findings([('_ZN3Kit3getEv', 50, False)], [('_ZN3Kit3getEv', 6, False)]), ['stub'])
        # A function which is that small in the original.
        self.assertEqual(self.findings([('_ZN3Kit4tinyEv', 30, False)], [('_ZN3Kit4tinyEv', 8, False)]), [])
        self.assertEqual(self.findings([('_ZN3Kit3getEv', 50, False)], [('_ZN3Kit3getEv', 30, False)]), [])

    def test_generated_functions_are_left_out(self):
        image = Image(symbol('_GLOBAL__I__ZN3Kit3getEv'), symbol('__tcf_0'), symbol('_ZN3Kit3getEv'),
                      symbol('_ZN3Kit3putEi', binding=2), SimpleNamespace(name='data', kind=1, section=1, size=4,
                                                                           binding=1, value=0))
        with patch.object(bulk_rules.ELF, 'read', return_value=image):
            self.assertEqual(bulk_rules.symbols(Path('unit.o')), {'_ZN3Kit3getEv': (40, False, '_ZN3Kit3getEv'),
                                                                  '_ZN3Kit3putEi': (40, True, '_ZN3Kit3putEi')})


KIT = '''#include "Kit.h"
int Kit::get()
{
    if (m) return m*2;
    return compute(m);
}

int Kit::put(int a)
{
    m = a;
    return a;
}

int Kit::spare()
{
    return m+compute(1);
}

Vec3 Kit::vec()
{
    return Vec3(m, compute(m), 1);
}
'''
BODY = '{\n    if (m) return m*2;\n    return compute(m);\n}\n'
PUT = 'int Kit::put(int a)\n{\n    m = a;\n    return a;\n}\n'


class Built(unittest.TestCase):
    """A unit of a build job which compiles for the first time."""
    def findings(self, rows, new, others=None):
        texts = dict({'A/Kit.cpp': KIT}, **(others or {}))
        store = corpus(texts)
        changes = {'A/Kit.cpp': rows}
        views = bulk_rules._views(store, changes)
        known = {key for old, _ in views.values() for _, _, key, *_ in old}
        known |= bulk_rules._sources(store, bulk_rules._closure(store, ['src/A/Kit.cpp'], changes), {'helper'})
        return [rule for rule, _ in bulk_rules.built_findings(bulk_rules.originals(ORIGINAL)[0], table(new), views,
                                                              known)]

    def test_a_function_which_the_reply_brings_in_must_be_one_of_the_original(self):
        rows = [change('int Kit::get()\n', 'static int helper(int v) { return v; }\nint Kit::get()\n')]
        base = [('_ZN3Kit3getEv', 50, False), ('_ZN3Kit5spareEv', 20, False)]
        self.assertEqual(self.findings(rows, base+[('_Z6helperi', 10, False)]), ['new'])
        # The function of the reference which the unit defined before is not the reply's, and a weak copy is none.
        self.assertEqual(self.findings([change('return m*2;', 'return m*3;')], base), [])
        self.assertEqual(self.findings(rows, base+[('_ZN3Kit6inlineEv', 10, True)]), [])
        self.assertEqual(self.findings(rows, base+[('_Z6helperi', 10, False)],
                                       others={'A/Help.h': 'int helper(int v)\n{\n    return v;\n}\n'}), [])

    def test_a_body_which_the_reply_cuts_down_is_a_stub(self):
        rows = [change(BODY, '{\n    return m;\n}\n')]
        self.assertEqual(self.findings(rows, [('_ZN3Kit3getEv', 6, False)]), ['stub'])
        # A small body which the reply leaves alone is not its doing.
        self.assertEqual(self.findings([change(PUT, PUT.replace('m = a;', 'm = a+1;'))], [('_ZN3Kit3getEv', 6, False)]),
                         [])


class Source(unittest.TestCase):
    def findings(self, rows, scores=None, text=KIT, original=ORIGINAL):
        self.assertNotEqual(bulk_rules.changed(text, rows)[0], text)
        views = bulk_rules._views(SimpleNamespace(text=lambda n: text if n == 'A/Kit.cpp' else None),
                                  {'A/Kit.cpp': rows})
        return [(rule, detail) for rule, detail in
                bulk_rules.source_findings(bulk_rules.originals(original), views, scores or {})]

    def rules(self, rows, **values):
        return [rule for rule, _ in self.findings(rows, **values)]

    def test_a_build_job_may_not_remove_a_definition_of_the_original(self):
        found = self.findings([change(PUT, '')])
        self.assertEqual(found, [('removed', 'the definition of Kit::put at A/Kit.cpp:8 is removed or put under a '
                                             'new condition')])
        # The original has no such function.
        self.assertEqual(self.findings([change('int Kit::spare()\n{\n    return m+compute(1);\n}\n', '')]), [])
        # A changed signature keeps the definition.
        self.assertEqual(self.findings([change('int Kit::put(int a)', 'int Kit::put(unsigned a)')]), [])
        # A second copy of a definition may go, and so may an overload which the original lacks.
        self.assertEqual(self.findings([change('// copy\n'+PUT, '')], text=KIT+'// copy\n'+PUT), [])
        alone = KIT.replace(PUT, '')+'// copy\n'+PUT
        self.assertEqual(self.rules([change('// copy\n'+PUT, '')], text=alone), ['removed'])
        overload = PUT.replace('int a', 'float a')
        self.assertEqual(self.findings([change(overload, '')], text=KIT+overload), [])
        both = Image(*ORIGINAL.symtab, symbol('_ZN3Kit3putEf', 80))
        self.assertEqual(self.rules([change(overload, '')], text=KIT+overload, original=both), ['removed'])
        # Variants of a constructor are one overload.
        built = Image(*ORIGINAL.symtab, symbol('_ZN3KitC1Ev'), symbol('_ZN3KitC2Ev'))
        extra = 'Kit::Kit(int a)\n{\n    m = a;\n}\n'
        made = KIT+'Kit::Kit()\n{\n    m = 0;\n}\n'+extra
        self.assertEqual(self.findings([change(extra, '')], text=made, original=built), [])
        self.assertEqual(self.rules([change(extra, ''), change('Kit::Kit()\n{\n    m = 0;\n}\n', '')],
                                    text=made, original=built), ['removed'])

    def test_a_definition_which_a_file_outside_the_change_keeps_may_go(self):
        header = 'struct Kit\n{\n    int put(int a) { m = a; return a; }\n    int m;\n};\n'
        texts = {'A/Kit.cpp': KIT, 'A/Kit.h': header}
        store = SimpleNamespace(text=texts.get, closure=lambda name: {'src/A/Kit.cpp', 'src/A/Kit.h'})
        rows = [change(PUT, '')]
        views = bulk_rules._views(store, {'A/Kit.cpp': rows})
        defined = bulk_rules.elsewhere(store, ['src/A/Kit.cpp'], {'A/Kit.cpp': rows})
        self.assertEqual(bulk_rules.source_findings(bulk_rules.originals(ORIGINAL), views, {}, defined), [])
        # Another class with a function of that name does not keep it.
        texts['A/Kit.h'] = header.replace('struct Kit', 'struct Box')
        defined = bulk_rules.elsewhere(store, ['src/A/Kit.cpp'], {'A/Kit.cpp': rows})
        self.assertEqual([r for r, _ in bulk_rules.source_findings(bulk_rules.originals(ORIGINAL), views, {}, defined)],
                         ['removed'])

    def test_a_body_inside_a_class_belongs_to_the_innermost_class(self):
        text = 'namespace n {\nstruct Kit : public Base<int> {\n    struct Part { int get() { return 1; } };\n' \
               '    int put(int a) { return a; }\n};\n}\nint free(int a) { return a; }\n'
        self.assertEqual([key for _, _, key, *_ in bulk_rules.bodies(text)],
                         [('Part', 'get'), ('Kit', 'put'), ('', 'free')])

    def test_a_definition_under_another_condition_is_removed(self):
        self.assertEqual(self.rules([change(PUT, '#if !DEDICATED\n'+PUT+'#endif\n')]), ['removed'])
        self.assertEqual(self.rules([change(PUT, '#if 0\n'+PUT+'#endif\n')]), ['removed'])
        # An alternative for this build.
        other = PUT.replace('m = a;', 'm = a+0;')
        self.assertEqual(self.findings([change(PUT, '#ifdef _WIN32\n'+PUT+'#else\n'+other+'#endif\n')]), [])
        guarded = KIT.replace(PUT, '#if DEDICATED\n'+PUT+'#endif\n')
        # A condition whose text changes is a new one, also around a kept definition.
        for old, new in (('#if DEDICATED\n', '#if 0\n'), ('#if DEDICATED\n', '#if !DEDICATED\n'),
                         ('#if DEDICATED\n', '#if DEDICATED || defined(_WIN32)\n'),
                         ('int Kit::put(int a)\n', '#else\nint Kit::put(int a)\n'),
                         ('#endif\n\nint Kit::spare()', '\nint Kit::spare()')):
            with self.subTest(new=new):
                self.assertEqual(self.rules([change(old, new)], text=guarded), ['removed'])
        moved = KIT.replace(PUT, '#if 0\n#endif\n'+PUT)
        self.assertEqual(self.rules([change('#if 0\n#endif\n'+PUT, '#if 0\n'+PUT+'#endif\n')], text=moved),
                         ['removed'])
        # The same group written again around a new body.
        self.assertEqual(self.findings([change('#if DEDICATED\n'+PUT+'#endif\n',
                                               '#if DEDICATED\n'+PUT.replace('m = a;', 'm = a+1;')+'#endif\n')],
                                       text=guarded), [])
        self.assertEqual(self.findings([change('    m = a;\n', '    m = a+1;\n')], text=guarded), [])

    def test_a_body_which_is_not_exact_is_not_emptied(self):
        found = self.findings([change(BODY, '{\n    return 0;\n}\n')])
        self.assertEqual(found, [('stub', 'the body of Kit::get at A/Kit.cpp:2 is emptied; keep its code')])
        for new in ('{\n    return (int)0;\n}\n', '{\n    return m;\n}\n', '{\n    {}\n    return 0;\n}\n',
                    '{\n    return this->m;\n}\n', '{\n}\n', 'int Kit::get() /* RECON: stub */\n{\n}\n'):
            with self.subTest(new=new):
                old = BODY if new.startswith('{') else 'int Kit::get()\n'+BODY
                self.assertEqual(self.rules([change(old, new)]), ['stub'])
        self.assertEqual(self.rules([change('    return Vec3(m, compute(m), 1);\n', '    return Vec3();\n')]), ['stub'])
        exact = {'u': [['_ZN3Kit3getEv', 1, 60, 'exact', 100]]}
        self.assertEqual(self.findings([change(BODY, '{\n    return 0;\n}\n')], exact), [])
        # A short body which does something is no stub, and neither is a function which is that small.
        self.assertEqual(self.findings([change(BODY, '{\n    return compute(m);\n}\n')]), [])
        tiny = KIT+'int Kit::tiny()\n{\n    return m*2+compute(m);\n}\n'
        self.assertEqual(self.findings([change('{\n    return m*2+compute(m);\n}\n', '{\n    return m;\n}\n')],
                                       text=tiny), [])


class Judge(unittest.TestCase):
    def setUp(self):
        texts = {'A/Kit.cpp': KIT}
        self.corpus = corpus(texts)
        old = [['_ZN3Kit3getEv', 1, 60, 'different', 50], ['_ZN3Kit3putEi', 2, 80, 'different', 80]]
        self.snapshot = SimpleNamespace(corpus=self.corpus, scores=dict(u=old), units=dict(u=dict(name='src/A/Kit.cpp')),
                                        builds=dict(u=dict(status='ok', folder=Path('before'))))
        self.planner = SimpleNamespace(snapshot=self.snapshot, image=ORIGINAL)
        self.job = dict(kind='match', unit='u', functions=[(1, '_ZN3Kit3getEv', 1, 60, 50, 's')])

    def judge(self, changes, new, objects, job=None):
        trial = (dict(u={}), dict(u=dict(status='ok', folder=Path('after'))), dict(u=new))
        area = Path(self.enterContext(tempfile.TemporaryDirectory()))
        with patch.object(bulk, 'trial', return_value=trial) as tried, \
                patch.object(bulk_rules.ELF, 'read', side_effect=lambda path: objects[path.parent.name]), \
                patch.object(bulk_work, '_tried', return_value={}):
            good, detail, *_ = bulk_work.judge(self.planner, job or self.job, changes, area)
            return (good, detail), tried.called

    def test_a_construct_is_refused_before_the_compilation(self):
        (good, detail), compiled = self.judge({'A/Kit.cpp': [change('    m = a;\n', '    __asm__("");\n')]}, [], {})
        self.assertEqual((good, compiled), (False, False))
        self.assertEqual(detail, 'rule: inline assembler `__asm__` at A/Kit.cpp:10')

    def test_the_objects_are_judged_before_the_scores(self):
        before = Image(symbol('_ZN3Kit3getEv', 60), symbol('_ZN3Kit3putEi', 80))
        after = Image(symbol('_ZN3Kit3getEv', 60), symbol('_ZN3Kit3putEi', 80), symbol('_ZN3Kit5extraEv', 20))
        better = [['_ZN3Kit3getEv', 1, 60, 'different', 90], ['_ZN3Kit3putEi', 2, 80, 'different', 80]]
        changes = {'A/Kit.cpp': [change('int Kit::spare()', 'int Kit::extra() { return 1; }\nint Kit::spare()')]}
        (good, detail), _ = self.judge(changes, better, dict(before=before, after=after))
        self.assertFalse(good)
        self.assertEqual(detail, 'rule: Kit::extra (_ZN3Kit5extraEv) at A/Kit.cpp:14 is no function of the original')
        (good, _), _ = self.judge(changes, better, dict(before=before, after=before))
        self.assertTrue(good)

    def test_a_stub_is_refused_however_it_is_marked(self):
        objects = dict(before=Image(symbol('_ZN3Kit3getEv', 60), symbol('_ZN3Kit3putEi', 80)),
                       after=Image(symbol('_ZN3Kit3getEv', 5), symbol('_ZN3Kit3putEi', 80)))
        scored = [['_ZN3Kit3getEv', 1, 60, 'different', 60], ['_ZN3Kit3putEi', 2, 80, 'different', 80]]
        (good, detail), _ = self.judge({'A/Kit.cpp': [change(BODY, '{\n}\n')]}, list(scored), objects)
        self.assertEqual((good, detail), (False, 'rule: Kit::get (_ZN3Kit3getEv) at A/Kit.cpp:2 is cut down to 5 bytes '
                                                 'from 60, the original has 60; keep its code'))
        marked = {'A/Kit.cpp': [change('int Kit::get()\n'+BODY, 'int Kit::get() /* RECON: stub */\n{\n}\n')]}
        (good, detail), compiled = self.judge(marked, list(scored), objects)
        self.assertEqual((good, detail, compiled), (False, 'rule: a mark of the stage at A/Kit.cpp:2; a stub of the '
                                                           'context step is written, moved or changed at A/Kit.cpp:2', False))
        # Every other mark of the stage is refused by the rules.
        marked = {'A/Kit.cpp': [change('int Kit::get()\n'+BODY, 'int Kit::get() /* RECON: different 33:1 */\n{\n}\n')]}
        (good, detail), compiled = self.judge(marked, list(scored), objects)
        self.assertEqual((good, detail, compiled), (False, 'rule: a mark of the stage at A/Kit.cpp:2', False))

    def test_a_build_job_is_judged_on_its_source_and_on_its_first_object(self):
        self.snapshot.builds = dict(u=dict(status='failed', errors=''))
        job = dict(kind='build', units=['u'], error='e')
        objects = dict(after=Image(symbol('_ZN3Kit3getEv', 40), symbol('_ZN3Kit3putEi', 80)))
        (good, detail), _ = self.judge({'A/Kit.cpp': [change(PUT, '')]}, [], objects, job)
        self.assertEqual((good, detail), (False, 'rule: the definition of Kit::put at A/Kit.cpp:8 is removed or put '
                                                 'under a new condition'))
        helper = {'A/Kit.cpp': [change('int Kit::get()\n', 'static int compute(int v) { return v; }\nint Kit::get()\n')]}
        objects['after'] = Image(*objects['after'].symtab, symbol('_Z7computei', 10, binding=0))
        (good, detail), _ = self.judge(helper, [], objects, job)
        self.assertEqual((good, detail), (False, 'rule: compute (_Z7computei) at A/Kit.cpp:2 is no function of the '
                                                 'original'))
        emptied = {'A/Kit.cpp': [change(BODY, '{\n    return m;\n}\n')]}
        objects['after'] = Image(symbol('_ZN3Kit3getEv', 6), symbol('_ZN3Kit3putEi', 80))
        (good, detail), _ = self.judge(emptied, [], objects, job)
        self.assertEqual((good, detail[:5]), (False, 'rule:'))
        self.assertIn('Kit::get (_ZN3Kit3getEv) at A/Kit.cpp:2 is cut down to 6 bytes, the original has 60', detail)
        (good, detail), _ = self.judge({'A/Kit.cpp': [change('return m*2;', 'return m*3;')]}, [],
                                       dict(after=Image(symbol('_ZN3Kit3getEv', 40))), job)
        self.assertEqual((good, detail), (True, '1 of 1 files progressed. '))


class Stubs(unittest.TestCase):
    """A stub of the context step carries a mark of the stage. The step writes it and a reply leaves it alone."""
    STUB = bulk_context.stub(1, 2, '33:1')

    judge = Judge.judge

    def setUp(self):
        Judge.setUp(self)
        self.text = bulk_context.insert(KIT, {1: self.STUB})
        self.assertIn('\n'+self.STUB+'\nint Kit::put(int a)\n', self.text)
        self.corpus.text = {'A/Kit.cpp': self.text}.get
        self.objects = dict(before=Image(symbol('_ZN3Kit3getEv', 60), symbol('_ZN3Kit3putEi', 80),
                                         symbol('_Z6stub_1Pi', 90, binding=0)))
        self.objects['after'] = self.objects['before']
        self.scored = [['_ZN3Kit3getEv', 1, 60, 'different', 60], ['_ZN3Kit3putEi', 2, 80, 'different', 80]]

    def refusal(self, *rows):
        return bulk_rules.added(self.snapshot, {'A/Kit.cpp': list(rows)}, ['u'])

    def test_a_reply_which_holds_a_stub_unchanged_or_leaves_it_where_it_is_passes(self):
        around = self.STUB+'\nint Kit::put(int a)\n{\n    m = a;\n'
        for rows in ([change(around, around.replace('m = a;', 'm = a+1;'))],
                     [change('    m = a;\n', '    m = a+1;\n')],
                     [change('    return compute(m);\n}\n\n'+self.STUB, '    return compute(m+1);\n}\n\n'+self.STUB)]):
            with self.subTest(rows=rows):
                self.assertEqual(self.refusal(*rows), '')
                for job in (self.job, dict(kind='build', units=['u'], error='e')):
                    if job['kind'] == 'build':
                        self.snapshot.builds = dict(u=dict(status='failed', errors=''))
                    (good, detail), compiled = self.judge({'A/Kit.cpp': rows}, list(self.scored), self.objects, job)
                    self.assertTrue(compiled)
                    self.assertNotIn('rule', detail)
                    self.assertNotIn('stub', detail)
                self.snapshot.builds = dict(u=dict(status='ok', folder=Path('before')))

    def test_a_reply_which_writes_or_moves_a_stub_is_refused(self):
        moved = [change(self.STUB+'\n', ''), change('    m = a;\n', '    m = a;\n'+self.STUB+'\n')]
        copied = [change('    m = a;\n', '    m = a;\n'+self.STUB.replace('stub_1', 'stub_2')+'\n')]
        for rows, line in ((moved, 10), (copied, 11)):
            with self.subTest(rows=rows):
                refusal = (f'rule: a mark of the stage at A/Kit.cpp:{line}; a stub of the context step is written, '
                           f'moved or changed at A/Kit.cpp:{line}')
                self.assertEqual(self.refusal(*rows), refusal)
                (good, detail), compiled = self.judge({'A/Kit.cpp': rows}, list(self.scored), self.objects)
                self.assertEqual((good, detail, compiled), (False, refusal, False))

    def test_the_stubs_of_the_context_step_reach_the_gate_without_the_rules_for_replies(self):
        # Judged as a reply, the step's own edit would be refused for its mark.
        rows = [change(KIT, self.text)]
        self.snapshot.corpus.text = {'A/Kit.cpp': KIT}.get
        self.assertEqual(self.refusal(*rows), 'rule: a mark of the stage at A/Kit.cpp:7; a stub of the context step is '
                                              'written, moved or changed at A/Kit.cpp:7')
        import test_bulk_context
        step = test_bulk_context.Step('test_the_gate_gets_one_marked_stub_for_the_open_function')
        step.setUp()
        self.addCleanup(step.doCleanups)
        with patch.object(bulk_context, 'log'), \
                patch.object(bulk_rules, 'added', side_effect=AssertionError('judged as a reply')), \
                patch.object(bulk_rules, 'structure', side_effect=AssertionError('judged as a reply')), \
                patch.object(bulk_work, 'judge', side_effect=AssertionError('judged as a reply')):
            count, _, (item,) = step.step()
        self.assertEqual((count, item['id']), (1, 'context:a.cpp'))
        self.assertIn('/* RECON: stub 9:2 */', step.offered(item))


if __name__ == '__main__':
    unittest.main()
