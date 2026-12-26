"""A generated module needs the original storage, call, declaration and layout witnesses."""
from copy import deepcopy
from hashlib import sha256
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import (auto_binding_module as module, auto_console, auto_console_dispatch as dispatch, auto_slots,
                   auto_console_inventory as inventory, auto_console_registration as reg,
                   auto_receiver_layout as receivers, source)


class ConsoleMethods(unittest.TestCase):
    def setUp(self):
        anon = '_GLOBAL__N__Z5light'
        self.family = dict(namespace='dice::hfe::world', anonymous=anon, classes={})
        row = dict(number=42, name='brightness', result='int', object='3:1', hooks={})
        self.family['classes'][42] = row
        prefix = module._scope('dice::hfe::world::'+anon+'::ConsoleClass42')
        self.image = SimpleNamespace(symtab=[None, SimpleNamespace(table=3, index=1, value=0x200)])
        self.order = ['getReturnValueAsString', 'isObjectActive', 'objectHasRange', 'getObjectRange',
                      'getObjectRangeAsString', 'checkObjectRange', 'setArgFromString', 'executeObjectMethod']
        for i, method in enumerate(['D0', 'D1']+self.order, 2):
            tail, = [k for k, v in inventory._METHODS.items() if v == method]
            name = ('_ZNK' if method in inventory._CONST else '_ZN')+prefix+tail
            self.image.symtab.append(SimpleNamespace(name=name, binding=2, kind=2, section=1, table=3,
                                                     index=i, size=1, value=i))
            row['hooks'][method] = '3:'+str(i)
        self.constructor = reg._constructor(row, 'settings', True)
        methods = dispatch._active('light != 0')+dispatch._execute('int', 'set(argument)', 'get()')
        self.text = auto_console._property(42, 'int', self.constructor+methods)
        self.table = '_ZTVN'+prefix+'E'

    def test_only_complete_overrides_move(self):
        ordered = module._ordered(self.text, self.image, self.family).decode()
        self.assertIn(self.constructor, ordered)
        self.assertTrue(ordered.endswith(self.text[self.text.index('private:'):]))

        def bodies(data):
            lines = data.splitlines(True)
            return {k: lines[v[0][0]-1:v[0][1]] for k, v in source.definitions(data).items() if k in self.order}
        self.assertEqual(list(bodies(ordered)), self.order)
        self.assertEqual(bodies(self.text), bodies(ordered))
        for bad in (self.text+self.text, self.text.replace('return false;', 'return __LINE__;'),
                    self.text.replace('virtual bool objectHasRange', 'virtual bool other'),
                    self.text.replace('private:', '#if SERVER\nprivate:')):
            self.assertIsNone(module._ordered(bad, self.image, self.family))
        first = self.image.symtab[4]
        for field in (dict(value=5), dict(section=2), dict(kind=1), dict(binding=1), dict(name='other')):
            with self.subTest(field=field), patch.dict(vars(first), field):
                self.assertIsNone(module._ordered(self.text, self.image, self.family))

    def test_shared_initializer_requires_both_observed_store_orders(self):
        header = 'class ConsoleObjectBaseImpl : public ConsoleObject\n{\n};\n'
        text = header+'static std::list<ConsoleObject*> settings;\n'+self.text
        fields = {('arg', 12): 'local', 'local': 512, 524: 16, 512: 1008,
                  673: ('byte value', 1), 672: ('byte value', 0)}
        tables = {self.table: [SimpleNamespace(value=1000)]}
        evidence = SimpleNamespace(image=self.image, types=SimpleNamespace(objects=tables),
                                   initialization=lambda: [fields])
        with patch.object(inventory, '_literal', return_value='brightness'):
            data = module._initializers(text, evidence, self.family).decode()
            self.assertIn('ConsoleObjectBaseImpl(mDefaultDynamicObjectName, "brightness")', data)
            self.assertIn('settings.push_back(this);', data)
            self.assertLess(data.index('m_isDynamic = true;'), data.index('m_hasReturnValue = false;'))
            for bad in ({512: 1000}, {672: ('byte value', 1)}, {673: ('byte value', 0)}):
                with patch.dict(fields, bad):
                    self.assertIsNone(module._initializers(text, evidence, self.family))
            for key in (524, 673):
                with patch.dict(fields, {}):
                    fields[key] = fields.pop(key)
                    self.assertIsNone(module._initializers(text, evidence, self.family))
            self.assertIsNone(module._initializers(text.replace('m_type = 1;', 'm_type = 2;'),
                                                   evidence, self.family))


class Receiver(unittest.TestCase):
    def test_module_allocation_is_within_a_single_verified_function(self):
        prefix = bytes.fromhex('c7042408000000e8')
        data = prefix+(0x2000-0x100c).to_bytes(4, 'little')+bytes.fromhex('c70000300000c7400401000000')
        section = SimpleNamespace(name='.text', size=len(data), address=0x1000)
        obj = SimpleNamespace(plt={0x2000: '_Znwj'}, sections=[section], bytes=lambda *args: data)
        layout = [dict(address=section.address, size=len(data))]
        instructions = [dict(offset=k) for k in (0, 7, 12, 18)]
        evidence = SimpleNamespace(image=obj, layout=layout, instructions=lambda row: instructions)
        self.assertTrue(module._Evidence.constructs(evidence, 0x3000))
        with patch.dict(obj.plt, {0x2000: '_ZdlPv'}):
            self.assertFalse(module._Evidence.constructs(evidence, 0x3000))
        instructions.pop()
        self.assertFalse(module._Evidence.constructs(evidence, 0x3000))
        layout.append(layout[0])
        with self.assertRaises(ValueError):
            module._Evidence.constructs(evidence, 0x3000)

    def test_factory_requires_the_emitting_unit_and_both_virtual_calls(self):
        def call(pc, target):
            return b'\xe8'+(target-pc-5).to_bytes(4, 'little', signed=True)

        code = bytes.fromhex('5589e583ec18895df88b450c8975fc85c0740d31c08b5df88b75fc89ec5dc390c7042418000000')
        code += call(0x1000+39, 0x3000)+bytes.fromhex('89042489c3')+call(0x1000+49, 0x2000)
        code += bytes.fromhex('8b45088b13891c2489442404ff520c85c089c6740489f0ebc68b03891c24ff5008ebf2')
        ctor = bytes.fromhex('5589e557565383ec3c8b7d08c70700500000')
        factory = '_ZN4dice3hfe5world12ClassFactoryINS1_4LampEE6createEjPNS0_5IBaseE'
        row = dict(name='_ZN4dice3hfe5world4LampC1Ev', address=0x2000)
        ev = SimpleNamespace(image=SimpleNamespace(plt={0x3000: '_Znwj'}), emitted={factory},
                             layout=[row], instructions=lambda entry: [{'bytes': '55'}])

        def check(data=code, point=0x5000):
            with patch.object(receivers, '_definition', side_effect=[(0x1000, data), (0x2000, ctor)]):
                return module._factory_site(ev, 'Lamp', point)
        self.assertEqual(check(), (24, [b'\x55']))
        for i in (0, 17, 40, 50, 67, 85):
            with self.subTest(offset=i), self.assertRaises(ValueError):
                check(code[:i]+bytes([code[i] ^ 1])+code[i+1:])
        with self.assertRaises(ValueError):
            check(point=0x5004)
        ev.emitted.clear()
        with self.assertRaises(ValueError):
            check()

    def test_size_alone_never_confirms_field_layout(self):
        rows = [dict(name='m_refCount', offset=4, type='int'), dict(name='m_links', offset=8, type='std::set<Node*>'),
                dict(name='m_enabled', offset=20, type='bool')]
        primary = dict(name='dice::hfe::world::Lamp', fields=rows)
        projection = '    bool getEnabled() const;\n    void setEnabled(bool);\n'
        stores = [bytes.fromhex(i) for i in ('c7470401000000', 'c7470800000000', 'c6471400')]
        reads = {'_ZN4dice3hfe5world4Lamp6getRefEv': (2, '5589e58b45085d8b4004c3'),
                 '_ZNK4dice3hfe5world4Lamp10getEnabledEv': (1, '5589e58b45085d0fb64014c3'),
                 '_ZN4dice3hfe5world4Lamp10setEnabledEb': (1, '5589e58b550c8b45088850145dc3')}

        def lookup(image, name, binding):
            expected, code = reads[name]
            self.assertEqual(binding, expected)
            return 0, bytes.fromhex(code)

        def valid(size=24, body=stores, declarations=projection):
            with patch.object(receivers, '_definition', side_effect=lookup):
                return module._fields(None, declarations, primary, size, body)

        self.assertTrue(valid())
        self.assertFalse(valid(size=28))
        self.assertFalse(valid(body=stores[1:]))
        self.assertFalse(valid(body=stores+stores[-1:]))
        self.assertFalse(valid(declarations=projection+'    void extra();\n'))
        with patch.dict(rows[1], offset=12):
            self.assertFalse(valid())
        for name, (binding, code) in reads.copy().items():
            with patch.dict(reads, {name: (binding, code.replace('14', '18').replace('04c3', '08c3'))}):
                self.assertFalse(valid())

    def test_ambiguous_slots_and_non_primary_bases_stop_the_trial(self):
        base = dict(type='p', public=True, offset=0)
        item = dict(name='method')
        table = dict(type='c', hierarchy={'c': dict(name='_ZTIN4LampE', bases=[base]),
                                         'p': dict(name='_ZTIN5ILampE', bases=[])},
                     groups=[dict(address_point=0x400, slots=[dict(targets=[item])])])

        def read(d):
            ev = SimpleNamespace(types=SimpleNamespace(describe=lambda name: d))
            return module._table(ev, ['Lamp', 'ILamp'])

        self.assertEqual(read(table), (0x400, ['method']))
        for change in (dict(offset=4), dict(public=False)):
            with patch.dict(base, change), self.assertRaises(ValueError):
                read(table)
        other = deepcopy(table)
        other['groups'][0]['slots'][0]['targets'].append(item)
        with self.assertRaises(ValueError):
            read(other)


class Retry(unittest.TestCase):
    def test_rebuild_stops_before_edits_on_stale_or_partial_input(self):
        key, path = '3:1', 'Lights.cpp'
        generated = b'namespace n {\nbool M::init() { return true; }\nbool M::close() { return true; }\n}\n'
        lifecycle = {'3:2': 'n::M::init()', '3:3': 'n::M::close()'}
        marked, slots, rejected = auto_slots.map_slots(generated.decode(), lifecycle)
        self.assertFalse(rejected)
        stamps = {'src/'+path: sha256(marked.encode()).hexdigest()}
        owner = SimpleNamespace(view=None, key=key, path='src/'+path, clean=lambda raw: raw,
                                items={k: dict(prototype=v) for k, v in lifecycle.items()},
                                plan=dict(reference=sha256(b'ref').hexdigest(), revision='rev', files=stamps,
                                          description=dict(units={key: dict(bodies=slots)})))
        checks = dict(coverage=dict(constructors=1, active=1, dispatch=1, unresolved_layouts=0),
                      registration_blockers={}, initializers={'init': '3:4'}, unresolved_layouts=[],
                      lists={'classes': '3:5', 'singletons': '3:6'}, lifecycle=lifecycle)
        family = dict(namespace='dice::hfe::world', anchor='anchor', classes={1: dict(hooks={'get': '3:7'})})
        with (patch.dict(auto_console._SOURCES, anchor=path),
              patch.object(inventory, 'inventory', return_value={key: family}),
              patch.object(auto_console, 'eligible', return_value=list(family['classes'].values())),
              patch.object(module.type_inventory, 'headers', return_value=('rev', {path: b'ref'})),
              patch.object(auto_console, 'expand', return_value=(generated, checks)),
              patch.object(module, '_ordered', return_value=None) as edits):
            attempt = lambda: module._projection(owner, None, marked.encode(), {'3:7'})
            for record, change in ((owner.plan, dict(reference='other')), (owner.plan, dict(revision='changed')),
                                   (stamps, {owner.path: 'other'}), (checks, dict(lists={})),
                                   (checks, dict(registration_blockers={'1': 'missing'})),
                                   (checks['coverage'], dict(unresolved_layouts=1)), (checks, dict(initializers={}))):
                with patch.dict(record, change):
                    self.assertIsNone(attempt())
            self.assertIsNone(module._projection(owner, None, marked.encode()+b'changed', {'3:7'}))
            self.assertIsNone(module._projection(owner, None, marked.encode(), {'3:99'}))
            edits.assert_not_called()
            attempt()
            edits.assert_called_once()

    def test_one_slot_only_for_exact_full_console_owners_with_a_current_gap(self):
        owner = SimpleNamespace(key='3:1', path='src/Lights.cpp', items={'3:2': {}}, exact=1,
                                plan=dict(console_family='3:1'))
        with patch.object(module, '_projection', return_value=b'candidate') as project:
            for flags in ({'console_family': '3:2'}, {'console_subset': {}}):
                with patch.dict(owner.plan, flags):
                    self.assertFalse(list(module.proposals(owner, None, b'', {'3:8'})))
            self.assertFalse(list(module.proposals(owner, None, b'', set())))
            owner.exact = 0
            self.assertFalse(list(module.proposals(owner, None, b'', {'3:8'})))
            project.assert_not_called()
            owner.exact = 1
            attempt, = module.proposals(owner, None, b'', {'3:8'})
            self.assertEqual(attempt['changes'], {owner.path: b'candidate'})
            project.side_effect = ValueError('unsupported layout')
            self.assertFalse(list(module.proposals(owner, None, b'', {'3:8'})))
