"""Original slot and emitting-unit identity checks for inherited dispatch."""
from copy import deepcopy
from pathlib import Path
import tempfile
from types import SimpleNamespace as NS
import unittest

from recon import type_batch as batch, type_family as family
from recon.config import ReconError
from recon.util import atomic_json, digest


class FamilyTests(unittest.TestCase):
    def setUp(self):
        self.entry = dict(symbol='3:8', target='3:9', name='adjust', target_name='normal',
                          offset=12, slot=1, primary_slot=0, this_adjustment=-12)
        self.signature = dict(symbol='3:9', state='resolved', owner='Base', aliases=[])
        slot = dict(index=0, address=777, targets=[dict(name='normal', symbol='3:9')])
        self.evidence = dict(layout=dict(thunks=[self.entry]), signatures=dict(normal=self.signature),
                             table=dict(groups=[dict(slots=[slot])]))
        self.probes = {'3:8': dict(name='adjust', unit='3:5', binding='weak'),
                       '3:9': dict(name='normal', unit='3:5', binding='global')}
        self.original = dict(name='normal', address=777, symbol_table=3, unit_index=5,
                             emitted_index='', binding='global')

    def test_only_explicit_distinct_ancestor_specs(self):
        target = {'class': 'Child', 'unit': '3:1'}
        spec = {'class': 'Base', 'unit': '3:5'}
        family.validate(target)
        family.validate(dict(target, bases=[spec]))
        for bases in (None, [], {}, [spec, spec], [dict(spec, unit='3:1')], [dict(spec, unknown=True)],
                      [dict(spec, unit=None)], [{'class': 'Child', 'unit': '3:5'}], [spec]*17):
            with self.subTest(bases=bases), self.assertRaises((ValueError, ReconError)):
                family.validate(dict(target, bases=bases))

    def test_names_without_verified_code_and_signature_are_insufficient(self):
        self.assertEqual(family.pairs(self.evidence), {(12, 1): dict(self.entry, owner='Base')})
        self.assertFalse(family.pairs(dict(self.evidence, layout={})))
        for change in [dict(aliases=[{}]), dict(state='unresolved'), dict(symbol='3:10')]:
            signatures = dict(normal=dict(self.signature, **change))
            self.assertFalse(family.pairs(dict(self.evidence, signatures=signatures)))
        self.evidence['layout']['thunks'].append(self.entry)
        with self.assertRaisesRegex(ValueError, 'ambiguous'):
            family.pairs(self.evidence)

    def test_require_consistent_adjustment_primary_and_secondary_positions_and_owner(self):
        pairs = family.pairs(self.evidence)
        def join(parent, probes):
            return family.inherited(pairs, parent, 'Base', '3:5', probes)
        self.assertEqual(join(pairs, self.probes), list(pairs.values()))
        for key in ['target', 'symbol', 'primary_slot', 'this_adjustment', 'owner', 'slot', 'offset']:
            base = deepcopy(pairs)
            base[12, 1][key] = 'other'
            with self.subTest(key=key), self.assertRaisesRegex(ValueError, 'different ancestor slot'):
                join(base, self.probes)
        for symbol in self.probes:
            for change in [dict(unit='3:6'), dict(name='other'), dict(binding='local')]:
                probes = deepcopy(self.probes)
                probes[symbol].update(change)
                with self.assertRaisesRegex(ValueError, 'expected pinned'):
                    join(pairs, probes)
        with self.assertRaisesRegex(ValueError, 'no verified'):
            family.inherited({}, pairs, 'Base', '3:5', self.probes)

    def test_shared_slots_exclude_overrides_aliases_and_uncertain_weak_owners(self):
        def slots(parent, entry):
            return family.shared_slots(self.evidence, parent, 'Base', '3:5', {'3:9': entry})
        self.assertEqual(slots(self.evidence, self.original)['3:9']['slot'], 0)
        weak = dict(self.original, binding='weak')
        self.assertFalse(slots(self.evidence, weak))
        self.assertTrue(slots(self.evidence, dict(weak, emitted_index=5)))
        for change in [dict(address=123), dict(name='alias'), dict(unit_index=6)]:
            self.assertFalse(slots(self.evidence, dict(self.original, **change)))
        parent = deepcopy(self.evidence)
        parent['signatures']['normal']['aliases'] = ['other']
        self.assertFalse(slots(parent, self.original))
        parent = deepcopy(self.evidence)
        parent['table']['groups'][0]['slots'][0]['targets'][0]['symbol'] = '3:10'
        self.assertFalse(slots(parent, self.original))

    def test_body_and_thunk_verdicts_are_independent_and_require_both_judges(self):
        checks = {k: dict(state='exact') for k in self.probes}
        facts = dict(functions={k: dict(name=v['name'], state='exact', pending=None)
                               for k, v in self.probes.items()}, binding_conflicts=[])

        def coverage():
            row, = family.inspect_links([self.entry], facts, checks)
            return row['thunk_supported'], row['target_supported']

        self.assertEqual(coverage(), (True, True))
        checks['3:9']['state'] = 'different'
        self.assertEqual(coverage(), (True, False))
        facts['binding_conflicts'].append('adjust')
        self.assertEqual(coverage(), (False, False))
        checks['3:9']['state'] = 'exact'
        self.assertEqual(coverage(), (False, True))
        facts['functions']['3:9']['pending'] = 'unresolved reference'
        self.assertEqual(coverage(), (False, False))

    def test_tally_never_inflates_local_results_or_counts_a_missing_table(self):
        checks = dict(thunks=4, open_thunks=['3:8'], methods={'3:9': {}, '3:10': {}}, open_methods=['3:9'])
        link = dict(self.entry, thunk_supported=True, target_supported=False)
        parent = dict(links=[link], supported_shared=[], table_supported=True)
        full = family.tally(checks, [parent, parent], True)
        self.assertEqual(full['local_thunks'], 3)
        self.assertEqual(full['inherited_thunks'], ['3:8'])
        self.assertEqual(full['open_methods'], ['3:9'])
        self.assertEqual(checks['open_thunks'], ['3:8'])
        parent['supported_shared'] = ['3:9', '3:10']
        self.assertEqual(family.tally(checks, [parent], True)['inherited_methods'], ['3:9'])
        for a, b in [(True, False), (False, True)]:
            result = family.tally(checks, [dict(parent, table_supported=a)], b)
            self.assertEqual(result['open_thunks'], ['3:8'])
            self.assertEqual(result['open_methods'], ['3:9'])

    def test_parent_study_preserves_ordered_paths_and_probes(self):
        from unittest.mock import patch
        import prepare_parents as study
        prefix = 'cache/frozen/'
        sources = {'child.cpp': 'kept'}
        doc = dict(units={'3:1': prefix+'child.cpp'}, includes=[prefix], probes=[{'symbol': '3:2'}],
                   pins={prefix+'child.cpp': '79f076abdd19a752db7267bfff2f9022161d120dea919fdaca2ffdfc24ca8c96'})
        def add(raw, contents, unit):
            contents[study.UNITS[unit]] = 'fixture'
        with patch.object(study, 'read', return_value=(doc, prefix, sources, {})), patch.object(study, 'add', add):
            result, files = study.prepare(None)
            self.assertEqual(result['units']['3:1'], doc['units']['3:1'])
            self.assertEqual(result['probes'][:1], doc['probes'])
            self.assertEqual(len(result['probes']), 7)
            self.assertEqual(set(files), set(result['units'].values()))
            sources['child.cpp'] = 'changed'
            with self.assertRaisesRegex(ValueError, 'changed ordered'):
                study.prepare(None)

    def test_resume_verifies_ancestor_ledger_as_well_as_child(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory).resolve()
            def record(name):
                data = dict(owner=name)
                file = 'state/types/ledger/'+digest(data)+'.json'
                atomic_json(root/file, data)
                return dict(ledger=file, ledger_sha256=digest(data))
            child, base = record('Child'), record('Base')
            config = NS(root=root, path=lambda n: root/n)
            folder = root/'state/types/trial/child/converted'
            batch.save(folder, dict(child, status='measured', family=dict(bases=[base])))
            self.assertEqual(batch.load(config, folder)['family']['bases'], [base])
            atomic_json(root/base['ledger'], {})
            with self.assertRaisesRegex(ValueError, 'changed trial ledger'):
                batch.load(config, folder)
