"""A console inventory is disassembly evidence, never a source ownership decision."""
import unittest
from unittest.mock import patch

from match import ELF
from match.layout import derive
from match_fixtures import Writer, u32
from recon import auto_console_inventory as console
from recon.config import ReconError


def instructions(*blocks):
    offset = 0
    for block in blocks:
        yield dict(offset=offset, bytes=block.hex(' '))
        offset += len(block)


def assign(address, value):
    return b'\xb8'+u32(value), b'\xa3'+u32(address)


class ConsoleInventory(unittest.TestCase):
    def fixture(self, *, deterministic=True, wrong_scope=False, duplicate=False, between=False, twice=False):
        """With between, the hooks follow the constructor and precede a function of a third file record."""
        anchor = '_ZN4dice3hfe6configE' if deterministic else 'Engine_Module.cppABcd12'
        token = '_GLOBAL__N_'+anchor
        prefix = '4dice3hfe'+str(len(token))+token
        blocks = []
        for offset, value in ((12, 0x300), (76, 0x307), (80, 0x307), (4, 1), (24, 0), (28, 1)):
            blocks.extend(assign(0x400+offset, value))
        code = b''.join(blocks)
        obj = Writer(2)
        obj.section('.text', code+bytes(12), address=0x100, flags=6)
        obj.section('.rodata', b'option\0bool\0', address=0x300)
        bss = obj.section('.bss', kind=8, address=0x400, size=200, flags=3)
        if wrong_scope:
            obj.symbol('Other.cpp', binding=0, kind=4, section=0xfff1)
        if not wrong_scope:
            obj.symbol('Module.cpp', binding=0, kind=4, section=0xfff1)
        obj.symbol('_ZN'+prefix+'15consoleObject30E', 0x400, 164, binding=0, kind=1, section=bss)
        if wrong_scope:
            obj.symbol('Module.cpp', binding=0, kind=4, section=0xfff1)
        obj.symbol(console._INIT, 0x100, len(code), binding=0)
        obj.symbol('_GLOBAL__I_'+anchor, 0x100+len(code)+(0 if between else 10), 1, binding=0)
        if between:
            obj.symbol('Other.cpp', binding=0, kind=4, section=0xfff1)
            obj.symbol('Last.cpp', binding=0, kind=4, section=0xfff1)
            obj.symbol('last', 0x100+len(code)+11, 1, binding=0)
        obj.symbol(anchor, 0x400+164, 4, kind=1, section=bss)
        if twice:
            obj.symbol(anchor, 0x400+168, 4, kind=1, section=bss)
        for i, (tail, name) in enumerate(console._METHODS.items()):
            if name in console._REQUIRED:
                obj.symbol(('_ZNK' if name in console._CONST else '_ZN')+prefix+'14ConsoleClass30'+tail,
                           0x100+len(code)+i+(1 if between else 0), 1, binding=2)
        if duplicate:
            obj.symbol('other', 0x100+len(code), 1, binding=2)
        image = ELF(obj.build())
        row = next(r for r in derive(image)[0] if r['name'] == console._INIT)
        self.record = dict(row, unit_table=str(row['unit_table']), unit_index=str(row['unit_index']),
                           coverage=True, alias='false', failure='',
                           listing=dict(origin=0x100, inside_instruction_jumps=[], instructions=list(instructions(*blocks))))
        return image

    def inventory(self, image):
        with patch.object(console.disasm, 'open_index'), patch.object(
                console.disasm, 'read_function', return_value=self.record):
            return console.inventory(None, image)

    def test_scoped_hook_family(self):
        owner, = self.inventory(self.fixture()).values()
        self.assertTrue(owner['deterministic'])
        self.assertEqual(owner['anchor'], '_ZN4dice3hfe6configE')
        self.assertEqual(owner['namespace'], 'dice::hfe')
        item = owner['classes'][30]
        self.assertEqual((item['name'], item['result'], item['arguments']), ('option', 'bool', ['bool']))
        self.assertEqual((item['min_args'], item['max_args'], item['kind']), (0, 1, 1))
        self.assertEqual(set(item['hooks']), console._REQUIRED)
        self.assertEqual(item['object'], '5:2')
        self.assertEqual(item['hooks']['D0'], '5:6')

    def test_path_suffix_is_not_a_reproducible_anchor(self):
        owner, = self.inventory(self.fixture(deterministic=False)).values()
        self.assertFalse(owner['deterministic'])
        self.assertIsNone(owner['anchor'])

    def test_decline_cross_scope_and_alias(self):
        self.assertEqual(self.inventory(self.fixture(wrong_scope=True)), {})
        self.assertEqual(self.inventory(self.fixture(duplicate=True)), {})

    def test_hooks_between_files_belong_to_the_file_whose_constructor_names_their_namespace(self):
        image = self.fixture(between=True)
        rows = [r for r in derive(image)[0] if 'ConsoleClass30' in r['name']]
        self.assertEqual({r['unit_basis'] for r in rows}, {'ambiguous'})
        owner, = self.inventory(image).values()
        self.assertEqual((owner['unit'], owner['anchor'], owner['deterministic']),
                         ('5:1', '_ZN4dice3hfe6configE', True))
        self.assertEqual(set(owner['classes'][30]['hooks']), console._REQUIRED)
        # A name which is not a unique global names no file.
        self.assertEqual(self.inventory(self.fixture(between=True, twice=True)), {})
        self.assertEqual(self.inventory(self.fixture(between=True, deterministic=False)), {})

    def test_a_named_namespace_assigns_only_hooks_whose_candidates_hold_its_file(self):
        candidates = '[{"table":5,"index":1,"file":"A.cpp"},{"table":5,"index":3,"file":"B.cpp"}]'
        row = dict(unit_basis='ambiguous', unit_candidates=candidates, symbol_table=5, emitted_index='')
        named = {'_GLOBAL__N_x': (5, 3)}
        self.assertEqual(console._emitted(row, '_GLOBAL__N_x', named), (5, 3))
        self.assertIsNone(console._emitted(row, '_GLOBAL__N_x', {'_GLOBAL__N_x': (5, 2)}))
        self.assertIsNone(console._emitted(row, '_GLOBAL__N_y', named))
        self.assertIsNone(console._emitted(dict(row, unit_basis='', unit_candidates=''), '_GLOBAL__N_x', named))
        # The layout's own assignment stands.
        bound = dict(row, unit_basis='bounded', unit_candidates='', emitted_index=7)
        self.assertEqual(console._emitted(bound, '_GLOBAL__N_x', named), (5, 7))

    def test_untrusted_listing_supplies_no_names_or_types(self):
        for field in ('bytes', 'scope', 'coverage', 'branch'):
            with self.subTest(field=field):
                image = self.fixture()
                if field == 'bytes':
                    self.record['listing']['instructions'][0]['bytes'] = '90'
                elif field == 'scope':
                    self.record['unit_index'] = '9'
                elif field == 'coverage':
                    self.record['coverage'] = False
                else:
                    self.record['listing']['inside_instruction_jumps'] = [1]
                owner, = self.inventory(image).values()
                item = owner['classes'][30]
                self.assertEqual((item['name'], item['result'], item['arguments']), (None, None, None))

    def test_missing_index(self):
        with patch.object(console.disasm, 'open_index', return_value=None):
            with self.assertRaisesRegex(ReconError, 'indexed disassembly'):
                console.inventory(None, self.fixture())

    def test_bad_field_spelling_or_inconsistent_arity(self):
        image = self.fixture()
        with patch.object(console, '_literal', return_value='invalid;'):
            item = console._fields(image, {0x418: 0, 0x41c: 1}, image.symtab[2])
            self.assertEqual((item['name'], item['result'], item['arguments']), (None, None, [None]))
        for high in (0, 11):
            item = console._fields(image, {0x418: 1, 0x41c: high}, image.symtab[2])
            self.assertIsNone(item['arguments'])
            self.assertIsNone(item['max_args'])

    def test_name_lengths_and_method_constness(self):
        name = '_ZNK4dice3hfe12_GLOBAL__N_x15ConsoleClass31014objectHasRangeEv'
        self.assertEqual(console._parse(name), ('dice::hfe', '_GLOBAL__N_x', 310, 'objectHasRange'))
        self.assertIsNone(console._parse(name.replace('15Console', '14Console')))
        self.assertIsNone(console._parse(name.replace('_ZNK', '_ZN')))
        self.assertIsNone(console._parse(name.replace('12_GLOBAL', '13_GLOBAL')))

    def test_store_scope_and_conflicts(self):
        load, store = assign(0x408, 9)
        for barrier in (b'\xe8'+u32(0), b'\x75\x00', b'\x8b\x03', b'\x40'):
            self.assertEqual(console._stores(instructions(load, barrier, store)), {})
        self.assertEqual(console._stores(instructions(b'\x74\x05', load, store)), {})
        self.assertEqual(console._stores(instructions(load, store, *assign(0x408, 7))), {})
        self.assertEqual(console._stores(instructions(load, b'\x8d\x51\x04', store)), {0x408: 9})
