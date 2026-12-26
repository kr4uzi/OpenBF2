"""A newly finished file gets one normal, independently verified owner slot."""
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_owners, auto_plan, auto_promote, auto_published
from recon.util import atomic_json, digest


class CompletionTests(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.config = SimpleNamespace(root=self.root)
        self.desc = dict(units={})
        self.covered = {}
        control = patch.object(auto_published, 'covered', return_value=self.covered)
        self.read = control.start()
        self.addCleanup(control.stop)

    def make(self, ident, size, *, gained=True, second=None, **options):
        key = '3:'+str(ident)
        view = SimpleNamespace(root=self.root, pool_unit=key)
        plan = dict(profile={}, units={key: 'src/F'+str(ident)+'.cpp'}, **options)
        items = {'4:'+str(ident): dict(address=1000*ident, size=size)}
        if second:
            items['5:'+str(ident)] = dict(address=1000*ident+1, size=second)
        rows = {sid: dict(state='exact', object_sha256='obj'+key, dependencies={}) for sid in items}
        base = dict(results={k: dict(state='different' if gained else 'exact') for k in rows})
        atomic_json(auto_plan.folder(view)/'baseline.json', base)
        state = dict(snapshot='measured', baseline=digest(base))
        return auto_owners.Owner(view, state, plan, key, items, rows)

    def select(self, entries, width=2):
        ready = [(o, self.root/(o.key+'.json')) for o in entries]
        with patch.object(auto_promote.auto_coverage, 'providers', return_value={}), \
             patch.object(auto_promote, '_pool', return_value=(ready, {'3:99':'blocked'}, {})):
            picked, waiting = auto_promote._select(self.config, {}, {}, {}, self.desc, width, None, 4, None)
        self.assertEqual(waiting, {'3:99':'blocked'})
        self.assertTrue(all(path == self.root/(owner.key+'.json') for owner, path in picked))
        return [o.key for o, _ in picked]

    def test_one_slot_for_largest_new_completion(self):
        old = self.make(1, 2000, gained=False)
        small, large = self.make(2, 60), self.make(3, 500)
        self.assertEqual(self.select([old, small, large]), [large.key, old.key])
        self.read.assert_called_once()

    def test_rank_overlapping_ranges_once_and_ignore_covered_symbols(self):
        a,b,c = self.make(1, 40, second=40), self.make(2, 55), self.make(3, 400)
        self.covered['4:3'] = c.key
        self.assertEqual(self.select([a,c,b], 1), [b.key])

    def test_first_measurements_are_still_eligible_and_ties_are_stable(self):
        a,b,c = [self.make(i,n,gained=False) for i,n in enumerate((1,70,70),1)]
        self.assertEqual(self.select([a,c,b]), [c.key,a.key])

    def test_exclude_mapped_unfinished_and_provisional_owners(self):
        installed = self.make(1, 400)
        self.desc['units'][installed.key] = dict(partial={'4:1':'different'})
        pending = self.make(2, 300)
        pending.rows['4:2']['state'] = 'different'
        provisional = self.make(3, 200, provisional_owner=True)
        measured = self.make(4, 90)
        self.assertEqual(self.select([installed,pending,provisional,measured], 1), [measured.key])

    def test_keep_console_and_indivisible_providers(self):
        a,b,c = self.make(1,12),self.make(2,20),self.make(3,400)
        family = self.make(4,1,console_family=True)
        self.assertEqual(self.select([family,a,b,c]), [family.key,c.key])
        self.config.weak_groups = [(800,'consumer',{'one':{a.key},'two':{b.key}},
                                    {x.key:'obj'+x.key for x in (a,b)})]
        self.assertEqual(set(self.select([a,b,c])), {a.key,b.key})
        self.assertEqual(set(self.select([a,b,self.make(5,5),c],3)), {a.key,b.key,c.key})

    def test_changed_baseline_does_not_influence_selection(self):
        a,b = self.make(1,3), self.make(2,4)
        b.state['baseline'] = 'stale'
        with self.assertRaisesRegex(auto_promote.ReconError, 'changed completion baseline'):
            self.select([a,b], 1)

    def test_does_not_touch_fixed_selections(self):
        a,b = self.make(1,3), self.make(2,4)
        self.assertEqual(self.select([a,b]), [a.key,b.key])
        owners = {o.key:o for o in (a,b)}
        pending = dict(order=[a.key], owners={a.key:a.checkpoint})
        for named, proof in ((a.key,None), (None,pending)):
            ready, _ = auto_promote._select(self.config, owners, {}, {}, self.desc, 1, named, 4, proof)
            self.assertEqual(ready, [(a,None)])
        self.read.assert_not_called()

    def test_verified_gap_closure_outranks_unknowns_then_remaining_gaps(self):
        from recon import auto_weak_window
        largest, almost, cleared, first = (self.make(i,n) for i,n in enumerate((850,470,90,120),1))
        family = self.make(8,50,console_family=True)
        counts = {largest.key:8, almost.key:1, cleared.key:0}
        with patch.object(auto_weak_window, 'remaining', side_effect=lambda cfg, o:counts.get(o.key)):
            entries = [family,largest,almost,first,cleared]
            self.assertEqual(self.select(entries,4), [family.key,cleared.key,first.key,almost.key])
            next(iter(cleared.rows.values()))['state'] = 'different'
            self.assertEqual(self.select([cleared,almost,first],1), [first.key])
            self.config.weak_groups = [(800,'consumer',{'one':{largest.key},'two':{almost.key}},
                                        {x.key:'obj'+x.key for x in (largest,almost)})]
            self.assertEqual(set(self.select(entries[1:],2)), {largest.key,almost.key})
