"""Scratch register places: stubs and the original order in the source, probe results, the choice of stubs,
the bounded step, and what the scores, an installation and a worker see of a stub."""
from contextlib import nullcontext
from itertools import product
from pathlib import Path
import random
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import bulk, bulk_context, bulk_counters, bulk_lines, bulk_marks, bulk_rows, bulk_work, judge_hosts
from recon.bulk_context import END

# The measurement itself, which Step replaces by its tables.
MEASURE = bulk_context.measure


TEXT = """#include "a.h"
#define TWICE(x) \\
    ((x)+(x))

namespace game {
/* The first

   function. */
int first(int a) { return a; }

struct Kit { int inside() const { return 1; } };

// Comment of second.
int second(const char* s)
{
    if (*s == '}') { return 2; }
    return 1;
}
REGISTER(second)
struct Late { int inside() { return 1; } };
extern "C" {
int third() { return 3; }

}
}
"""
# Addresses of the original for the five definitions: a, the constructor and c, then d and e.
ADDRESSES = {0: 0x30, 1: 0x10, 2: 0x20, 3: 0x50, 4: 0x40}
ORDER = """#include "a.h"

// Third in the original.
int c(int x)
{
    return x+3;
}

/* First. */
int Kit::a() const { return 1; }

Kit::Kit() : n(0)
{
}

static Kit kit;

int e() { return 5; }
int d() { return 4; }
"""
ORDERED = """#include "a.h"

/* First. */
int Kit::a() const { return 1; }

Kit::Kit() : n(0)
{
}

// Third in the original.
int c(int x)
{
    return x+3;
}

static Kit kit;

int d() { return 4; }
int e() { return 5; }
"""


class Source(unittest.TestCase):
    def test_a_stub_takes_a_free_line_or_the_first_line_of_the_function(self):
        starts = [TEXT[first:].split('\n')[0] for first, _ in bulk_context.definitions(TEXT)]
        # The blank line within the comment is not free, and a method of a class has no place.
        self.assertEqual(starts, ['int first(int a) { return a; }', '', 'int third() { return 3; }'])
        self.assertTrue(TEXT[bulk_context.definitions(TEXT)[1][0]:].startswith('\n// Comment of second.'))

    def test_stubs_move_no_line_and_can_be_removed(self):
        stubs = {0: bulk_context.stub(0, 3, '9:1'), 1: bulk_context.stub(1, 0), END: bulk_context.stub(END, 10, '9:2')}
        marked = bulk_context.insert(TEXT, stubs)
        # The stub at the end has a line of its own after the last one, and the file still ends with its line.
        rows = marked.split('\n')
        self.assertEqual((len(rows), rows[-2], rows[-1]), (len(TEXT.split('\n'))+1, stubs[END], ''))
        self.assertTrue(all(new.endswith(old) for old, new in zip(TEXT.split('\n'), rows)))
        self.assertEqual(marked.count('/* RECON: stub 9:1 */ {'), 1)
        self.assertEqual(bulk_context.remove(marked), (TEXT, {0: 3, 1: 0, END: 10}))

    def test_every_stub_carries_a_mark_which_no_installation_removes(self):
        for place, key in product(range(bulk_context.PLACES), (None, '33:123')):
            text = bulk_context.stub(place, place, key)
            with self.subTest(place=place, key=key):
                self.assertTrue(bulk_marks._STUB.search(text, 0, text.index('{')))
                self.assertEqual(bulk_marks.strip(text), text)
                self.assertEqual(bulk_context.remove('int f();\n'+text+'\n'), ('int f();\n', {END: place}))

    def test_replacements_lead_from_one_set_of_stubs_to_another(self):
        texts = [bulk_context.insert(TEXT, {n: bulk_context.stub(n, p) for n, p in stubs.items()})
                 for stubs in ({}, {0: 1, END: 4}, {1: 2, 2: 7}, {END: 3}, {})]
        for old, new in zip(texts, texts[1:]):
            self.assertEqual(bulk.apply(old, bulk_context.changes(old, new)), (new, []))
        text = '}\n'*3
        self.assertEqual(bulk.apply(text, bulk_context.changes(text, text+'stub\n')), (text+'stub\n', []))
        self.assertIsNone(bulk_context.changes('', 'a'))

    def test_an_unfinished_last_line_gets_no_stub(self):
        text = 'int f() { return 1; }\n// end'
        self.assertEqual(bulk_context.insert(text, {END: 'stub'}), text)


class Arrange(unittest.TestCase):
    def test_definitions_take_the_order_of_the_original_with_their_comments(self):
        self.assertEqual(bulk_context.arrange(ORDER, ADDRESSES), (ORDERED, {0: 1, 1: 2, 2: 0, 3: 4, 4: 3}))
        self.assertEqual(bulk_context.arrange(ORDERED, {0: 0x10, 1: 0x20, 2: 0x30, 3: 0x40, 4: 0x50}), (ORDERED, {}))

        # The include and the object, which is initialised between the functions, keep their lines.
        def fixed(text):
            return [(n, row) for n, row in enumerate(text.split('\n')) if row.startswith(('#', 'static'))]
        self.assertEqual(fixed(ORDERED), fixed(ORDER))
        self.assertEqual(len(fixed(ORDER)), 2)

    def test_a_definition_without_an_address_keeps_its_position(self):
        text, moved = bulk_context.arrange(ORDER, {0: 0x30, 1: 0, 2: 0x20})
        self.assertEqual(moved, {0: 2, 2: 0})
        self.assertEqual(text.split('\n')[2:9], ['Kit::Kit() : n(0)', '{', '}', '', '/* First. */',
                                                'int Kit::a() const { return 1; }', ''])
        self.assertEqual(bulk_context.arrange(ORDER, {}), (ORDER, {}))

    def test_nothing_moves_across_code_which_is_no_function(self):
        for between, moves in (('', True), ('// Only a comment.', True), ('static Kit kit;', False),
                               ('int counter = 0;', False), ('int declared();', False), ('#include "b.h"', False),
                               ('#line 40', False), ('#define N 1', False), ('REGISTER(b)', False),
                               ('struct Late { int inside() { return 1; } };', False), ('}\nnamespace other {', False)):
            text = f'namespace game {{\nint b() {{ return 2; }}\n{between}\nint a() {{ return 1; }}\n}}\n'
            with self.subTest(between=between):
                self.assertEqual(bool(bulk_context.arrange(text, {0: 0x20, 1: 0x10})[1]), moves)

    def test_a_function_which_must_keep_its_lines_stays_and_divides_its_neighbours(self):
        for held in ('int b()\n{\n    ASSERT(x);\n    return 2;\n}', 'int b() { return __LINE__; }',
                     'int b()\n{\n#ifdef X\n    return 2;\n#endif\n}', 'int b() { return 2; } int after;',
                     'int before; int b() { return 2; }', 'int x; /* begins\nends */\nint b() { return 2; }',
                     'int b() { return 2; } /* begins\nends */', 'IMPLEMENT(Late) { return 2; }',
                     'REGISTER(b) int b() { return 2; }', 'REGISTER(b)\nint b() { return 2; }'):
            text = f'int c()\n{{\n    return 3;\n}}\n{held}\nint a() {{ return 1; }}\n'
            with self.subTest(held=held):
                self.assertEqual(len(bulk_context.definitions(text)), 3)
                self.assertEqual(bulk_context.arrange(text, {0: 0x30, 1: 0x20, 2: 0x10}), (text, {}))
        # The last line of a file can lack its end.
        text = 'int c() { return 3; }\nint a() { return 1; }'
        self.assertEqual(bulk_context.arrange(text, {0: 0x30, 1: 0x10}), (text, {}))

    def test_methods_operators_and_constructors_move(self):
        for header in ('Kit::Kit() : n(0), m(1)', 'Kit::~Kit() throw()', 'bool Less::operator()(int a, int b) const',
                       'const char* Kit::name() const', 'static int local(void)'):
            text = f'int b() {{ return 2; }}\n{header}\n{{\n}}\n'
            with self.subTest(header=header):
                self.assertEqual(bulk_context.arrange(text, {0: 0x20, 1: 0x10}),
                                 (f'{header}\n{{\n}}\nint b() {{ return 2; }}\n', {0: 1, 1: 0}))

    def test_replacements_lead_to_the_order_and_its_stubs(self):
        self.assertEqual(bulk.apply(ORDER, bulk_context.changes(ORDER, ORDERED)), (ORDERED, []))
        marked = bulk_context.insert(ORDERED, {2: bulk_context.stub(2, 4), END: bulk_context.stub(END, 1)})
        self.assertEqual(marked.count('\n'), ORDER.count('\n')+1)
        self.assertEqual(bulk.apply(ORDER, bulk_context.changes(ORDER, marked)), (marked, []))
        self.assertEqual(bulk.apply(marked, bulk_context.changes(marked, ORDER)), (ORDER, []))

    def test_the_results_follow_their_definitions(self):
        table = [([[0, 0x30, [3], 1], [1, 0x10, [1], 2], [2, 0x20, [], 0]], [9])]
        self.assertEqual(bulk_context._moved(table, {0: 1, 1: 2, 2: 0}),
                         [([[0, 0x10, [1], 2], [1, 0x20, [], 0], [2, 0x30, [3], 1]], [9])])


class Probe(unittest.TestCase):
    ENCODED = dict(eax=b'\xa3', ecx=b'\x89\x0d', edx=b'\x89\x15', ebx=b'\x89\x1d', esi=b'\x89\x35', edi=b'\x89\x3d')

    def image(self, functions):
        """functions: [(name, registers of the last six stores)]."""
        code, symbols, relocations = b'', [], []
        for name, stores in functions:
            start = len(code)
            for n, register in stores:
                code += self.ENCODED[register]
                relocations.append(SimpleNamespace(offset=len(code), symbol=SimpleNamespace(name='_ZN1a10left_wordsE')))
                code += (4*n).to_bytes(4, 'little')
            code += b'\xc3'
            symbols.append(SimpleNamespace(name=name, kind=2, section=1, value=start, size=len(code)-start))
        return SimpleNamespace(symtab=symbols, relocations={1: relocations},
                               section=lambda n: SimpleNamespace(name='.text'),
                               bytes=lambda section, at, size: code[at:at+size])

    def test_the_last_stores_show_every_place(self):
        # The compiler assigns from the last store to the first. The table ends with five more names of eax.
        names = ['eax', 'edx', 'ecx', 'ebx', 'esi', 'edi']+['eax']*5
        for place in range(bulk_context.PLACES):
            stores = [(5-n, names[(place+n) % 11]) for n in range(6)]
            random.Random(place).shuffle(stores)
            image = self.image([('_Z6left_0Pi', stores)])
            with self.subTest(place=place), patch.object(bulk_context.ELF, 'read', return_value=image):
                parts, _ = bulk_context.read(None, [])
                self.assertEqual(parts, [[0, 0, [], place]])

    def test_functions_belong_to_the_definition_between_their_probes(self):
        stores = [(n, 'edx') for n in range(6)]
        image = self.image([('_ZN1a6stub_0EPi', []), ('_ZN1a3KitC2Ev', []), ('_ZN1a3KitC1Ev', []),
                            ('_ZN1a6left_0EPi', stores), ('_Z6stub_1Pi', []), ('_Z6left_1Pi', stores), ('included', []),
                            ('_Z8stub_endPi', []), ('later', [])])
        rows = [['_ZN1a3KitC2Ev', 40, 8, 'exact', 100], ['_ZN1a3KitC1Ev', 48, 8, 'different', 90],
                ['included', 70, 8, 'exact', 100], ['later', 80, 8, 'exact', 100], ['weak', 90, 8, 'exact', 100],
                ['', 0, 0, 'unusable', 0]]
        with patch.object(bulk_context.ELF, 'read', return_value=image):
            self.assertEqual(bulk_context.read(None, rows), ([[0, 40, [40], 1], [1, 0, [], 1]], [80, 90]))


def table(*definitions, others=((),)*3):
    """definitions: [(exact addresses, place left) for each of three places]."""
    return [([[n, 0, list(options[p][0]), options[p][1]] for n, options in enumerate(definitions)], list(others[p]))
            for p in range(3)]


@patch.object(bulk_context, 'PLACES', 3)
class Plan(unittest.TestCase):
    @staticmethod
    def value(found):
        """Addresses below 10 are exact only here, those below 20 are new and the others are exact elsewhere."""
        return (sum(a for a in found if a < 10), sum(a for a in found if 10 <= a < 20), sum(a for a in found if a >= 20))

    def test_no_stub_without_a_gain(self):
        rows = table([((1,), 1), ((), 1), ((), 1)], [((), 0), ((2,), 0), ((), 0)])
        self.assertEqual(bulk_context.plan(rows, self.value, {}), {})
        self.assertEqual(bulk_context.follow(rows, {}, self.value), ((3, 0, 0, 0), {1, 2}))

    def test_a_known_match_is_worth_more_than_new_ones(self):
        rows = table([((1,), 0), ((12,), 0), ((), 0)])
        self.assertEqual(bulk_context.plan(rows, self.value, {}), {})

    def test_a_second_stub_protects_the_next_function(self):
        rows = table([((), 0), ((12,), 2), ((), 0)], [((3,), 0), ((), 0), ((), 0)])
        self.assertEqual(bulk_context.plan(rows, self.value, {}), {0: 1, 1: 0})

    def test_a_stub_stands_directly_before_the_function_which_needs_it(self):
        rows = table([((1,), 0), ((1,), 1), ((1,), 2)], [((), 0), ((12,), 0), ((), 0)])
        self.assertEqual(bulk_context.plan(rows, self.value, {}), {1: 1})

    def test_a_stub_stands_only_where_the_original_predecessor_of_the_next_function_is_not_exact_before_it(self):
        # An unfinished function, then the exact original predecessor of the last one, which needs place 1.
        rows = table([((), 0), ((), 1), ((), 2)], [((2,), 0), ((2,), 1), ((2,), 2)], [((), 0), ((12,), 1), ((), 2)])
        self.assertEqual(bulk_context.plan(rows, self.value, {}), {2: 1})
        self.assertEqual(bulk_context.plan(rows, self.value, {1: 30, 2: 2}), {1: 1})
        # Where the predecessor is unfinished, the stub can stand after it.
        for parts, _ in rows:
            parts[1][2] = []
        self.assertEqual(bulk_context.plan(rows, self.value, {1: 30, 2: 2}), {2: 1})
        # A function which only the order of the file puts before the next one holds no stub.
        self.assertEqual(bulk_context.plan(table([((2,), 0)]*3, [((), 0), ((12,), 1), ((), 2)]), self.value,
                                           {0: 30, 1: 50}), {1: 1})

    def test_functions_after_the_last_definition_have_one_place(self):
        rows = table([((1,), 0), ((), 0), ((), 0)], others=((25,), (), (15,)))
        self.assertEqual(bulk_context.plan(rows, self.value, {}), {END: 2})
        # The stub does not follow the exact last function of the original.
        rows = table([((1,), 0)]*3, others=((25,), (), (15,)))
        self.assertEqual([bulk_context.plan(rows, self.value, before) for before in ({}, {END: 1})], [{END: 2}, {}])

    def test_no_other_choice_is_better(self):
        source = random.Random(7)

        def obeys(rows, stubs, before):
            """Does each stub stand where the definition before it lacks the exact original predecessor?"""
            place, found = 0, []
            for options in zip(*(parts for parts, _ in rows)):
                if options[0][0] in stubs:
                    place = stubs[options[0][0]]
                    if before.get(options[0][0]) in found:
                        return False
                _, _, found, place = options[place]
            return END not in stubs or before.get(END) not in found
        for _ in range(40):
            rows = table(*[[(source.sample([n+1, n+11, n+14], source.choice((0, 0, 1, 2))), source.randrange(3))
                            for _ in range(3)] for n in range(3)],
                         others=[source.sample([9, 19, 29], source.choice((0, 1))) for _ in range(3)])
            before = {n: source.choice((None, 30, n, n+10, n+13)) for n in (1, 2)}
            before[END] = source.choice((None, 30, 3, 13, 16))
            choices = [{n: p for n, p in zip((0, 1, 2, END), places) if p is not None}
                       for places in product((None, 0, 1, 2), repeat=4)]
            for rule in ({}, before):
                best = max(bulk_context.follow(rows, stubs, self.value)[0] for stubs in choices
                           if obeys(rows, stubs, rule))
                stubs = bulk_context.plan(rows, self.value, rule)
                self.assertTrue(obeys(rows, stubs, rule))
                self.assertEqual(bulk_context.follow(rows, stubs, self.value)[0], best)


class Order(unittest.TestCase):
    def test_a_stub_names_the_function_before_where_it_belongs_to_the_file(self):
        rows = [dict(address=16*n, section='.text', binding=binding, unit_table=unit and 9, unit_index=unit,
                     symbol_table=9, symbol_index=n, emitted_index=emitted)
                for n, unit, binding, emitted in ((1, 1, 'global', ''), (2, 1, 'local', ''), (3, '', 'weak', 1),
                                                  (4, 5, 'global', ''), (5, '', 'global', ''), (6, 5, 'global', ''))]
        with patch.object(bulk_context, 'derive', return_value=(rows, [], {})):
            order = bulk_context._Order(None)
        table = [([[n, address, [], 0] for n, address in enumerate((0, 16, 32, 48, 64, 96))], [])]
        before = order.before('9:1', table)
        self.assertEqual({n: row and row['symbol_index'] for n, row in before.items()},
                         {0: None, 1: None, 2: 1, 3: 2, 4: 3, 5: 5, END: 2})
        # A weak function belongs to the file which emitted it, and a function without a file to the file which
        # defines it.
        self.assertEqual([order.name('9:1', before[n], ()) for n in (2, 3, 4, 5, END)],
                         ['9:1', '9:2', '9:3', None, '9:2'])
        self.assertEqual([order.name('9:5', before[5], defined) for defined in ((), (80,))], [None, '9:5'])
        self.assertEqual([order.name('9:5', order.before('9:5', table)[END], ()), order.before('9:7', table)[END]],
                         ['9:6', None])


class Notes:
    """The attempts of a planner without the original program."""
    allowed, note = bulk_work.Planner.allowed, bulk_work.Planner.note

    def __init__(self, root):
        self.history, self.path, self.image = {}, root/'attempts.json', None


def results(*definitions):
    """A measured table. definitions: [(original address, exact addresses after a place, place left after it)]."""
    return [([[n, address, found(p), left(p)] for n, (address, found, left) in enumerate(definitions)], [])
            for p in range(bulk_context.PLACES)]


def same(place):
    return place


SWAPPED = 'int late() { return 2; }\nint early() { return 1; }\n'
IN_ORDER = 'int early() { return 1; }\nint late() { return 2; }\n'


class Step(unittest.TestCase):
    """Units a and b. The original function before the second function of a is missing, the second function
    matches after place 2, and the probe of b does not compile."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.texts, self.hashes, self.tables = {'b.cpp': 'int g() { return 1; }\n'}, {'src/a.h': 1}, {}
        corpus = SimpleNamespace(config=SimpleNamespace(root=self.root), text=self.texts.get, hash=self.hashes.get,
                                 closure=lambda name: {name, 'src/a.h'}, profile=dict(sets=dict(cpp=dict(kit='k'))))
        self.snapshot = SimpleNamespace(
            corpus=corpus, exact={}, scores=dict(b=[['g', 50, 90, 'different', 70]]),
            units=dict(b=dict(name='src/b.cpp', path='src/b.cpp', origin='reference', set='cpp', record='9:1')),
            builds={})
        self.objects, self.layout = {}, []
        self.build('b')
        self.unit('a')
        self.planner = Notes(self.root)
        self.measure = self.enterContext(patch.object(bulk_context, 'measure', side_effect=lambda snapshot, texts: {
            key: self.tables.get(key, []) for key in texts}))
        self.pins = self.enterContext(patch.object(bulk_context.remote, 'pins', return_value='pins'))
        self.enterContext(patch.object(bulk_context.ELF, 'read',
                                       side_effect=lambda path: self.objects[path.parent.name]))
        self.enterContext(patch.object(bulk_context, 'derive', side_effect=lambda image: (self.layout, [], {})))

    def build(self, key, anonymous='B30Gta', code=b'code'):
        """The object of a unit. Each compilation draws another name for the anonymous namespace."""
        data, name = code, f'_ZN42_GLOBAL__N__checkout_src_{key}.cpp{anonymous}1fEv'
        self.objects[key] = SimpleNamespace(data=data, symtab=[SimpleNamespace(name=name, value=0, size=4, kind=2,
                                                                                binding=1, section=1)],
                                            sections=[SimpleNamespace(name='.text', kind=1, flags=6, offset=0,
                                                                      size=len(data))])
        self.snapshot.builds[key] = dict(status='ok', object_sha256=key+anonymous+code.decode(), folder=self.root/key)

    def unit(self, key, base=0):
        """A file whose first function is exact and whose second function matches after place 2.

        The original has a function between them which the file lacks.
        """
        self.texts[key+'.cpp'] = 'int zero() { return 0; }\n\nint f() { return 1; }\n'
        self.snapshot.units[key] = dict(name=f'src/{key}.cpp', path=f'src/{key}.cpp', origin='reference', set='cpp',
                                        record='9:1')
        self.build(key)
        self.snapshot.scores[key] = [['zero', base+1, 8, 'exact', 100], ['f', base+3, 16, 'different', 95]]
        self.snapshot.exact[base+1] = 8
        self.tables[key] = results((base+1, lambda p: [base+1], same), (base+3, lambda p: [base+3]*(p == 2), same))
        self.original(base+1, base+2, base+3)

    def original(self, *addresses):
        """Functions of the original file 9:1. Symbol and address are equal."""
        self.layout = sorted(self.layout+[dict(address=a, section='.text', binding='global', unit_table=9, unit_index=1,
                                               symbol_table=9, symbol_index=a, emitted_index='') for a in addresses],
                             key=lambda row: row['address'])

    def swapped(self, late, early, exact=(2,)):
        """The two functions of a stand in the wrong order. Each is (exact after this place or any, place left).

        The original has a function before early and one between early and late, which the file both lacks.
        """
        self.texts['a.cpp'] = SWAPPED
        self.snapshot.scores['a'] = [['late', 4, 16, 'different', 95],
                                     ['early', 2, 8, 'exact' if 2 in exact else 'different', 95]]
        self.snapshot.exact = {a: 8 for a in exact}
        self.tables['a'] = results(*((a, lambda p, a=a, after=after: [a]*(after in (None, p)), left)
                                     for a, (after, left) in ((4, late), (2, early))))
        self.original(4)

    def step(self, scores=None, refuse=()):
        """One pass. The trial shows these scores and the gate refuses these proposals."""
        scores = scores or {key: [[name, address, size, 'exact', 100] for name, address, size, _, _ in rows]
                            for key, rows in self.snapshot.scores.items()}

        def gate(snapshot, items):
            return [i['id'] for i in items if i['id'] not in refuse], {i['id']: refuse[i['id']] for i in items
                                                                     if i['id'] in refuse}
        with patch.object(bulk, 'trial', return_value=({}, {}, scores)) as trial, \
                patch.object(bulk, 'accept', side_effect=gate) as accept:
            count = bulk_context.align(self.snapshot, self.planner)
        return count, trial, accept.call_args[0][1] if accept.called else None

    def offered(self, item, name='a.cpp'):
        text, stale = bulk.apply(self.texts[name], item['changes'][name])
        self.assertEqual(stale, [])
        return text

    def measured(self):
        return [set(call[0][1]) for call in self.measure.call_args_list]

    def test_the_gate_gets_one_marked_stub_for_the_open_function(self):
        count, _, (item,) = self.step()
        text = self.offered(item)
        self.assertEqual((count, item['id'], text.count('\n'), text.count('RECON:')), (1, 'context:a.cpp', 3, 1))
        # The mark names the original function which the file lacks.
        self.assertIn('\nstatic int stub_1(int*) /* RECON: stub 9:2 */ { int a[40]; a[0] = 0; a[1] = 0; stub_1(a);', text)
        self.assertEqual(bulk_context.remove(text), (self.texts['a.cpp'], {1: 2}))

    def test_results_are_measured_again_only_for_another_input(self):
        self.step()
        self.step()
        self.assertEqual(self.measured(), [{'a', 'b'}])
        # A header changed, but the objects did not, apart from the names of anonymous namespaces.
        self.hashes['src/a.h'] = 2
        self.build('a', anonymous='M2Lc3a')
        self.step()
        self.assertEqual(self.measured(), [{'a', 'b'}])
        self.hashes['src/a.h'] = 3
        self.build('a', code=b'c0de')
        self.step()
        self.texts['b.cpp'] += '// More.\n'
        self.step()
        self.pins.return_value = 'other'
        self.step()
        self.assertEqual(self.measured(), [{'a', 'b'}, {'a'}, {'b'}, {'a', 'b'}])

    def test_results_are_measured_again_for_another_compilation_or_scoring_rule(self):
        self.step()
        # The compiler receives a file under the name of its record or with a seed. Neither changes the object
        # apart from names which the comparison of objects leaves out.
        self.snapshot.units['a']['path'] = 'src/A.cpp'
        self.step()
        self.snapshot.units['b']['seed'] = '0123abcd'
        self.step()
        self.step()
        with patch.object(bulk, 'SCORING', bulk.SCORING+1):
            self.step()
        self.assertEqual(self.measured(), [{'a', 'b'}, {'a'}, {'b'}, {'a', 'b'}])

    def test_with_judge_hosts_results_are_measured_again_for_other_code_between_a_host_and_its_rows(self):
        self.step()
        with patch.object(judge_hosts, 'transport', return_value='other'):
            self.step()
        self.snapshot.corpus.config.data = dict(judge_hosts=dict(hosts=[dict(
            host='judge@first.example', identity_file='/keys/first', root='/home/judge/recon-judge', workers=1)]))
        self.step()
        self.step()
        with patch.object(judge_hosts, 'transport', return_value='other'):
            self.step()
        self.assertEqual(self.measured(), [{'a', 'b'}, {'a', 'b'}, {'a', 'b'}])

    def test_stubs_in_a_file_do_not_change_its_results(self):
        self.step()
        self.texts['a.cpp'] = bulk_context.insert(self.texts['a.cpp'], {1: bulk_context.stub(1, 2, '9:2')})
        self.build('a', code=b'with a stub')
        self.step()
        self.assertEqual(self.measured(), [{'a', 'b'}])

    def test_a_pass_measures_a_bounded_number_of_files(self):
        with patch.object(bulk_context, 'FILES', 1):
            self.step()
            self.step()
            self.step()
        self.assertEqual(self.measured(), [{'a'}, {'b'}])

    def test_a_pass_offers_a_bounded_number_of_files(self):
        self.unit('c', 10)
        self.unit('d', 20)
        self.assertEqual([i['id'] for i in self.step()[2]], ['context:a.cpp', 'context:c.cpp', 'context:d.cpp'])
        with patch.object(bulk_context, 'FILES', 2):
            self.assertEqual([i['id'] for i in self.step()[2]], ['context:a.cpp', 'context:c.cpp'])

    def test_stubs_without_an_effect_are_tried_once(self):
        count, _, items = self.step(dict(a=self.snapshot.scores['a']))
        self.assertEqual((count, items), (0, []))
        self.assertEqual([(r['outcome'], r.get('final')) for r in self.planner.history['context:a.cpp']],
                         [('no function becomes exact', True)])
        count, trial, items = self.step()
        self.assertEqual((count, trial.called, items), (0, False, None))

    def test_a_refusal_of_the_gate_is_final_and_a_proposal_which_it_did_not_try_comes_again(self):
        count, _, _ = self.step(refuse={'context:a.cpp': 'conflicts with other edits, not tried alone'})
        self.assertEqual((count, self.planner.history), (0, {}))
        count, _, items = self.step(refuse={'context:a.cpp': 'loses 1 exact functions or breaks 0 files'})
        self.assertEqual((count, len(items)), (0, 1))
        count, trial, _ = self.step()
        self.assertEqual((count, trial.called), (0, False))
        self.assertEqual([r.get('final') for r in self.planner.history['context:a.cpp']], [True])

    def test_present_stubs_which_are_as_good_stay(self):
        self.texts['a.cpp'] = bulk_context.insert(self.texts['a.cpp'], {1: bulk_context.stub('old', 2)})
        self.assertEqual(bulk_context.propose(self.snapshot, self.planner), [])

    def test_a_stub_which_is_no_longer_needed_is_removed(self):
        bare = self.texts['a.cpp']
        self.texts['a.cpp'] = bulk_context.insert(bare, {1: bulk_context.stub('old', 5)})
        self.snapshot.scores['a'] = [['zero', 1, 8, 'exact', 100], ['f', 3, 16, 'exact', 100]]
        self.snapshot.exact = {1: 8, 3: 16}
        self.tables['a'] = results((1, lambda p: [1], same), (3, lambda p: [3], same))
        # However many other offers for the file failed before.
        self.planner.history['context:a.cpp'] = [dict(stamp=f'other {n}', outcome='refused', final=True)
                                                 for n in range(4*bulk_work.ATTEMPTS)]
        # No function becomes exact, and the proposal reaches the gate all the same.
        count, _, (item,) = self.step()
        self.assertEqual((count, self.offered(item)), (1, bare))

    def test_the_order_of_the_original_is_offered_without_a_stub_where_it_is_enough(self):
        self.swapped(late=(2, same), early=(None, lambda p: 2))
        count, _, (item,) = self.step()
        self.assertEqual((count, self.offered(item)), (1, IN_ORDER))

    def test_the_stubs_alone_are_the_next_offer_after_a_refused_order(self):
        self.swapped(late=(2, same), early=(None, lambda p: 2))
        self.step(refuse={'context:a.cpp': 'loses 1 exact functions or breaks 0 files'})
        _, _, (item,) = self.step()
        self.assertEqual(self.offered(item), bulk_context.insert(SWAPPED, {0: bulk_context.stub(0, 2, '9:3')}))
        self.step(dict(a=self.snapshot.scores['a']))
        self.assertEqual(bulk_context.propose(self.snapshot, self.planner), [])

    def test_of_two_equal_ways_the_order_of_the_original_comes_first(self):
        self.swapped(late=(2, same), early=(None, same))
        _, _, (item,) = self.step()
        self.assertEqual(self.offered(item), bulk_context.insert(IN_ORDER, {1: bulk_context.stub(1, 2, '9:3')}))

    def test_an_order_which_takes_more_stubs_is_not_the_first_offer(self):
        self.swapped(late=(2, lambda p: 3), early=(3, lambda p: 5), exact=())
        _, _, (item,) = self.step()
        self.assertEqual(self.offered(item), bulk_context.insert(SWAPPED, {0: bulk_context.stub(0, 2, '9:3')}))

    def test_a_stub_follows_the_unfinished_function_instead_of_the_exact_original_predecessor(self):
        self.texts['a.cpp'] = 'int u() { return 0; }\n\nint e() { return 1; }\n\nint n() { return 2; }\n'
        self.snapshot.scores['a'] = [['u', 1, 8, 'different', 90], ['e', 2, 8, 'exact', 100],
                                     ['n', 3, 16, 'different', 95]]
        self.snapshot.exact = {2: 8}
        self.tables['a'] = results((1, lambda p: [], same), (2, lambda p: [2], same), (3, lambda p: [3]*(p == 2), same))
        _, _, (item,) = self.step()
        # The stub stands for the unfinished function, which the mark names.
        self.assertEqual(self.offered(item),
                         bulk_context.insert(self.texts['a.cpp'], {1: bulk_context.stub(1, 2, '9:1')}))

    def test_a_function_which_one_file_gains_is_not_counted_for_the_next(self):
        self.unit('c', 10)
        self.snapshot.scores['c'][1][1] = 3
        self.tables['c'] = results((11, lambda p: [11], same), (3, lambda p: [3]*(p == 2), same))
        self.assertEqual([i['id'] for i in self.step()[2]], ['context:a.cpp'])

    def test_a_function_which_one_file_gives_up_is_kept_by_the_next(self):
        # Both files have function 1 exact. A stub before the first function gains it and costs function 1.
        for key, new in (('a', 2), ('c', 6)):
            self.unit(key)
            self.snapshot.scores[key] = [['f', new, 16, 'different', 95], ['zero', 1, 8, 'exact', 100]]
            self.tables[key] = results((0x10, lambda p, new=new: [new]*(p == 2), same), (0x20, lambda p: [1]*(p == 0), same))
        first, second = self.step()[2]
        self.assertEqual(bulk_context.remove(self.offered(first))[1], {0: 2})
        self.assertEqual(bulk_context.remove(self.offered(second, 'c.cpp'))[1], {0: 2, 1: 0})


class Boxed(unittest.TestCase):
    """The time box of a pass which can send requests stops the measurement before a place. The units of Step."""
    build, unit, original = Step.build, Step.unit, Step.original

    def setUp(self):
        Step.setUp(self)
        self.now, self.places = [0.0], []
        self.measure.side_effect = MEASURE

        def trial(snapshot, probes, area, keys):
            # Each place takes a second. The probe of b does not compile.
            self.places.append(sorted(keys))
            self.now[0] += 1
            return {}, {key: dict(folder=self.root/key) for key in keys}, {key: [] for key in keys if key != 'b'}
        self.enterContext(patch.object(bulk, 'trial', side_effect=trial))
        self.enterContext(patch.object(bulk, 'scoring', return_value=nullcontext()))
        self.enterContext(patch.object(bulk_context, 'read', side_effect=lambda path, scored: len(self.places)))
        self.enterContext(patch.object(bulk_context, 'log'))

    def box(self, seconds):
        return bulk_work.Box(seconds, lambda: self.now[0])

    def test_a_measurement_goes_on_at_the_place_where_the_box_stopped_it(self):
        texts = {'a': self.texts['a.cpp'], 'b': self.texts['b.cpp']}
        self.assertEqual(MEASURE(self.snapshot, texts, self.box(2)), dict(a=[1, 2], b=[]))
        self.assertEqual(self.places, [['a', 'b'], ['a']])
        # A unit whose probe did not compile is not measured again. A unit which the box stopped before its first
        # place is left out.
        self.assertEqual(MEASURE(self.snapshot, texts, self.box(0)), {})
        table = MEASURE(self.snapshot, dict(a=texts['a']), partial=dict(a=[1, 2]))
        self.assertEqual(table, dict(a=list(range(1, 3))+list(range(3, bulk_context.PLACES+1))))

    def test_the_tables_of_a_stopped_measurement_are_kept_for_the_next_pass(self):
        texts = {'a': self.texts['a.cpp'], 'b': self.texts['b.cpp']}
        self.assertEqual(bulk_context._tables(self.snapshot, ['a', 'b'], texts, self.box(3)), {})
        saved = bulk.read(bulk.folder(self.snapshot.corpus.config, 'context')/'a.json', {})
        self.assertEqual((saved['done'], saved['table']), (3, [1, 2, 3]))
        # Without a box the next pass measures the places which are left, and only those.
        tables = bulk_context._tables(self.snapshot, ['a', 'b'], texts)
        self.assertEqual((tables, self.places[3:]), (dict(a=list(range(1, bulk_context.PLACES+1))),
                                                     [['a']]*(bulk_context.PLACES-3)))
        self.assertEqual(bulk_context._tables(self.snapshot, ['a', 'b'], texts), tables)
        self.assertEqual(len(self.places), bulk_context.PLACES)

    def test_a_used_box_ends_each_local_step_at_once(self):
        # The steps see nothing of the snapshot but the box.
        snapshot = SimpleNamespace(corpus=SimpleNamespace(config=SimpleNamespace(local_box=self.box(0))))
        self.assertEqual([step.align(snapshot, self.planner) for step in (bulk_lines, bulk_counters, bulk_context)],
                         [0, 0, 0])
        self.assertEqual(self.places, [])

    def test_known_results_are_offered_before_others_are_measured(self):
        self.snapshot.corpus.config.local_box = self.box(5)
        calls = []
        propose = bulk_context.propose

        def proposed(snapshot, planner, box=None, measured=True):
            found = propose(snapshot, planner, box, measured)
            calls.append((measured, [key for _, _, key, _ in found]))
            return found
        with patch.object(bulk_context, 'propose', side_effect=proposed), \
                patch.object(bulk, 'accept', side_effect=lambda snapshot, items: ([], {})):
            bulk_context.align(self.snapshot, self.planner)
        # Nothing was known. The measurement of a took the box, so its offer waits for the next pass.
        self.assertEqual(calls, [(False, []), (True, [])])
        self.assertEqual(self.places, [['a', 'b']]+[['a']]*4)


    def test_tables_which_a_measurement_finishes_as_the_box_ends_are_offered_by_the_next_pass(self):
        def measure(snapshot, texts, box=None, partial=None):
            # The whole measurement takes the second of the box.
            self.now[0] += 1
            return {key: self.tables.get(key, []) for key in texts}
        self.measure.side_effect = measure
        self.assertEqual(bulk_context.propose(self.snapshot, self.planner, self.box(1)), [])
        self.assertEqual([key for _, _, key, _ in bulk_context.propose(self.snapshot, self.planner)], ['a'])
        self.assertEqual(self.measure.call_count, 1)


class Candidates(unittest.TestCase):
    def test_files_of_the_compiler_with_open_functions_or_stubs_are_tried(self):
        texts = dict.fromkeys(('big', 'open', 'far', 'equal', 'other', 'console', 'done', 'elsewhere'), 'int f();\n')
        texts['stubs'] = 'int f();\n'+bulk_context.stub(END, 1)
        rows = dict(big=[['f', 1, 400, 'different', 90]], open=[['f', 2, 16, 'different', 95]],
                    far=[['f', 3, 400, 'different', 50]], equal=[['f', 4, 400, 'unverified', 100]],
                    other=[['f', 5, 400, 'different', 95]], console=[['f', 6, 400, 'different', 95]],
                    done=[['f', 7, 400, 'exact', 100]], elsewhere=[['f', 7, 400, 'different', 95]],
                    stubs=[['f', 8, 400, 'exact', 100]])
        units = {key: dict(name=f'src/{key}', origin='reference', set='cpp') for key in rows}
        units['other']['set'], units['console']['origin'] = 'c', 'console'
        snapshot = SimpleNamespace(corpus=SimpleNamespace(text=texts.get), units=units, scores=rows, exact={7: 400, 8: 400})
        self.assertEqual(bulk_context.candidates(snapshot), ['big', 'open', 'stubs'])


class Scores(unittest.TestCase):
    def test_a_stub_has_no_row_and_so_no_place_in_the_ledger(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        symbols = [SimpleNamespace(name=n, kind=2, section=1) for n in ('f', '_Z6stub_0Pi', '_ZN4game8stub_endEPi')]
        judge = SimpleNamespace(compare=lambda name: dict(original=dict(address=1), original_size=8, state='exact',
                                                          percentage=100))
        with patch.object(bulk_rows, '_names', {'f': [None]}), patch('match.function.Judge', return_value=judge), \
                patch.object(bulk.ELF, 'read', return_value=SimpleNamespace(symtab=symbols)):
            rows = bulk._score((str(root/'unit.o'), 1, 'stamp'))
        self.assertEqual(rows, [['f', 1, 8, 'exact', 100]])
        units, builds = dict(a=dict(origin='reference', record='9:1', name='src/a.cpp')), dict(a=dict(object_sha256='o'))
        self.assertEqual([r['name'] for r in bulk.ledger(None, units, builds, dict(a=rows))], ['f'])

    def test_the_proof_of_the_unit_judge_gives_a_stub_no_row(self):
        # The unit judge only confirms rows of original functions, which the function judge found equal.
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        symbols = [SimpleNamespace(name=n, kind=2, section=1) for n in ('f', '_Z6stub_0Pi', '_ZN4game8stub_endEPi')]
        judge = SimpleNamespace(compare=lambda name: dict(original=dict(address=1), original_size=8, state='unverified',
                                                          percentage=100))
        proved = {('f', 1), ('_Z6stub_0Pi', 1), ('_ZN4game8stub_endEPi', 1)}
        with patch.object(bulk_rows, '_names', {'f': [None]}), patch('match.function.Judge', return_value=judge), \
                patch.object(bulk.ELF, 'read', return_value=SimpleNamespace(symtab=symbols)), \
                patch.object(bulk_rows, 'proved', return_value=proved):
            rows = bulk._score((str(root/'unit.o'), 1, 'stamp'))
        self.assertEqual(rows, [['f', 1, 8, 'exact', 100.0]])


class Marks(unittest.TestCase):
    def test_an_installation_keeps_the_mark_of_a_stub_and_adds_none_to_it(self):
        # The stub shares a line with the exact function or with the open one, or has the line after the last.
        for number, line in ((0, 1), (1, 2), (END, 3)):
            text = bulk_context.insert('int f() { return 1; }\nint g() { return 1; }\n',
                                       {number: bulk_context.stub(number, 1, '9:4')})
            self.assertEqual(bulk_marks.strip(text), text)
            root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
            (root/'src').mkdir()
            (root/'src/a.cpp').write_text(text)
            (root/'unit.o').write_text('')
            config = SimpleNamespace(original=lambda name: root/'program')
            snapshot = SimpleNamespace(corpus=SimpleNamespace(root=root, config=config),
                                       units=dict(a=dict(name='src/a.cpp', path='src/a.cpp', record='9:1')),
                                       scores=dict(a=[['f', 1, 8, 'exact', 100], ['g', 2, 8, 'different', 90]]))
            image = SimpleNamespace(symtab=[SimpleNamespace(name=n, kind=2, value=v, table=9, index=v)
                                            for n, v in (('f', 1), ('g', 2))])
            places = {'f': ('/checkout/src/a.cpp', 1), 'g': ('/checkout/src/a.cpp', 2),
                      f'_Z{len(str(number))+5}stub_{number}Pi': ('/checkout/src/a.cpp', line)}
            with self.subTest(number=number), patch.object(bulk_marks.ELF, 'read', return_value=image), \
                    patch.object(bulk_marks, 'positions', return_value=places), \
                    patch.object(bulk_marks, '_debug', return_value=dict(a=dict(status='ok', folder=root))):
                marks = bulk_marks.source(snapshot, ['a'], ['src/a.cpp'])['src/a.cpp']
                marked = bulk_marks.annotate(text, marks, '9:1', ['9:5 h'])
                self.assertEqual(marked.count('RECON:'), 4)
                self.assertTrue(marked.startswith('/* RECON: partial 9:1 */ '))
                self.assertIn(f'static int stub_{number}(int*) /* RECON: stub 9:4 */ {{ int a[40];', marked)
                self.assertIn('int g() /* RECON: different 9:2 */ {', marked)
                # Every line ends, also the stub at the end before the missing functions.
                self.assertTrue(marked.endswith('}\n/* RECON: missing 9:5 h */\n'))
                self.assertEqual(bulk_marks.strip(marked), text)


class Workers(unittest.TestCase):
    def planner(self, text):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        planner = object.__new__(bulk_work.Planner)
        tiers = dict(small=dict(models=['m'], attempts=3, batch=8))
        planner.corpus = SimpleNamespace(config=SimpleNamespace(root=root, data=dict(tiers=tiers)), text={'a.cpp': text}.get,
                                         closure=lambda name: {name}, printed={})
        planner.floor, planner.locals, planner._absent, planner._sources = bulk_work.FLOOR, set(), dict(a={}), {}
        planner._showable, planner.unshown = {}, {}
        planner.snapshot = SimpleNamespace(units=dict(a=dict(name='src/a.cpp', origin='reference')), exact={1: 8},
                                           builds=dict(a=dict(errors='a.cpp:2: error: syntax error\n')),
                                           scores=dict(a=[['zero', 1, 8, 'exact', 100], ['before', 4, 50, 'different', 90]]))
        planner.history = {}
        return planner

    def test_a_request_which_shows_a_stub_says_what_it_is(self):
        job = dict(kind='build', name='a.cpp', units=['a'], target='build:a.cpp', stamp='s')
        text = 'int zero() { return 0; }\nint f() { return 1 }\n'
        plain = self.planner(text).prompt(job)
        self.assertIn(text, plain)
        self.assertNotIn('stub', plain)
        marked = bulk_context.insert(text, {1: bulk_context.stub(1, 2, '9:4')})
        shown = self.planner(marked).prompt(job)
        self.assertIn(marked, shown)
        self.assertTrue(shown.endswith(bulk_context._NOTE))
        for words in ('marked "RECON: stub"', 'not source of the program', 'missing, unfinished or elsewhere',
                      'a function which\nthe original does not have', 'Leave each stub as it is',
                      'Never write, copy or move one', 'no longer needs it'):
            self.assertIn(words, shown)

    def test_a_pass_of_the_loop_runs_the_step_after_those_which_free_its_functions(self):
        calls, summary = [], dict(functions_exact=1, code_bytes_exact=8)
        # No batch of an earlier pass is open.
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()

        def step(name, count):
            return patch.object(getattr(bulk_work, name), 'align', side_effect=lambda s, p: calls.append(name) or count)
        with patch.object(bulk, 'measure', side_effect=lambda config: calls.append('measure') or (None, summary)), \
                patch.object(bulk_work, 'Planner'), patch.object(bulk_work.auto_advance, '_paused', return_value=False), \
                step('bulk_lines', 0), step('bulk_counters', 0), step('bulk_join', 0), step('bulk_shared', 0), \
                step('bulk_iostream', 0), step('bulk_context', 1), step('bulk_place', 0):
            result = bulk_work.advance(SimpleNamespace(root=root))
        # Without a request budget a pass asks nothing.
        self.assertEqual((result['status'], result['jobs']), ('idle', 0))
        # The stream objects come after the joined sources and the shared causes, the register places after them and
        # the claims of units last. A step which changed something is measured before the next one.
        self.assertEqual(calls, ['measure', 'bulk_lines', 'bulk_counters', 'bulk_join', 'bulk_shared', 'bulk_iostream',
                                 'bulk_context', 'measure', 'bulk_place'])

    def test_the_open_function_of_a_file_with_stubs_stays_a_task(self):
        planner = self.planner(bulk_context.insert('int before() { return 0; }\nint zero() { return 0; }\n',
                                                   {1: bulk_context.stub(1, 2, '9:4')}))
        planner.history = {'context:a.cpp': [dict(stamp='s', outcome='no function becomes exact', final=True)]}
        job, = planner.near()
        self.assertEqual([row[1] for row in job['functions']], ['before'])


class Placeholders(unittest.TestCase):
    LINE = 'namespace game { int Kit::total() const /* RECON: placeholder */ { } }\n'

    def test_a_placeholder_is_no_definition_and_stays_at_the_end(self):
        text = ORDER+self.LINE
        self.assertEqual(bulk_context.definitions(text), bulk_context.definitions(ORDER))
        arranged, moved = bulk_context.arrange(text, ADDRESSES)
        self.assertEqual((arranged, moved), (ORDERED+self.LINE, {0: 1, 1: 2, 2: 0, 3: 4, 4: 3}))
        stubbed = bulk_context.insert(text, {0: bulk_context.stub(0, 2), END: bulk_context.stub(END, 1)})
        self.assertTrue(stubbed.split('\n')[-2].startswith('static int stub_end'))
        self.assertEqual(stubbed.split('\n')[-3], self.LINE.rstrip('\n'))

    def test_a_placeholder_gets_no_note_of_stubs(self):
        self.assertEqual(bulk_context.note(ORDER+self.LINE), '')

    def test_the_note_of_stubs_does_not_speak_of_placeholders(self):
        # A request can show both, and the note of placeholders asks for the opposite.
        self.assertNotIn('placeholder', bulk_context.note('/* RECON: stub */'))


if __name__ == '__main__':
    unittest.main()
