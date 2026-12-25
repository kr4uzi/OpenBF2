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
        for name in ('auto_console_dispatch.py', 'comparison.py', 'disasm.py', 'source.py', 'type_inventory.py'):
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
