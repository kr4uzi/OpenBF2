"""A destructor pair's position alone cannot prove its origin."""
from types import SimpleNamespace
import unittest

from recon import destructor_trace as trace
from recon.type_evidence import TypeEvidence
from test_destructor_ownership import primary_image


def table(name, first, base=None):
    symbol = '_ZTV'+name
    hierarchy = {name: dict(name='_ZTI'+name, bases=[])}
    if base:
        hierarchy[name]['bases'].append(dict(type=base, offset=0, public=True))
        hierarchy[base] = dict(name='_ZTI'+base, bases=[])
    slots = [dict(index=i, targets=[]) for i in range(first)]
    for variant in ('D1', 'D0'):
        target = dict(symbol=variant, name='_ZN'+name+variant+'Ev')
        slots.append(dict(index=len(slots), targets=[target]))
    return dict(table=symbol, name=symbol, type=name, hierarchy=hierarchy, groups=[dict(slots=slots)])


class Trace(unittest.TestCase):
    def test_reachable_root_overrides_and_distinct_slot_ids(self):
        base = table('4Base', 1)
        child = table('5Child', 1, '4Base')
        db = {'_ZTV4Base': base}
        read = SimpleNamespace(objects=db, describe=db.__getitem__)
        result = trace.observe(None, 'sample', read, child)
        self.assertEqual(result['introduced_by'], 'Base')
        self.assertEqual([r['name'] for r in result['chain']], ['Child', 'Base'])
        self.assertEqual(result['chain'][0]['D0']['slot'], 2)
        base['groups'][0]['slots'] = []
        self.assertEqual(trace.observe(None, 'sample', read, child)['introduced_by'], 'Child')

    def test_no_inference_from_missing_ambiguous_or_reversed_entries(self):
        for options in ({}, {'alias': True}, {'swapped': True}):
            reader = TypeEvidence(primary_image(**options))
            result = trace.observe(None, 'sample', reader, reader.describe('_ZTVN4demo5ChildE'))
            self.assertEqual(result['state'], 'unresolved')
            self.assertIsNone(result['introduced_by'])
            self.assertEqual(len(result['chain']), int(not options))

    def test_conflicting_base_pair_or_multiple_address_points_stop_trace(self):
        child = table('5Child', 3, '4Base')
        db = {'_ZTV4Base': table('4Base', 0)}
        reader = SimpleNamespace(objects=db, describe=db.__getitem__)
        self.assertEqual(trace.observe(None, 'sample', reader, child)['state'], 'unresolved')
        child['groups'] *= 2
        self.assertEqual(trace.observe(None, 'sample', reader, child)['chain'], [])
