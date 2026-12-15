"""Only a complete, disjoint family can locate a single source destructor."""
from types import SimpleNamespace
import unittest

from recon import auto_destructors, auto_owner_issues, auto_owners, auto_slots


class Destructors(unittest.TestCase):
    def setUp(self):
        self.prototype = 'test::Box::~Box()'
        self.text = 'namespace test {\nBox::Box() : Base() {}\nBox::~Box() {}\n}\n'
        self.symbols = [
            SimpleNamespace(table=7, index=i+1, kind=2, binding=1, visibility=0, section=4, size=20,
                            value=100+32*i, name='_ZN4test3Box'+variant+'Ev')
            for i, variant in enumerate(('D2', 'D0', 'D1'))]
        self.population = {'7:'+str(s.index): dict(prototype=self.prototype, size=s.size, unit='7:8',
                                                  address=s.value) for s in self.symbols}
        self.selected = {k: self.prototype for k in self.population}

    def identify(self):
        return auto_destructors.identify(SimpleNamespace(symtab=self.symbols), '7:8',
                                         self.population, self.selected)

    def test_single_body_reidentified_after_cleaning(self):
        family = self.identify()
        self.assertEqual(family, dict(D0='7:2', D1='7:3', D2='7:1'))
        sid = family['D1']
        self.assertFalse(auto_slots.map_slots(self.text, self.selected)[1])
        selected = {sid: self.prototype}
        self.assertFalse(auto_slots.map_slots(self.text, selected)[1])
        marked, slots, errors = auto_slots.map_slots(self.text, selected, destructor=sid)
        self.assertEqual((slots, errors), ({sid: 'slot_7_3'}, {}))
        self.assertIn('Box::~Box();', auto_slots.declarations(marked, slots[sid], ''))
        unit = dict(bodies=slots)
        plan = dict(description=dict(units={'7:8': unit}), destructor_family=family)
        owner = auto_owners.Owner(None, {}, plan, '7:8', {sid: self.population[sid]}, {})
        self.assertEqual(owner.clean(marked.encode()), marked.encode())
        plan.pop('destructor_family')
        with self.assertRaises(auto_owners.ReconError):
            owner.clean(marked.encode())

    def test_mismatched_incomplete_ambiguous_or_overlapping_family(self):
        for field, value in [('name', '_ZN4test3BoxD0Ev'), ('visibility', 2), ('index', 4),
                             ('kind', 1), ('binding', 2), ('size', 0), ('value', 99), ('section', 0)]:
            with self.subTest(field=field):
                first = self.symbols[0]
                self.symbols[0] = SimpleNamespace(**(vars(first) | {field: value}))
                self.assertIsNone(self.identify())
                self.symbols[0] = first
        self.population['7:1']['address'] = self.symbols[0].value = 115
        self.assertIsNone(self.identify())
        self.selected.pop('7:1')
        self.assertIsNone(self.identify())

    def test_no_ambiguous_or_indirect_destructor_slots(self):
        for text in [self.text*2, self.text.replace('~Box', '~Base'), self.text.replace('Box::~Box()', ''),
                     '#if DEDICATED\n'+self.text+'#endif\n', self.text.replace('~Box()', '~Box(int)')]:
            self.assertFalse(auto_slots.map_slots(text, {'7:3': self.prototype}, destructor='7:3')[1])
        self.assertFalse(auto_slots.map_slots(self.text, self.selected, destructor='7:3')[1])
        self.assertFalse(auto_slots.map_slots(self.text, {'7:3': self.prototype}, destructor='7:2')[1])

    def test_projection_and_migration_fail_closed_on_unknown_inputs(self):
        self.assertEqual(auto_destructors.declarations(auto_destructors._BUNDLE, {}, set()), {})
        self.assertEqual(auto_owner_issues.ordinary_rules(['unknown', 'other']), ['unknown', 'other'])
