"""What a match request shows: the source of each function it asks about, files a reply can name, and the rows
which earlier requests left."""
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

from recon import bulk_listing, bulk_plan, bulk_work
from recon.util import digest

TIERS = dict(small=dict(models=['a'], max_code_bytes=128, attempts=3, batch=8),
             medium=dict(models=['a'], max_code_bytes=512, attempts=3, batch=3),
             large=dict(models=['a'], attempts=3, batch=1))

# Symbols and their names as c++filt reads them, by component. A thunk keeps its symbol, a conversion names the
# last name of its type, and the standard string is std::basic_string, as its constructors are named.
QUALIFIED = [
    ('_ZN4dice3hfe5worldlsERSoNS1_12WeaponActionE', ['dice', 'hfe', 'world', 'operator<<']),
    ('_ZN4dice3hfe2airsERSiRNS1_18CombatStrengthTypeE', ['dice', 'hfe', 'ai', 'operator>>']),
    ('_ZlsRSoRK4Vec3', ['operator<<']),
    ('_ZN4dice3hfe4PoolnwEj', ['dice', 'hfe', 'Pool', 'operator new']),
    ('_ZN4dice3hfe4PoolnaEj', ['dice', 'hfe', 'Pool', 'operator new[]']),
    ('_ZN4dice3hfe4PooldlEPv', ['dice', 'hfe', 'Pool', 'operator delete']),
    ('_ZN4dice3hfe4PooldaEPv', ['dice', 'hfe', 'Pool', 'operator delete[]']),
    ('_ZN4dice3hfe4LessclERKiS3_', ['dice', 'hfe', 'Less', 'operator()']),
    ('_ZN4dice3hfe4ListIPNS0_6PlayerEEixEi', ['dice', 'hfe', 'List', 'operator[]']),
    ('_ZNK4dice3hfe4Vec3eqERKS1_', ['dice', 'hfe', 'Vec3', 'operator==']),
    ('_ZNK4dice3hfe6StringplERKS1_', ['dice', 'hfe', 'String', 'operator+']),
    ('_ZN4dice3hfe4Vec3pLERKS1_', ['dice', 'hfe', 'Vec3', 'operator+=']),
    ('_ZN4dice3hfe4Vec3aSERKS1_', ['dice', 'hfe', 'Vec3', 'operator=']),
    ('_ZNK4dice3hfe4Vec3ngEv', ['dice', 'hfe', 'Vec3', 'operator-']),
    ('_ZNK4dice3hfe6HandleIiEptEv', ['dice', 'hfe', 'Handle', 'operator->']),
    ('_ZNK4dice3hfe6StringcvPKcEv', ['dice', 'hfe', 'String', 'operator char const*']),
    ('_ZN4maya12AwQuaternioncvNS_8AwMatrixEEv', ['maya', 'AwQuaternion', 'operator AwMatrix']),
    ('_ZN4dice3hfe19GameEventMakerMakerINS0_10MedalEventEE11createEventEv',
     ['dice', 'hfe', 'GameEventMakerMaker', 'createEvent']),
    ('_ZN4dice3hfe19GameEventMakerMakerINS0_10MedalEventEEC2Ev',
     ['dice', 'hfe', 'GameEventMakerMaker', 'GameEventMakerMaker']),
    ('_ZN4dice3hfe19GameEventMakerMakerINS0_10MedalEventEED0Ev',
     ['dice', 'hfe', 'GameEventMakerMaker', '~GameEventMakerMaker']),
    ('_ZN4dice3hfe4ListINS0_6PlayerEE4pushERKS2_', ['dice', 'hfe', 'List', 'push']),
    ('_ZN4dice3hfe3MapISsiE4findERKSs', ['dice', 'hfe', 'Map', 'find']),
    ('_ZN4dice3hfe8functionIiEEvT_', ['dice', 'hfe', 'function']),
    ('_ZNSt6vectorIiSaIiEEixEj', ['std', 'vector', 'operator[]']),
    ('_ZNSs6appendEPKcj', ['std', 'basic_string', 'append']),
    ('_ZNSt8ios_base4InitC1Ev', ['std', 'ios_base', 'Init', 'Init']),
    ('_ZN4dice3hfe6PlayerC1Ev', ['dice', 'hfe', 'Player', 'Player']),
    ('_ZN4dice3hfe6PlayerD0Ev', ['dice', 'hfe', 'Player', '~Player']),
    ('_ZN4dice3hfe8IModInfo3ModC1ERKS2_', ['dice', 'hfe', 'IModInfo', 'Mod', 'Mod']),
    ('_ZN4dice3hfe16ConsoleClass12344execEv', ['dice', 'hfe', 'ConsoleClass1234', 'exec']),
    ('_Z3foo3Bar', ['foo']),
    ('unzOpen2', ['unzOpen2']),
    ('_ZThn300_N4dice3hfe10SpawnPoint16getSpawnRotationEv', ['_ZThn300_N4dice3hfe10SpawnPoint16getSpawnRotationEv']),
]


def planner(files, history=None):
    """A planner over the files of one unit `u`, a.cpp, without the original program. Its rows stay in memory."""
    planner = bulk_work.Planner.__new__(bulk_work.Planner)
    config = SimpleNamespace(root=Path('/absent'), data=dict(tiers=TIERS))
    corpus = SimpleNamespace(config=config, text=files.get, printed={},
                             closure=lambda name: {'src/'+p for p in files})
    snapshot = SimpleNamespace(units=dict(u=dict(name='src/a.cpp', origin='reference', record='33:1')), scores={},
                               exact={}, builds=dict(u=dict(status='ok', folder=Path('/absent'))))
    planner.__dict__.update(snapshot=snapshot, corpus=corpus, history=history or {}, path=None,
                            floor=bulk_work.FLOOR, locals=set(), weights={}, _absent={}, _sources={}, _showable={},
                            unshown={})
    return planner


def job(*names, step='text'):
    """A match job of unit u. The first function has the highest value."""
    rows = [(float(len(names)-n), name, 0x100*(n+1), 40, 50., digest([name, 50.])) for n, name in enumerate(names)]
    return dict(kind='match', target='match:u', unit='u', tier='small', step=step, functions=rows, value=1.,
                local=[])


def filler(lines):
    """Lines of a large file which name no function."""
    return ''.join(f'int value{n} = {n};  // filler text of a large unit file\n' for n in range(lines))


class Names(unittest.TestCase):
    """The name of a function in the source, by components, from its symbol."""

    def test_the_components_agree_with_the_demangler(self):
        for symbol, parts in QUALIFIED:
            with self.subTest(symbol):
                self.assertEqual(bulk_listing.qualified(symbol), parts)

    def test_an_operator_is_found_by_its_sign_with_any_spacing(self):
        for component, text in [('operator<<', 'ostream& operator << (ostream& s'),
                                ('operator>>', 'istream &operator>>(istream &s'),
                                ('operator new', 'void* Pool::operator new (size_t n)'),
                                ('operator new[]', 'void* Pool::operator new [ ] (size_t n)'),
                                ('operator()', 'bool operator ( ) (int a'),
                                ('operator[]', 'T& operator[](int i)'),
                                ('operator char const*', 'String::operator const char*() const'),
                                ('operator AwMatrix', 'AwQuaternion::operator maya::AwMatrix() const'),
                                ('~Player', 'Player::~ Player()')]:
            with self.subTest(component):
                self.assertRegex(text, bulk_listing.spelling(component)+r'\s*\(')
        for component, text in [('operator new', 'void* operator new[](size_t n)'),
                                ('operator-', 'T* operator->()'), ('operator=', 'bool operator==(int a)')]:
            with self.subTest(component):
                self.assertNotRegex(text, bulk_listing.spelling(component)+r'\s*\(')


class FileLines(unittest.TestCase):
    """The line which names the file of a block, as requests write it and replies repeat it."""

    BLOCK = '<<<<<<< SEARCH\nold\n=======\nnew\n>>>>>>> REPLACE\n'

    def shown(self):
        """The files of a request, one whole and one in excerpts."""
        found = planner({'a.cpp': 'int f()\n{\n    return 1;\n}\n'+filler(1200), 'b.h': 'struct B { int x; };\n'})
        return [bulk_work._show(found.corpus, 'b.h', [1]), bulk_work._show(found.corpus, 'a.cpp', [(0, 4)])]

    def test_every_file_line_of_a_request_names_its_path_alone(self):
        whole, excerpts = self.shown()
        self.assertTrue(whole.startswith('FILE: b.h\n```\n'))
        self.assertTrue(excerpts.startswith(bulk_work.EXCERPTS+'\nFILE: a.cpp\n```\n[lines 1-4]\n'))
        lines = [line for text in (whole, excerpts) for line in text.split('\n') if 'FILE:' in line]
        self.assertEqual(lines, ['FILE: b.h', 'FILE: a.cpp'])
        for line in lines:
            with self.subTest(line):
                self.assertEqual(list(bulk_work.parse(line+'\n'+self.BLOCK)), [line.removeprefix('FILE: ')])

    def test_the_note_before_excerpts_names_no_file(self):
        self.assertEqual(bulk_work.parse(bulk_work.EXCERPTS+'\n'+self.BLOCK), {})
        self.assertEqual(bulk_work.parse('FILE: a.cpp\n'+bulk_work.EXCERPTS+'\n'+self.BLOCK), {'a.cpp': [
            dict(old='old\n', new='new\n')]})

    def test_a_reply_may_note_or_mark_the_path(self):
        for line in ['FILE: a.cpp', 'FILE: src/a.cpp', 'FILE: a.cpp (excerpts, labels are not part of the file)',
                     'FILE: a.cpp:', 'FILE: a.cpp (whole file):', 'FILE: `a.cpp`', '**FILE:** `a.cpp`',
                     'FILE: **a.cpp**', '**FILE: a.cpp**', '### FILE: a.cpp', 'FILE:a.cpp', 'FILE: a.cpp  ',
                     '1. FILE: a.cpp', 'FILE: <a.cpp>', 'FILE: a.cpp [lines 1-20]']:
            with self.subTest(line):
                answer = line+'\n'+self.BLOCK
                self.assertEqual((list(bulk_work.parse(answer)), bulk_work.unnamed(answer)), (['a.cpp'], None))

    def test_other_lines_name_no_file(self):
        for line in ['FILE *f;', 'FILE: a.cpp and b.cpp', 'FILE:', 'static FILE: a.cpp']:
            with self.subTest(line):
                self.assertEqual(bulk_work.parse(line+'\n'+self.BLOCK), {})

    def test_a_file_line_which_names_no_path_ends_the_blocks_of_the_file_before_it(self):
        for line in ['FILE: b.h:12', 'File: b.h', 'FILE: b.h and c.h', '2. file: b.h, the header', 'FILE:']:
            with self.subTest(line):
                answer = 'FILE: a.cpp\n'+self.BLOCK+'\n'+line+'\n'+self.BLOCK.replace('old', 'int h;')
                self.assertEqual(bulk_work.parse(answer), {'a.cpp': [dict(old='old\n', new='new\n')]})
                self.assertEqual(bulk_work.unnamed(answer), line)
                self.assertEqual(bulk_work._nothing(answer), 'FILE line not understood: '+line)
        # Lines inside the blocks are text of the file, whatever they say.
        answer = 'FILE: a.cpp\n<<<<<<< SEARCH\n// File: old.cpp\n=======\n// FILE: b.h\n>>>>>>> REPLACE\n'+self.BLOCK
        self.assertEqual(bulk_work.parse(answer), {'a.cpp': [dict(old='// File: old.cpp\n', new='// FILE: b.h\n'),
                                                             dict(old='old\n', new='new\n')]})
        self.assertIsNone(bulk_work.unnamed(answer))

    def test_a_reply_with_a_block_after_such_a_line_is_refused_as_a_whole(self):
        found = planner({'a.cpp': 'int f()\n{\n    return 1;\n}\n'})
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        current = bulk_work.Round(SimpleNamespace(root=root), found, dict(functions_exact=0, code_bytes_exact=0))
        self.enterContext(patch.object(bulk_work, 'log'))
        judge = self.enterContext(patch.object(bulk_work, 'judge'))
        answer = 'FILE: a.cpp\n'+self.BLOCK+'FILE: a.cpp line 3\n'+self.BLOCK
        current.evaluate(0, found.shown(job('_Z1fv')), answer)
        judge.assert_not_called()
        row, = found.history['match:_Z1fv']
        self.assertEqual((row['outcome'], row['judged']), ('FILE line not understood: FILE: a.cpp line 3', False))

    def test_the_instructions_name_the_labels_which_excerpts_carry(self):
        text, whole = bulk_work._window('\n'.join(f'line {n}' for n in range(1, 20000)), [5, 900])
        self.assertFalse(whole)
        self.assertRegex(text, r'^\[lines \d+-\d+\]\n')
        self.assertIn('\n[...]\n', text)
        # A range which does not fit its room is cut, and its label says so.
        text, _ = bulk_work._window('\n'.join(f'line {n}' for n in range(1, 20000)), [(10, 9000)], limit=2000)
        self.assertRegex(text, r'^\[lines 10-\d+, cut, the range ends at line 9000\]\n')
        for words in ('FILE: <path exactly as shown>', '[lines A-B]', '[lines A-B, cut, the range ends at line C]',
                      '[...]', 'not part of the file'):
            self.assertIn(words, bulk_work.SYSTEM)
        self.assertIn('[lines A-B], [lines A-B, cut, ...] and [...] are not part of the file', bulk_work.EXCERPTS)


class Source(unittest.TestCase):
    """A request asks only about functions whose source it shows."""

    def test_a_body_is_shown_as_it_stands(self):
        body = 'int A::f(int x)\n{\n    return x+1;\n}'
        found = planner({'a.cpp': filler(10)+body+'\n'+filler(1200)})
        text, kinds = found._files(job('_ZN1A1fEi'))
        self.assertEqual(kinds, {'_ZN1A1fEi': 'body'})
        self.assertIn('\n'+body+'\n', text)

    def test_a_body_in_a_header_is_shown_with_its_header(self):
        body = '    int g() const { return m_g; }'
        found = planner({'a.cpp': '#include "a.h"\nint A::f() { return 0; }\n',
                         'a.h': 'class A\n{\npublic:\n    int f();\n'+body+'\n    int m_g;\n};\n'})
        text, kinds = found._files(job('_ZNK1A1gEv'))
        self.assertEqual(kinds, {'_ZNK1A1gEv': 'body'})
        self.assertIn('FILE: a.h\n```\n', text)
        self.assertIn('\n'+body+'\n', text)

    def test_without_a_body_the_whole_unit_file_is_shown_where_it_holds_the_source(self):
        # A macro of the file generates the function, so no body names it.
        for maker, name in (('#define MAKE(n) \\\n    int n() { return 1; }\nMAKE(g)\n', '_Z1gv'),
                            ('#define MAKE(n) \\\n    int get##n() { return 1; }\nMAKE(g)\n', '_Z4getgv')):
            text = maker+'int A::f() { return 0; }\n'
            found = planner({'a.cpp': text})
            shown, kinds = found._files(job(name, '__tcf_0'))
            self.assertEqual(kinds, {name: 'file', '__tcf_0': 'file'})
            self.assertTrue(shown.startswith('FILE: a.cpp\n```\n'+text+'\n```\n'))
        # A file which only calls a function does not show its source.
        found = planner({'a.cpp': '#define TWICE(x) ((x)*2)\nint g() { return helper(3)+TWICE(1); }\n'})
        self.assertFalse(found.showable('u', '_Z6helperi'))

    def test_bodies_which_a_fallback_cannot_tell_apart_are_shown_together(self):
        header = 'inline int twice(int x)\n{\n    return x*2;\n}\ninline int twice(float x)\n{\n    return x*3;\n}\n'
        found = planner({'a.cpp': '#include "b.h"\nint g() { return twice(3); }\n', 'b.h': header})
        shown, kinds = found._files(job('_Z5twicei'))
        self.assertEqual(kinds, {'_Z5twicei': 'body'})
        self.assertIn('FILE: b.h\n```\n'+header+'\n```\n', shown)
        # The blocks of a reply are still given to a body only where it is found alone.
        self.assertEqual(found._bodies('_Z5twicei', found.snapshot.units['u']), [])

    def test_a_large_unit_file_shows_the_lines_which_define_the_function(self):
        # The locator does not read the nested arguments of the owner.
        definition = 'float A<B<int> >::getSpeed() const\n{'
        text = filler(600)+'// getSpeed() { is a comment\n'+definition+'\n    return m_speed;\n}\n'+filler(600)
        found = planner({'a.cpp': text+'    v = getSpeed();\n'+filler(10)})
        shown, kinds = found._files(job('_ZNK1AIN1BIiEEE8getSpeedEv'))
        self.assertEqual(kinds, {'_ZNK1AIN1BIiEEE8getSpeedEv': 'lines'})
        self.assertTrue(shown.startswith(bulk_work.EXCERPTS+'\nFILE: a.cpp\n```\n'))
        self.assertIn('\n'+definition+'\n', shown)
        self.assertNotIn('v = getSpeed();', shown)
        # A call or a comment is no definition, and neither is the definition of another owner.
        found = planner({'a.cpp': filler(600)+'int A::f(int x)\n{\n    return helper(x);\n}\n// helper(int x) {\n'
                                  'int B::helper(int x)\n{\n    return x;\n}\n'+filler(1200)})
        self.assertEqual(found._files(job('_ZN1A1fEi', '_Z6helperi'))[1], {'_ZN1A1fEi': 'body'})
        self.assertFalse(found.showable('u', '_Z6helperi'))
        # A definition of C may declare its parameters after their names.
        definition = 'extern int ZEXPORT zipOpen (pathname, append)\n    const char *pathname;\n    int append;\n{'
        found = planner({'a.c': filler(1200)+definition+'\n    return 0;\n}\n'+filler(10)})
        found.snapshot.units['u']['name'] = 'src/a.c'
        shown, kinds = found._files(job('zipOpen'))
        self.assertEqual(kinds, {'zipOpen': 'lines'})
        self.assertIn('\n'+definition+'\n', shown)

    def test_a_definition_found_by_its_lines_is_shown_whole_or_not_asked_about(self):
        # A definition in C with old-style parameters and a body longer than the lines around its name.
        body = ''.join(f'    s->field{n} = {n};\n' for n in range(300))
        definition = ('extern unzFile ZEXPORT unzOpen2 (path, def)\n    const char *path;\n    void *def;\n{\n'
                      '#if defined(STRICT)\n    if (path == NULL) {\n#else\n    if (path == 0) {\n#endif\n'
                      '        return NULL;\n    }\n'+body+'    return s;\n}')
        found = planner({'a.c': filler(1200)+definition+'\n'+filler(600)})
        found.snapshot.units['u']['name'] = 'src/a.c'
        shown, kinds = found._files(job('unzOpen2'))
        self.assertEqual(kinds, {'unzOpen2': 'lines'})
        self.assertIn('\n'+definition+'\n', shown)
        # A body which does not fit the room of its file is not asked about.
        found = planner({'a.c': filler(1200)+definition.replace(body, body*8)+'\n'+filler(600)})
        found.snapshot.units['u']['name'] = 'src/a.c'
        self.assertEqual(found._files(job('unzOpen2'))[1], {})
        self.assertFalse(found.showable('u', 'unzOpen2'))
        # Nor is a definition whose body does not close.
        found = planner({'a.c': filler(1200)+definition.removesuffix('}')+'\n'+filler(600)})
        found.snapshot.units['u']['name'] = 'src/a.c'
        self.assertFalse(found.showable('u', 'unzOpen2'))

    def test_a_build_request_shows_the_whole_function_of_an_error(self):
        body = ''.join(f'    value += {n};\n' for n in range(200))
        function = 'int A::f()\n{\n    int value = 0;\n'+body+'    return value\n}'
        text = filler(800)+function+'\n'+filler(800)
        found = planner({'a.cpp': text})
        line = text.split('\n').index('    return value')+1
        found.snapshot.builds = dict(u=dict(status='failed', errors=f'a.cpp:{line}: error: syntax error before `}}\''))
        request = found._build_prompt(dict(kind='build', target='build:a.cpp', name='a.cpp', stamp='s', units=['u']))
        self.assertIn('\n'+function+'\n', request)
        # The lines around the error stay.
        self.assertIn(text.split('\n')[line+40], request)

    @staticmethod
    def failing(*lines):
        """A file of functions of the given numbers of lines, each with an error on its last statement, and the
        errors."""
        text, errors = filler(50), []
        for n, count in enumerate(lines):
            body = ''.join(f'    value += {k};  // a statement of a long function body\n' for k in range(count))
            text += f'int A::f{n}()\n{{\n    int value = 0;\n'+body+'    return value\n}\n'+filler(50)
            errors.append(f"a.cpp:{text.count(chr(10))-51}: error: syntax error before `}}'")
        return text, '\n'.join(errors)

    def test_a_build_request_shows_the_whole_functions_of_its_errors_or_is_not_built(self):
        job = dict(kind='build', target='build:a.cpp', name='a.cpp', stamp='s', units=['u'])
        for lines, built in (((400, 250), True), ((900,), False), ((420, 420), False)):
            with self.subTest(lines=lines):
                text, errors = self.failing(*lines)
                found = planner({'a.cpp': text})
                found.snapshot.builds = dict(u=dict(status='failed', errors=errors))
                functions = [part.split('\n}\n')[0]+'\n}' for part in text.split('int A::')[1:]]
                self.assertEqual(found.holds(job), built)
                if built:
                    # Together they fit the room of the file, before the lines around the errors.
                    request = found._build_prompt(job)
                    for function in functions:
                        self.assertIn('\nint A::'+function+'\n', request)
                else:
                    with self.assertRaises(bulk_work.Unshown):
                        found._build_prompt(job)

    def test_a_build_job_whose_request_cannot_show_its_functions_stays_open_and_is_counted(self):
        text, errors = self.failing(900)
        found = planner({'a.cpp': text})
        found.weights = {'33:1': 300}
        found.snapshot.builds = dict(u=dict(status='failed', errors=errors))
        self.assertEqual((found.blockers(), found.unshown), ([], {'build:a.cpp': 300}))
        text, errors = self.failing(300)
        found = planner({'a.cpp': text})
        found.weights = {'33:1': 300}
        found.snapshot.builds = dict(u=dict(status='failed', errors=errors))
        self.assertEqual(([job['target'] for job in found.blockers()], found.unshown), (['build:a.cpp'], {}))

    def test_an_operator_is_found_by_its_sign(self):
        body = 'std::ostream& operator <<(std::ostream& s, const Vec3& v)\n{\n    return s << v.x;\n}'
        found = planner({'a.cpp': filler(5)+body+'\n'+filler(1200)})
        shown, kinds = found._files(job('_ZlsRSoRK4Vec3'))
        self.assertEqual(kinds, {'_ZlsRSoRK4Vec3': 'body'})
        self.assertIn('\n'+body+'\n', shown)

    # A header whose macros generate a console class, among other text.
    MACROS = ('#define BF2_CC_CAT(a, b) a##b\n#define BF2_CC_NAME BF2_CC_CAT(ConsoleClass, __LINE__)\n'
              '#define BF2_CC_HOOKS \\\n    virtual bool active() const { return true; }\n'
              + filler(500)
              + '#define BF2_CONSOLE_METHOD(group, fn, T, member) \\\nclass BF2_CC_NAME : public Base \\\n{ \\\n'
                '    virtual void exec() { member = T(); } \\\n    BF2_CC_HOOKS \\\n};\n'
              + '#define BF2_OTHER_HOOKS \\\n    virtual bool unused() const { return true; }\n')

    def test_a_console_class_shows_its_macro_call_and_the_macros_which_define_it(self):
        # The class is named after the line on which its macro call ends.
        call = 'BF2_CONSOLE_METHOD(Game, setSpeed,\n    float, m_speed)'
        found = planner({'a.cpp': '#include "c.h"\n'+filler(1231)+call+'\n'+filler(600), 'c.h': self.MACROS})
        names = ['_ZN16ConsoleClass12344execEv', '_ZNK16ConsoleClass12346activeEv', '_ZN16ConsoleClass1234D0Ev']
        shown, kinds = found._files(job(*names))
        self.assertEqual(kinds, dict.fromkeys(names, 'macro'))
        self.assertIn('\n'+call+'\n', shown)
        for macro in ('BF2_CONSOLE_METHOD(group', 'BF2_CC_HOOKS \\', 'BF2_CC_NAME BF2_CC_CAT', 'BF2_CC_CAT(a, b)'):
            self.assertIn('\n#define '+macro, shown)
        self.assertNotIn('BF2_OTHER_HOOKS', shown)
        # No macro of the class names this method, and the macro call of another line is not its class.
        self.assertFalse(found.showable('u', '_ZNK16ConsoleClass12346unusedEv'))
        self.assertFalse(found.showable('u', '_ZN16ConsoleClass12354execEv'))

    def test_a_console_class_of_the_unit_file_shows_the_macros_which_it_uses(self):
        record = 'class ConsoleClass77 : public Base\n{\n    BF2_CC_HOOKS\n};'
        found = planner({'a.cpp': '#include "c.h"\n'+filler(1300)+record+'\n'+filler(10), 'c.h': self.MACROS})
        shown, kinds = found._files(job('_ZNK14ConsoleClass776activeEv', '_ZN14ConsoleClass77D1Ev'))
        self.assertEqual(kinds, {'_ZNK14ConsoleClass776activeEv': 'macro', '_ZN14ConsoleClass77D1Ev': 'macro'})
        self.assertIn('\n'+record+'\n', shown)
        self.assertIn('\n#define BF2_CC_HOOKS \\\n    virtual bool active() const { return true; }\n', shown)
        # Where no body is found, a class of the file shows a method which it names itself.
        record = 'class ConsoleClass78 : public Base\n{\n    virtual void exec()\n    {\n        run();\n    }\n};'
        found = planner({'a.cpp': filler(1300)+record+'\n'+filler(10)})
        names = ['_ZN14ConsoleClass784execEv', '_ZN14ConsoleClass786activeEv']
        with patch.object(found, '_bodies', return_value=[]):
            shown, kinds = found._files(job(*names))
        self.assertEqual(kinds, {names[0]: 'macro'})
        self.assertIn('\n'+record+'\n', shown)

    def test_a_member_which_the_compiler_generates_shows_its_class(self):
        record = 'class Map\n{\npublic:\n    int m_id;\n    String m_name;\n};'
        found = planner({'a.cpp': '#include "m.h"\n'+filler(1200), 'm.h': record+'\n'})
        shown, kinds = found._files(job('_ZN3MapC1ERKS_', '_ZN3MapD2Ev'))
        self.assertEqual(kinds, {'_ZN3MapC1ERKS_': 'class', '_ZN3MapD2Ev': 'class'})
        self.assertIn('\n'+record+'\n', shown)

    def test_a_thunk_shows_the_function_which_it_calls(self):
        body = 'Vec3 SpawnPoint::getSpawnRotation()\n{\n    return m_rotation;\n}'
        found = planner({'a.cpp': filler(10)+body+'\n'+filler(1200)})
        shown, kinds = found._files(job('_ZThn300_N10SpawnPoint16getSpawnRotationEv'))
        self.assertEqual(kinds, {'_ZThn300_N10SpawnPoint16getSpawnRotationEv': 'body'})
        self.assertIn('\n'+body+'\n', shown)

    def test_a_function_whose_source_no_request_shows_is_left_out(self):
        found = planner({'a.cpp': 'int f()\n{\n    return 1;\n}\n'+filler(1200)})
        self.assertTrue(found.showable('u', '_Z1fv'))
        # Neither a body nor a line names it, and the file is too large to be shown whole.
        self.assertFalse(found.showable('u', '_Z1hv'))
        kept = found.shown(job('_Z1hv', '_Z1fv'))
        self.assertEqual([r[1] for r in kept['functions']], ['_Z1fv'])
        self.assertEqual(kept['source'], {'_Z1fv': 'body'})
        self.assertEqual(found.unshown, {'match:_Z1hv': 40})
        self.assertIsNone(found.shown(job('_Z1hv')))
        self.assertEqual(found.history, {})

    def test_a_function_which_no_request_shows_is_not_offered(self):
        found = planner({'a.cpp': 'int f()\n{\n    return 1;\n}\n'+filler(1200)})
        found.snapshot.scores = dict(u=[['_Z1fv', 0x100, 40, 'different', 50.], ['_Z1hv', 0x200, 40, 'different', 60.]])
        found.blocked = lambda key, name: False
        self.assertEqual([[r[1] for r in j['functions']] for j in found.near()], [['_Z1fv']])
        self.assertEqual(found.unshown, {'match:_Z1hv': 40})

    def test_where_the_sources_do_not_fit_the_function_of_the_lowest_value_is_left_out(self):
        def body(name):
            return f'int {name}()\n{{\n'+''.join(f'    x += {n};  // a long body of one function\n'
                                                 for n in range(500))+'}\n'
        found = planner({'a.cpp': body('f')+body('g')+filler(100)})
        request = job('_Z1fv', '_Z1gv')
        # The function of less value comes first, so its body takes the room of the file.
        request['functions'].reverse()
        self.assertEqual(found._files(request)[1], {'_Z1gv': 'body'})
        kept = found.shown(request)
        self.assertEqual([r[1] for r in kept['functions']], ['_Z1fv'])
        self.assertEqual(kept['source'], {'_Z1fv': 'body'})
        self.assertEqual(found.unshown, {'match:_Z1gv': 40})

    def prompt(self, found, request):
        image = SimpleNamespace(symtab=[SimpleNamespace(name=r[1], kind=2, section=1) for r in request['functions']])
        found.original = SimpleNamespace(listing=lambda address, size: ['ret'])
        with patch.object(bulk_work.ELF, 'read', return_value=image), \
                patch.object(bulk_listing, 'candidate', return_value=['nop']):
            return found.prompt(request)

    def test_a_request_shows_the_source_of_each_function_it_asks_about(self):
        body = 'int f()\n{\n    return 1;\n}'
        found = planner({'a.cpp': body+'\n'+filler(1200)})
        text = self.prompt(found, found.shown(job('_Z1fv')))
        self.assertIn('Function f (_Z1fv)', text)
        self.assertIn(bulk_work.EXCERPTS+'\nFILE: a.cpp\n```\n[lines 1-', text)
        self.assertIn('\n'+body+'\n', text)

    def test_a_request_never_asks_about_source_it_does_not_show(self):
        found = planner({'a.cpp': 'int f()\n{\n    return 1;\n}\n'+filler(1200)})
        with self.assertRaisesRegex(bulk_work.Unshown, 'would not show the source of _Z1hv'):
            self.prompt(found, job('_Z1fv', '_Z1hv'))
        # Such a request is not sent and leaves no row.
        current = bulk_work.Round(SimpleNamespace(root=Path('/absent')), found, dict(functions_exact=0,
                                                                                     code_bytes_exact=0))
        self.enterContext(patch.object(bulk_work, 'log'))
        self.enterContext(patch.object(bulk_work, '_stopped', return_value=False))
        with patch.object(bulk_work.Planner, 'prompt', side_effect=bulk_work.Unshown('the request would not show')):
            bulk_work._send_batch(None, current, [job('_Z1fv', '_Z1hv')])
        self.assertEqual(found.history, {})

    def test_the_rows_of_a_reply_keep_how_its_request_showed_the_source(self):
        found = planner({'a.cpp': 'int f()\n{\n    return 1;\n}\n'+filler(1200)})
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        current = bulk_work.Round(SimpleNamespace(root=root), found, dict(functions_exact=0, code_bytes_exact=0))
        self.enterContext(patch.object(bulk_work, 'log'))
        with patch.object(bulk_work, 'judge', return_value=(False, 'f 50.0% to 50.0%', {
                '_Z1fv': dict(after=50., difference='-a\n+b')})):
            current.evaluate(0, found.shown(job('_Z1fv')), 'FILE: a.cpp\n'+FileLines.BLOCK)
        row, = found.history['match:_Z1fv']
        self.assertEqual((row['step'], row['source'], row['judged']), ('text', 'body', True))


class Declarations(unittest.TestCase):
    """A match request shows the declarations which its functions need, in a room which the other files share."""
    METHOD = '_ZN7Derived3runEv'
    BODY = ('int Derived::run()\n{\n    Handle h = helper(LIMIT);\n'
            '    return h + KindB + m_value + s_count + Tool::make();\n}\n')

    def files(self, **more):
        files = {'a.cpp': '#include "derived.h"\n'+filler(1000)+self.BODY+filler(100),
                 'derived.h': '#include "base.h"\nclass Derived : public Base\n{\npublic:\n    int run();\nprivate:\n'
                              '    int m_value;\n};\n'+filler(400),
                 'base.h': 'class Root\n{\npublic:\n    virtual ~Root();\n};\n'+filler(400)
                           + 'class Base : public Root\n{\npublic:\n    virtual int run() = 0;\n    static int s_count;\n};\n',
                 'kinds.h': filler(400)+'enum Kind { KindA, KindB };\ntypedef unsigned int Handle;\n#define LIMIT 4\n'
                            'int helper(int limit);\n'+filler(400),
                 'tool.h': filler(300)+'class Tool\n{\npublic:\n    static int make();\n};\n'+filler(300),
                 'other.h': filler(300)+'int unrelated(int x);\n'+filler(300)}
        return dict(files, **more)

    @staticmethod
    def others(shown):
        """The text of the files other than the unit's file which a request shows."""
        return ''.join(part.split('\n```\n', 1)[1].rsplit('\n```', 1)[0]
                       for part in shown.split('FILE: ')[1:] if not part.startswith('a.cpp\n'))

    def test_the_class_of_a_method_its_bases_and_the_names_its_body_uses_are_declared(self):
        shown, kinds = planner(self.files())._files(job(self.METHOD))
        self.assertEqual(kinds, {self.METHOD: 'body'})
        for declaration in ('class Derived : public Base\n{\npublic:\n    int run();\nprivate:\n    int m_value;\n};',
                            'class Base : public Root\n{\npublic:\n    virtual int run() = 0;\n    static int s_count;\n};',
                            'class Root\n{\npublic:\n    virtual ~Root();\n};', 'enum Kind { KindA, KindB };',
                            'typedef unsigned int Handle;', '#define LIMIT 4', 'int helper(int limit);',
                            'class Tool\n{\npublic:\n    static int make();\n};'):
            self.assertIn('\n'+declaration+'\n', shown)
        # A name which the function does not use is not declared, and a large file is shown in excerpts.
        self.assertNotIn('unrelated', shown)
        self.assertNotIn('value999 = 999', self.others(shown))

    def test_the_declarations_change_no_source_which_a_request_shows(self):
        large = ''.join(f'    int member{n};\n' for n in range(1200))
        files = self.files(**{f'big{n}.h': f'class Big{n}\n{{\n'+large+'};\n' for n in range(4)})
        files['inline.h'] = filler(300)+'inline int Derived::twice() { return 2*m_value; }\n'+filler(300)
        found = planner(files)
        rows = job(self.METHOD, '_ZN7Derived5twiceEv')
        self.assertEqual(found._files(rows)[1], found._files(rows, context=False)[1])
        self.assertEqual(found._files(rows)[1], {self.METHOD: 'body', '_ZN7Derived5twiceEv': 'body'})

    def test_the_other_files_share_one_room_which_the_class_and_its_bases_take_first(self):
        large = ''.join(f'    int member{n};\n' for n in range(1200))
        files = self.files(**{f'big{n}.h': f'class Big{n}\n{{\n'+large+'};\n' for n in range(4)})
        body = 'int Derived::run()\n{\n    return Big0::a + Big1::a + Big2::a + Big3::a + m_value;\n}\n'
        files['a.cpp'] = files['a.cpp'].replace(self.BODY, body)
        shown, kinds = planner(files)._files(job(self.METHOD))
        self.assertEqual(kinds, {self.METHOD: 'body'})
        self.assertLessEqual(len(self.others(shown)), bulk_work.FILE_LIMIT+500)
        self.assertIn('\nclass Derived : public Base\n', shown)
        self.assertIn('\nclass Base : public Root\n', shown)
        # A class which does not fit what is left of the room keeps its first lines which fit, at most one here.
        self.assertEqual(sum(f'\nclass Big{n}\n' in shown for n in range(4)), 1)

    def test_after_a_reply_which_did_not_compile_the_declaration_which_its_first_error_names_is_shown(self):
        files = self.files(**{'event.h': filler(300)+'class Event\n{\npublic:\n    virtual void exec(int a);\n};\n'
                                        + filler(300),
                              'later.h': filler(300)+'class Later : public Event\n{\npublic:\n'
                                         '    virtual void exec(int a);\n};\n'+filler(300),
                              'free.h': filler(300)+'int exec(int a, int b);\n'+filler(300)})
        target = job(self.METHOD)
        shown, _ = planner(files)._files(target)
        self.assertNotIn('virtual void exec(int a);', shown)
        message = ("does not compile: later.h:304: error: conflicting return type specified for `virtual bool "
                   "Later::exec(int)' | later.h:304: error:   overriding `virtual void Event::exec(int)'")
        _, name, _, _, _, stamp = target['functions'][0]
        history = {'match:'+name: [dict(stamp=stamp, outcome=message, answer='x', step='text', judged=False)]}
        shown, kinds = planner(files, history)._files(target)
        self.assertEqual(kinds, {self.METHOD: 'body'})
        for declaration in ('class Event\n{\npublic:\n    virtual void exec(int a);\n};',
                            'class Later : public Event\n{\npublic:\n    virtual void exec(int a);\n};'):
            self.assertIn('\n'+declaration+'\n', shown)
        # A namesake outside the classes of the message is no subject of it.
        self.assertNotIn('int exec(int a, int b);', shown)
        self.assertEqual(bulk_work._subjects(message.split(' | ')[0]), ['exec', 'Later'])

    def test_a_build_request_shows_the_declaration_which_its_first_error_names(self):
        # The failing line names no macro, so no header comes with the macros.
        files = self.files()
        files['a.cpp'] = files['a.cpp'].replace('helper(LIMIT)', 'helper(4)')
        found = planner(files)
        line = files['a.cpp'].split('\n').index('    Handle h = helper(4);')+1
        found.snapshot.builds = dict(u=dict(status='failed', errors=f"a.cpp:{line}: error: no matching function for "
                                                                   "call to `helper(int, int)'"))
        request = found._build_prompt(dict(kind='build', target='build:a.cpp', name='a.cpp', stamp='s', units=['u']))
        self.assertIn('\nint helper(int limit);\n', request)
        self.assertNotIn('enum Kind', request)

    def test_the_index_reads_declarations_and_bases_outside_function_bodies(self):
        found, bases = bulk_work._declarations(
            '#define LIMIT 4\nenum Kind { KindA = 1, KindB };\ntypedef unsigned int Handle;\n'
            'class Derived : public Base, protected ns::Other<int, char>\n{\npublic:\n'
            '    virtual bool exec(int a);\n    static int s_count;\n    int value() const { return helper(1); }\n};\n'
            'extern int g_total;\nint v = helper(2);\n')
        self.assertEqual(bases, dict(Derived=['Base', 'Other']))
        self.assertEqual({name: [(a, b, record, kind) for a, b, record, kind in places]
                          for name, places in found.items()},
                         dict(LIMIT=[(1, 1, None, 'macro')], Kind=[(2, 2, None, 'enum')], KindA=[(2, 2, None, 'enum')],
                              KindB=[(2, 2, None, 'enum')], Handle=[(3, 3, None, 'typedef')],
                              Derived=[(4, 10, None, 'record')], exec=[(7, 7, ('Derived',), 'prototype')],
                              s_count=[(8, 8, ('Derived',), 'variable')], value=[(9, 9, ('Derived',), 'function')],
                              g_total=[(11, 11, None, 'variable')]))
        # The members of an anonymous record belong to no named class.
        found, _ = bulk_work._declarations('union\n{\n    int count;\n};\nstruct\n{\n    static int s_total;\n};\n')
        self.assertEqual(found['s_total'], [(7, 7, (), 'variable')])


class Plan(unittest.TestCase):
    """The plan counts the functions which its requests leave out."""

    def test_a_function_which_no_request_shows_stays_open_and_is_counted(self):
        found = planner({'a.cpp': 'int f()\n{\n    return 1;\n}\n'+filler(1200)})
        found.snapshot.scores = dict(u=[['_Z1fv', 0x100, 40, 'different', 50.], ['_Z1hv', 0x200, 40, 'different', 60.]])
        found.blocked = lambda key, name: False
        # The listing check needs the objects. Without it the check of the source remains.
        found.prune = found.shown
        self.assertEqual(bulk_plan.requests(found), {'match small informed': 1, 'match small text': 1})
        self.assertEqual(found.unshown, {'match:_Z1hv': 40})
        self.assertEqual(list(found.history), ['match:_Z1fv'])


class StoredRows(unittest.TestCase):
    """Rows of requests which did not have to show the source."""

    STAMP = digest(['_Z1fv', 50.])

    def rows(self, *outcomes, **fields):
        return {'match:_Z1fv': [dict(stamp=self.STAMP, outcome=o, answer=f'reply {n}', **fields)
                                for n, o in enumerate(outcomes)]}

    def test_a_row_without_a_step_neither_settles_nor_uses_up_a_step(self):
        found = planner({}, self.rows('no replacement in the reply', 'edit does not apply: a.cpp: this SEARCH text '
                                      'occurs 0 times', 'no replacement in the reply', 'f 50.0% to 50.0%'))
        self.assertEqual(found.step('match:_Z1fv', self.STAMP), 'text')

    def test_rows_without_a_step_count_toward_the_rows_of_the_target_and_a_final_one_closes(self):
        found = planner({}, self.rows(*['no replacement in the reply']*12))
        self.assertIsNone(found.step('match:_Z1fv', self.STAMP))
        found = planner({}, self.rows('the instructions agree', final=True))
        self.assertIsNone(found.step('match:_Z1fv', self.STAMP))

    def test_an_earlier_guess_is_never_shown_and_an_earlier_judged_try_may_be(self):
        found = planner({}, self.rows('f 50.0% to 50.0%', 'no replacement in the reply',
                                      'edit does not apply: a.cpp: this SEARCH text occurs 0 times'))
        replies = []
        text = found._earlier('match:_Z1fv', self.STAMP, 'text', replies)
        self.assertEqual(replies, ['reply 0'])
        self.assertIn('Earlier reply 1 was tried: f 50.0% to 50.0%', text)
        self.assertNotIn('rejected', text)

    def test_a_reply_without_a_replacement_to_a_request_which_showed_the_source_counts(self):
        found = planner({}, self.rows(*['no replacement in the reply']*2, step='text', judged=False, source='body'))
        self.assertEqual(found.step('match:_Z1fv', self.STAMP), 'text')
        replies = []
        self.assertIn('was rejected: no replacement in the reply',
                      found._earlier('match:_Z1fv', self.STAMP, 'text', replies))
        self.assertEqual(replies, ['reply 1'])
        # Such replies have a limit of their own, above the tries of a step.
        rows = found.history['match:_Z1fv']
        while len(rows) < bulk_work.EMPTY_ATTEMPTS:
            self.assertEqual(found.step('match:_Z1fv', self.STAMP), 'text')
            rows.append(dict(rows[0]))
        self.assertIsNone(found.step('match:_Z1fv', self.STAMP))

    def test_only_the_rows_of_steps_lower_the_value_of_a_function(self):
        old = self.rows(*['no replacement in the reply']*3)['match:_Z1fv']
        found = planner({'a.cpp': 'int f()\n{\n    return 1;\n}\nint g()\n{\n    return 2;\n}\n'},
                        {'match:_Z1fv': old, 'match:_Z1gv': [dict(r, step='text') for r in old]})
        found.snapshot.scores = dict(u=[['_Z1fv', 0x100, 40, 'different', 50.], ['_Z1gv', 0x200, 40, 'different', 50.]])
        found.blocked = lambda key, name: False
        values = {r[1]: r[0] for rows in found.offer(40).values() for _, _, r in rows}
        self.assertAlmostEqual(values['_Z1fv'], 4*values['_Z1gv'])

    def test_a_build_request_never_shows_an_older_guess_and_its_rows_keep_their_step(self):
        stamp, name = 's', 'build:a.cpp'
        found = planner({'a.cpp': 'int f(\n'}, {name: [
            dict(stamp=stamp, outcome='0 of 1 files progressed. a.cpp:1: error', answer='reply 0'),
            dict(stamp=stamp, outcome='edit does not apply: a.cpp: this SEARCH text occurs 0 times', answer='reply 1')]})
        self.assertIn('rejected: 0 of 1 files progressed', found._previous(name, stamp))
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        current = bulk_work.Round(SimpleNamespace(root=root), found, dict(functions_exact=0, code_bytes_exact=0))
        current.reject(dict(kind='build', target=name, name='a.cpp', stamp=stamp, units=['u']),
                       'no replacement in the reply', 'reply 2')
        self.assertEqual(found.history[name][-1]['step'], 'text')
        self.assertIn('rejected: no replacement in the reply\nThat reply was:\nreply 2', found._previous(name, stamp))


if __name__ == '__main__':
    unittest.main()
