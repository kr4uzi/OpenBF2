"""Declaration hints vs synthetic linked table, override and storage observations."""
import json
import unittest

from recon.type_reconcile import compare


def method(name, args='', const=False):
    return dict(name=name, parameters=args, const=const, pure=False, return_type='void', line=1)


def decl(name, bases, virtuals):
    return dict(name='n::'+name, line=1, virtuals=virtuals, issues=[], fields=[],
                bases=[dict(name=b, public=True, virtual=False) for b in bases])


def node(name, *bases):
    return dict(name='_ZTIN1n1'+name+'E', bases=[
        dict(type=b, offset=n, public=True) for b, n in bases])


class ReconcileTests(unittest.TestCase):
    def setUp(self):
        self.base = decl('A', [], [method('one', 'unsigned int index')])
        self.face = decl('B', ['A'], [method('two', 'const T* value', True),
                                     method('one', 'unsigned index = 0')])
        self.root = decl('C', ['P', '::n::B'], [method('two', 'T const* t', True),
                                                method('one', 'unsigned int n')])
        self.root['fields'] = [dict(name='value', type='int', offset=12, line=4)]
        self.classes = {d['name']: d for d in [self.root, self.face, self.base, decl('P', [], [])]}
        hierarchy = dict(A=node('A'), B=node('B', ('A', 0)), P=node('P'), C=node('C', ('P', 0), ('B', 8)))
        self.primary = dict(subobject_offset=0, address_point=104, types=['C', 'P'], slots=[])
        self.secondary = dict(subobject_offset=8, address_point=124, types=['B', 'A'], slots=[])
        table = dict(name='_ZTVN1n1CE', type='C', table='3:100', hierarchy=hierarchy,
                     groups=[self.primary, self.secondary])
        layout = dict(table='3:100', vptr_writes=[dict(offset=8, address_point=124, symbol='3:90')],
                      fields=[dict(getters=['getValue'], offset=12, size=4, evidence=[dict(symbol='3:5')])],
                      thunks=[])
        self.evidence = dict(table=table, signatures={}, layout=layout)
        for i, (name, args) in enumerate([('one', 'unsigned int'), ('two', 'n::T const*')]):
            target = dict(name=name, symbol=f'3:{i+1}')
            thunk = dict(symbol=f'3:{i+3}', name='thunk'+name, this_adjustment=-8, target_name=name)
            layout['thunks'].append(dict(offset=8, slot=i, symbol=thunk['symbol'], target=target['symbol']))
            self.primary['slots'].append(dict(index=i, byte_offset=i*4, targets=[target]))
            self.secondary['slots'].append(dict(index=i, byte_offset=i*4, targets=[thunk]))
            self.evidence['signatures'][name] = dict(state='resolved', method=name, owner='n::C',
                parameters=args, const=bool(i), symbol=target['symbol'], aliases=[])

    def read(self):
        return compare(self.root, self.classes, self.evidence)

    def test_secondary_reuses_inherited_positions_without_guessing_primary_order(self):
        result = self.read()
        self.assertEqual(json.loads(json.dumps(result)), result)
        primary, face = result['groups']
        self.assertIsNone(primary['declared'])
        self.assertEqual(primary['matched'], 0)
        self.assertTrue(all(s['implementation_agrees'] for s in primary['slots']))
        self.assertEqual(face['matched'], 2)
        self.assertEqual([s['declaration']['name'] for s in face['slots']], ['one', 'two'])
        self.assertEqual([r['offset'] for r in result['bases']], [0, 8])
        self.assertTrue(all(r['agrees'] for r in result['bases']))
        self.assertEqual(face['vptr_writes'], self.evidence['layout']['vptr_writes'])
        self.assertTrue(result['fields'][0]['agrees'])

    def test_const_parameters_and_scoped_lookup(self):
        method = self.face['virtuals'][0]
        for params, const in [('T*', True), ('const T*', False), ('wrong::T const*', True),
                              ('const T&', True), ('void (*callback)()', True)]:
            with self.subTest(params=params, const=const):
                method.update(parameters=params, const=const)
                slot = self.read()['groups'][1]['slots'][1]
                self.assertFalse(slot['agrees'])
        method.update(parameters='::n::T const * arg', const=True)
        self.assertEqual(self.read()['groups'][1]['matched'], 2)

    def test_primary_order_uses_base_then_secondary_only_methods_in_derived_order(self):
        self.classes['n::P']['virtuals'] = [method('one', 'unsigned int')]
        primary, secondary = self.read()['groups']
        self.assertEqual((primary['matched'], secondary['matched']), (2, 2))
        self.assertEqual([s['declaration']['name'] for s in primary['slots']], ['one', 'two'])
        self.assertEqual([m['name'] for m in self.root['virtuals']], ['two', 'one'])
        self.classes['n::P']['virtuals'][0]['return_type'] = 'int'
        self.assertIsNone(self.read()['groups'][0]['declared'])

    def test_explicit_new_destructor_uses_distinct_complete_and_deleting_slots(self):
        self.classes['n::P']['virtuals'] = [method('one', 'unsigned int')]
        self.root['virtuals'].insert(0, dict(method('~C'), return_type=''))
        last = self.primary['slots'].pop()
        for i, variant in enumerate(('D1', 'D0'), 1):
            target = dict(symbol=f'3:{i+10}', name=variant)
            self.evidence['signatures'][variant] = dict(
                state='resolved', symbol=target['symbol'], owner='n::C', method='~C',
                const=False, parameters='', destructor=variant)
            self.primary['slots'].append(dict(index=i, byte_offset=i*4, targets=[target]))
        self.primary['slots'].append(dict(last, index=3, byte_offset=12))
        primary, secondary = self.read()['groups']
        self.assertEqual((primary['matched'], secondary['matched']), (4, 2))
        self.assertEqual([r['declaration'].get('destructor') for r in primary['slots']],
                         [None, 'D1', 'D0', None])
        self.evidence['signatures']['D0']['destructor'] = 'D2'
        self.assertFalse(self.read()['groups'][0]['slots'][2]['agrees'])
        self.classes['n::P']['virtuals'].append(dict(method('~P'), return_type=''))
        self.assertIsNone(self.read()['groups'][0]['declared'])

    def test_inherited_interface_and_implicit_destructor_need_linked_evidence(self):
        # Add a zero-offset derived class above C. Its inherited secondary
        # group still belongs to C's second base.
        self.classes['n::P']['virtuals'] = [method('one', 'unsigned int')]
        self.root['virtuals'].append(dict(method('~C'), return_type=''))
        self.root = self.classes['n::D'] = decl('D', ['C'], [])
        table = self.evidence['table']
        table.update(name='_ZTVN1n1DE', type='D')
        table['hierarchy']['D'] = node('D', ('C', 0))
        self.primary['types'].insert(0, 'D')
        for i, variant in enumerate(('D1', 'D0'), 2):
            target = dict(symbol=f'3:{i+10}', name=variant)
            self.evidence['signatures'][variant] = dict(
                state='resolved', symbol=target['symbol'], owner='n::D', method='~D',
                const=False, parameters='', destructor=variant)
            self.primary['slots'].append(dict(index=i, byte_offset=i*4, targets=[target]))
        primary = self.read()['groups'][0]
        self.assertEqual(primary['matched'], 4)
        self.assertTrue(primary['slots'][2]['declaration']['implicit'])
        self.assertEqual(primary['slots'][3]['declaration']['introduced_by'], 'n::C')
        self.evidence['signatures']['D1']['destructor'] = 'D2'
        self.assertIsNone(self.read()['groups'][0]['declared'])
        self.evidence['signatures']['D1']['destructor'] = 'D1'
        table['hierarchy']['C']['bases'][1]['offset'] += 4
        self.assertIsNone(self.read()['groups'][0]['declared'])

    def test_secondary_return_spelling_conflict_requires_direct_thunk(self):
        self.classes['n::P']['virtuals'] = [method('one', 'unsigned int')]
        self.root['virtuals'][0]['return_type'] = 'T*'
        self.face['virtuals'][0]['return_type'] = 'alias::T*'
        result = self.read()
        self.assertEqual(result['groups'][0]['matched'], 2)
        self.assertIn('secondary return type spellings differ for two', result['issues'])
        self.evidence['layout'].pop('thunks')
        self.assertIsNone(self.read()['groups'][0]['declared'])

    def test_incomplete_or_ambiguous_secondary_interface_blocks_primary_projection(self):
        self.classes['n::P']['virtuals'] = [method('one', 'unsigned int')]
        self.evidence['layout']['thunks'].pop()
        self.assertIsNone(self.read()['groups'][0]['declared'])
        self.secondary['slots'].pop()
        self.assertIsNone(self.read()['groups'][0]['declared'])

    def test_source_and_elf_ambiguities_remain_open(self):
        self.evidence['layout']['thunks'].pop()
        self.assertEqual(self.read()['groups'][1]['matched'], 1)
        slot = self.secondary['slots'][0]
        slot['targets'].append(dict(slot['targets'][0]))
        self.assertEqual(self.read()['groups'][1]['matched'], 0)
        slot['targets'].pop()
        self.face['virtuals'].append(method('one', 'int n'))
        self.assertIsNone(self.read()['groups'][1]['declared'])
        self.face['virtuals'].pop()
        del self.classes['n::A']
        self.assertIsNone(self.read()['groups'][1]['declared'])

    def test_wrong_base_order_and_overlapping_field_annotations(self):
        self.root['bases'].reverse()
        self.assertFalse(any(r['agrees'] for r in self.read()['bases']))
        self.root['fields'].append(dict(name='other', offset=14, type='short', line=5))
        self.assertFalse(self.read()['fields'][0]['agrees'])
        self.root['fields'].pop()
        self.root['fields'][0]['type'] = 'short'
        self.assertFalse(self.read()['fields'][0]['agrees'])

    def test_mixed_evidence_or_class_identity(self):
        with self.assertRaises(ValueError):
            compare(self.face, self.classes, self.evidence)
        self.evidence['layout']['table'] = '3:101'
        with self.assertRaises(ValueError):
            self.read()
