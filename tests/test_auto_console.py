"""Local console generation is deliberate, bounded and never a production receipt."""
from copy import deepcopy
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_console as console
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
