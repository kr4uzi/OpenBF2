"""Registration is a private projection from initializer evidence, never a match."""
import unittest
from unittest.mock import patch

from match import ELF
from match.layout import derive
from match_fixtures import Writer, u32
from test_auto_console_inventory import assign, instructions
from recon import auto_console_inventory as inventory, auto_console_registration as reg
from recon.config import ReconError


def argument(offset, value):
    return b'\xb8'+u32(value), b'\x89\x44\x24'+bytes([offset])


class Registration(unittest.TestCase):
    def fixture(self, *, category=16, insert=0x304, list_value=0x500, dynamic=1, flag=0x600+120,
                wrong_scope=False, repeat=False, stale=False, object_name=0x704, second=False):
        anchor = '_ZN4dice3hfe6configE'
        anonymous = '_GLOBAL__N_'+anchor
        prefix = '_ZN4dice3hfe'+str(len(anonymous))+anonymous
        blocks = []

        def call(destination):
            blocks.append(b'\xe8'+u32(destination-0x100-sum(map(len, blocks))-5))

        blocks.extend((b'\xc7\x04\x24'+u32(0x504), *argument(12, category),
                       *argument(8, 2), *argument(4, 0x400)))
        call(0x300)
        blocks.extend((b'\xc7\x45\xc4'+u32(0x600), *assign(0x604, 1),
                       b'\xa1'+u32(object_name), b'\xa3'+u32(0x608), *assign(0x60c, 0x405),
                       b'\xa1'+u32(0x708), b'\xa3'+u32(0x610),
                       b'\x0f\xb6\x05'+u32(0x70c), b'\xa2'+u32(0x614),
                       *assign(0x618, 0), *assign(0x61c, 1), *assign(0x64c, 0x40c),
                       b'\xc6\x05'+u32(0x6a0)+b'\0', b'\xc6\x05'+u32(0x6a1)+bytes([dynamic]),
                       b'\xa1'+u32(0x500), b'\x89\x45\xb8',
                       b'\x8d\x45\xc4', b'\x89\x44\x24\x0c',
                       b'\x8d\x45\xb8', b'\x89\x44\x24\x08', *argument(4, list_value)))
        call(insert)
        blocks.extend((*assign(0x650, 0x40c), *argument(4, 0x40c), b'\x8d\x45\xb8', b'\x89\x04\x24'))
        call(0x800)
        blocks.extend((*argument(4, 0x411), b'\x8d\x45\xb8', b'\x89\x04\x24'))
        call(0x810)
        blocks.extend((b'\x85\xc0', b'\x0f\x94\xc0', b'\x0f\xb6\xc0', b'\x48', b'\xa3'+u32(flag)))
        code = b''.join(blocks)
        obj = Writer(2)
        obj.section('.text', code+bytes(0x210-len(code)), address=0x100, flags=6)
        obj.section('.rodata', b'Game\0option\0bool\0std::string\0', address=0x400)
        bss = obj.section('.bss', kind=8, address=0x500, size=0x220, flags=3)
        obj.symbol('Other.cpp' if wrong_scope else 'Module.cpp', binding=0, kind=4, section=0xfff1)
        obj.symbol(prefix+'6myListE', 0x500, 4, binding=0, kind=1, section=bss)
        if wrong_scope:
            obj.symbol('Module.cpp', binding=0, kind=4, section=0xfff1)
        if repeat:
            obj.symbol(prefix+'6myListE', 0x510, 4, binding=0, kind=1, section=bss)
        setter = 'GamefullAccessSetConsoleClassDefaults'
        obj.symbol(prefix+str(len(setter))+setter+'E', 0x504, 1, binding=0, kind=1, section=bss)
        index = obj.symbol(prefix+'15consoleObject30E', 0x600, 164, binding=0, kind=1, section=bss)
        obj.symbol(inventory._INIT, 0x100, len(code), binding=0)
        obj.symbol('_GLOBAL__I_'+anchor, 0x2f0, 1, binding=0)
        if second:
            obj.symbol('_GLOBAL__I_other', 0x2f8, 1, binding=0)
        obj.symbol(anchor, 0x710, 4, kind=1, section=bss)
        for i, tail in enumerate(('24mDefaultStaticObjectName', '25mDefaultDynamicObjectName',
                                  '14mDefaultAccess', '16mDefaultCategory')):
            obj.symbol('_ZN4dice3hfe13ConsoleObject'+tail+'E', 0x700+i*4, 1 if i == 3 else 4, kind=1, section=bss)
        obj.symbol(reg._DEFAULTS, 0x300, 3)
        obj.symbol(reg._INSERT, 0x304, 3, binding=2)
        self.image = ELF(obj.build())
        self.image.plt.update({0x800: reg._STRING, 0x810: reg._COMPARE})
        row = next(r for r in derive(self.image)[0] if r['name'] == inventory._INIT)
        self.record = dict(row, unit_table=str(row['unit_table']), unit_index=str(row['unit_index']),
                           coverage=not stale, alias='false', failure='',
                           listing=dict(origin=0x100, inside_instruction_jumps=[], instructions=list(instructions(*blocks))))
        self.item = dict(number=30, object='5:'+str(index), size=164, name='option', kind=1, result='bool',
                         min_args=0, max_args=1, arguments=['bool'])
        self.owner = dict(namespace='dice::hfe', anonymous=anonymous, anchor=anchor, deterministic=True,
                          unit='5:'+str(row['unit_index']), file='Module.cpp', classes={30: self.item})

    def compile_plan(self):
        with patch.object(reg.disasm, 'open_index'), patch.object(
                reg.disasm, 'read_function', return_value=self.record):
            return reg.plan(None, self.image, self.owner, [self.item])

    def test_decoded_defaults_registration_and_conversion(self):
        self.fixture()
        result = self.compile_plan()
        self.assertEqual(result['unsupported'], {})
        self.assertEqual(result['list_name'], 'myList')
        self.assertIn('static std::list<ConsoleObject*> myList;', result['preamble'])
        self.assertEqual(result['before'][30], 'static SetConsoleClassDefaults GamefullAccessSetConsoleClassDefaults("Game", 2, 16);\n')
        constructor = result['constructors'][30]
        self.assertIn('m_objectName = mDefaultDynamicObjectName;', constructor)
        self.assertIn('m_functionName = "option";', constructor)
        self.assertIn('m_argTypes[0] = "bool";', constructor)
        self.assertLess(constructor.index('myList.push_back(this)'), constructor.index('m_argNeedsConversion[0]'))
        self.assertEqual(result['registration'][inventory._INIT], '5:5')

    def test_static_read_must_agree_with_dynamic_flag(self):
        self.fixture(dynamic=0, object_name=0x700)
        constructor = self.compile_plan()['constructors'][30]
        self.assertIn('m_isDynamic = false;', constructor)
        self.assertIn('m_objectName = mDefaultStaticObjectName;', constructor)

    def test_uncertain_evidence_emits_nothing(self):
        for config in (dict(category=256), dict(insert=0x305), dict(list_value=0x504),
                       dict(dynamic=0), dict(flag=0x600+124), dict(wrong_scope=True),
                       dict(repeat=True), dict(stale=True)):
            with self.subTest(config=config):
                self.fixture(**config)
                result = self.compile_plan()
                self.assertIn(30, result['unsupported'])
                self.assertEqual(result['constructors'], {})
                self.assertEqual(result['list_name'], '')
                self.assertEqual(result['registration'], {})

    def test_an_owner_without_an_anchor_has_one_initializer_of_any_name(self):
        self.fixture(second=True)
        self.assertEqual(self.compile_plan()['list_name'], 'myList')
        self.owner['anchor'] = None
        self.assertIn(30, self.compile_plan()['unsupported'])
        self.fixture()
        self.owner['anchor'] = None
        result = self.compile_plan()
        self.assertEqual((result['unsupported'], result['list_name']), ({}, 'myList'))
        self.owner['deterministic'] = False
        self.assertIn(30, self.compile_plan()['unsupported'])

    def test_untrusted_input_does_not_change_source(self):
        self.fixture()
        self.item['name'] = 'another'
        self.assertIn(30, self.compile_plan()['unsupported'])
        self.owner['deterministic'] = False
        self.assertIn(30, self.compile_plan()['unsupported'])
        with self.assertRaises(ReconError):
            reg.plan(None, self.image, self.owner, [self.item, self.item])
