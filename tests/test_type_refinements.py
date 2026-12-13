"""Refinement preconditions and fixed discovery diagnostics."""
from types import SimpleNamespace
import unittest

from recon import type_refinements as changes
from type_calibration import options


class RefinementTests(unittest.TestCase):
    def setUp(self):
        self.text = ''
        self.symbols = []
        for n, name in enumerate(changes.INTERFACES, 1):
            field = 'IID_'+name
            self.text += 'const unsigned int '+field+' = '+str(n)+'u;\n'
            namespace = '_ZN4dice3hfe' if name == 'IBase' else '_ZN4dice3hfe2io'
            self.symbols.append(SimpleNamespace(name=namespace+str(len(field))+field+'E', table=1, index=n,
                                                binding=1, kind=1, section=1, value=n*4, size=4))
        self.image = SimpleNamespace(symtab=self.symbols, section=lambda i: SimpleNamespace(
            flags=2, address=0, kind=1), sections=[None, None],
            bytes=lambda i, p, size: (p//4).to_bytes(size, 'little'))

    def test_replaces_only_pinned_external_definitions(self):
        source, ids = changes.identifiers(self.image, self.text+'const unsigned int x = 1;\n')
        self.assertEqual(source.count('extern const unsigned int IID_'), 6)
        self.assertTrue(source.endswith('const unsigned int x = 1;\n'))
        self.assertEqual(ids['IID_IBase'], '1:1')
        self.assertEqual(ids['IID_IAsyncStream'], '1:6')

    def test_changed_identifier_value_namespace_binding_or_alias(self):
        with self.assertRaisesRegex(ValueError, 'inconsistent'):
            changes.identifiers(self.image, self.text.replace(' = 1u;', ' = 7u;'))
        self.symbols.append(self.symbols[0])
        with self.assertRaisesRegex(ValueError, 'ambiguous'):
            changes.identifiers(self.image, self.text)
        self.symbols.pop()
        self.symbols[0].binding = 2
        with self.assertRaisesRegex(ValueError, 'missing'):
            changes.identifiers(self.image, self.text)
        self.symbols[0].binding = 1
        self.symbols[0].name = '_ZN4dice3hfe2io9IID_IBaseE'
        with self.assertRaisesRegex(ValueError, 'missing'):
            changes.identifiers(self.image, self.text)

    def test_different_header_or_class_cannot_select_recipe(self):
        with self.assertRaisesRegex(ValueError, 'changed stream'):
            changes.stream_header('class MemStream {};')
        with self.assertRaisesRegex(ValueError, 'changed Camera'):
            changes.camera('', '', dict(table=dict(name='_ZTV1C')))

    def test_diagnostic_keeps_base_flags_and_macros_distinct(self):
        doc = dict(options=['-O2'], macros=['S=1'], kit='fixed')
        spec = dict(options=['-O2', '-ffunction-sections', '-DS=1'], kit='fixed')
        self.assertEqual(options(doc, spec), ['-O2', '-ffunction-sections'])
        for row in (dict(spec, kit='changed'), dict(spec, options=['-O2', '-DS=0']),
                    dict(spec, options=['-O3', '-DS=1'])):
            with self.assertRaises(ValueError):
                options(doc, row)
