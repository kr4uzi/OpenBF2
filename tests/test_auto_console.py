"""Local console generation is deliberate, bounded and never a production receipt."""
from copy import deepcopy
from pathlib import Path
import re
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_console as console, build, bulk_console
from recon.config import ReconError
from support import RootCase


class Expansion(unittest.TestCase):
    def setUp(self):
        self.row = dict(number=80, result='float', arguments=['float'], kind=1, min_args=0, max_args=1,
                        size=168, name='test', sizes=dict(console._RANGE), hooks={'getObjectRange': '3:2'})
        self.owner = dict(namespace='dice::hfe::world', deterministic=True, anchor=console._CONSTANT,
                          classes={80: self.row})

    def test_expansion_uses_only_trusted_type_and_number(self):
        self.row['name'] = 'bad\n#include "external.h"'
        data = console.source(self.owner, [self.row], 'class ConsoleObjectBaseImpl {};')
        self.assertIn(b'ConsoleClass80', data)
        self.assertIn(b'float m_returnValue;', data)
        self.assertIn(b'addConstantHelper', data)
        self.assertNotIn(b'external.h', data)
        self.assertNotIn(b'__LINE__', data)
        self.assertNotIn(b'GLOBAL__N_', data)

    def test_unknowns_ranges_and_collisions_are_not_generated(self):
        for changes in (dict(size=164), dict(number=True), dict(arguments=None),
                        dict(result='Unknown'), dict(min_args=1), dict(kind=None),
                        dict(sizes=dict(console._RANGE, objectHasRange=9)),
                        dict(hooks={'getObjectDeltaAsString': '3:8'})):
            altered = dict(self.row, **changes)
            self.assertFalse(console.eligible(dict(self.owner, classes={80: altered})))
        for changes in (dict(deterministic=False), dict(anchor='other'), dict(namespace='other')):
            self.assertFalse(console.eligible(dict(self.owner, **changes)))
        with self.assertRaises(ReconError):
            console.source(self.owner, [self.row]*2, '')

    def test_an_owner_without_an_anchor_opens_its_own_namespace_before_any_definition(self):
        for space, opening in (('dice::hfe::tool', b'namespace tool {\n'), ('dice::hfe', None)):
            owner = dict(self.owner, anchor=None, namespace=space)
            with self.subTest(space=space):
                self.assertEqual(console.eligible(owner), [self.row])
                data = console.source(owner, [self.row], 'class ConsoleObjectBaseImpl {};')
                # The anonymous namespace is the first definition, so the compiler names it after the source path.
                inner = data[data.index(b'class ConsoleObjectBaseImpl {};'):data.index(b'namespace {\n')]
                self.assertEqual(inner.count(b'namespace '), 1 if opening else 0)
                self.assertTrue(opening is None or opening in inner)
                self.assertNotIn(b'addConstantHelper', data)
                self.assertEqual(data.count(b'{'), data.count(b'}'))
        for changes in (dict(namespace='dice::hfe::tool::inner'), dict(namespace='dice::hfetool'), dict(namespace='other'),
                        dict(deterministic=False)):
            self.assertEqual(console.eligible(dict(self.owner, anchor=None, **changes)), [])

    def test_match_requires_supported_function_without_pending_evidence(self):
        facts = dict(functions={'3:2': dict(name='getObjectRange', state='exact', pending=None)}, binding_conflicts=[])
        self.assertEqual(console._score([self.row], facts)['exact_bytes'], 23)
        with self.assertRaises(ReconError):
            console._score([self.row]*2, facts)
        for key, value in (('pending', 'unverified'), ('state', 'different')):
            partial = deepcopy(facts)
            partial['functions']['3:2'][key] = value
            self.assertEqual(console._score([self.row], partial)['matches'], {})
        facts['binding_conflicts'].append('getObjectRange')
        self.assertEqual(console._score([self.row], facts)['exact_functions'], 0)

    def test_unbounded_input_never_starts_build(self):
        for unit, limit, offset in ((None, 5, 0), ('3:1', True, 0), ('3:1', 65, 0),
                                   ('3:1', 1, -1), ('3:1', None, 2)):
            with self.assertRaises(ReconError):
                console.run(None, unit, limit, offset=offset)
        cfg = SimpleNamespace(original=lambda p: p)
        with patch.object(console.ELF, 'read'), patch.object(console, '_measure') as measured, \
                patch.object(console.auto_console_inventory, 'inventory', return_value={'3:1': dict(
                    self.owner, file='Test.cpp')}):
            self.assertEqual(console.run(cfg)['owners']['3:1']['properties'], 1)
            with self.assertRaises(ReconError):
                console.run(cfg, '3:1', 1, offset=1)
            measured.assert_not_called()


class ConsoleCLI(RootCase):
    def test_no_publication_or_unbounded_compile(self):
        for args in (('--apply',), ('--limit', '1'), ('--unit', '3:1', '--limit', '65'),
                     ('--offset', '1'), ('--limit', '2', '--offset', '-1')):
            self.assertNotEqual(self.cli('auto', 'console', *args).returncode, 0)
        self.assertNotEqual(self.cli('auto', 'run', '--offset', '1').returncode, 0)


_HUD = '_ZN4dice3hfe19hudInformationLayerE'
_OBJECTS = '_ZN4dice3hfe5world13objectManagerE'


class Anchors(unittest.TestCase):
    """A module defines the global which names its anonymous namespace, before that namespace."""

    def test_each_variable_anchor_defines_its_own_global_in_its_namespace(self):
        for anchor, (inner, text) in console._ANCHORS.items():
            with self.subTest(anchor=anchor):
                self.assertTrue(console._SOURCES[anchor].endswith('.cpp'))
                parts, rest = [], anchor[3:]
                while length := re.match('[1-9][0-9]*', rest):
                    stop = length.end()+int(length[0])
                    parts.append(rest[length.end():stop])
                    rest = rest[stop:]
                if rest != 'E':
                    continue  # A function anchor defines a function.
                self.assertEqual(parts[:2], ['dice', 'hfe'])
                self.assertEqual(parts[2:-1], [inner] if inner else [])
                self.assertRegex(text.splitlines()[-1], r'^\w+\* '+parts[-1]+';$')

    def test_the_definition_opens_the_module_namespace_and_precedes_the_anonymous_one(self):
        row = dict(number=80, result='float', arguments=['float'], kind=1, min_args=0, max_args=1,
                   size=168, name='test', sizes=dict(console._RANGE), hooks={})
        for anchor, space, opening in ((_HUD, 'dice::hfe', b''),
                                       (_OBJECTS, 'dice::hfe::world', b'namespace world {\n')):
            owner = dict(namespace=space, deterministic=True, anchor=anchor, classes={80: row})
            with self.subTest(anchor=anchor):
                self.assertEqual(console.eligible(owner), [row])
                data = console.source(owner, [row], 'class ConsoleObjectBaseImpl {};')
                definition = console._ANCHORS[anchor][1].encode()
                self.assertIn(opening+b'\n'+definition+b'\nnamespace {\n', data)
                self.assertEqual(data.count(b'namespace world'), 1 if opening else 0)
                self.assertNotIn(b'addConstantHelper', data)
        for anchor, space in ((_HUD, 'dice::hfe::world'), (_OBJECTS, 'dice::hfe')):
            owner = dict(namespace=space, deterministic=True, anchor=anchor, classes={80: row})
            self.assertEqual(console.eligible(owner), [])


_SOURCE = 'Game/Objects/Base/ModuleProbe.cpp'
_USERS = ('world', ('cstdio',), ('Grip',), (
    ('_ZN4dice3hfe5worldlsERSoNS1_4GripE', 'std::ostream& operator<<(std::ostream&, Grip)'),
    ('_ZN4dice3hfe5worldrsERSiRNS1_4GripE', 'std::istream& operator>>(std::istream&, Grip&)')))
_REFERENCE = """#include <cstdio>
namespace dice {
namespace hfe {
namespace world {
// The vocabulary.
enum Grip : unsigned int
{
    GripNone = 1, GripRoll = 2   // "bits"
};

void other() {}

// Writes a name.
std::ostream& operator<<(std::ostream &stream, Grip value)
{
    return stream << (value == GripRoll ? "GripRoll" : "GripNone");   
}

std::istream & operator>>( std::istream& stream , Grip& )
{
    std::ostringstream text;
    int numeric = 0;
    std::sscanf("1", "%d", &numeric);
    return stream;
}
} } }
"""


class StreamUsers(unittest.TestCase):
    """A file whose own functions use the string streams gets them in its module, after the lifecycle methods."""

    def setUp(self):
        self.enterContext(patch.dict(console._STREAM_USERS, {_SOURCE: _USERS}))
        self.owner = dict(namespace='dice::hfe::world', deterministic=True, anchor=None, source=_SOURCE,
                          classes={})
        self.image = SimpleNamespace(symtab=[SimpleNamespace(name=n, kind=2, size=10, section=1)
                                             for n, _ in _USERS[3]])

    def users(self, reference=_REFERENCE, owner=None, image=None):
        return console.stream_users(image or self.image, owner or self.owner, reference.encode())

    def test_the_definitions_come_from_the_reference_converted_to_cpp98(self):
        headers, text = self.users()
        self.assertEqual(headers, ('cstdio',))
        self.assertTrue(text.startswith('enum Grip {\n'))
        self.assertIn('std::ostream& operator<<(std::ostream &stream, Grip value)\n{\n', text)
        self.assertIn('std::istream & operator>>( std::istream& stream , Grip& )\n{\n', text)
        self.assertIn('return stream << (value == GripRoll ? "GripRoll" : "GripNone");\n}\n', text)
        self.assertLess(text.index('operator<<'), text.index('operator>>'))
        for absent in ('other()', 'vocabulary', 'Writes', '"bits"', 'unsigned int', '#include', 'namespace'):
            self.assertNotIn(absent, text)
        self.assertFalse(re.search(r'[ \t]$', text, re.M))
        self.assertTrue(text.endswith('return stream;\n}\n'))
        console.comparison.style(text)

    def test_the_owner_must_be_the_one_of_the_entry_and_the_original_must_define_every_function(self):
        for changes in (dict(source='Game/Other.cpp'), dict(source=None), dict(namespace='dice::hfe'),
                        dict(namespace='dice::hfe::tool'), dict(anchor=console._CONSTANT)):
            with self.subTest(**changes):
                self.assertEqual(self.users(owner=dict(self.owner, **changes)), ((), ''))
        for index in range(2):
            for changes in (dict(size=0), dict(kind=1), dict(section=0), dict(name='other')):
                with self.subTest(index=index, **changes):
                    image = deepcopy(self.image)
                    vars(image.symtab[index]).update(changes)
                    self.assertEqual(self.users(image=image), ((), ''))

    def test_the_reference_must_define_each_function_and_enumeration_once_without_directives(self):
        for old, new in (('std::ostream& operator<<(std::ostream &stream, Grip value)',
                          'std::ostream& operator<<(std::ostream &stream, int value)'),
                         ('enum Grip : unsigned int', 'enum Other : unsigned int'),
                         ('void other() {}', 'enum Grip { GripOne };'),
                         ('void other() {}', 'std::istream& operator>>(std::istream& in, Grip& value)\n{\n}'),
                         ('    std::ostringstream text;', '#if 1\n    std::ostringstream text;\n#endif'),
                         # The conversion writes an opaque enumeration as a guarded definition.
                         ('    std::ostringstream text;', '    enum Other : int;\n    std::ostringstream text;'),
                         ('    return stream;\n}\n} } }\n', '    return stream;\n')):
            with self.subTest(new=new):
                self.assertIn(old, _REFERENCE)
                self.assertEqual(self.users(_REFERENCE.replace(old, new)), ((), ''))
        # An enumeration inside a definition would be defined twice.
        inside = _REFERENCE.replace('enum Grip : unsigned int\n{\n    GripNone = 1, GripRoll = 2   // "bits"\n};\n', '')
        inside = inside.replace('    return stream << (value', '    enum Grip { GripNone = 1, GripRoll = 2 };\n'
                                '    return stream << (value')
        self.assertEqual(inside.count('enum Grip'), 1)
        self.assertEqual(self.users(inside), ((), ''))
        # A commented definition does not count.
        twice = _REFERENCE.replace('void other() {}',
                                   '/*\nstd::istream& operator>>(std::istream& in, Grip& v)\n{\n}\n*/')
        self.assertEqual(self.users(twice), self.users())

    def test_every_entry_names_its_enumerations_in_the_original_names_and_parses_its_declarations(self):
        for source, (inner, headers, enums, functions) in console._STREAM_USERS.items():
            with self.subTest(source=source):
                self.assertTrue(source.endswith('.cpp'))
                self.assertTrue(all(re.fullmatch('[a-z]+', h) for h in headers))
                for name, declaration in functions:
                    self.assertTrue(name.startswith('_ZN4dice3hfe'+str(len(inner))+inner))
                    self.assertTrue(any(str(len(e))+e in name for e in enums))
                    self.assertEqual(console._definition(declaration+'\n{\n}\n', declaration), (0, len(declaration)+4))

    def test_expansion_places_them_after_the_lifecycle_methods_and_includes_their_headers(self):
        row = dict(number=80, result='float', arguments=['float'], kind=1, min_args=0, max_args=1,
                   size=168, name='test', sizes=dict(console._RANGE), hooks={})
        owner = dict(self.owner, classes={80: row})
        lifecycle = 'bool ProbeModule::close()\n{\n    return true;\n}\n'
        plan = dict(list_name='list', constructors={}, registration={}, unsupported={})
        from recon import auto_console_dispatch, auto_console_module, auto_console_registration
        for target, name, value in (
                (auto_console_registration, 'plan', lambda *_: plan),
                (auto_console_dispatch, 'generate', lambda *_: ('', {}, set())),
                (auto_console_module, 'lifecycle', lambda *_: ('', lifecycle, [])),
                (auto_console_module, 'registry', lambda image, owner, headers, decl, modules: (decl, modules, [])),
                (console, '_base', lambda headers: 'class ConsoleObjectBaseImpl {};')):
            self.enterContext(patch.object(target, name, value))
        data, _ = console.expand(None, self.image, owner, [row], {_SOURCE: _REFERENCE.encode()})
        _, users = self.users()
        plain = console.source(owner, [row], 'class ConsoleObjectBaseImpl {};', lifecycle=('', lifecycle))
        self.assertEqual(data, plain.replace(b'#include <vector>\n', b'#include <vector>\n#include <cstdio>\n')
                         .replace(lifecycle.encode(), (lifecycle+users).encode()))
        self.assertTrue(data.endswith((lifecycle+users).encode()+b'}\n} }\n'))
        # The anonymous namespace stays the first definition, so its name still comes from the source path.
        self.assertLess(data.index(b'namespace {\n'), data.index(b'operator<<'))
        with self.assertRaises(ReconError):
            console.source(owner, [row], '', includes=('cstdio>\n#include <other',))


class CorpusModules(unittest.TestCase):
    """The generated modules of the bulk corpus are stored and generated again when an input changes."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        (self.root/'original').write_bytes(b'program')
        self.listing = self.root/'targets'/console.PROGRAM/'disasm.json'
        self.listing.parent.mkdir(parents=True)
        self.listing.write_text('{}')
        self.config = SimpleNamespace(root=self.root, data=dict(reference=dict(commit='c')),
                                      original=lambda name: self.root/'original')
        self.read, self.judge = 0, 'judge'

        def inventory(config, image):
            if not self.listing.is_file():
                raise ReconError('console inventory requires indexed disassembly')
            self.read += 1
            return {'33:1': dict(anchor=_OBJECTS, file='ModuleWorld.cpp')}
        for target, name, value in (
                (bulk_console.auto_console_inventory, 'inventory', inventory),
                (bulk_console.auto_console, 'eligible', lambda owner: [1]),
                (bulk_console.type_inventory, 'headers', lambda config, sources: ('revision', {})),
                (bulk_console.auto_console, 'expand', lambda config, image, owner, *_, bound: (b'text', {})),
                (build, 'judge_hash', lambda: self.judge)):
            self.enterContext(patch.object(target, name, value))

    def modules(self):
        return bulk_console.modules(self.config, SimpleNamespace(symtab=[]), {})

    def assertGenerated(self, count):
        self.assertEqual(self.modules(), {'33:1': ('Scene/Object/ModuleWorld.cpp', 'text')})
        self.assertEqual(self.read, count)
        self.modules()
        self.assertEqual(self.read, count)

    def test_the_result_is_reused_until_an_input_changes(self):
        self.assertGenerated(1)
        changes = (lambda: (self.root/'original').write_bytes(b'other program'),
                   lambda: self.config.data['reference'].update(commit='d'),
                   lambda: setattr(self, 'judge', 'other judge'),
                   lambda: self.listing.write_text('{"database": "other"}'),
                   lambda: self.enterContext(patch.object(bulk_console, '_rules', return_value={})))
        for count, change in enumerate(changes, 2):
            change()
            self.assertGenerated(count)

    def test_the_helpers_which_read_the_reference_and_the_listing_are_inputs(self):
        real = bulk_console.file_hash
        for name in ('auto_console_dispatch.py', 'bulk_convert.py', 'comparison.py', 'disasm.py', 'source.py',
                     'type_inventory.py'):
            with self.subTest(name=name):
                self.modules()
                count = self.read
                with patch.object(bulk_console, 'file_hash',
                                  lambda p, name=name: 'edited' if Path(p).name == name else real(p)):
                    self.assertGenerated(count+1)

    def test_stored_modules_stay_in_use_without_the_listing(self):
        self.assertGenerated(1)
        self.listing.unlink()
        self.assertGenerated(1)
        # Modules of other inputs need the listing.
        self.config.data['reference'].update(commit='d')
        with self.assertRaisesRegex(ReconError, 'indexed disassembly'):
            self.modules()
        self.config.data['reference'].update(commit='c')
        self.assertGenerated(1)
        self.listing.write_text('{}')
        self.assertGenerated(1)
        self.listing.write_text('{"database": "other"}')
        self.assertGenerated(2)
