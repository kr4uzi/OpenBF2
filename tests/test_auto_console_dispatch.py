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

    def test_explicit_elf_offset_unprefixed_fields_and_class_boundaries(self):
        self.field()
        self.headers['Game/Objects/Probe.h'] = b'''class ProbeTemplate : public Base {
    void local() {
        /* +0x20 */ float collision;
    }
    struct Nested {
        /* +0x20 */ float other;
    };
    /* ELF +0x20 / PE +0x48 */ float speed; };
class NextTemplate : public Base {
    /* +0x20 */ float different;
};'''
        preamble, methods, gaps = self.generate()
        self.assertIn('float speed;', preamble)
        self.assertIn('->speed = argument', methods[18])
        self.assertEqual(gaps, {18})
        for replacement in (b'/* ELF +0x48 / PE +0x20 */ float speed;',
                            b'/* +0x20 */ float collision;', b'/* +0x20 */ float speed; // +0x24'):
            self.headers['Game/Objects/Probe.h'] = b'class ProbeTemplate : public Base {\n'+replacement+b'\n};'
            self.assertNotIn('executeObjectMethod', self.generate()[1][18])

    def test_array_dispatch_requires_both_accessors_at_the_same_element(self):
        self.field()
        original = b'''class ProbeTemplate : public Base {
    void setSpeed(float v) { m_limits[1] = v; }
    float getSpeed() const { return m_limits[1]; }
    /* +0x1C */ float m_limits[2];
};'''
        self.headers['Game/Objects/Probe.h'] = original
        preamble, methods, gaps = self.generate()
        self.assertIn('m_unresolved0[28];', preamble)
        self.assertIn('float m_limits[2];', preamble)
        self.assertIn('->m_limits[1] = argument', methods[18])
        self.assertIn('->m_limits[1];', methods[18])
        self.assertEqual(gaps, {18})
        for before, after in ((b'm_limits[2]', b'm_limits[1]'), (b'+0x1C', b'+0x20'),
                              (b'm_limits[2];', b'm_limits[2];\n    /* +0x20 */ float collision;'),
                              (b'setSpeed', b'setHeading'), (b'm_limits[1] =', b'm_limits[0] ='),
                              (b'return m_limits[1]', b'return m_limits[0]')):
            self.headers['Game/Objects/Probe.h'] = original.replace(before, after)
            self.assertNotIn('executeObjectMethod', self.generate()[1][18])

    def test_array_binding_requires_matching_registration_and_receiver(self):
        self.field()
        self.headers['Game/Objects/Probe.h'] = b'''class ProbeTemplate : public Base {
    /* +0x1C */ float m_limits[2];
};'''
        receiver = b'''ProbeTemplate* activeProbe()
{
    return static_cast<ProbeTemplate*>(getActiveTemplateComponent(IID_IProbe, CID_ProbeTemplate));
}
BF2_CONSOLE_FIELD(demo.speed, float, activeProbe(), m_limits[1], tag)'''
        self.ref = receiver
        self.assertIn('->m_limits[1]', self.generate()[1][18])
        for before, after in ((b'm_limits[1]', b'm_limits[0]'), (b'demo.speed', b'demo.other'),
                              (b'activeProbe(),', b'other(),'), (b'IID_IProbe,', b'IID_Other,')):
            self.ref = receiver.replace(before, after)
            self.assertNotIn('executeObjectMethod', self.generate()[1][18])

    def test_registered_alias_requires_the_verified_class_lookup_and_member(self):
        self.field()
        self.headers['Game/Objects/Probe.h'] = b'''class ProbeTemplate : public Base {
    /* +0x20 */ float m_rate;
};'''
        receiver = b'''ProbeTemplate* activeProbe()
{
    return static_cast<ProbeTemplate*>(getActiveTemplateComponent(IID_IProbe, CID_ProbeTemplate));
}
BF2_CONSOLE_FIELD(demo.speed, float, activeProbe(), m_rate, tag)'''
        self.ref = receiver
        self.assertIn('->m_rate = argument', self.generate()[1][18])
        for before, after in ((b'm_rate', b'm_other'), (b'ProbeTemplate* active', b'OtherProbeTemplate* active'),
                              (b'float,', b'int,'), (b'CID_ProbeTemplate)', b'CID_OtherTemplate)')):
            self.ref = receiver.replace(before, after)
            self.assertNotIn('executeObjectMethod', self.generate()[1].get(18, ''))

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


_TYPE = '_ZTIN4dice3hfe5world'


class Accessors(unittest.TestCase):
    """Accessors called on the looked-up object take their names from the original table or call target."""
    _PROBE = '_ZN4dice3hfe5world13ProbeTemplate'
    _CONST = '_ZNK4dice3hfe5world13ProbeTemplate'

    def setUp(self):
        self.case = Dispatch()
        self.case.setUp()
        self.case.headers['Scene/Object/ObjectTemplateUtil.h'] += (
            b'\nIObjectTemplateComponent* getActiveTemplateComponent(unsigned int iid);')
        self.image = self.case.image
        self.functions = {}
        self.lookups = {}
        self.rows = [self.case.row]

    def generate(self):
        return dispatch.generate(self.image, self.case.owner, self.rows, self.case.headers, self.case.ref)

    def row(self, number, result='float'):
        row = dict(number=number, sizes={}, hooks={}, name='demo.'+str(number), result=result)
        self.rows.append(row)
        return row

    def hook(self, row, method, address, data):
        prefix = '_ZNK' if method == 'isObjectActive' else '_ZN'
        number = str(row['number'])
        name = (prefix+'4dice3hfe5world15_GLOBAL__N_demo'+str(len('ConsoleClass'+number))+'ConsoleClass'+number
                + str(len(method))+method+'Ev')
        row['sizes'][method] = len(data)
        row['hooks'][method] = self.image.add(name, address, data)

    def function(self, name, address):
        self.functions[name] = address
        self.image.add(name, address, b'\xc3')
        return address

    def table(self, cls, entries, top=0):
        """A primary table: offset to top, type information, then one address per slot."""
        data = word(top)+word(0)+b''.join(word(a) for a in entries)
        self.image.add('_ZTVN4dice3hfe5world'+str(len(cls))+cls+'E', 1600, data, 1)
        return self.image.symtab[-1]

    def probe_table(self, getter=_CONST+'8getSpeedEv', setter=_PROBE+'8setSpeedEf', extra=()):
        names = [self._PROBE+'4tickEv', setter, getter, *extra]
        return self.table('ProbeTemplate', [self.function(n, 1000+16*i) for i, n in enumerate(names)])

    def types(self, bases=None, version='@@GLIBCPP_3.2'):
        """Type information of Probe: by default a first base IProbe at offset 0 and a second base."""
        self.image.add('_ZTVN10__cxxabiv120__si_class_type_infoE'+version, 2000, bytes(44), 1)
        self.image.add('_ZTVN10__cxxabiv121__vmi_class_type_infoE'+version, 2100, bytes(44), 1)
        self.image.add(_TYPE+'6IProbeE', 2200, word(2008)+word(0)+word(2400), 1)
        self.image.add('_ZTIN4dice3hfe2io16IConsoleSaveableE', 2400, word(2108)+bytes(12), 1)
        bases = [(2200, 2), (2400, 4 << 8 | 2)] if bases is None else bases
        data = word(2108)+word(0)+word(0)+word(len(bases))+b''.join(word(a)+word(f) for a, f in bases)
        self.image.add(_TYPE+'5ProbeE', 2300, data+bytes(8), 1)

    def lookup(self, kind='class', row=None, address=100):
        """The activity check of a row on a class, a one-ID or a two-ID lookup; the loads before the call."""
        op = bytes.fromhex
        identifiers = dict(cls=('17CID_ProbeTemplateE', 80, 75), one=('10IID_IProbeE', 88, 24),
                           prefix=('9IID_ProbeE', 96, 25))
        for key in dict(two=('cls', 'one'), one=('one',), prefix=('prefix',)).get(kind, ('cls',)):
            name, at, value = identifiers[key]
            if key not in self.lookups:
                self.lookups[key] = self.image.add(dispatch._WORLD+name, at, word(value), 1)
        if kind == 'two':
            loads, func, callee = b'\xa1'+word(80)+op('89442404 a1')+word(88), '26getActiveTemplateComponentEjj', 820
        elif kind in ('one', 'prefix'):
            loads = b'\xa1'+word(88 if kind == 'one' else 96)
            func, callee = '26getActiveTemplateComponentEj', 810
        else:
            loads, func, callee = b'\xa1'+word(80), '17getActiveTemplateEj', 800
        if func not in self.lookups:
            self.lookups[func] = self.image.add(dispatch._WORLD+func, callee, b'\xc3')
        loads += op('890424')
        active = op('55 89e5 83ec08')+loads+b'\xe8'
        active += word(callee-address-len(active)-4)+op('85c0 0f95c0 89ec 5d 0fb6c0 c3')
        self.hook(row or self.case.row, 'isObjectActive', address, active)
        return loads, callee

    def execute(self, found, setter, getter, result='float', row=None, start=300, padding=b'', other=None,
                tail=None, cut=None):
        """Both arms on the same lookup: setter and getter add the bytes after the lookup call."""
        op = bytes.fromhex
        loads, callee = found

        def call(code, target):
            return code+b'\xe8'+word(target-start-len(code)-5)

        head = op('55 89e5 83ec18 8975fc 8b7508 895df8 8b5620 85d2 74')
        code = head+b'\0'+op('31c0 4a 740a 8b5df8 8b75fc 89ec 5d c3')
        code += op('8b4624')+op('0fb618' if result == 'bool' else '8b18')
        code = call(code+loads[:5]+op('c686 a0000000 00')+loads[5:], callee)
        code = setter(code, start)+op('31c0 eb')
        code += bytes([(27-len(code)-1) & 255])+padding
        get = len(code)
        code = bytearray(code)
        code[21] = get-22
        code = call(bytes(code)+op('c686 a0000000 01')+loads, callee if other is None else other)
        store = tail or {'bool': '8886 a2000000 8d86 a2000000', 'float': '8d86 a4000000 d99e a4000000'}.get(
            result, '8986 a4000000 8d86 a4000000')
        code = getter(code, start)+op(store)+b'\xeb'
        code += bytes([(27-len(code)-1) & 255])
        self.hook(row or self.case.row, 'executeObjectMethod', start, code[:cut])

    @staticmethod
    def virtual(slot, setter):
        op = bytes.fromhex
        return lambda code, start: code+op('8b10 890424')+(op('895c2404') if setter else b'')+op('ff52')+bytes([slot])

    def direct(self, name, setter):
        op = bytes.fromhex

        def bytes_(code, start):
            code += op('890424')+(op('895c2404') if setter else b'')+b'\xe8'
            return code+word(self.functions[name]-start-len(code)-4)
        return bytes_

    def field(self, row, start, found):
        """A field projection of ProbeTemplate.m_speed, as in Dispatch.field."""
        op = bytes.fromhex
        loads, callee = found
        code = op('55 89e5 83ec18 8975fc 8b7508 895df8 8b5620 85d2 743a')
        code += op('31c0 4a 740a 8b5df8 8b75fc 89ec 5d c3 8b4624 8b18')
        code += loads[:5]+op('c686 a0000000 00')+loads[5:]+b'\xe8'
        code += word(callee-start-len(code)-4)+op('895820 31c0 ebcd 6690')
        code += op('c686 a0000000 01')+loads+b'\xe8'
        code += word(callee-start-len(code)-4)+op('8b40 20')
        code += op('8986 a4000000 8d86 a4000000 eb9d')
        self.hook(row, 'executeObjectMethod', start, code)

    def assertGateOnly(self, number=18):
        preamble, methods, _ = self.generate()
        self.assertIn('isObjectActive', methods[number])
        self.assertNotIn('executeObjectMethod', methods[number])
        return preamble

    def test_virtual_accessors_take_names_and_slots_from_the_original_table(self):
        self.probe_table()
        self.execute(self.lookup(), self.virtual(4, True), self.virtual(8, False))
        preamble, methods, gaps = self.generate()
        self.assertIn('getActiveTemplate(CID_ProbeTemplate) != 0', methods[18])
        self.assertIn('reinterpret_cast<ProbeTemplate*>(getActiveTemplate(CID_ProbeTemplate))'
                      '->setSpeed(argument);', methods[18])
        self.assertIn('->getSpeed();', methods[18])
        self.assertIn('unresolved virtual table', preamble)
        self.assertIn('    virtual void unresolvedSlot0();\n    virtual void setSpeed(float);\n'
                      '    virtual float getSpeed() const;\n};', preamble)
        self.assertFalse(gaps)

    def test_virtual_accessors_need_a_paired_name_the_property_type_and_a_full_table(self):
        for case in ('other getter', 'int setter', 'short table', 'swapped', 'getter with argument'):
            with self.subTest(case=case):
                self.setUp()
                if case == 'other getter':
                    self.probe_table(self._CONST+'8getOtherEv')
                elif case == 'int setter':
                    self.probe_table(setter=self._PROBE+'8setSpeedEi')
                elif case == 'getter with argument':
                    self.probe_table(self._CONST+'8getSpeedEi')
                else:
                    self.probe_table()
                slots = (4, 12) if case == 'short table' else (8, 4) if case == 'swapped' else (4, 8)
                self.execute(self.lookup(), self.virtual(slots[0], True), self.virtual(slots[1], False))
                self.assertNotIn('unresolved virtual table', self.assertGateOnly())

    def test_the_table_must_be_a_primary_table_of_named_functions_in_constant_data(self):
        for case in ('control', 'offset to top', 'not constant', 'not an object', 'earlier slot no function'):
            with self.subTest(case=case):
                self.setUp()
                table = self.probe_table()
                if case == 'offset to top':
                    self.image.blocks[1600] = word(-4)+self.image.blocks[1600][4:]
                elif case == 'not constant':
                    table.section = 2
                elif case == 'not an object':
                    table.kind = 2
                elif case == 'earlier slot no function':
                    self.image.blocks[1600] = self.image.blocks[1600][:8]+word(80)+self.image.blocks[1600][12:]
                self.execute(self.lookup(), self.virtual(4, True), self.virtual(8, False))
                methods = self.generate()[1]
                self.assertEqual('executeObjectMethod' in methods[18], case == 'control')

    def test_both_arms_must_call_the_same_lookup_and_end_as_the_original_does(self):
        op = bytes.fromhex
        for case, changes in (('control', {}), ('padding', dict(padding=op('90'))),
                              ('other padding', dict(padding=op('9090'))), ('other lookup', dict(other=805)),
                              ('other store', dict(tail='8986 a4000000 8d86 a4000000')),
                              ('cut after the slot call', dict(cut=-1)), ('extra instruction', None)):
            with self.subTest(case=case):
                self.setUp()
                self.probe_table()
                setter = self.virtual(4, True)
                if changes is None:
                    changes, setter = {}, (lambda code, start: self.virtual(4, True)(code, start)+b'\x90')
                self.execute(self.lookup(), setter, self.virtual(8, False), **changes)
                if case == 'cut after the slot call':
                    # The getter arm ends inside its call: no slot can be read.
                    code = self.image.blocks[300]
                    cut = code[:code.rindex(op('ff52'))+2]
                    self.image.blocks[300] = cut
                    self.image.symtab[-1].size = self.case.row['sizes']['executeObjectMethod'] = len(cut)
                methods = self.generate()[1]
                self.assertEqual('executeObjectMethod' in methods[18], case in ('control', 'padding'))

    def test_one_id_component_gate_and_interface_view(self):
        self.types()
        names = ['_ZN4dice3hfe5world5Probe4tickEv', '_ZN4dice3hfe5world5Probe7setRateEi',
                 '_ZN4dice3hfe5world5Probe7getRateEv']
        self.table('Probe', [self.function(n, 1000+16*i) for i, n in enumerate(names)])
        self.case.row.update(result='int')
        self.execute(self.lookup('one'), self.virtual(4, True), self.virtual(8, False), result='int')
        preamble, methods, _ = self.generate()
        self.assertIn('IObjectTemplateComponent* getActiveTemplateComponent(unsigned int);', preamble)
        self.assertIn('extern const unsigned int IID_IProbe;', preamble)
        self.assertIn('getActiveTemplateComponent(IID_IProbe) != 0', methods[18])
        self.assertIn('reinterpret_cast<IProbe*>(getActiveTemplateComponent(IID_IProbe))->setRate(argument);',
                      methods[18])
        self.assertIn('class IProbe\n{\npublic:', preamble)
        self.assertIn('virtual int getRate();', preamble)
        # Without the declaration in the reference no gate is generated.
        util = 'Scene/Object/ObjectTemplateUtil.h'
        self.case.headers[util] = self.case.headers[util].replace(
            b'IObjectTemplateComponent* getActiveTemplateComponent(', b'x(')
        self.assertFalse(self.generate()[1])

    def test_a_one_id_view_reads_the_table_of_a_class_which_begins_with_the_interface(self):
        names = ['_ZN4dice3hfe5world5Probe4tickEv', '_ZN4dice3hfe5world5Probe7setRateEi',
                 '_ZN4dice3hfe5world5Probe7getRateEv']
        middle = _TYPE+'9ProbeBaseE'
        for case, bases in (('control', None), ('without version', None), ('through a single base', None),
                            ('no type information', None), ('not constant', None),
                            ('second base', [(2400, 2), (2200, 4 << 8 | 2)]),
                            ('first base at 4', [(2200, 4 << 8 | 2)]), ('virtual base', [(2200, 3)]),
                            ('no bases', []), ('no bases counted', None), ('no class with bases', None)):
            with self.subTest(case=case):
                self.setUp()
                self.types(bases, version='' if case == 'without version' else '@@GLIBCPP_3.2')
                if case == 'through a single base':
                    info = self.image.symtab[-1]
                    info.name = middle
                    self.image.add(_TYPE+'5ProbeE', 2500, word(2008)+word(0)+word(2300), 1)
                elif case == 'no type information':
                    self.image.symtab[-1].name = _TYPE+'5OtherE'
                elif case == 'not constant':
                    self.image.symtab[-1].section = 2
                elif case == 'no bases counted':
                    self.image.blocks[2300] = self.image.blocks[2300][:12]+word(0)+self.image.blocks[2300][16:]
                elif case == 'no class with bases':
                    # Type information of a class without bases, followed by the address of the interface.
                    self.image.add('_ZTVN10__cxxabiv117__class_type_infoE', 2600, bytes(44), 1)
                    self.image.blocks[2300] = word(2608)+word(0)+word(2200)+self.image.blocks[2300][12:]
                self.table('Probe', [self.function(n, 1000+16*i) for i, n in enumerate(names)])
                self.case.row.update(result='int')
                self.execute(self.lookup('one'), self.virtual(4, True), self.virtual(8, False), result='int')
                evidence = dispatch._Evidence(self.image, self.case.owner, self.case.headers, self.case.ref)
                works = case in ('control', 'without version', 'through a single base')
                self.assertEqual(evidence.primary('Probe', 'IProbe'), works)
                methods = self.generate()[1]
                self.assertIn('getActiveTemplateComponent(IID_IProbe) != 0', methods[18])
                self.assertEqual('executeObjectMethod' in methods[18], works)

    def test_a_one_id_identifier_must_name_an_interface(self):
        self.case.headers['Core/Ids.h'] += b'\nconst unsigned int IID_Probe = 25;'
        self.lookup('prefix')
        self.assertEqual(self.generate()[1], {})

    def test_direct_accessors_are_plain_members_of_the_target_class(self):
        self.function(self._PROBE+'8setSpeedEf', 1000)
        self.function(self._CONST+'8getSpeedEv', 1016)
        self.execute(self.lookup(), self.direct(self._PROBE+'8setSpeedEf', True),
                     self.direct(self._CONST+'8getSpeedEv', False))
        preamble, methods, _ = self.generate()
        self.assertIn('class ProbeTemplate\n{\npublic:\n    float getSpeed() const;\n    void setSpeed(float);\n};',
                      preamble)
        self.assertIn('->setSpeed(argument);', methods[18])
        self.assertNotIn('unresolved virtual table', preamble)
        # A const setter, or accessors outside the world namespace, are not generated.
        for setter, getter in ((self._CONST+'8setSpeedEf', self._CONST+'8getSpeedEv'),
                               ('_ZN4dice3hfe2io13ProbeTemplate8setSpeedEf',
                                '_ZNK4dice3hfe2io13ProbeTemplate8getSpeedEv')):
            with self.subTest(setter=setter):
                self.setUp()
                self.function(setter, 1000)
                self.function(getter, 1016)
                self.execute(self.lookup(), self.direct(setter, True), self.direct(getter, False))
                self.assertGateOnly()

    def test_an_int_property_may_call_an_unsigned_setter_of_the_same_width(self):
        self.case.row.update(result='int')
        self.function(self._PROBE+'8setCountEj', 1000)
        self.function(self._CONST+'8getCountEv', 1016)
        self.execute(self.lookup(), self.direct(self._PROBE+'8setCountEj', True),
                     self.direct(self._CONST+'8getCountEv', False), result='int')
        preamble = self.generate()[0]
        self.assertIn('void setCount(unsigned int);', preamble)
        self.assertIn('unsigned int getCount() const;', preamble)

    def test_a_view_with_projected_fields_gets_no_table(self):
        for fields in (False, True):
            with self.subTest(fields=fields):
                self.setUp()
                self.probe_table()
                if fields:
                    self.field(self.case.row, 300, self.lookup('two'))
                else:
                    self.rows = []
                other = self.row(19)
                self.execute(self.lookup('two', other, 150), self.virtual(4, True), self.virtual(8, False),
                             row=other, start=500)
                preamble, methods, gaps = self.generate()
                self.assertEqual('executeObjectMethod' in methods[19], not fields)
                self.assertEqual('unresolved virtual table' in preamble, not fields)
                if fields:
                    self.assertIn('->m_speed = argument;', methods[18])
                    self.assertEqual(gaps, {18})

    def test_a_view_whose_slot_names_are_declared_members_gets_no_table(self):
        self.probe_table()
        self.execute(self.lookup(), self.direct(self._PROBE+'8setSpeedEf', True),
                     self.direct(self._CONST+'8getSpeedEv', False))
        other = self.row(19)
        self.execute(self.lookup('class', other, 150), self.virtual(4, True), self.virtual(8, False), row=other,
                     start=500)
        preamble, methods, _ = self.generate()
        self.assertIn('->setSpeed(argument);', methods[18])
        self.assertIn('isObjectActive', methods[19])
        self.assertNotIn('executeObjectMethod', methods[19])
        self.assertNotIn('unresolved virtual table', preamble)

    def test_rows_which_read_one_slot_with_other_types_drop_the_table(self):
        self.probe_table(extra=[self._PROBE+'8setSpeedEi'])
        self.execute(self.lookup(), self.virtual(4, True), self.virtual(8, False))
        other = self.row(19, 'int')
        self.execute(self.lookup('class', other, 150), self.virtual(12, True), self.virtual(8, False), row=other,
                     start=500, result='int')
        preamble, methods, _ = self.generate()
        for number in (18, 19):
            self.assertIn('isObjectActive', methods[number])
            self.assertNotIn('executeObjectMethod', methods[number])
        self.assertNotIn('unresolved virtual table', preamble)
