"""A generated family can enter only the ordinary compiler, binding and owner checks."""
from copy import deepcopy
import unittest

from match import ELF
from match_fixtures import Writer, u32
from recon import auto_console_enroll as enroll, auto_console_module as module


class Enrollment(unittest.TestCase):
    def setUp(self):
        self.owner = dict(unit='3:1', classes={30: {}})
        self.data = b'namespace a { bool Module::init() { return true; } }\n'
        self.details = dict(coverage=dict(constructors=1, active=1, dispatch=1, unresolved_layouts=0),
                            lifecycle={'3:2': 'a::Module::init()'}, initializers={'init': '3:4'},
                            registration_blockers={}, unresolved_layouts=[])
        self.items = {'3:2': dict(symbol='3:2', unit='3:1', prototype='a::Module::init()', address=100, size=6)}
        self.index = {(100, 'a::Module::init()'): {'Code/BF2/Core/ModuleRegistry.cpp'}}

    def proposal(self, **kw):
        args = dict(owner=self.owner, selected=[{}], data=self.data, details=self.details,
                    population=self.items, index=self.index, spans=[(106, 2)])
        return enroll.proposal(**(args | kw))

    def test_only_ordinary_mapped_slots_are_proposed(self):
        data, slots, items, spans = self.proposal()
        self.assertIn(b'/* recon:slot_3_2 */', data)
        self.assertEqual(slots, {'3:2': 'slot_3_2'})
        self.assertEqual(items, list(self.items.values()))
        self.assertEqual(spans, [(106, 2), (100, 6)])

    def test_private_projections_and_ambiguous_mappings_stay_out(self):
        for key in ('active', 'constructors', 'dispatch', 'unresolved_layouts'):
            invalid = deepcopy(self.details)
            invalid['coverage'][key] ^= 1
            with self.assertRaises(ValueError):
                self.proposal(details=invalid)
        for changes in (dict(index={}), dict(selected=[]), dict(population={}), dict(spans=[(99, 2)]),
                        dict(data=self.data+b'// unresolved layout\n'), dict(data=self.data*2),
                        dict(details=dict(self.details, registration_blockers={'30': 'missing'})),
                        dict(details=dict(self.details, initializers={}))):
            with self.assertRaises(ValueError):
                self.proposal(**changes)


class Lists(unittest.TestCase):
    def recover(self, *, factory=0x1000, iid=12, title=b'Demo', source=b'Demo'):
        prefix = '_ZN4dice3hfe5world'
        w = Writer(2)
        text = bytearray(180)
        text[25:30] = b'\xb8'+u32(0x2000)
        text[44:51] = b'\xc7\x45\xd8'+u32(8)
        text[57:64] = b'\xc7\x45\xe0'+u32(factory)
        text[91:96] = b'\xba'+u32(0x2005)
        for i, value in enumerate((0x3000, iid, 8, 1)):
            at = 137+7*i
            text[at:at+7] = b'\xc7\x45'+bytes([0xcc+4*i])+u32(value)
        t = w.section('.text', bytes(text), address=0x1000, flags=6)
        ro = w.section('.rodata', b'Root\0'+title+b'\0\0\0\0'+u32(8)+u32(12), address=0x2000, flags=2)
        b = w.section('.bss', size=4, kind=8, address=0x3000, flags=3)
        w.symbol(prefix+'12ClassFactoryINS1_4DemoEE6createEjPNS0_5IBaseE', 0x1000, 1, binding=2, kind=2, section=t)
        w.symbol(prefix+'4demoE', 0x3000, 4, binding=1, kind=1, section=b)
        w.symbol(prefix+'8CID_DemoE', 0x200d, 4, binding=1, kind=1, section=ro)
        w.symbol(prefix+'9IID_IDemoE', 0x2011, 4, binding=1, kind=1, section=ro)
        for i, method in enumerate(('12getClassListERSt6vectorINS0_12ClassRegInfoESaIS4_EE',
                                    '16getSingletonListERSt6vectorINS0_16SingletonRegInfoESaIS4_EE')):
            w.symbol(prefix+'6Module'+method, 0x1000+90*i, 90, binding=1, kind=2, section=t)
        headers = {'Core/Ids.h': b'const unsigned int CID_Demo = 8; const unsigned int IID_IDemo = 12;',
                   'Core/ModuleRegistry.cpp': b'''
void Module::getClassList(std::vector<ClassRegInfo>& out) {
    out.push_back(ClassRegInfo{CID_Demo, "Root", &world::ClassFactory<world::Demo>::create});
}
void Module::getSingletonList(std::vector<SingletonRegInfo>& out) {
    out.push_back(SingletonRegInfo{"'''+source+b'''", &demo, IID_IDemo, CID_Demo, 1});
}'''}
        return module.registry(ELF(w.build()), dict(namespace='dice::hfe::world', anchor=prefix+'4demoE'), headers,
                               'struct ClassRegInfo;\nstruct SingletonRegInfo;',
                               'class Module : public IModule {};\nbool Module::init() {}\nbool Module::close() {}\n')

    def test_original_and_reference_must_agree_on_both_lists(self):
        decl, body, ids = self.recover()
        self.assertEqual(set(ids), {'classes', 'singletons'})
        self.assertIn('IBase** instance;', decl)
        self.assertIn('ClassFactory<Demo>::create', body)
        self.assertLess(body.index('Module::getSingletonList'), body.index('Module::init'))
        for kw in (dict(factory=0x1001), dict(iid=11), dict(title=b'Nope'), dict(source=b'Nope')):
            self.assertEqual(self.recover(**kw)[2], {})
