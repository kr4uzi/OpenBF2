"""Console dispatch requires agreeing inventory, linked references and C++ declarations."""
from types import SimpleNamespace
import unittest

from recon import auto_console_dispatch as dispatch


def word(number):
    return number.to_bytes(4, 'little', signed=True)


class Image:
    """Tiny synthetic IA-32 symbol table with separate code and constant sections."""
    def __init__(self):
        self.symtab = []
        self.blocks = {}

    def add(self, name, address, data, kind=2):
        index = len(self.symtab)
        self.symtab.append(SimpleNamespace(name=name, value=address, kind=kind, section=kind,
                                           size=len(data), binding=1, table=3, index=index))
        self.blocks[address] = data
        return '3:'+str(index)

    def section(self, index):
        return SimpleNamespace(name='.rodata' if index == 1 else '.text', address=0)

    def bytes(self, section, offset, size):
        return self.blocks[offset][:size]


class Dispatch(unittest.TestCase):
    def setUp(self):
        self.image = Image()
        self.owner = dict(namespace='dice::hfe::world', anonymous='_GLOBAL__N_demo',
                          anchor=dispatch._OBJECTS)
        self.row = dict(number=18, sizes={}, hooks={}, name='demo.speed', result='float')
        self.headers = {
            'Core/Ids.h': b'const unsigned int CID_ProbeTemplate = 75;\nconst unsigned int IID_IProbe = 24;',
            'Scene/Object/ObjectTemplateUtil.h': b'''
IObjectTemplate* getActiveTemplate(unsigned int classId);
void* getActiveTemplateComponent(unsigned int iid, unsigned int cid);''',
            'Game/Objects/Probe.h': b'''class ProbeTemplate : public Base
{
    /* +0x20 */ float m_speed;
};'''}
        self.ref = b'getActiveTemplateComponent(IID_IProbe, CID_ProbeTemplate)'

    def hook(self, method, address, data):
        prefix = '_ZNK' if method == 'isObjectActive' else '_ZN'
        prefix += ''.join(str(len(part))+part for part in self.owner['namespace'].split('::'))
        name = prefix+'15_GLOBAL__N_demo14ConsoleClass18'+str(len(method))+method+'Ev'
        self.row['sizes'][method] = len(data)
        self.row['hooks'][method] = self.image.add(name, address, data)

    def generate(self):
        return dispatch.generate(self.image, self.owner, [self.row], self.headers, self.ref)

    def query(self, component=True):
        op = bytes.fromhex
        self.image.add(dispatch._WORLD+'17CID_ProbeTemplateE', 80, word(75), 1)
        loads = b'\xa1'+word(80)
        if component:
            self.image.add(dispatch._WORLD+'10IID_IProbeE', 88, word(24), 1)
            loads += op('89442404 a1')+word(88)
        func = '26getActiveTemplateComponentEjj' if component else '17getActiveTemplateEj'
        self.image.add(dispatch._WORLD+func, 800, b'\xc3')
        loads += op('890424')
        active = op('55 89e5 83ec08')+loads+b'\xe8'
        active += word(800-100-len(active)-4)+op('85c0 0f95c0 89ec 5d 0fb6c0 c3')
        self.hook('isObjectActive', 100, active)
        return loads

    def field(self, read=32, callee=800):
        loads = self.query()
        op = bytes.fromhex
        # A synthetic pair of word operations, one at the end of each arm.
        code = op('55 89e5 83ec18 8975fc 8b7508 895df8 8b5620 85d2 743a')
        code += op('31c0 4a 740a 8b5df8 8b75fc 89ec 5d c3 8b4624 8b18')
        code += loads[:5]+op('c686 a0000000 00')+loads[5:]+b'\xe8'
        code += word(800-300-len(code)-4)+op('895820 31c0 ebcd 6690')
        code += op('c686 a0000000 01')+loads+b'\xe8'
        code += word(callee-300-len(code)-4)+op('8b40')+bytes([read])
        code += op('8986 a4000000 8d86 a4000000 eb9d')
        self.hook('executeObjectMethod', 300, code)

    def test_one_id_gate_needs_matching_id_and_target(self):
        self.query(component=False)
        preamble, methods, gaps = self.generate()
        self.assertIn('extern const unsigned int CID_ProbeTemplate;', preamble)
        self.assertIn('getActiveTemplate(CID_ProbeTemplate) != 0', methods[18])
        self.assertNotIn('executeObjectMethod', methods[18])
        self.assertFalse(gaps)
        self.image.blocks[80] = word(76)
        self.assertEqual(self.generate(), ('', {}, set()))
        self.image.blocks[80] = word(75)
        self.image.add('other', 800, b'\xc3')
        self.assertFalse(self.generate()[1])

    def test_an_owner_without_an_anchor_looks_templates_up_only_in_the_world_namespace(self):
        for space, anchor, found in (('dice::hfe::world', None, True), ('dice::hfe::tool', None, False),
                                     ('dice::hfe::tool', dispatch._OBJECTS, False)):
            with self.subTest(space=space, anchor=anchor):
                self.setUp()
                self.owner.update(namespace=space, anchor=anchor)
                self.query(component=False)
                evidence = dispatch._Evidence(self.image, self.owner, self.headers, self.ref)
                self.assertEqual(evidence.hook(self.row, 'isObjectActive')[0], 100)
                methods = self.generate()[1]
                self.assertEqual('getActiveTemplate(CID_ProbeTemplate) != 0' in methods.get(18, ''), found)
                self.assertEqual(bool(methods), found)

    def test_component_gate_rejects_reversed_ids_and_stale_identity(self):
        self.query()
        _, methods, _ = self.generate()
        self.assertIn('getActiveTemplateComponent(IID_IProbe, CID_ProbeTemplate)', methods[18])
        self.row['number'] = 19
        self.assertFalse(self.generate()[1])
        self.row['number'] = 18
        self.image.blocks[100] = self.image.blocks[100].replace(word(80), word(88))
        self.assertFalse(self.generate()[1])

    def test_matching_reads_and_writes_are_explicitly_private(self):
        self.field()
        preamble, methods, gaps = self.generate()
        self.assertEqual(gaps, {18})
        self.assertIn('unresolved layout', preamble)
        self.assertIn('m_unresolved0[32];', preamble)
        self.assertIn('float m_speed;', preamble)
        self.assertIn('->m_speed = argument;', methods[18])
        self.assertIn('return &m_returnValue;', methods[18])
        self.assertIn('static_cast<ProbeTemplate*>', methods[18])
        for change in (b'int m_speed;', b'float m_other;', b'float m_speed[2];'):
            self.headers['Game/Objects/Probe.h'] = b'class ProbeTemplate : public Base\n{\n/* 32 */ '+change+b'\n};'
            self.assertNotIn('executeObjectMethod', self.generate()[1][18])

    def test_conflicting_field_or_query_keeps_only_the_gate(self):
        for changes in (dict(read=36), dict(callee=805)):
            with self.subTest(**changes):
                self.setUp()
                self.field(**changes)
                preamble, methods, gaps = self.generate()
                self.assertIn('isObjectActive', methods[18])
                self.assertNotIn('executeObjectMethod', methods[18])
                self.assertNotIn('unresolved layout', preamble)
                self.assertEqual(gaps, set())

    def test_global_gate_uses_named_pointer_not_an_arbitrary_address(self):
        self.owner.update(namespace='dice::hfe', anchor=dispatch._LOGIC)
        self.headers['Game/IGameLogic.h'] = b'extern IGameLogic* gameLogic;'
        self.image.add(dispatch._LOGIC, 1040, word(0), 1)
        self.hook('isObjectActive', 100, bytes.fromhex('55 31c0 89e5 833d')+word(1040)
                  +bytes.fromhex('00 5d 0f95c0 c3'))
        self.assertIn('gameLogic != 0', self.generate()[1][18])
        self.image.symtab[0].name = dispatch._ENGINE
        self.assertFalse(self.generate()[1])

    def test_direct_calls_require_exact_receiver_prototypes_and_targets(self):
        self.owner.update(namespace='dice::hfe', anchor=dispatch._GAME)
        self.row.update(name='rate', result='int')
        self.ref = (b'extern BF2Engine* bf2Engine;\n'
                    b'BF2_CONSOLE_PROPERTY(rate, int, ::dice::hfe::bf2Engine, setRate, getRate, tag)')
        self.headers['Game/Main/BF2Engine.h'] = b'class BF2Engine { void setRate(int v); int getRate() const; };'
        self.image.add(dispatch._ENGINE, 1200, word(0), 1)
        self.image.add('_ZN4dice3hfe9BF2Engine7setRateEi', 1000, b'\xc3')
        self.image.add('_ZNK4dice3hfe9BF2Engine7getRateEv', 1100, b'\xc3')
        op = bytes.fromhex
        self.hook('isObjectActive', 100, op('55 31c0 89e5 833d')+word(1200)+op('00 5d 0f95c0 c3'))
        load = b'\xa1'+word(1200)+op('890424 e8')
        code = op('55 89e5 83ec18 895dfc 8b5d08 8b5320 85d2 742e 31c0 4a 7408')
        code += op('8b5dfc 89ec 5d c3 90 8b4324 8b00 c683 a0000000 00 89442404')+load
        code += word(1000-300-len(code)-4)+op('31c0 ebd7 c683 a0000000 01')+load
        code += word(1100-300-len(code)-4)+op('8983 a4000000 8d83 a4000000 ebb5')
        self.hook('executeObjectMethod', 300, code)
        preamble, methods, gaps = self.generate()
        self.assertIn('int getRate() const;', preamble)
        self.assertIn('bf2Engine->setRate(argument);', methods[18])
        self.assertFalse(gaps)
        self.image.symtab[2].name = '_ZN4dice3hfe9BF2Engine7getRateEv'
        self.assertNotIn('executeObjectMethod', self.generate()[1][18])
