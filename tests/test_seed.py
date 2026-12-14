"""Offline checks for the isolated header-to-method handoff."""
from copy import deepcopy
from pathlib import Path
import sqlite3
import tempfile
from types import SimpleNamespace as NS
import unittest
from unittest.mock import patch

from recon import seed, seed_bodies
from recon.config import ReconError
from recon.util import atomic_json, digest, file_hash


class ReferenceSeedTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name).resolve()
        self.ref = self.root/'ref'
        self.path = self.ref/'Code/BF2/Thing.cpp'
        self.path.parent.mkdir(parents=True)
        self.src = 'namespace app {\nint Thing::size(int n) const\n{ return n + 42; }\n}\n'
        self.path.write_text(self.src)
        self.name = 'app::Thing::size'
        self.new = self.src.replace('42', '7')
        self.config = NS(root=self.root, reference=self.ref, original=lambda _: self.path,
                         path=lambda path: self.root/path)
        self.state = NS(db=sqlite3.connect(':memory:'))
        self.addCleanup(self.state.db.close)
        self.state.db.execute('CREATE TABLE reference_entries(program,address,symbol,file,start,end)')
        self.state.db.execute("INSERT INTO reference_entries VALUES('x','0x100','app::Thing::size(int) const',"
                              "'Code/BF2/Thing.cpp',2,3)")
        self.doc = dict(program='x', units={'1:2': 'tree/Thing.cpp'})
        self.item = NS(doc=self.doc, prefix='tree/', evidence={},
                       plan=dict(unit='1:2', header='Thing.h'), proposed={'Thing.cpp': self.new, 'Thing.h': ''})
        self.case = NS(item=self.item, declaration=dict(name='app::Thing'))
        member = '_ZNK3app5Thing4sizeEi'
        self.probe = dict(unit='1:2', symbol='1:3', name=member, address=256)
        self.symbol = NS(table=1, index=3, name=member, value=256)

    def locate(self):
        with patch.object(seed_bodies.type_signatures, '_prototype', return_value='app::Thing::size(int) const'):
            return seed_bodies.locate(self.config, self.state, None, self.case, self.item.proposed,
                                      self.probe, self.symbol, self.src.encode())

    def test_same_line_count_cannot_hide_reference_drift_or_wrong_signature(self):
        self.path.write_text(self.new)
        with self.assertRaisesRegex(ValueError, 'pinned reference'):
            self.locate()
        for change in (self.src.replace(' const', ''), self.src.replace('int n', 'float n')):
            self.src = change
            self.path.write_text(change)
            self.item.proposed['Thing.cpp'] = change
            with self.assertRaisesRegex(ValueError, 'indexed signature'):
                self.locate()

    def test_schedule_preserves_already_matching_probes(self):
        search = NS(dice={'1:3': self.probe, '1:8': dict(self.probe, symbol='1:8')})
        checks = {'1:3': dict(state='different'), '1:8': dict(state='exact')}
        blobs = ('revision', {'Thing.cpp': self.src.encode()})
        with patch.object(seed_bodies.type_inventory, 'headers', return_value=blobs), \
             patch.object(seed_bodies.type_signatures, '_prototype', return_value='app::Thing::size(int) const'):
            available, issues, matched = seed_bodies.options(
                self.config, self.state, None, self.case, self.item.proposed, search, {'1:3': self.symbol}, checks)
        self.assertEqual([pair[0]['symbol'] for pair in available], ['1:3'])
        self.assertEqual(matched, ['1:8'])
        self.assertFalse(issues)

    def test_defer_ties_and_missing_or_pending_drafts(self):
        context = NS(config=self.config, search=NS(program=NS(symtab=[])),
                     plan=dict(targets=[{'class': 'Thing', 'imports': ['Base.h']}]))
        drafts = dict(classes={'Thing': dict(path='Thing.h')},
                      headers={'Thing.h': dict(status='draft'), 'Base.h': dict(status='pending')})
        batch = dict(summary=dict(shortlist={'Thing': ['inline', 'converted']}),
                     trials=[dict(owner='Thing', variant='inline', status='measured')])
        with patch.object(seed, 'partial', return_value={}):
            proposals, groups = seed.collect(context, self.state, None, drafts, batch)
            self.assertFalse(groups)
            self.assertEqual(proposals[0]['deferred'], 'tied variants')
            batch['summary']['shortlist']['Thing'] = ['inline']
            proposals, groups = seed.collect(context, self.state, None, drafts, batch)
            self.assertFalse(groups)
            self.assertEqual(proposals[0]['unavailable_drafts'], ['Base.h'])

    def test_exact_location_is_bound_to_address_symbol_file_and_original_unit(self):
        meta, revised = self.locate()
        self.assertEqual(revised, self.src)
        self.assertEqual(meta['reference_sha256'], file_hash(self.path))
        self.assertTrue(meta['changed'])
        self.assertEqual(self.path.read_text(), self.src)
        self.probe['unit'] = '1:4'
        with self.assertRaisesRegex(ValueError, 'wrong function'):
            self.locate()
        self.probe['unit'] = '1:2'
        self.state.db.execute('UPDATE reference_entries SET address="0x101"')
        with self.assertRaisesRegex(ValueError, 'reference body'):
            self.locate()

    def test_uses_the_actual_header_when_a_body_has_moved(self):
        self.item.proposed['Thing.h'] = self.new
        with self.assertRaisesRegex(ValueError, 'repeated'):
            self.locate()
        self.item.proposed['Thing.cpp'] = ''
        meta, revised = self.locate()
        self.assertEqual(meta['destination'], 'Thing.h')
        self.assertEqual(revised, self.src)

    def test_refuses_ambiguous_sources_and_line_drift(self):
        self.state.db.execute("INSERT INTO reference_entries SELECT program,address,symbol,'other',start,end "
                              "FROM reference_entries")
        with self.assertRaisesRegex(ValueError, 'ambiguous'):
            self.locate()
        for target, lines in ((self.new, (1, 3)), (self.new*2, (2, 3)),
                              (self.new.replace('int n', 'int count'), (2, 3))):
            with self.assertRaises(ValueError):
                seed_bodies.transplant(self.src, target, self.name, lines)

    def test_body_rules_preserve_outer_source(self):
        changed = self.src.replace('return n + 42;', '/* } */ return n;')
        before = '// prefix\n'+self.new+'// trailing\n'
        result, _, _ = seed_bodies.transplant(changed, before, self.name, (2, 3))
        self.assertEqual(result, '// prefix\n'+changed+'// trailing\n')
        for body in ('asm("nop");', '#include "x.h"'):
            with self.assertRaises(ReconError):
                seed_bodies.transplant(self.src.replace('return n + 42;', body), self.new, self.name, (2, 3))

    def test_one_per_class_before_repeating_and_explicit_bounds(self):
        self.assertEqual(list(seed.schedule([['a', 'b'], [], ['c'], ['d']], 3)), ['a', 'c', 'd'])
        self.assertEqual(list(seed.schedule([], 2)), [])
        for limit in (0, 65):
            with self.assertRaisesRegex(ValueError, 'limit'):
                seed.run(self.config, NS(headers=12, functions=limit))

    def test_replay_preserves_partial_properties_without_promotion(self):
        props = dict(table_supported=True, bases=[dict(name='Base', corroborated=False)], open_types=['type'],
                     fields=[dict(offset=8, corroborated=False)], open_slots=[], ambiguities=[], limitations=[],
                     size=dict(allocations=[dict(size=32, factory_supported=False)], conflicting=False),
                     lifetime={'1:7': dict(supported=False)}, open_methods=['1:3'],
                     groups=[dict(offset=8, constructor_supported=False, slots=[dict(target_supported=False)])])
        ledger = dict(scope='isolated', owner='Thing', header=dict(failures=['unconfirmed fields']), properties=props)
        path = self.root/'ledger.json'
        atomic_json(path, ledger)
        row = dict(ledger='ledger.json', ledger_sha256=digest(ledger), owner='Thing',
                   layout=dict(probe=dict(size=32), without_witness=['value']))
        result = seed.partial(self.config, row)
        self.assertEqual(result['compiled_size'], 32)
        self.assertTrue(result['unresolved']['size'])
        self.assertEqual(result['unresolved']['lifetime'], ['1:7'])
        self.assertEqual(result['unresolved']['fields'], [8])
        self.assertEqual(result['unresolved']['virtual_targets'], [dict(offset=8, slot=0)])
        atomic_json(path, dict(ledger, scope='production'))
        with self.assertRaises(ValueError):
            seed.partial(self.config, row)

    def test_measure_changed_body_checks_regressions_across_units(self):
        meta, revised = self.locate()
        search = NS(program=object())
        def facts(program, obj, key, evidence):
            return dict(functions={'1:3': dict(state='exact', pending=False, name='member')},
                        binding_conflicts=[], facts=[obj], unit_state='different')
        context = NS(config=self.config, search=search, observe=facts)
        self.item.doc['program_sha256'] = file_hash(self.path)
        old = dict(spec={}, checks={'1:3': dict(state='different'), '1:9': dict(state='exact')},
                   builds={'1:2': dict(sha256='a'), '1:8': dict(sha256='b')})
        before = (old, {'1:2': 'same', '1:8': 'lost'})
        new = deepcopy(old)
        new['checks'] = {'1:3': dict(state='exact', percentage=100), '1:9': dict(state='different')}
        new['builds']['1:2'] = dict(sha256='c', dependencies={'/checkout/tree/Thing.cpp': dict(sha256=seed.sha(revised))})
        new['builds']['1:8']['sha256'] = 'd'
        with patch.object(seed.type_check, 'measure', return_value=(new, {'1:2': 'same', '1:8': 'new'})):
            row = seed.check_body(context, (self.case, before), meta, revised, self.root/'trial')
            self.assertEqual(file_hash(self.root/'trial/body.cpp'), meta['body_sha256'])
            with self.assertRaisesRegex(ValueError, 'changed candidate body'):
                seed.check_body(context, (self.case, before), meta, self.new, self.root/'trial')
            self.assertTrue(row['regression'])
            self.assertEqual(row['lost_probes'], ['1:9'])
            self.assertIn('1:8', row['lost_facts'])
            self.assertEqual(self.item.proposed['Thing.cpp'], self.new)
            with self.assertRaisesRegex(ValueError, 'did not consume'):
                seed.check_body(context, (self.case, before), meta, revised+' ', self.root/'trial')
