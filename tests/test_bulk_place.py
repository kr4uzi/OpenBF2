"""Claims of units: holes and their classes, signature repairs, placeholders and their place, the guards, the gate,
the bounded step, the marks and the removal of placeholders."""
from concurrent.futures import ProcessPoolExecutor
from contextlib import nullcontext
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import Unusable
from recon import bulk, bulk_context, bulk_place, bulk_rows, bulk_work, judge_hosts
from recon.bulk_place import MARK, DECLARATION
from recon.config import ReconError
from recon.util import digest
import local_judges


HEADER = """namespace dice {
namespace hfe {
class Kit : public Base
{
public:
    enum State { ON, OFF };
    Kit();
    virtual ~Kit();
    int count(int n, const char* s = 0) const;
    State state();
    int total() const;
    void shown() { }
    static void loud(int n);
};
void loose(int);
}
}
"""
MAIN = """#include "kit.h"

namespace dice {
namespace hfe {
int Kit::count(int n, const char* s) const
{
    return n;
}
}
}
"""
C_HEADER = """typedef struct GP GP;
int gpThing(GP* c, int);
"""
PROTOTYPES = {
    '_ZNK4dice3hfe3Kit5countEiPKc': 'dice::hfe::Kit::count(int, char const*) const',
    '_ZN4dice3hfe3Kit5countEiPKc': 'dice::hfe::Kit::count(int, char const*)',
    '_ZNK4dice3hfe3Kit5countElPKc': 'dice::hfe::Kit::count(long, char const*) const',
    '_ZNK4dice3hfe3Kit5countEi': 'dice::hfe::Kit::count(int) const',
    '_ZN4dice3hfe3Kit5stateEv': 'dice::hfe::Kit::state()',
    '_ZNK4dice3hfe3Kit5totalEv': 'dice::hfe::Kit::total() const',
    '_ZNK4dice3hfe3Kit4sizeEv': 'dice::hfe::Kit::size() const',
    '_ZN4dice3hfe3Kit5shownEv': 'dice::hfe::Kit::shown()',
    '_ZN4dice3hfe3KitC1Ev': 'dice::hfe::Kit::Kit()',
    '_ZN4dice3hfe3KitC2Ev': 'dice::hfe::Kit::Kit()',
    '_ZN4dice3hfe3KitC1El': 'dice::hfe::Kit::Kit(long)',
    '_ZN4dice3hfe3KitC2El': 'dice::hfe::Kit::Kit(long)',
    '_ZN4dice3hfe3KitD0Ev': 'dice::hfe::Kit::~Kit()',
    '_ZN4dice3hfe3KitD1Ev': 'dice::hfe::Kit::~Kit()',
    '_ZN4dice3hfe3KitD2Ev': 'dice::hfe::Kit::~Kit()',
    '_ZN4dice3hfe5looseEi': 'dice::hfe::loose(int)',
    '_ZN4dice3hfe4lostEPKc': 'dice::hfe::lost(char const*)',
    '_ZN4dice3hfe3Kit4loudEi': 'dice::hfe::Kit::loud(int)',
}


def name(mangled):
    return bulk_place.Name(mangled, PROTOTYPES.get(mangled, mangled))


class Corpus:
    def __init__(self, texts, closures=None, root=None):
        self.texts, self.closures, self.root = dict(texts), closures or {}, root
        self.config = SimpleNamespace(root=root)

    def text(self, name):
        return self.texts.get(name)

    def closure(self, name):
        return {'src/'+n for n in self.closures.get(name, [name.removeprefix('src/'), 'kit.h'])}


def texts(**files):
    files = {k.replace('_', '.'): v for k, v in files.items()}
    return bulk_place.Texts(Corpus(files))


UNIT = dict(name='src/kit.cpp', record='9:1', origin='reference', set='cpp', path='Kit.cpp')
FILES = ['kit.cpp', 'kit.h']


def moved(old, new):
    """Whether a line of the old text is not the same line of the new one, but for added text on it. The stub at
    the end of a file moves down by the placeholders in front of it."""
    rows, wanted = old.split('\n'), new.split('\n')
    for n, row in enumerate(rows):
        if n >= len(wanted):
            return True
        stub = row.startswith('static int stub_end(int*) /* RECON: stub') and n == len(rows)-2
        if not stub and row.strip() and row.strip() not in wanted[n]:
            return True
    return False


def applied(t, fill):
    changes = bulk_place.compose(t, [fill])
    return {f: bulk.apply(t.text(f), rows)[0] for f, rows in changes.items()}


class Names(unittest.TestCase):
    def test_a_name_gives_its_scope_its_function_its_const_and_its_parameters(self):
        hole = name('_ZNK4dice3hfe3Kit5countEiPKc')
        self.assertEqual((hole.scope, hole.method, hole.const, hole.special, hole.parameters, hole.why),
                         (('dice', 'hfe', 'Kit'), 'count', True, '', ['int', 'char const*'], ''))
        self.assertEqual(hole.stem, 'dice::hfe::Kit::count')

    def test_both_constructors_and_all_destructors_are_one_function(self):
        self.assertEqual(name('_ZN4dice3hfe3KitC1Ev').key, name('_ZN4dice3hfe3KitC2Ev').key)
        self.assertEqual(len({name(f'_ZN4dice3hfe3KitD{n}Ev').key for n in range(3)}), 1)
        self.assertEqual(name('_ZN4dice3hfe3KitD1Ev').method, '~Kit')

    def test_names_which_the_step_does_not_write(self):
        for mangled in ('_ZNSt6vectorIiE9push_backERKi', '_ZN12_GLOBAL__N_13fooEv', '_ZThn4_N4dice3hfe3Kit1fEv',
                        '_GLOBAL__I_main', '_ZN4dice3hfe3KitplERKS1_'):
            self.assertTrue(name(mangled).why, mangled)
        self.assertEqual(name('gpThing').c, True)

    def test_parameters_of_a_plain_form(self):
        self.assertEqual(bulk_place.plain('const char* s = 0'), ('const char*', ' s = 0'))
        self.assertEqual(bulk_place.plain('unsigned int'), ('unsigned int', ''))
        self.assertEqual(bulk_place.plain('io::PResult r'), ('io::PResult', ' r'))
        self.assertIsNone(bulk_place.plain('void (*f)(int)'))
        self.assertIsNone(bulk_place.plain('int a[4]'))


class Holes(unittest.TestCase):
    def test_the_run_of_each_side(self):
        self.assertEqual(bulk_place.holes('after', [2, 3], 6), [0, 1])
        self.assertEqual(bulk_place.holes('before', [1, 2], 5), [3, 4])
        self.assertEqual(bulk_place.holes('inside', [1, 4], 6), [2, 3])
        self.assertEqual(bulk_place.run('inside', [1, 4], 6), (1, 4))
        self.assertEqual(bulk_place.holes('after', [], 3), [])


def census(globals_=None, weak=None, held=None, called=None, index=None, closures=None, profile=None, builds=None,
           functions=None, classes=(('dice', 'hfe', 'Kit'),), strays=None):
    """A census of two units a (kit.cpp) and b (other.cpp) without objects."""
    result = object.__new__(bulk_place.Census)
    units = dict(a=dict(UNIT), b=dict(UNIT, name='src/other.cpp', record='9:2'))
    corpus = Corpus({}, closures or {})
    corpus.profile = dict(units=profile or {'1': dict(source='kit.cpp'), '2': dict(source='other.cpp')})
    result.snapshot = SimpleNamespace(units=units, corpus=corpus, builds=builds or {
        'reference:1': dict(status='ok'), 'reference:2': dict(status='ok')})
    result.original = SimpleNamespace(name=name, functions=functions or dict.fromkeys(PROTOTYPES), classes=set(classes))
    result.objects = SimpleNamespace(globals=globals_ or {}, weak=weak or {}, held=held or {}, called=called or {},
                                     functions={k: set(v) for k, v in (globals_ or {}).items()})
    result.free = {}
    for n in result.original.functions:
        if n not in result.objects.held:
            result.free.setdefault(bulk_place.stem(n), []).append(n)
    result.lacked = {}
    for key, names in result.objects.globals.items():
        for n in names:
            if n not in result.original.functions:
                result.lacked.setdefault(bulk_place.stem(n), {}).setdefault(key, []).append(n)
    result.index = index or {}
    result.strays = strays or {}
    return result


class Kinds(unittest.TestCase):
    def test_each_class_of_hole(self):
        hole = '_ZN4dice3hfe3Kit5stateEv'
        self.assertEqual(census().kind('a', '_ZThn4_N4dice3hfe3Kit1fEv')[0], 'work')
        self.assertEqual(census(weak=dict(a={hole})).kind('a', hole), ('work', 'inline here'))
        self.assertEqual(census(globals_=dict(b={hole: 2}), held={hole: {'b'}}).kind('a', hole),
                         ('work', 'defined by another unit'))
        self.assertEqual(census(called={hole: {'b'}}).kind('a', hole),
                         ('placeholder', 'declared and called, defined nowhere'))
        self.assertEqual(census().kind('a', hole), ('placeholder', 'absent'))

    def test_a_definition_under_another_signature_is_repaired_only_with_one_free_name(self):
        wrong = '_ZN4dice3hfe3Kit5countEiPKc'
        functions = dict.fromkeys(n for n in PROTOTYPES if '5count' not in n or n.endswith('5countEiPKc'))
        del functions[wrong]
        found = census(globals_=dict(a={wrong: 2}), functions=functions)
        self.assertEqual(found.kind('a', '_ZNK4dice3hfe3Kit5countEiPKc'), ('signature', wrong))
        self.assertEqual(found.kind('b', '_ZNK4dice3hfe3Kit5countEiPKc'), ('work', 'signature in another unit'))
        # Three original functions of the name are free.
        functions['_ZNK4dice3hfe3Kit5countElPKc'] = functions['_ZNK4dice3hfe3Kit5countEi'] = None
        found = census(globals_=dict(a={wrong: 2}), functions=functions)
        self.assertEqual(found.kind('a', '_ZNK4dice3hfe3Kit5countEiPKc'), ('work', 'signature with several free names'))

    def test_a_function_which_a_reference_source_defines_needs_other_work(self):
        hole = '_ZN4dice3hfe3Kit5stateEv'
        index = {('Kit', 'state'): {'other.cpp': 1}}
        self.assertEqual(census(index=index).kind('a', hole), ('work', 'a source of another unit defines it'))
        self.assertEqual(census(index=index, builds={'reference:1': dict(status='ok')}).kind('a', hole),
                         ('work', 'a source of a unit which does not compile defines it'))
        self.assertEqual(census(index={('Kit', 'state'): {'loose.cpp': 1}}).kind('a', hole),
                         ('work', 'a reference source which no unit lists defines it'))
        self.assertEqual(census(index={('Kit', 'state'): {'kit.cpp': 1}}).kind('a', hole),
                         ('work', 'its own source defines it under a condition'))

    def test_a_source_which_the_join_step_placed_is_a_source_of_the_unit_of_its_record(self):
        hole, index = '_ZN4dice3hfe3Kit5stateEv', {('Kit', 'state'): {'Lib/Free.cpp': 1}}
        self.assertEqual(census(index=index).kind('a', hole), ('work', 'a reference source which no unit lists defines it'))
        builds = {f'reference:{n}': dict(status='ok') for n in '123'}
        for row in (dict(kind='B', sources=[dict(source='Lib/Free.cpp', place='main', address=1)]),
                    dict(kind='C', main='Lib/Made.cpp', sources=[dict(source='Lib/Free.cpp', place='after', address=1)])):
            with self.subTest(kind=row['kind']):
                found = census(index=index, builds=builds)
                found.snapshot.corpus.joined = {'3': row}
                self.assertEqual(found.kind('a', hole), ('work', 'a source of another unit defines it'))
                del builds['reference:3']
                self.assertEqual(found.kind('a', hole), ('work', 'a source of a unit which does not compile defines it'))
                builds['reference:3'] = dict(status='ok')
        found = census(index=index, builds=builds)
        found.snapshot.corpus.joined = {'2': dict(kind='A', sources=[dict(source='Lib/Free.cpp', place='after', address=1)])}
        self.assertEqual(found.kind('a', hole), ('work', 'a source of another unit defines it'))

    def test_a_function_of_a_namespace_is_found_without_the_name_of_its_namespace(self):
        unlisted = ('work', 'a reference source which no unit lists defines it')
        for key in (('', 'loose'), ('hfe', 'loose')):
            self.assertEqual(census(index={key: {'loose.cpp': 1}}).kind('a', '_ZN4dice3hfe5looseEi'), unlisted)
        # A member outside of its class is always written with the name of the class.
        member = '_ZN4dice3hfe3Kit5stateEv'
        self.assertEqual(census(index={('', 'state'): {'loose.cpp': 1}}).kind('a', member), ('placeholder', 'absent'))
        # A scope which the original does not show to be a class can be a namespace.
        self.assertEqual(census(index={('', 'state'): {'loose.cpp': 1}}, classes=()).kind('a', member), unlisted)

    def test_a_scope_which_holds_functions_under_names_the_original_lacks(self):
        found = census(strays=dict(a={('dice', 'hfe', 'Kit')}))
        self.assertEqual(found.kind('a', '_ZN4dice3hfe3Kit5stateEv'),
                         ('work', 'its class or namespace holds functions under names the original lacks'))
        self.assertEqual(found.kind('a', '_ZN4dice3hfe5looseEi'), ('placeholder', 'absent'))
        self.assertEqual(found.kind('b', '_ZN4dice3hfe3Kit5stateEv'), ('placeholder', 'absent'))

    def test_the_scopes_of_the_names_which_the_original_lacks(self):
        objects = SimpleNamespace(images={}, held={}, globals=dict(a={
            '_ZN4dice3hfe3Kit6updateEv': 2, '_ZN4dice3hfe3Kit5countEi': 2, 'helper': 2, '_ZN4dice3hfe3Kit4dataE': 1,
            '_ZN4dice3hfe4PartC1Ev': 2}))
        original = SimpleNamespace(functions=dict.fromkeys(PROTOTYPES),
                                   stems={bulk_place.stem(n) for n in PROTOTYPES}-{None})
        found = bulk_place.Census(SimpleNamespace(), original, objects)
        # count is an original function under another signature, data no function, Part::Part a constructor.
        self.assertEqual(dict(found.strays), {'a': {('dice', 'hfe', 'Kit'), ()}})

    def test_classes_which_the_original_shows(self):
        self.assertEqual(bulk_place.known_classes([
            '_ZTVN4dice3hfe3KitE', '_ZN4dice3hfe4PartC1Ev', '_ZNK4dice3hfe4Cell4sizeEv', '_ZN4dice3hfe5looseEi',
            '_ZTI3Top', '_ZTIi', 'gpThing']), {('dice', 'hfe', 'Kit'), ('dice', 'hfe', 'Part'), ('dice', 'hfe', 'Cell'),
                                               ('Top',)})


class Reference(unittest.TestCase):
    def test_definitions_are_indexed_by_the_name_in_front_of_their_parameters(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        (root/'ref/Code/BF2/Game').mkdir(parents=True)
        (root/'ref/Code/BF2/Game/Leaves.cpp').write_text(
            'namespace dice {\nObstacleTemplate::ObstacleTemplate() : m_unknown17C(5.0f), m_b(Vec3(1, 2)) {}\n'
            'Kit::~Kit()\n{\n}\nvoid fullInvert(const Mat4& s, Mat4& d)\n{\n}\n'
            'int Kit::count(int n, const char* s = Kit::none()) const\n{\n    return 0;\n}\n}\n')
        config = SimpleNamespace(root=root, data=dict(reference=dict(commit='c')))
        with patch.object(bulk, 'folder', side_effect=lambda config, name='': root/'state'/name):
            index = bulk_place.defined_sources(config)
            self.assertEqual(bulk_place.defined_sources(config), index)
        found = {'Game/Leaves.cpp': 1}
        self.assertEqual(index, {('ObstacleTemplate', 'ObstacleTemplate'): found, ('Kit', '~Kit'): found,
                                 ('', 'fullInvert'): found, ('Kit', 'count'): found})
        self.assertEqual(bulk_place._head('Kit::Kit(int n) : Base(n)'), 'Kit::Kit(int n) ')
        self.assertEqual(bulk_place._head('std::string Kit::name(int n = Kit::none) const'),
                         'std::string Kit::name(int n = Kit::none) const')


class Signatures(unittest.TestCase):
    def repair(self, header=HEADER, main=MAIN, hole='_ZNK4dice3hfe3Kit5countEiPKc', lacking='_ZN4dice3hfe3Kit5countEiPKc',
               callers=()):
        t = texts(kit_h=header, kit_cpp=main)
        return t, bulk_place.signature(t, FILES, [name(hole)], lacking, callers)

    def test_const_is_added_to_the_declaration_and_the_definition(self):
        header = HEADER.replace('int count(int n, const char* s = 0) const;', 'int count(int n, const char* s = 0);')
        t, fill = self.repair(header, MAIN.replace(' const\n{', '\n{'))
        self.assertEqual((fill.why, fill.form), ('', 'const'))
        result = applied(t, fill)
        self.assertIn('int count(int n, const char* s = 0) const;', result['kit.h'])
        self.assertIn('int Kit::count(int n, const char* s) const\n{', result['kit.cpp'])

    def test_const_is_removed(self):
        t, fill = self.repair(hole='_ZN4dice3hfe3Kit5countEiPKc', lacking='_ZNK4dice3hfe3Kit5countEiPKc')
        self.assertEqual(fill.form, 'const')
        result = applied(t, fill)
        self.assertIn('int count(int n, const char* s = 0);', result['kit.h'])
        self.assertIn('int Kit::count(int n, const char* s)\n{', result['kit.cpp'])

    def test_const_on_a_line_of_its_own_is_removed_without_its_line_break(self):
        header = HEADER.replace('int count(int n, const char* s = 0) const;', 'int count(int n, const char* s = 0)\n        const;')
        main = MAIN.replace(') const\n{', ')\n    const\n{')
        t, fill = self.repair(header, main, hole='_ZN4dice3hfe3Kit5countEiPKc', lacking='_ZNK4dice3hfe3Kit5countEiPKc')
        self.assertEqual(fill.form, 'const')
        result = applied(t, fill)
        self.assertIn('int count(int n, const char* s = 0)\n;', result['kit.h'])
        self.assertIn('int Kit::count(int n, const char* s)\n\n{', result['kit.cpp'])
        self.assertEqual([len(t.text(f).split('\n')) for f in FILES], [len(result[f].split('\n')) for f in FILES])

    def test_parameter_types_are_replaced_position_by_position(self):
        t, fill = self.repair(hole='_ZNK4dice3hfe3Kit5countElPKc', lacking='_ZNK4dice3hfe3Kit5countEiPKc')
        self.assertEqual(fill.form, 'parameters')
        result = applied(t, fill)
        # The names and the default stay, a type which agrees stays as written.
        self.assertIn('int count(long n, const char* s = 0) const;', result['kit.h'])
        self.assertIn('int Kit::count(long n, const char* s) const\n{', result['kit.cpp'])
        self.assertEqual([len(t.text(f).split('\n')) for f in FILES], [len(result[f].split('\n')) for f in FILES])

    def test_a_parameter_list_over_two_lines_keeps_its_lines(self):
        main = MAIN.replace('int Kit::count(int n, const char* s) const\n{',
                            'int Kit::count(int n,\n               const char* s) const\n{\n    assert(n);')
        t, fill = self.repair(main=main, hole='_ZNK4dice3hfe3Kit5countElPKc', lacking='_ZNK4dice3hfe3Kit5countEiPKc')
        self.assertEqual(fill.form, 'parameters')
        result = applied(t, fill)
        self.assertIn('int Kit::count(long n,\n               const char* s) const\n{\n    assert(n);',
                      result['kit.cpp'])
        # Only the line of the changed type differs. The assertion keeps its line.
        old, new = main.split('\n'), result['kit.cpp'].split('\n')
        self.assertEqual(len(old), len(new))
        self.assertEqual([n for n, row in enumerate(old) if row != new[n]], [old.index('int Kit::count(int n,')])

    def test_a_fill_which_joins_or_splits_lines_is_not_composed(self):
        main = MAIN.replace('int Kit::count(int n, const char* s) const\n{',
                            'int Kit::count(int n,\n               const char* s) const\n{\n    assert(n);')
        t = texts(kit_h=HEADER, kit_cpp=main)
        paren = main.index('count(')+len('count')
        close = main.index(')', paren)
        for new in ('long n, const char* s', 'long n,\n\n               const char* s'):
            with self.subTest(new=new):
                fill = bulk_place.Fill(['_ZNK4dice3hfe3Kit5countElPKc'], 'signature')
                fill.edits.append(('kit.cpp', paren+1, close, new))
                self.assertIsNone(bulk_place.compose(t, [fill]))
        fill = bulk_place.Fill(['_ZNK4dice3hfe3Kit5countElPKc'], 'signature')
        fill.edits.append(('kit.cpp', paren+1, paren+4, 'long'))
        self.assertIn('int Kit::count(long n,\n', applied(t, fill)['kit.cpp'])

    def test_a_line_break_is_inserted_only_where_placeholders_stand(self):
        t = texts(kit_h=HEADER, kit_cpp=MAIN)
        at, before = bulk_place.end(MAIN)
        # An inserted line anywhere else moves every line after it.
        for where in (MAIN.index('int Kit::count'), MAIN.index('}\n}\n'), 0):
            for new in ('void Kit::other() { }\n', '\nvoid Kit::other() { }'):
                with self.subTest(where=where, new=new):
                    fill = bulk_place.Fill(['_ZN4dice3hfe3Kit5otherEv'], 'placeholder')
                    fill.edits.append(('kit.cpp', where, where, new))
                    self.assertIsNone(bulk_place.compose(t, [fill]))
        fill = bulk_place.Fill(['_ZN4dice3hfe3Kit5otherEv'], 'placeholder')
        fill.edits.append(('kit.cpp', at, at, before+'void Kit::other() { }\n'))
        self.assertEqual(applied(t, fill)['kit.cpp'], MAIN+'void Kit::other() { }\n')

    def test_refusals(self):
        twice = HEADER.replace('    State state();', '    State state();\n    int count(int n);')
        for why, values in (
                ('a unit without editable source calls it', dict(callers=None)),
                ('a unit which calls it does not read its declaration', dict(callers=[{'kit.h'}, {'other.cpp'}])),
                ('a virtual function', dict(header=HEADER.replace('    int count(', '    virtual int count('))),
                ('a virtual function', dict(header=HEADER.replace('    int count(', '    virtual std::size_t count('))),
                ('a static member function', dict(header=HEADER.replace('    int count(int n, const char* s = 0) const;',
                                                                        '    static int count(int n, const char* s = 0);'),
                                                  lacking='_ZN4dice3hfe3Kit5countEiPKc')),
                ('a base class declares the name', dict(header='class Base { int count(int, const char*); };\n'+HEADER)),
                ('parameter counts differ', dict(hole='_ZNK4dice3hfe3Kit5countEi')),
                ('the class declares 2 functions of the name', dict(header=twice)),
                ('a parameter without a plain form', dict(header=HEADER.replace('int n, const', 'int (*n)(int), const'))),
                ('0 definitions of the name', dict(main='')),
                ('2 definitions of the name', dict(main=MAIN+MAIN.split('\n', 1)[1])),
                ('its class is defined 0 times', dict(header=HEADER.replace('class Kit', 'class Other'))),
                ('the written signature already agrees', dict(lacking='_ZNK4dice3hfe3Kit5countEiPKc'))):
            with self.subTest(why=why):
                self.assertEqual(self.repair(**values)[1].why, why)
        t = texts(kit_h=HEADER, kit_cpp=MAIN)
        self.assertEqual(bulk_place.signature(t, FILES, [name('_ZN4dice3hfe3KitD1Ev')], '_ZN4dice3hfe3KitD1Ev', ()).why,
                         'not a member function')

    def test_both_constructors_are_one_repair(self):
        header = HEADER.replace('    Kit();', '    Kit(int n);')
        main = MAIN+'namespace dice {\nnamespace hfe {\nKit::Kit(int n) : Base(n)\n{\n}\n}\n}\n'
        t = texts(kit_h=header, kit_cpp=main)
        fill = bulk_place.signature(t, FILES, [name('_ZN4dice3hfe3KitC1Ev'), name('_ZN4dice3hfe3KitC2Ev')],
                                    '_ZN4dice3hfe3KitC1Ei', ())
        self.assertEqual((fill.why, fill.names), ('parameter counts differ', ['_ZN4dice3hfe3KitC1Ev', '_ZN4dice3hfe3KitC2Ev']))
        fill = bulk_place.signature(t, FILES, [name('_ZN4dice3hfe3KitC1El'), name('_ZN4dice3hfe3KitC2El')],
                                    '_ZN4dice3hfe3KitC1Ei', [{'kit.h', 'b.cpp'}])
        result = applied(t, fill)
        self.assertIn('    Kit(long n);', result['kit.h'])
        self.assertIn('Kit::Kit(long n) : Base(n)\n{', result['kit.cpp'])


class Placeholders(unittest.TestCase):
    def fill(self, *holes, header=HEADER, unit=UNIT, main=MAIN):
        t = texts(kit_h=header, kit_cpp=main)
        fill = bulk_place.placeholder(t, FILES, 'kit.cpp', [name(h) for h in holes], unit)
        return t, fill

    def line(self, *holes, **values):
        t, fill = self.fill(*holes, **values)
        self.assertEqual(fill.why, '')
        result = applied(t, fill)
        return fill.form, result['kit.cpp'].split('\n')[-2], result.get('kit.h')

    def test_a_declared_member_takes_the_declared_return_type(self):
        self.assertEqual(self.line('_ZNK4dice3hfe3Kit5totalEv')[:2], (
            'declared', f'namespace dice {{ namespace hfe {{ int Kit::total() const {MARK} {{ }} }} }}'))
        # A type of the class is named with its class outside of it.
        self.assertEqual(self.line('_ZN4dice3hfe3Kit5stateEv')[1],
                         f'namespace dice {{ namespace hfe {{ Kit::State Kit::state() {MARK} {{ }} }} }}')

    def test_a_static_member(self):
        self.assertEqual(self.line('_ZN4dice3hfe3Kit4loudEi')[1],
                         f'namespace dice {{ namespace hfe {{ void Kit::loud(int) {MARK} {{ }} }} }}')

    def test_an_absent_const_member_is_declared_on_the_line_of_the_closing_brace(self):
        form, line, header = self.line('_ZNK4dice3hfe3Kit4sizeEv')
        self.assertEqual((form, line), ('declaration added',
                                        f'namespace dice {{ namespace hfe {{ void Kit::size() const {MARK} {{ }} }} }}'))
        self.assertIn(f'\n{DECLARATION} public: void size() const; }};\n', header)
        self.assertEqual(len(header.split('\n')), len(HEADER.split('\n')))
        self.assertFalse(moved(HEADER, header))

    def test_constructors_and_destructors_are_one_definition(self):
        form, line, _ = self.line('_ZN4dice3hfe3KitC1Ev', '_ZN4dice3hfe3KitC2Ev')
        self.assertEqual((form, line), ('constructor, declared',
                                        f'namespace dice {{ namespace hfe {{ Kit::Kit() {MARK} {{ }} }} }}'))
        form, line, _ = self.line(*(f'_ZN4dice3hfe3KitD{n}Ev' for n in range(3)))
        self.assertEqual((form, line), ('destructor, declared',
                                        f'namespace dice {{ namespace hfe {{ Kit::~Kit() {MARK} {{ }} }} }}'))
        bare = HEADER.replace('    Kit();\n', '')
        form, line, header = self.line('_ZN4dice3hfe3KitC1Ev', header=bare)
        self.assertEqual(form, 'constructor, declaration added')
        self.assertIn(f'{DECLARATION} public: Kit(); }};', header)

    def test_a_free_function_in_its_namespace(self):
        self.assertEqual(self.line('_ZN4dice3hfe5looseEi')[:2], (
            'free function, declared', f'namespace dice {{ namespace hfe {{ void loose(int) {MARK} {{ }} }} }}'))
        form, line, header = self.line('_ZN4dice3hfe4lostEPKc')
        self.assertEqual((form, line, header), (
            'free function, declared by its definition',
            f'namespace dice {{ namespace hfe {{ void lost(char const*) {MARK} {{ }} }} }}', None))

    def test_a_c_function_names_its_parameters(self):
        t = texts(kit_h=C_HEADER, kit_cpp='#include "kit.h"\n')
        fill = bulk_place.placeholder(t, FILES, 'kit.cpp', [name('gpThing')], dict(UNIT, set='c'))
        self.assertEqual(fill.line, f'int gpThing(GP* c, int p1) {MARK} {{ }}')
        fill = bulk_place.placeholder(t, FILES, 'kit.cpp', [name('gpOther')], dict(UNIT, set='c'))
        self.assertEqual(fill.line, f'void gpOther(void) {MARK} {{ }}')
        fill = bulk_place.placeholder(t, FILES, 'kit.cpp', [name('gpOther')], UNIT)
        self.assertEqual(fill.why, 'a C function without a declaration in a C++ unit')

    def test_refusals(self):
        self.assertEqual(self.fill('_ZN4dice3hfe3Kit5shownEv')[1].why, 'its class defines it inline')
        self.assertEqual(self.fill('_ZN4dice3hfe3Kit5totalEv', header=HEADER+HEADER)[1].why,
                         'its class is defined 2 times')
        self.assertEqual(self.fill('_ZN4dice3hfe3KitC1Ev', header='')[1].why, 'its class or namespace is not found')

    def test_no_declaration_hides_a_function_of_a_base(self):
        bases = 'namespace dice {\nnamespace hfe {\nclass Root { public: void size(double); };\nclass Base : public Root { };\n}\n}\n'
        self.assertEqual(self.fill('_ZNK4dice3hfe3Kit4sizeEv', header=bases+HEADER)[1].why, 'a base class declares the name')
        self.assertEqual(self.fill('_ZNK4dice3hfe3Kit4sizeEv', header=bases.replace('size', 'other')+HEADER)[1].form,
                         'declaration added')

    def test_an_empty_body_for_every_return_type(self):
        _, fill = self.fill('_ZNK4dice3hfe3Kit5totalEv')
        self.assertTrue(fill.line.endswith(MARK+' { } } }'))


class Insertion(unittest.TestCase):
    def place(self, main):
        t = texts(kit_h=HEADER, kit_cpp=main)
        fill = bulk_place.placeholder(t, FILES, 'kit.cpp', [name('_ZNK4dice3hfe3Kit5totalEv')], UNIT)
        return applied(t, fill)['kit.cpp']

    def test_a_placeholder_follows_the_last_line(self):
        result = self.place(MAIN)
        self.assertTrue(result.startswith(MAIN))
        self.assertEqual(result.count('\n'), MAIN.count('\n')+1)
        self.assertTrue(self.place(MAIN.rstrip('\n')).startswith(MAIN))

    def test_a_placeholder_follows_a_second_source(self):
        second = MAIN+'#include "Kit2.cpp" /* RECON: second source of this file record */\n'
        result = self.place(second)
        self.assertTrue(result.startswith(second))
        self.assertIn(MARK, result.split('\n')[-2])

    def test_a_placeholder_stands_before_the_stub_at_the_end(self):
        stubbed = bulk_context.insert(MAIN, {bulk_context.END: bulk_context.stub(bulk_context.END, 2)})
        result = self.place(stubbed)
        self.assertTrue(result.startswith(MAIN))
        self.assertIn(MARK, result.split('\n')[-3])
        self.assertEqual(bulk_context.remove(result)[0], self.place(MAIN))
        self.assertFalse(moved(stubbed, result))

    def test_no_line_moves(self):
        self.assertFalse(moved(MAIN, self.place(MAIN)))
        self.assertTrue(moved(MAIN, '\n'+MAIN))

    def test_an_empty_main_text_takes_no_placeholder(self):
        # The main text of a generated main source is empty: its tree file holds only the lines of its record.
        t = texts(kit_h=HEADER, kit_cpp='')
        fill = bulk_place.placeholder(t, FILES, 'kit.cpp', [name('_ZNK4dice3hfe3Kit5totalEv')], UNIT)
        self.assertEqual(fill.why, 'the main source has no text of its own')


def gap(names, before=(9, 1), after=(9, 3)):
    return dict(id=dict(section=1, kind=2, first=dict(name=names[0]), last=dict(name=names[-1])),
                entries=[dict(table=1, index=n, name=x, address=0x100+16*n) for n, x in enumerate(names)],
                before=list(before), after=list(after), units=[[9, 1], [9, 2], [9, 3]])


class World(bulk_place.Census):
    """A census of prepared claims. units: {key: (record, file, defined names)}."""

    def __init__(self, gaps, units, exact=(), texts_=None, other=None):
        self.gaps = {bulk_place.gid(g['id']): g for g in gaps}
        self.texts = texts_
        self.snapshot = SimpleNamespace(
            units={k: dict(UNIT, record=r, name='src/'+f) for k, (r, f, _) in units.items()},
            scores={k: [[e['name'], e['address'], 16, 'exact' if e['name'] in exact else 'different', 0]
                        for g in gaps for e in g['entries'] if e['name'] in names] for k, (_, _, names) in units.items()},
            affected=lambda changes: {k: None for k, (_, f, _) in units.items() if f in changes or 'kit.h' in changes},
            corpus=SimpleNamespace(config=None))
        self.original = SimpleNamespace(name=name, functions={e['name']: SimpleNamespace(size=16)
                                                              for g in gaps for e in g['entries']}, classes=set())
        held = {}
        for k, (_, _, names) in units.items():
            for n in names:
                held.setdefault(n, set()).add(k)
        self.objects = SimpleNamespace(globals={k: dict.fromkeys(n, 2) for k, (_, _, n) in units.items()},
                                       weak={}, held=held, called={},
                                       functions={k: set(n) for k, (_, _, n) in units.items()})
        self.free, self.lacked, self.index, self.strays = {}, {}, {}, {}
        self.claims, self.runs = {}, {}
        from match.ownership import Ownership
        for key, (record, _, names) in units.items():
            self.claims[key] = []
            for g in gaps:
                positions = [n for n, e in enumerate(g['entries']) if e['name'] in names]
                if not positions:
                    continue
                side = Ownership.side(g, [int(x) for x in record.split(':')])
                self.claims[key].append(dict(gap=g['id'], side=side, valid=Ownership.valid(side, positions, len(g['entries'])),
                                             claimed=[g['entries'][n] for n in positions]))
                self.runs.setdefault(bulk_place.gid(g['id']), {})[key] = positions


KIT = ['_ZN4dice3hfe3KitC1Ev', '_ZN4dice3hfe3KitC2Ev', '_ZNK4dice3hfe3Kit5totalEv', '_ZN4dice3hfe3Kit5stateEv']


class Guards(unittest.TestCase):
    def plan(self, gaps, units, exact=('_ZN4dice3hfe3KitC1Ev',), main=MAIN):
        t = texts(kit_h=HEADER, kit_cpp=main, other_cpp=main)
        world = World(gaps, units, exact)
        return bulk_place.plan(world.snapshot, world.original, t, world)

    def test_a_claim_with_its_holes_filled_is_a_candidate(self):
        row, = self.plan([gap(KIT)], dict(a=('9:1', 'kit.cpp', KIT[:2]+KIT[3:])))
        self.assertEqual((row['side'], [h['name'] for h in row['holes']], row['verdict']),
                         ('after', [KIT[2]], 'candidate'))
        self.assertEqual(row['guards'], dict(elsewhere='passed', bound='passed', overlap='passed'))
        self.assertEqual(row['fills'][0]['kind'], 'placeholder')

    def test_a_claim_without_an_exact_function_waits(self):
        row, = self.plan([gap(KIT)], dict(a=('9:1', 'kit.cpp', KIT[:2]+KIT[3:])), exact=())
        self.assertEqual(row['verdict'], 'waits')

    def test_a_run_into_a_function_of_another_unit_is_refused(self):
        rows = self.plan([gap(KIT)], dict(a=('9:1', 'kit.cpp', KIT[:2]+KIT[3:]), b=('9:2', 'other.cpp', KIT[2:3])))
        self.assertEqual(rows[0]['verdict'], f'elsewhere: another unit defines {KIT[2]}')

    def test_far_more_holes_than_own_functions_are_refused(self):
        names = KIT+['_ZN4dice3hfe5looseEi', '_ZN4dice3hfe4lostEPKc']
        row, = self.plan([gap(names)], dict(a=('9:1', 'kit.cpp', names[-1:])))
        self.assertEqual(row['verdict'], 'bound: 5 holes for 1 functions of its own, 1 with a sibling')
        row, = self.plan([gap(names[:4])], dict(a=('9:1', 'kit.cpp', names[2:4])))
        self.assertEqual(row['guards']['bound'], 'passed')
        # More holes than own functions, but of the class of the unit.
        row, = self.plan([gap(names[:4])], dict(a=('9:1', 'kit.cpp', names[3:4])))
        self.assertEqual(row['guards']['bound'], 'passed')

    def test_holes_with_a_sibling_among_the_functions_of_the_unit_are_marked(self):
        names = ['_ZN4dice3hfe5looseEi', '_ZN4dice3hfe3KitC1Ev', '_ZN4dice3hfe3KitD1Ev', '_ZN4dice3hfe8KitsDataC1Ev',
                 '_ZN4dice3hfe4lostEPKc', '_ZN4dice3hfe3Kit5totalEv', '_ZNK4dice3hfe3Kit5totalEv']
        row, = self.plan([gap(names)], dict(a=('9:1', 'kit.cpp', names[-2:])))
        self.assertEqual([h['sibling'] for h in row['holes']], [False, True, True, True, False])
        # Three of five holes have a sibling.
        self.assertEqual(row['guards']['bound'], 'passed')

    def test_a_run_over_the_run_of_another_unit_is_refused(self):
        # Both units have the record before the gap: the second one runs over the hole of the first.
        names = ['_ZN4dice3hfe3KitC1Ev', '_ZNK4dice3hfe3Kit5totalEv', '_ZN4dice3hfe3KitD1Ev', '_ZN4dice3hfe3KitD2Ev']
        first, second = self.plan([gap(names)], dict(a=('9:1', 'kit.cpp', names[2:3]), c=('9:1', 'other.cpp', names[3:])),
                                  exact=names)
        self.assertEqual(first['verdict'], 'overlap: its run overlaps the run of c')
        self.assertEqual(second['verdict'], f'elsewhere: another unit defines {names[2]}')

    def test_holes_of_other_work_are_counted_with_their_bytes(self):
        main = MAIN.replace('}\n}\n}\n', '}\nvoid Kit::shown() { }\n}\n}\n')
        names = ['_ZN4dice3hfe3KitC1Ev', '_ZN4dice3hfe3Kit5shownEv', '_ZN4dice3hfe3KitD1Ev']
        row, = self.plan([gap(names)], dict(a=('9:1', 'kit.cpp', names[:1]+names[2:])), main=main)
        self.assertEqual(row['work'], [dict(name=names[1], need='placeholder: its class defines it inline', size=16)])
        self.assertEqual(row['verdict'], 'work: placeholder: its class defines it inline')


class Gate(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.folders = {k: root/k for k in ('a', 'b', 'a-new', 'b-new')}
        self.current = SimpleNamespace(
            units=dict(a=dict(UNIT), b=dict(UNIT, name='src/b.cpp', record='9:2')),
            builds=dict(a=dict(status='ok', folder=self.folders['a']), b=dict(status='ok', folder=self.folders['b'])),
            scores=dict(a=[['f', 1, 8, 'exact', 100], ['g', 2, 8, 'exact', 100]], b=[['g', 2, 8, 'exact', 100]]),
            exact={1: 8, 2: 8})
        self.row = dict(unit='a', gap='G', first='f', side='after', claim=True,
                        fills=[dict(kind='placeholder', form='declared', names=['h'])])
        self.defined = {self.folders['a']/'unit.o': {'f', 'g'}, self.folders['a-new']/'unit.o': {'f', 'g', 'h'}}
        self.original = SimpleNamespace(functions=dict.fromkeys('fgh'))
        self.then = dict(reason='', exact=[[1, 8]], claims=[dict(gap='G', valid=False)])
        self.now = dict(reason='', exact=[[1, 8], [2, 8]], claims=[dict(gap='G', valid=True)])

    def gate(self, scores=None, status='ok', units=('a',)):
        builds = dict(a=dict(status=status, folder=self.folders['a-new'], errors="kit.cpp:3: error: `State' does "
                                                                              "not name a type\n"),
                      b=dict(status='ok', folder=self.folders['b-new']))
        builds = {k: builds[k] for k in units}
        scores = scores or dict(a=self.current.scores['a'])
        trial = ({k: None for k in units}, builds, {k: v for k, v in scores.items() if k in units})
        with patch.object(bulk, 'trial', return_value=trial) as called, \
                patch.object(bulk_place, 'defined', side_effect=lambda path: self.defined[path]):
            result, entry = bulk_place.gate(self.current, self.row, {'kit.cpp': ['new']}, {'kit.h': ['old']}, Path('x'),
                                            lambda items: [self.then, self.now], self.original, list(units))
        # The trial holds the changes kept before.
        self.assertEqual(called.call_args[0][1], {'kit.cpp': ['new'], 'kit.h': ['old']})
        return result, entry

    def test_a_proposal_which_settles_the_claim_is_kept(self):
        result, entry = self.gate()
        self.assertIsNotNone(result)
        self.assertEqual((entry['decision'], entry['unit_judge']['before'], entry['unit_judge']['after']),
                         ('kept', dict(valid=False, exact=[1, 8]), dict(valid=True, exact=[2, 16])))
        self.assertEqual(entry['corpus'], dict(before=[2, 16], after=[2, 16], lost=[0, 0], broken=[]))

    def test_a_loss_in_the_corpus(self):
        _, entry = self.gate(dict(a=[['f', 1, 8, 'different', 90], ['g', 2, 8, 'exact', 100]]))
        self.assertEqual(entry['reason'], 'loses 1 exact functions in the corpus')

    def test_a_loss_in_one_unit_of_a_function_which_another_keeps(self):
        _, entry = self.gate(dict(a=[['f', 1, 8, 'exact', 100], ['g', 2, 8, 'different', 99]]))
        self.assertEqual(entry['reason'], 'loses 1 exact functions in the corpus')

    def test_a_loss_of_the_unit_judge(self):
        self.now['exact'] = [[2, 8], [3, 8]]
        self.assertEqual(self.gate()[1]['reason'], 'loses 1 functions which the unit judge counts exact')

    def test_a_claim_which_stays_invalid(self):
        self.now['claims'][0]['valid'] = False
        self.assertEqual(self.gate()[1]['reason'], 'the claim is still invalid')

    def test_no_gain_of_the_unit_judge(self):
        self.now['exact'] = [[1, 8]]
        self.assertEqual(self.gate()[1]['reason'], 'the unit judge counts no more functions exact')

    def test_a_name_which_the_original_lacks(self):
        self.defined[self.folders['a-new']/'unit.o'] = {'f', 'g', 'h', 'other'}
        self.assertEqual(self.gate()[1]['reason'], 'the object defines a name the original lacks: other')
        # The names of anonymous namespaces change with every compilation without a seed.
        self.defined[self.folders['a-new']/'unit.o'] = {'f', 'g', 'h', '_ZN12_GLOBAL__N_a.cppXYZ1fEv'}
        self.assertEqual(self.gate()[1]['decision'], 'kept')

    def test_a_hole_which_the_object_does_not_define(self):
        self.defined[self.folders['a-new']/'unit.o'] = {'f', 'g'}
        self.assertEqual(self.gate()[1]['reason'], 'the object does not define h')

    def test_a_unit_which_does_not_compile(self):
        _, entry = self.gate(status='failed')
        self.assertEqual(entry['reason'], 'does not compile: a type which is not declared there')
        self.assertIn('kit.cpp:3', entry['error'])

    def test_a_unit_which_compiled_before_and_breaks(self):
        with patch.object(bulk_place, 'corpus_view', return_value=(dict(broken=['b']), {})):
            self.assertTrue(self.gate()[1]['reason'].startswith('breaks 1 units'))

    def test_a_repair_outside_of_claims_needs_more_exact_bytes(self):
        self.row.update(claim=False, fills=[dict(kind='signature', form='const', names=['h'])])
        self.now['exact'] = [[1, 8]]
        self.assertEqual(self.gate()[1]['reason'], 'no more exact bytes in either view')
        self.now['exact'] = [[1, 8], [2, 8]]
        self.assertEqual(self.gate()[1]['decision'], 'kept')


class Step(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        (self.root/'src').mkdir()
        self.corpus = Corpus(dict(kit_cpp=MAIN, kit_h=HEADER), root=self.root)
        self.corpus.texts = {'kit.cpp': MAIN, 'kit.h': HEADER}
        self.snapshot = SimpleNamespace(
            corpus=self.corpus, units=dict(a=dict(UNIT), b=dict(UNIT, name='src/b.cpp', record='9:2')),
            builds=dict(a=dict(status='ok', folder=self.root/'a'), b=dict(status='ok', folder=self.root/'b')),
            scores=dict(a=[], b=[]), exact={})
        self.planner = object.__new__(bulk_work.Planner)
        self.planner.history, self.planner.path, self.planner.image = {}, self.root/'attempts.json', None
        self.rows, self.gates, self.saved, self.record = [], [], [], []
        self.answers, self.functions, self.order = [], {}, []

    def row(self, unit='a', affected=('a',), files=('kit.cpp',), line=f'void f() {MARK} {{ }}'):
        return dict(unit=unit, record=self.snapshot.units[unit]['record'], first=f'first {len(self.rows)}', gap='G',
                    side='after', holes=[dict(name=f'h{len(self.rows)}')], verdict='candidate', exact=1,
                    exact_bytes=8, affected=list(affected), files=list(files), work=[],
                    changes={f: [dict(old='}\n}\n', new=f'}}\n}}\n// {len(self.rows)}\n')] for f in files},
                    fills=[dict(kind='placeholder', form='declared', names=[f'h{len(self.rows)}'], line=line)])

    def gate(self, current, row, changes, stacked, area, judge, original, units):
        self.gates.append(dict(unit=row['unit'], units=list(units), stacked={k: list(v) for k, v in stacked.items()},
                               scores=dict(current.scores)))
        answer = self.answers.pop(0) if self.answers else 'kept'
        if isinstance(answer, Exception):
            raise answer
        entry = dict(unit=row['unit'], gap=row['first'], decision='kept' if answer == 'kept' else 'refused',
                     reason='' if answer == 'kept' else answer, units=len(units))
        if answer != 'kept':
            return None, entry
        return ({row['unit']: None}, {row['unit']: dict(status='ok', folder=self.root/'new')},
                {row['unit']: [['h', 1, 8, 'exact', 100]]}), entry

    def step(self, repaired=None, **values):
        judge = SimpleNamespace()
        census = SimpleNamespace(objects=SimpleNamespace(functions=self.functions))
        with patch.object(bulk_place, 'repair', return_value=repaired or {}), patch.object(bulk_place, 'Original'), \
                patch.object(bulk_place, 'Census', return_value=census), \
                patch.object(bulk_place, 'plan', return_value=self.rows), \
                patch.object(bulk_place, 'signatures', return_value=[]), \
                patch.object(bulk_place, 'Texts', return_value=bulk_place.Texts(self.corpus)), \
                patch.object(bulk, 'folder', side_effect=lambda config, name='': self.root/'state'/name), \
                patch.object(bulk, 'scoring', return_value=nullcontext()) as scoring, \
                patch.object(bulk_place, 'Judge', return_value=judge), patch.object(bulk_place, 'gate', self.gate), \
                patch.object(bulk, 'save_edits', side_effect=lambda config, changes: self.saved.append(changes) or
                             self.order.append('edit')), \
                patch.object(bulk_place, 'read', return_value=[]), \
                patch.object(bulk_place, 'save', side_effect=lambda config, rows: self.record.append(list(rows)) or
                             self.order.append('record')), \
                patch.object(bulk_place, 'log'):
            result = bulk_place.align(self.snapshot, self.planner, **values)
        self.pools = scoring.call_count
        return result

    def test_a_later_proposal_is_judged_after_the_kept_ones(self):
        self.rows += [self.row(), self.row('b', ('b',), ('b.cpp',))]
        self.corpus.texts['b.cpp'] = MAIN
        self.assertEqual(self.step(), 2)
        first, second = self.gates
        self.assertEqual((first['stacked'], first['scores']['a']), ({}, []))
        self.assertEqual(second['stacked'], self.rows[0]['changes'])
        self.assertEqual(second['scores']['a'], [['h', 1, 8, 'exact', 100]])
        self.assertEqual(len(self.saved), 2)
        self.assertEqual(self.record[-1][0], dict(unit='a', file='kit.cpp', names=['h0'], line=digest('void f() { }')))

    def test_a_proposal_over_a_file_changed_in_the_pass_is_filled_again(self):
        self.rows += [self.row(), self.row()]
        with patch.object(bulk_place, 'fill', return_value={'kit.cpp': [dict(old='x', new='y')]}) as filled:
            self.step()
        self.assertEqual(filled.call_count, 1)

    def test_a_refusal_is_final_and_a_pass_on_the_same_texts_compiles_nothing(self):
        self.rows.append(self.row())
        self.answers.append('the claim is still invalid')
        self.assertEqual(self.step(), 0)
        (target, rows), = self.planner.history.items()
        self.assertEqual([(r['outcome'], r.get('final')) for r in rows], [('the claim is still invalid', True)])
        self.gates.clear()
        self.assertEqual(self.step(), 0)
        self.assertEqual(self.gates, [])

    def test_a_host_error_is_no_attempt_and_ends_the_pass(self):
        self.rows += [self.row(), self.row('b', ('b',), ('b.cpp',))]
        self.corpus.texts['b.cpp'] = MAIN
        for _ in range(bulk_work.ATTEMPTS+1):
            self.gates.clear()
            self.answers.append(ReconError('build_host: SSH operation timed out'))
            self.assertEqual(self.step(), 0)
            self.assertEqual(len(self.gates), 1)
        self.assertEqual(self.planner.history, {})
        self.assertEqual(self.step(), 2)

    def test_a_proposal_builds_on_the_marks_repaired_in_the_pass(self):
        repaired = {'kit.cpp': [dict(old='    return n;\n', new='    return n; // repaired\n')]}
        self.rows.append(self.row())
        seen = []

        def refill(texts, census, key, row):
            text = texts.text('kit.cpp')
            seen.append(text)
            row['changes'] = {'kit.cpp': bulk_context.changes(text, text+'// placeholder\n')}
            return row['changes']
        with patch.object(bulk_place, 'fill', side_effect=refill):
            self.assertEqual(self.step(repaired), 2)
        self.assertIn('// repaired', seen[0])
        self.assertEqual(self.gates[0]['stacked'], repaired)
        # The edits of the pass apply in their order, as the tree is built from them.
        text, stale = bulk.apply(MAIN, repaired['kit.cpp']+self.saved[0]['kit.cpp'])
        self.assertEqual((stale, text), ([], MAIN.replace('return n;', 'return n; // repaired')+'// placeholder\n'))

    def test_the_record_is_written_before_the_edit(self):
        self.rows.append(self.row())
        self.step()
        self.assertEqual(self.order, ['record', 'edit'])

    def test_a_pass_without_a_trial_starts_no_scoring_pool(self):
        self.assertEqual((self.step(), self.pools), (0, 0))
        self.rows.append(self.row())
        self.answers.append('the claim is still invalid')
        self.step()
        self.assertEqual(self.pools, 1)
        # Tried before.
        self.step()
        self.assertEqual(self.pools, 0)

    def test_a_header_is_probed_on_its_own_unit_first(self):
        many = [f'u{n}' for n in range(bulk_place.PROBE_UNITS)]
        for key in many:
            self.snapshot.units[key] = dict(UNIT, name=f'src/{key}.cpp')
        self.rows.append(self.row(affected=['a']+many, files=('kit.h',)))
        self.step()
        self.assertEqual([g['units'] for g in self.gates], [['a'], ['a']+sorted(many)])
        # A refusal of the probe compiles nothing else.
        self.gates.clear()
        self.rows[0] = self.row(affected=['a']+many, files=('kit.h',))
        self.answers.append('the claim is still invalid')
        self.step()
        self.assertEqual([g['units'] for g in self.gates], [['a']])

    def test_bounds_of_a_proposal_and_of_a_pass(self):
        self.rows.append(self.row(affected=['a']+[f'u{n}' for n in range(bulk_place.UNITS)], files=('kit.h',)))
        self.assertEqual((self.step(), self.gates), (0, []))
        self.rows[:] = [self.row(), self.row('b', ('b',), ('b.cpp',))]
        self.corpus.texts['b.cpp'] = MAIN
        with patch.object(bulk_place, 'PASS_UNITS', 1):
            self.assertEqual(self.step(), 1)
        # The first proposal of the next pass is the one skipped.
        self.gates.clear()
        self.rows[:] = [self.rows[1]]
        self.step()
        self.assertEqual([g['unit'] for g in self.gates], ['b'])

    def test_a_unit_too_large_for_the_unit_judge_is_not_tried(self):
        self.rows.append(self.row())
        self.functions['a'] = set(range(bulk_place.FUNCTIONS+1))
        self.assertEqual((self.step(), self.gates), (0, []))

    def test_limit(self):
        self.rows += [self.row(), self.row('b', ('b',), ('b.cpp',))]
        self.corpus.texts['b.cpp'] = MAIN
        table = []
        self.assertEqual(self.step(limit=1, table=table), 1)
        self.assertEqual(len(table), 1)

    def test_a_pass_within_the_pool_of_its_caller_starts_none_of_its_own(self):
        self.rows.append(self.row())
        shared = SimpleNamespace(map=map)
        with patch.object(bulk, '_shared', shared):
            self.assertEqual(self.step(), 1)
            self.assertIs(bulk._shared, shared)
        self.assertEqual((len(self.gates), self.pools), (1, 0))


class Stamp(unittest.TestCase):
    def test_a_changed_text_which_a_unit_reads_gives_a_new_stamp(self):
        t = texts(kit_h=HEADER, kit_cpp=MAIN)
        current = SimpleNamespace(units=dict(a=dict(UNIT)))
        row = dict(affected=['a'], holes=[dict(name='h')])
        changes = {'kit.cpp': [dict(old='x', new='y')]}
        first = bulk_place._stamp(t, current, row, changes)
        self.assertEqual(bulk_place._stamp(t, current, row, changes), first)
        t.keep({'kit.h': [dict(old='int total() const;', new='int total() const; // changed')]})
        self.assertNotEqual(bulk_place._stamp(t, current, row, changes), first)
        self.assertNotEqual(bulk_place._stamp(t, current, dict(row, holes=[dict(name='i')]), changes), first)


class Judged(unittest.TestCase):
    def test_results_are_kept_by_object_and_record(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        objects = {}
        for n in 'abc':
            objects[n] = root/f'{n}.o'
            objects[n].write_bytes(n.encode())
        config = SimpleNamespace(original=lambda program: objects['a'])
        calls = []
        shared = SimpleNamespace(map=lambda f, items: [calls.append(i) or dict(judged=list(i)) for i in items])
        self.enterContext(patch.object(bulk, '_shared', shared))
        self.enterContext(patch.object(bulk, 'folder', side_effect=lambda config, name='': root/name))
        self.enterContext(patch.object(bulk_place.build, 'judge_hash', return_value='j'))
        current = {bulk_place.file_hash(objects['a'])}
        judge = bulk_place.Judge(config, current)
        first, second = judge([(objects['a'], 1), (objects['b'], 1)])
        self.assertEqual((first['judged'], second['judged']), ([str(objects['a']), 1], [str(objects['b']), 1]))
        # Another record of the same object is another result.
        self.assertEqual(judge([(objects['a'], 2)])[0]['judged'], [str(objects['a']), 2])
        self.assertEqual(judge([(objects['a'], 1)])[0], first)
        self.assertEqual(len(calls), 3)
        # A later pass keeps the results of the measured objects and those which it uses.
        again = bulk_place.Judge(config, current)
        self.assertEqual(again([(objects['b'], 1)])[0], second)
        again([(objects['c'], 1)])
        kept = bulk.read(root/'place/judged.json')['objects']
        self.assertEqual(len(calls), 4)
        self.assertEqual(sorted(k.split(' ')[0] for k in kept), ['1', '1', '1', '2'])
        third = bulk_place.Judge(config, current)
        third([(objects['c'], 1)])
        self.assertEqual(len(calls), 4)


class LocalJudges(unittest.TestCase):
    """The unit judge of a trial runs in the local judge processes of the pass, never on a judge host."""

    def setUp(self):
        self.objects = local_judges.Objects(self.enterContext(tempfile.TemporaryDirectory()))
        self.expected = [self.timeless(r) for r in self.objects.expected(bulk_place._judged)]
        # Exact, unverified and different functions, and an object which the judge cannot use.
        self.assertEqual([len(r['exact']) for r in self.expected], [2, 1, 1, 1, 0])
        self.assertTrue(self.expected[-1]['reason'])

    @staticmethod
    def timeless(result):
        return {k: v for k, v in result.items() if k != 'seconds'}

    def judged(self, config):
        return [self.timeless(r) for r in bulk_place.Judge(config)(self.objects.items)]

    def test_the_processes_of_the_pass_hold_the_original_and_its_measurement(self):
        config = self.objects.config()
        with local_judges.scoring(config) as shared:
            self.assertIsInstance(shared, ProcessPoolExecutor)
            self.assertEqual(self.judged(config), self.expected)
        self.assertEqual(self.objects.scores(), [])

    def test_with_judge_hosts_the_unit_judge_never_reaches_a_host_and_saves_no_score(self):
        config = self.objects.config(hosts=True)
        with local_judges.scoring(config) as shared:
            self.assertIsInstance(shared, judge_hosts.Dispatcher)
            host, = shared.hosts
            self.assertEqual((host.dropped, host.greeted), (None, 1))
            self.assertEqual(self.judged(config), self.expected)
            self.assertEqual((shared.runs, host.count, shared.audited, shared.copies), (0, 0, 0, 0))
        self.assertEqual(self.objects.scores(), [])

    def test_a_judge_process_reads_the_original_and_the_measurement_of_its_load(self):
        original, measurement = object(), object()
        with patch.multiple(bulk_rows, _original=original, _measurement=measurement), \
                patch('match.unit.run_unit', side_effect=Unusable('stop')) as run:
            self.assertEqual(bulk_place._judged(self.objects.items[0])['reason'], 'stop')
        self.assertIs(run.call_args.args[0], original)
        self.assertIs(run.call_args.kwargs['_measurement'], measurement)

    def test_the_unit_judge_needs_the_judge_processes_of_a_pass(self):
        with self.assertRaisesRegex(RuntimeError, 'scoring'):
            self.judged(self.objects.config())


class Marks(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.line = f'namespace dice {{ namespace hfe {{ int Kit::total() const {MARK} {{ }} }} }}'
        self.plain = self.line.replace(' '+MARK, '')
        self.text = MAIN+self.line+'\n'
        (self.root/'src').mkdir()
        self.corpus = Corpus({'kit.cpp': self.text}, root=self.root)
        self.config = self.corpus.config
        self.write()
        self.rows = [dict(unit='a', file='kit.cpp', names=['_ZNK4dice3hfe3Kit5totalEv'], line=digest(self.plain))]

    def write(self):
        (self.root/'src/kit.cpp').write_text('#line 1 "Kit.cpp"\n'+self.corpus.texts['kit.cpp'])

    def repair(self, state='different'):
        snapshot = SimpleNamespace(corpus=self.corpus, scores=dict(a=[['_ZNK4dice3hfe3Kit5totalEv', 1, 8, state, 0]]))
        with patch.object(bulk_place, 'read', return_value=self.rows), patch.object(bulk, 'save_edits') as saved, \
                patch.object(bulk_place, 'log'):
            result = bulk_place.repair(snapshot)
        return {n: bulk.apply(self.corpus.texts[n], rows)[0] for n, rows in result.items()}, saved.call_count

    def test_true_marks_stay(self):
        self.assertEqual(self.repair(), ({}, 0))

    def test_a_placeholder_proven_exact_loses_its_mark(self):
        result, saved = self.repair('exact')
        self.assertEqual((result, saved), ({'kit.cpp': MAIN+self.plain+'\n'}, 1))

    def test_a_lost_mark_comes_back(self):
        self.corpus.texts['kit.cpp'] = MAIN+self.plain+'\n'
        self.write()
        self.assertEqual(self.repair()[0], {'kit.cpp': self.text})

    def test_a_written_body_loses_the_mark(self):
        self.corpus.texts['kit.cpp'] = MAIN+self.line.replace('{ }', '{ return 1; }')+'\n'
        self.write()
        self.assertEqual(self.repair()[0], {'kit.cpp': MAIN+self.plain.replace('{ }', '{ return 1; }')+'\n'})

    def test_a_placeholder_whose_head_was_changed_keeps_its_mark(self):
        changed = self.line.replace('int Kit::total() const', 'long Kit::total() const')
        self.corpus.texts['kit.cpp'] = MAIN+changed+'\n'
        self.write()
        self.assertEqual(self.repair(), ({}, 0))
        self.corpus.texts['kit.cpp'] = MAIN+changed.replace(' '+MARK, '')+'\n'
        self.write()
        self.assertEqual(self.repair()[0], {'kit.cpp': MAIN+changed+'\n'})
        # With its body written it is no placeholder any more.
        self.corpus.texts['kit.cpp'] = MAIN+changed.replace('{ }', '{ return 1; }')+'\n'
        self.write()
        self.assertEqual(self.repair()[0], {'kit.cpp': MAIN+changed.replace(' '+MARK, '').replace('{ }', '{ return 1; }')+'\n'})
        # Two lines which could be it: neither is marked.
        unmarked = changed.replace(' '+MARK, '')
        self.corpus.texts['kit.cpp'] = MAIN+unmarked+'\n'+unmarked.replace('long', 'short')+'\n'
        self.write()
        self.assertEqual(self.repair(), ({}, 0))

    def test_the_name_which_a_placeholder_line_defines(self):
        self.assertEqual(bulk_place._defined(self.line), 'dice::hfe::Kit::total')
        self.assertEqual(bulk_place._defined(f'GPResult gpThing(GP* c, int p1) {MARK} {{ }}'), 'gpThing')
        self.assertEqual(bulk_place._defined(f'namespace a {{ A::~A() {MARK} {{ }} }}'), 'a::A::~A')
        self.assertIsNone(bulk_place._defined('int Kit::total() const { return 1; }'))
        self.assertEqual([bulk_place.qualified(n) for n in ('_ZN4dice3hfe3KitD1Ev', '_ZNK4dice3hfe3Kit5totalEv',
                                                             'gpThing')],
                         ['dice::hfe::Kit::~Kit', 'dice::hfe::Kit::total', 'gpThing'])

    def test_a_request_which_shows_a_placeholder_says_what_it_is(self):
        planner = object.__new__(bulk_work.Planner)
        planner.corpus = SimpleNamespace(config=SimpleNamespace(root=self.root), text={'a.cpp': self.text}.get,
                                         closure=lambda name: {name}, printed={})
        planner.snapshot = SimpleNamespace(units=dict(a=dict(name='src/a.cpp', origin='reference')), exact={},
                                           builds=dict(a=dict(errors='a.cpp:2: error: syntax error\n')), scores={})
        planner.history = {}
        # The caches which a planner starts empty.
        planner._absent, planner._sources, planner._showable, planner.unshown = {}, {}, {}, {}
        job = dict(kind='build', name='a.cpp', units=['a'], target='build:a.cpp', stamp='s')
        shown = planner.prompt(job)
        self.assertTrue(shown.endswith(bulk_place._NOTE))
        self.assertNotIn(bulk_context._NOTE, shown)
        for words in ('function of the program whose body is not written yet', 'Do not\ncopy a placeholder',
                      'rely on what it does', 'replace its whole definition', 'Its mark\nstays',
                      'correct it if it is wrong'):
            self.assertIn(words, shown)
        planner.corpus.text = {'a.cpp': MAIN}.get
        self.assertNotIn('placeholder', planner.prompt(job))


if __name__ == '__main__':
    unittest.main()
