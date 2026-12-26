"""Tests of the two changes to whole files. All code and every symbol table here is invented."""
import types
import unittest

from recon import emission as unit


def symbol(index, name, value=0, binding=unit.GLOBAL, section=1, kind=unit.FUNCTION):
    return types.SimpleNamespace(table=7, index=index, name=name, value=value, binding=binding, section=section,
                                 kind=kind)


def program(*rows):
    return unit.Program(types.SimpleNamespace(symtab=rows))


def compiled(*names, binding=unit.GLOBAL):
    """The functions of an object in the order of the names."""
    return [unit.Compiled(name, binding, 3, 16*place) for place, name in enumerate(names)]


OPEN, SELL, CLOSE = '_ZN4Shop4openEv', '_ZN4Shop4sellEi', '_ZN4Shop5closeEv'
FILE = '''#include "Shop.h"

// Opens the door.
void Shop::open() /* recon:slot_7_1 */ { m_open = true; } /* end:slot_7_1 */

int Shop::sell(int count) /* recon:slot_7_2 */
{
    return m_stock -= count;
} /* end:slot_7_2 */  // checked

void Shop::close() { m_open = false; }
'''


class NameTest(unittest.TestCase):
    def test_plain_names_come_apart(self):
        for name, parts in ((OPEN, ('Shop', 'open')), ('_ZNK4Shop4sizeEv', ('Shop', 'size')),
                            ('_ZN4town4Shop4openEv', ('town', 'Shop', 'open')), ('_Z4ringv', ('ring',)),
                            ('_ZeqRK4ShopS1_', ('operator==',)), ('_ZN4ShopaSERKS_', ('Shop', 'operator=')),
                            ('_ZN4ShopixEi', ('Shop', 'operator[]')), ('main', ('main',))):
            self.assertEqual(unit.identifiers(name), (parts, name))

    def test_the_copies_of_a_constructor_or_destructor_share_a_name(self):
        for one, other, kind in (('_ZN4ShopC1Ei', '_ZN4ShopC2Ei', unit.CONSTRUCTOR),
                                 ('_ZN4ShopD1Ev', '_ZN4ShopD0Ev', unit.DESTRUCTOR)):
            self.assertEqual(unit.identifiers(one)[0], ('Shop', kind))
            self.assertEqual(unit.identifiers(one), unit.identifiers(other))
        self.assertNotEqual(unit.identifiers('_ZN4ShopC1Ei')[1], unit.identifiers('_ZN4ShopC1Ev')[1])

    def test_everything_else_is_not_read(self):
        for name in ('_ZN4ShopI4DoorE4openEv', '_ZSt4cout', '_ZNSt6vectorIiE4sizeEv', '_ZN4ShopcvbEv', '_Z3minIiET_S0_',
                     '_ZN22_GLOBAL__N_a.cppabcdef4ringEv', '_ZZN4Shop4openEvE5count', '_ZN99Shop4openEv', '_Z', '_ZN',
                     '_ZN4Shop4open', '4Shop', ''):
            self.assertIsNone(unit.identifiers(name), name)


class ReadTest(unittest.TestCase):
    def functions(self, text):
        return [item.names for item in unit.read(text) if item.kind == 'function']

    def test_plain_definitions_are_found_among_other_things(self):
        text = '''#include "Shop.h"
using namespace town;
namespace street = town::street;
class Door { public: void shut() { } };
enum Size { small = 1, big };
static const int limits[] = { f(1), 2 };
struct Pair { int a; } pair = { 1 };
typedef struct { int a; } Other;
int ring(int);
typedef void (*Bell)(int);
template <class T> T pick(T a) { return a; }
extern "C" { void bell(); }
void Shop::open() { if (m_open) { ring(1); } }
Shop::Shop(int size) : Base(size), m_size(size) { }
Shop::~Shop() { }
bool operator==(const Shop& a, const Shop& b) { return true; }
Shop& Shop::operator=(const Shop& other) { return *this; }
int Shop::operator()(int a) { return a; }
void* Shop::operator new[](unsigned int size) { return 0; }
const Map<Door*, 4>& town::Shop::doors(const Door* a, int (*b)(int, char), int c[2], ...) const { return m_doors; }
inline unsigned long ring() { return 1; }
'''
        self.assertEqual(self.functions(text), [
            ('Shop', 'open'), ('Shop', unit.CONSTRUCTOR), ('Shop', unit.DESTRUCTOR), ('operator==',),
            ('Shop', 'operator='), ('Shop', 'operator()'), ('Shop', 'operatornew[]'), ('town', 'Shop', 'doors'),
            ('ring',)])
        self.assertEqual([item.names for item in unit.read(text) if item.kind == 'alias'],
                         [('street', 'town', 'street')])

    def test_a_head_that_holds_anything_else_is_not_read(self):
        for head in ('template <class T> void f()', 'template <> int f<int>()', 'int Door<int>::f()', 'int ::f()',
                     'f()', 'Shop::f()', 'int Shop::Shop()', 'void f(int a = 1)', 'void Shop::f(int a, int b = 1)',
                     'Shop::Shop(int a = 1)', 'int Shop::operator()(int a, int b = 1)', 'Shop::operator bool() const',
                     'struct Door* f()', 'void f(struct Door* a)', 'enum Size f()', 'void f() throw()', 'f() const',
                     'ALIGN(1) int f()', 'ALIGN(1) const int f()', 'static ALIGN(1) const int f(int a)',
                     '__attribute__((unused)) int f()', '__attribute((unused)) const int f()', 'int f() ALIGN(1)',
                     'int (f)()', 'const Door (*f(int a))(int)', 'static Door (*f(int a))(int)',
                     'bool (operator<)(Door a)', 'bool operator and(Door a, Door b)', 'extern "C" void f()',
                     'DEFINE(Shop, f)', 'static DEFINE(f)', 'BEGIN void Shop::f()', 'BEGIN const int Shop::f()',
                     'BEGIN Door* Shop::f()', 'BEGIN Shop::Shop()', 'void EXPORT f()', 'int* CALLED f()',
                     'Row<int> CALLED f()', 'unsigned BEGIN f()',
                     'class Box : public Row<sizeof(int)>', 'static struct Impl : Row<sizeof(int)>, Base',
                     'void f() try', 'class ALIGN(4) Box', 'typename Shop::Size f()', 'void Shop::f() : m_a(1)'):
            items = unit.read('%s { }\nvoid Shop::open() { }\n' % head)
            self.assertEqual([item.kind for item in items], ['barrier', 'function'], head)

    def test_scopes_and_storage(self):
        items = unit.read('namespace town { namespace { static int ring() { return 1; } } '
                          'inline void Shop::open() { } }')
        self.assertEqual([(item.scope, sorted(item.storage)) for item in items if item.kind == 'function'],
                         [(('town', ''), ['static']), (('town',), ['inline'])])
        self.assertEqual([item.kind for item in items],
                         ['border', 'border', 'function', 'border', 'function', 'border'])

    def test_a_definition_takes_its_comment_and_its_marker_along(self):
        items = [FILE[item.start:item.end] for item in unit.read(FILE) if item.kind == 'function']
        self.assertTrue(items[0].startswith('// Opens') and items[0].endswith('/* end:slot_7_1 */'))
        self.assertTrue(items[1].startswith('int Shop') and items[1].endswith('// checked'))
        self.assertEqual([item.slot for item in unit.read(FILE)], ['', '7:1', '7:2', ''])

    def test_a_comment_belongs_to_what_stands_right_below_it(self):
        for text, start in (('int a;\n\n// one\n// two\nvoid f() { }', '// one'), ('// far\n\nvoid f() { }', 'void'),
                            ('int a; // of a\nvoid f() { }', 'void'),
                            ('int a;\n/* one\n   two */\nvoid f() { }', '/* one'),
                            ('int a;\n/* same line */ void f() { }', 'void')):
            self.assertTrue(text[unit.read(text)[-1].start:].startswith(start), text)

    def test_text_that_cannot_be_divided_is_refused(self):
        for text in ('void f() { ', 'void f() { } }', 'int a', '/* open', 'int a = "x;', 'int \u00e4;',
                     '#define A \\\n 1', 'namespace a { void f() { }', 'namespace a { int b }',
                     'void f() {\n#ifdef A\n}\n#endif\n', 'void f() /* recon:slot_7_1 */ { }',
                     'void f() /* recon:slot_7_1 */ { } /* end:slot_7_2 */', 'void f() { } /* end:slot_7_1 */',
                     'void f() /* recon:slot_7_1 */ { } int a; /* end:slot_7_1 */', 'int a /* recon:slot_7_1 */;',
                     'struct Shop { void f() /* recon:slot_7_1 */ { } /* end:slot_7_1 */ };',
                     'void f() <% }', 'void f() { int a<:1]; }', 'void f() { } // why??/', 'int a = b??!b;',
                     '%:define A\nvoid f() { }', 'extern "C" { void f() { } }',
                     'extern "C++" { struct Door { int a; }; }'):
            with self.assertRaises(unit.Unclear, msg=text):
                unit.read(text)
        for text in ('void f() { a = b < ::c; ring("??x<%"); } // <%', 'namespace ::;'):
            unit.change(text, [], program())

    def test_a_macro_that_can_hide_a_definition_is_refused(self):
        for text in ('#define END } void f() {\n', '#define STATE int g() { return 1; }\nSTATE\nvoid Shop::f() { }\n',
                     '#define STATE int g() { return 1; }\nSTATE int a;\n',
                     '#define NAME f\nint NAME() { return 1; }\n',
                     '#define NAME f\nint Shop::NAME() { return 1; }\n', '#define A(x) x\nA(void f() { });\n',
                     '#define ONE TWO\n#define TWO void f() { }\nONE int a;\n',
                     '#define STATE void g() { }\nint a[] = { 1 } STATE;\n',
                     '#define STATE void g() { }\nextern "C" { STATE }\n',
                     '#define NAME a { void g() { } } namespace b\nnamespace NAME { void f() { } }\n'):
            with self.assertRaises(unit.Unclear, msg=text):
                unit.read(text)
        for text in ('#define CHECK(x) if (!(x)) { fail(); }\nvoid f() { CHECK(1); }\n',
                     '#define CHECK(x) if (!(x)) { fail(); }\nstruct Door { void g() { CHECK(1); } };\nvoid f() { }\n',
                     '#define SIZE 4\nint a[SIZE];\nvoid f() { }\n', '#define WIN32\nvoid f() { }\n',
                     '#define SIZE 4\nShop::operator bool() const { return m_a < SIZE; }\nvoid f() { }\n'):
            self.assertEqual(self.functions(text), [('f',)], text)


class ChangeTest(unittest.TestCase):
    def test_a_file_like_the_original_stays_as_it_is(self):
        change = unit.change(FILE, compiled(OPEN, SELL, CLOSE),
                             program(symbol(1, OPEN, 10), symbol(2, SELL, 20), symbol(3, CLOSE, 30)))
        self.assertEqual(change, (FILE, 0, 0, {}, ''))

    def test_the_word_goes_to_functions_that_the_original_holds_weak_or_not_at_all(self):
        rows = symbol(1, OPEN, 10), symbol(2, SELL, 20)
        for more in ((), (symbol(3, CLOSE, 5, unit.WEAK),)):
            change = unit.change(FILE, compiled(OPEN, SELL, CLOSE), program(*rows, *more))
            self.assertEqual((change.words, change.moved, change.unclear, change.kept), (1, 0, {}, ''))
            self.assertEqual(change.text, FILE.replace('void Shop::close', 'inline void Shop::close'))
            self.assertTrue(unit.same(FILE, change.text))

    def test_a_marked_body_never_gets_the_word(self):
        change = unit.change(FILE, compiled(OPEN, SELL, CLOSE), program(symbol(3, CLOSE, 30)))
        self.assertEqual((change.text, change.words), (FILE, 0))

    def test_a_weak_function_of_the_compiled_file_is_left_alone(self):
        text = 'inline void Shop::close() { }\n'
        self.assertEqual(unit.change(text, compiled(CLOSE, binding=unit.WEAK), program()).text, text)

    def test_a_function_that_the_original_keeps_local_is_counted(self):
        change = unit.change('void ring() { }', compiled('_Z4ringv'), program(symbol(1, '_Z4ringv', 1, unit.LOCAL)))
        self.assertEqual((change.words, change.unclear), (0, {unit.STATIC: 1}))

    def test_definitions_take_the_order_of_the_addresses(self):
        change = unit.change(FILE, compiled(OPEN, SELL, CLOSE),
                             program(symbol(1, OPEN, 30), symbol(2, SELL, 20), symbol(3, CLOSE, 10)))
        self.assertEqual((change.words, change.moved, change.kept), (0, 2, ''))
        self.assertEqual(change.text, '''#include "Shop.h"

void Shop::close() { m_open = false; }

int Shop::sell(int count) /* recon:slot_7_2 */
{
    return m_stock -= count;
} /* end:slot_7_2 */  // checked

// Opens the door.
void Shop::open() /* recon:slot_7_1 */ { m_open = true; } /* end:slot_7_1 */
''')
        self.assertTrue(unit.same(FILE, change.text))

    def test_each_change_can_be_left_out(self):
        rows = program(symbol(1, OPEN, 30), symbol(2, SELL, 20))
        both = unit.change(FILE, compiled(OPEN, SELL, CLOSE), rows)
        self.assertEqual((both.words, both.moved), (1, 2))
        one = unit.change(FILE, compiled(OPEN, SELL, CLOSE), rows, order=False)
        other = unit.change(FILE, compiled(OPEN, SELL, CLOSE), rows, words=False)
        self.assertEqual((one.words, one.moved, other.words, other.moved), (1, 0, 0, 2))

    def test_all_copies_of_a_constructor_count_as_one_definition(self):
        text = 'void Shop::open() { }\nShop::Shop() { }\nShop::~Shop() { }\n'
        names = compiled(OPEN, '_ZN4ShopC2Ev', '_ZN4ShopC1Ev', '_ZN4ShopD2Ev', '_ZN4ShopD1Ev', '_ZN4ShopD0Ev')
        change = unit.change(text, names, program(
            symbol(1, '_ZN4ShopC1Ev', 10), symbol(2, '_ZN4ShopC2Ev', 20), symbol(3, OPEN, 30),
            symbol(4, '_ZN4ShopD1Ev', 5, unit.WEAK), symbol(5, '_ZN4ShopD0Ev', 6, unit.WEAK)))
        self.assertEqual(change.text, 'Shop::Shop() { }\nvoid Shop::open() { }\ninline Shop::~Shop() { }\n')

    def test_one_ordinary_copy_keeps_the_whole_definition_ordinary(self):
        change = unit.change('Shop::~Shop() { }', compiled('_ZN4ShopD1Ev', '_ZN4ShopD0Ev'),
                             program(symbol(1, '_ZN4ShopD1Ev', 5), symbol(2, '_ZN4ShopD0Ev', 6, unit.WEAK)))
        self.assertEqual((change.words, change.unclear), (0, {}))

    def test_functions_of_one_name_are_told_apart_by_their_order(self):
        text = 'void Shop::sell(int) { one(); }\nvoid Shop::sell(char) { two(); }\n'
        names = compiled('_ZN4Shop4sellEi', '_ZN4Shop4sellEc')
        change = unit.change(text, names, program(symbol(1, '_ZN4Shop4sellEi', 10)))
        self.assertEqual(change.text, text.replace('void Shop::sell(char)', 'inline void Shop::sell(char)'))
        change = unit.change(text, names[:1], program())
        self.assertEqual((change.text, change.unclear), (text, {unit.COUNT: 1}))

    def test_a_marker_that_names_another_function_stops_the_match(self):
        text = 'void Shop::sell(int) /* recon:slot_7_2 */ { } /* end:slot_7_2 */\nvoid Shop::sell(char) { }\n'
        change = unit.change(text, compiled('_ZN4Shop4sellEi', '_ZN4Shop4sellEc'),
                             program(symbol(1, '_ZN4Shop4sellEi', 10), symbol(2, '_ZN4Shop4sellEc', 5)))
        self.assertEqual((change.words, change.unclear), (0, {unit.SLOT: 1}))

    def test_a_marker_gives_the_place_of_a_function_with_another_name(self):
        text = 'void Shop::close() { }\nvoid Shop::sell(char) /* recon:slot_7_2 */ { } /* end:slot_7_2 */\n'
        change = unit.change(text, compiled(CLOSE, '_ZN4Shop4sellEc'),
                             program(symbol(2, '_ZN4Shop4sellEi', 10), symbol(3, CLOSE, 20)))
        self.assertEqual((change.words, change.moved), (0, 2))
        self.assertTrue(change.text.startswith('void Shop::sell'))

    def test_names_reach_through_scopes_and_aliases(self):
        name = '_ZN4town4Shop5closeEv'
        for text in ('namespace town { void Shop::close() { } }', 'void town::Shop::close() { }',
                     'using namespace town; void Shop::close() { }', 'namespace t = town; void t::Shop::close() { }'):
            self.assertEqual(unit.change(text, compiled(name), program()).words, 1, text)
        for text in ('namespace city { void Shop::close() { } }', 'void Shop::shut() { }',
                     'namespace town { namespace { void close() { } } }', 'static void close() { }'):
            change = unit.change(text, compiled(name), program())
            self.assertEqual((change.words, change.unclear), (0, {unit.COUNT: 1}), text)

    def test_functions_of_an_unnamed_namespace_are_left_alone(self):
        change = unit.change('namespace { void ring() { } }', compiled('_ZN22_GLOBAL__N_a.cppabcdef4ringEv'), program())
        self.assertEqual((change.words, change.unclear), (0, {unit.NAME: 1}))

    def test_the_word_needs_the_very_function_to_be_weak_or_missing(self):
        text = 'void Shop::sell(int) { }\n'
        for rows, words in (((symbol(1, '_ZN4Shop4sellEj'),), 0),                  # perhaps the same one
                            ((symbol(1, '_ZN4Shop4sellERN22_GLOBAL__N_a.cppabcdef5LocalE'),), 0),
                            ((symbol(1, '_ZN4Shop4sellEj'), symbol(2, SELL, 5, unit.WEAK)), 1),
                            ((symbol(1, '_ZN4Shop4sellEj', 5, unit.WEAK),), 1), ((symbol(1, '_ZN4Door4sellEj'),), 1)):
            change = unit.change(text, compiled(SELL), program(*rows))
            self.assertEqual((change.words, change.unclear), (words, {} if words else {unit.NAMESAKE: 1}))
        both = compiled(SELL, '_ZN4Shop4sellEj')
        change = unit.change(text+'void Shop::sell(unsigned) { }\n', both, program(symbol(1, '_ZN4Shop4sellEj')))
        self.assertEqual((change.words, change.unclear), (1, {}))                  # the other one is here as well
        change = unit.change('void ring(Local&) { }', compiled('_Z4ringRN22_GLOBAL__N_a.cppabcdef5LocalE'),
                             program())
        self.assertEqual((change.words, change.unclear), (0, {unit.NAME: 1}))

    def test_a_definition_that_is_not_read_leaves_its_name_unclear(self):
        close, ctor, less = 'void Hook::close()', 'Hook::Hook()', 'bool Hook::operator<(int a)'
        for head, name, other in (('TRACE(1) void town::Hook::close()', '_ZN4town4Hook5closeEv', close),
                                  ('template <> void Hook::close<int>(int a)', '_ZN4town4Hook5closeEv', close),
                                  ('TRACE(1) town::Hook::Hook()', '_ZN4town4HookC1Ev', ctor),
                                  ('TRACE(1) bool town::Hook::operator<(int a)', '_ZN4town4HookltEi', less)):
            text = '%s { }\n%s { }\n' % (head, other)                # the compiled function is the first one
            change = unit.change(text, compiled(name), program())
            self.assertEqual((change.words, change.unclear), (0, {unit.COUNT: 1}), text)
            self.assertEqual(unit.change('%s { }\n' % other, compiled(name), program()).words, 1)

    def test_a_member_is_not_taken_for_a_free_function(self):
        text = 'void Shop::close() { }\nvoid close() { }\n'
        change = unit.change(text, compiled(CLOSE, '_Z5closev'), program(symbol(1, CLOSE, 20)))
        self.assertEqual((change.text, change.unclear), (text.replace('\nvoid', '\ninline void'), {}))
        change = unit.change('void Shop::close() { }\n', compiled('_Z5closev'), program())
        self.assertEqual((change.words, change.unclear), (0, {unit.COUNT: 1}))

    def test_a_storage_word_is_not_joined_by_another(self):
        change = unit.change('extern void ring() { }', compiled('_Z4ringv'), program())
        self.assertEqual((change.words, change.unclear), (0, {unit.STORAGE: 1}))

    def test_what_the_language_does_not_let_be_inline_never_gets_the_word(self):
        for head, name in (('int main()', 'main'), ('void* operator new(unsigned int a)', '_Znwj'),
                           ('void operator delete[](void* a)', '_ZdaPv')):
            change = unit.change(head+' { }', compiled(name), program())
            self.assertEqual((change.words, change.unclear), (0, {unit.FIXED: 1}), head)
        self.assertEqual(unit.change('void* Shop::operator new(unsigned int a) { }', compiled('_ZN4ShopnwEj'),
                                     program()).words, 1)

    def moved(self, between, first='void Shop::open() { ring(k); }', last='void Shop::close() { }'):
        text = '%s\n%s\n%s\n' % (first, between, last)
        change = unit.change(text, compiled(OPEN, CLOSE), program(symbol(1, OPEN, 20), symbol(2, CLOSE, 10)))
        self.assertEqual(change.text == text, bool(change.kept))
        self.assertEqual(change.moved, 0 if change.kept else 2)
        return change.kept

    def test_definitions_do_not_pass_a_free_function_that_they_could_mean(self):
        for between, use in (('static int ring(int a) { return a; }', 'ring(1);'), ('void ring() { }', '&ring;'),
                             ('bool operator<(const Door& a, const Door& b) { return true; }', 'a < b;'),
                             ('void* operator new(unsigned int a, int b) { return 0; }', 'new (1) int;')):
            self.assertEqual(self.moved(between, 'void Shop::open() { %s }' % use), unit.MEANING, between)
        for between in ('int Shop::ring(int a) { return a; }', 'static int other(int a) { return a; }', '',
                        'static int operators(int a) { return a; }',
                        'Shop& Shop::operator=(const Shop& other) { return *this; }', 'Shop::Shop(int a) : m_a(a) { }',
                        'bool Shop::operator<(const Shop& other) const { return true; }'):
            self.assertEqual(self.moved(between), '', between)
        text = 'void ring() { }\nvoid Shop::shut() { ring(); }\nvoid Shop::close() { }\n'     # the moved one is meant
        change = unit.change(text, compiled('_Z4ringv', '_ZN4Shop4shutEv', CLOSE), program(
            symbol(1, '_Z4ringv', 20), symbol(2, '_ZN4Shop4shutEv', 30, unit.WEAK), symbol(3, CLOSE, 10)))
        self.assertEqual((change.moved, change.kept), (0, unit.MEANING))

    def test_definitions_pass_the_beginning_of_a_namespace_only_without_its_name(self):
        for between in ('namespace town { }', 'namespace { }', 'namespace town { void ring() { } }',
                        'namespace { void ring() { } }', 'namespace town { namespace street { } }'):
            self.assertEqual(self.moved(between, 'void Shop::open() { }'), '', between)
        for use in ('town::street::ring();', 'using namespace street;'):
            self.assertEqual(self.moved('namespace town { namespace street { } }', 'void Shop::open() { %s }' % use),
                             unit.MEANING)
        self.assertEqual(self.moved('namespace { int k; }'), unit.BARRIER)

    def test_a_macro_shows_the_names_that_it_stands_for(self):
        for macros, use, kept in (('#define RING(x) ring(x)', 'RING(1);', unit.MEANING), ('', 'RING(1);', ''),
                                  ('#define ONE TWO\n#define TWO ring', 'ONE(1);', unit.MEANING),
                                  ('#define CALL(x) ri##x', 'CALL(ng)(1);', unit.MEANING),
                                  ('#define delete ring(1); delete', 'delete m_a;', unit.MEANING),
                                  ('#define RING(x) ring(x)\n#define k 1', 'm_a = k;', unit.MEANING),
                                  ('#define RING(x) ring(x)', 'm_a = k;', '')):
            for between, found in (('static void ring(int a) { }', kept), ('void Shop::ring(int a) { }', '')):
                text = '%s\nvoid Shop::open() { %s }\n%s\nvoid Shop::close() { }\n' % (macros, use, between)
                change = unit.change(text, compiled(OPEN, CLOSE), program(symbol(1, OPEN, 20), symbol(2, CLOSE, 10)))
                self.assertEqual((change.kept, change.moved), (found, 0 if found else 2), text)

    def test_definitions_pass_nothing_but_plain_definitions(self):
        for between in ('#define k 2', '#include "Door.h"', 'using namespace town;', 'using town::ring;', 'int other;',
                        'class Door { int a; };', 'struct Door : Shop { } door;', 'typedef struct { int a; } Pair;',
                        'union { int a; };', 'template <class T> class Box { };', 'struct ALIGN(4) Pair { int a; };',
                        'class Door;', 'int other(int);', 'const int Shop::k = 1;', 'const int Shop::k(5);', ';',
                        'namespace t = town;', 'DECLARE(k);', 'extern int k asm("k2");', 'asm("nop");', 'int k UNUSED;',
                        'template <class T> bool operator<(const T& a, const Door& b);',
                        'template <class T> class Box : public Row<sizeof(T)>, public Base { };',
                        'static struct Impl : public Row<sizeof(int)>, public Base { } g_impl;',
                        'template <class T = int> class Box : public Base { };', 'interface Impl : Base { };',
                        'int Shop::ring(int a, int b = 1) { return a; }',
                        'int Shop::operator()(int a = 1) { return a; }',
                        'Shop::Shop(int a, int b = 1) { }', 'ALIGN(1) const int ring(int a) { return a; }',
                        'struct Door (*find(int a))(int) { return 0; }', 'struct Door ALIGN(1) find(int a) { }',
                        'static bool operator and(const Door& a, const Door& b) { return true; }',
                        'extern "C" { void ring(int a); }', 'template <> int ring<int>(int a) { return a; }',
                        'extern "C" { }'):
            self.assertEqual(self.moved(between, 'void Shop::open() { }'), unit.BARRIER, between)

    def test_a_definition_that_shares_its_lines_stays(self):
        for first, last in (('void Shop::open() { }', 'void Shop::close() { } void ring() { }  // checked'),
                            ('/* first */ void Shop::open() { }', '// Closes the door.\nvoid Shop::close() { }')):
            self.assertEqual(self.moved('', first, last), unit.LINE)
        self.assertEqual(self.moved('void ring() { } void bell() { }', 'void Shop::open() { }  // checked'), '')

    def test_moved_definitions_are_compared_with_each_other_too(self):
        text = 'int one() { return two(); }\nint three() { return 0; }\nint two() { return 2; }\n'
        names = compiled('_Z3onev', '_Z5threev', '_Z3twov')
        change = unit.change(text, names, program(symbol(1, '_Z3onev', 30), symbol(2, '_Z5threev', 20),
                                                  symbol(3, '_Z3twov', 10)))
        self.assertEqual((change.text, change.kept), (text, unit.MEANING))
        change = unit.change(text, names, program(symbol(1, '_Z3onev', 10), symbol(2, '_Z5threev', 30),
                                                  symbol(3, '_Z3twov', 20)))
        self.assertEqual((change.moved, change.kept), (2, ''))

    def test_definitions_stay_in_their_namespace(self):
        text = 'namespace a { void f() { } }\nnamespace b { void g() { } }\n'
        change = unit.change(text, compiled('_ZN1a1fEv', '_ZN1b1gEv'),
                             program(symbol(1, '_ZN1a1fEv', 20), symbol(2, '_ZN1b1gEv', 10)))
        self.assertEqual((change.text, change.moved), (text, 0))

    def test_several_sections_have_no_common_order(self):
        change = unit.change(FILE, compiled(OPEN, SELL, CLOSE), program(
            symbol(1, OPEN, 30), symbol(2, SELL, 20, section=4), symbol(3, CLOSE, 10)))
        self.assertEqual((change.text, change.kept), (FILE, unit.PLACES))

    def test_a_position_is_set_on_the_line_of_each_named_body(self):
        text = unit.positioned(FILE, {'7:1', '7:2', '7:9'}, 3)
        self.assertEqual(text.count('\n'), FILE.count('\n'))
        for slot, head in (('7_1', 'void Shop::open()'), ('7_2', 'int Shop::sell(int count)')):
            self.assertIn('%s %s' % (unit.setter(slot, 3), head), text)
            text = text.replace(unit.setter(slot, 3)+' ', '')
        self.assertEqual(text, FILE)
        self.assertEqual(unit.positioned(FILE, {'7:9'}, 3), FILE)

    def test_order_must_preserve_diagnostic_context_and_line_numbers(self):
        prefix = '#define CHECK(x) BF_ASSERT(x)\n'
        short = 'void Shop::close() { }\n'
        long = 'void Shop::open() {\n    ring();\n}\n'
        for call in ('BF_ASSERT(done);', 'CHECK(done);', 'assert(done);', 'Debug(-1);',
                     'int n = __LINE__;', 'check(); // BF2_r.exe line 146'):
            body = 'void Shop::sell() {\n    '+call+'\n}\n'
            self.assertFalse(unit.same(prefix+short+body+long, prefix+long+body+short), call)
            self.assertFalse(unit.same(prefix+short+body, prefix+body+short), call)
            self.assertTrue(unit.same(prefix+short+long+body, prefix+long+short+body), call)
        first = 'void Shop::open() { BF_ASSERT(value); }\n'
        second = first.replace('open', 'sell')
        self.assertFalse(unit.same(first+second, second+first))

    def test_the_comparison_of_two_files_sees_any_other_difference(self):
        for other in (FILE.replace('true', 'false'), FILE.replace('#include "Shop.h"', '#include "Door.h"'),
                      FILE.replace('// Opens the door.\n', ''), FILE+'\n', FILE.replace('int Shop', 'static int Shop')):
            self.assertFalse(unit.same(FILE, other))
        text = 'namespace a { void f() { } }\nnamespace b { void g() { } }\nint a = f();\nint b = g();\n' + FILE
        self.assertTrue(unit.same(text, text))
        for old, new in (('int a = f();\nint b = g();', 'int b = g();\nint a = f();'), ('void f() { }', ''),
                         ('f() { } }\nnamespace b { void g() { } }', 'g() { } }\nnamespace b { void f() { } }'),
                         ('void Shop::open', 'inline void Shop::open'), ('m_open = false', 'm_open = true'),
                         ('{ m_open', '{ {')):
            self.assertIn(old, text)
            self.assertFalse(unit.same(text, text.replace(old, new)), new)
        self.assertTrue(unit.same(text, text.replace('void Shop::close', 'inline void Shop::close')))
        self.assertFalse(unit.same(text.replace('void Shop::close', 'inline void Shop::close'), text))
        self.assertFalse(unit.same('using a::b;\nvoid f() { }\n', 'void f() { }\nusing a::b;\n'))
        for between, right in (('void h() { }', True), ('int a;', False), ('class Door { };', False),
                               ('#define k 2', False)):
            one, other = ('void %s() { }\n%s\nvoid %s() { }\n' % (a, between, b) for a, b in ('fg', 'gf'))
            self.assertEqual(unit.same(one, other), right, between)
        for old in ('static void f() { }', 'inline void f() { }', 'void f(int a = 1) { }', 'int a;'):
            self.assertFalse(unit.same(old, 'inline '+old), old)


if __name__ == '__main__':
    unittest.main()
