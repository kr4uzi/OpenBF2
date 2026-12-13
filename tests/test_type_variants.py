"""Source placement hypotheses using invented declarations and linked slot observations."""
import json
from types import SimpleNamespace
import unittest

from recon import type_declarations, type_reconcile, type_variants
from recon.config import ReconError


HEADER = '''namespace n {
class A {
public:
    virtual int count(unsigned int n) const; // count hint
    virtual ~A();
    struct Nested { int x; };
    virtual void reset();
private:
    virtual bool ready();
    int value;
};
} // namespace n
'''

SOURCE = '''#include "A.h"
namespace n {
void A::reset() { value = 0; }
int A::count(unsigned int length) const { return value + length; }
bool A::ready() { return value != 0; }
A::~A() {}
}
'''


class VariantTests(unittest.TestCase):
    def setUp(self):
        self.converted = {'A.h': HEADER, 'A.cpp': SOURCE, 'Other.h': '// unchanged\n'}
        self.owner = 'n::A'
        self.decl = type_declarations.analyze(HEADER)['declarations'][0]
        slots, signatures = [], {}
        for index, name in enumerate(('reset', 'ready', '~A', 'count')):
            symbol = f'12:{index+1}'
            target = dict(symbol=symbol, name='implementation'+str(index))
            signatures[target['name']] = dict(state='resolved', owner=self.owner, method=name, symbol=symbol,
                                              weak=name != 'ready', aliases=[], const=name == 'count',
                                              destructor='D0' if name == '~A' else None,
                                              parameters='unsigned int' if name == 'count' else '')
            slots.append(dict(index=index, targets=[target], byte_offset=4*index))
        table = dict(table='12:9', type='A', name='_ZTVN1n1AE',
                     hierarchy={'A': dict(name='_ZTIN1n1AE', bases=[])},
                     groups=[dict(types=['A'], address_point=40, subobject_offset=0, slots=slots)])
        evidence = dict(table=table, signatures=signatures, layout=dict(table='12:9', fields=[], vptr_writes=[]))
        self.item = SimpleNamespace(plan=dict(header='A.h', unit='12:5'), prefix='pin/',
                                    doc=dict(units={'12:5': 'pin/A.cpp'}), evidence=evidence)
        self.rec = type_reconcile.compare(self.decl, {}, evidence)

    def generate(self, variant):
        return type_variants.generate(self.item, self.decl, self.rec, self.converted, variant)

    def test_converted_is_a_copy(self):
        proposal, report = self.generate('converted')
        self.assertEqual(proposal, self.converted)
        self.assertIsNot(proposal, self.converted)
        self.assertEqual(report, dict(variant='converted', order=[], inline=[], skipped=[]))
        with self.assertRaises(ValueError):
            self.generate('other')

    def test_order_keeps_access_destructor_and_unrelated_lines(self):
        proposal, report = self.generate('order')
        expected = HEADER.splitlines(keepends=True)
        expected[3], expected[6] = expected[6], expected[3]
        self.assertEqual(proposal, {**self.converted, 'A.h': ''.join(expected)})
        self.assertEqual(report['order'], [dict(method='reset', slot=0, from_line=7, to_line=4),
                                           dict(method='count', slot=3, from_line=4, to_line=7)])
        self.assertEqual(self.converted['A.h'], HEADER)

    def test_combined_moves_only_weak_definitions_inside_the_namespace(self):
        proposal, report = self.generate('order-inline')
        self.assertEqual(report['inline'], ['reset', 'count'])
        self.assertEqual(len(report['order']), 2)
        self.assertFalse(report['skipped'])
        self.assertEqual(report, json.loads(json.dumps(report)))
        self.assertIn('};\n\ninline void A::reset()', proposal['A.h'])
        self.assertIn('inline int A::count(unsigned int length) const', proposal['A.h'])
        self.assertNotIn('A::count', proposal['A.cpp'])
        self.assertNotIn('A::reset', proposal['A.cpp'])
        self.assertIn('bool A::ready()', proposal['A.cpp'])
        self.assertIn('A::~A()', proposal['A.cpp'])
        self.assertEqual(self.converted['A.cpp'], SOURCE)
        self.assertEqual(self.generate('order-inline'), (proposal, report))

    def test_uncertain_or_inline_definition_is_left_in_place(self):
        definition = 'void A::reset() { value = 0; }'
        for replacement in ('inline '+definition, definition+'\n'+definition, '', 'void A::reset(int n) {}',
                            'void A::reset() const {}', 'int A::reset() { return 1; }',
                            'void A::reset() { if (value) { value = 0; } }',
                            'void A::reset() { __asm__("nop"); }'):
            with self.subTest(replacement=replacement):
                self.converted['A.cpp'] = SOURCE.replace(definition, replacement)
                proposal, report = self.generate('inline')
                self.assertEqual(report['inline'], ['count'])
                skipped, = report['skipped']
                self.assertEqual(skipped['method'], 'reset')
                self.assertTrue(skipped['reason'])
                self.assertIn(replacement, proposal['A.cpp'])

    def test_inline_carries_guarded_direct_constant_dependency(self):
        self.converted['A.cpp'] = '#include "Ids.h"\n'+SOURCE.replace('value = 0', 'value = KEY_count')
        self.converted['Ids.h'] = '#ifndef IDS_H\n#define IDS_H\nconst unsigned int KEY_count = 4;\n#endif\n'
        self.converted['A.h'] = HEADER.replace('namespace n {', '#include "Other.h"\nnamespace n {')
        self.decl = type_declarations.analyze(self.converted['A.h'])['declarations'][0]
        self.rec = type_reconcile.compare(self.decl, {}, self.item.evidence)
        proposal, edits = self.generate('inline')
        self.assertEqual(edits['includes'], ['Ids.h'])
        self.assertIn('#include "Ids.h"', proposal['A.h'])
        self.converted['Ids.h'] = 'const unsigned int KEY_count = 4;'
        with self.assertRaisesRegex(ValueError, 'unsafe inline dependency'):
            self.generate('inline')

    def test_signature_disagreement_disables_movement(self):
        self.rec['groups'][0]['slots'][0]['implementation_agrees'] = False
        proposal, report = self.generate('order-inline')
        self.assertEqual(report['inline'], ['count'])
        self.assertEqual(report['order'], [])
        self.assertIn('void A::reset()', proposal['A.cpp'])

    def test_rejects_stale_declaration_and_slot(self):
        self.converted['A.h'] = '\n'+HEADER
        with self.assertRaisesRegex(ValueError, 'declaration'):
            self.generate('order')
        self.converted['A.h'] = HEADER
        self.rec['groups'][0]['slots'][0]['index'] = 5
        with self.assertRaisesRegex(ValueError, 'slot identity'):
            self.generate('inline')

    def test_rechecks_header_style(self):
        self.converted['A.h'] += 'void f() { __asm__("nop"); }\n'
        with self.assertRaises(ReconError):
            self.generate('order')
