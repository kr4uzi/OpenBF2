"""Private edits can request one ordinary comparison, never establish a match."""
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_owners, auto_plan, auto_promote, auto_published, auto_weak_window
from recon.util import atomic_json, digest


class RepairSelection(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root)
        self.desc = dict(units={})
        self.gaps = {}
        self.enterContext(patch.object(auto_promote.auto_coverage, 'providers', return_value={}))
        self.enterContext(patch.object(auto_published, 'covered', return_value={}))
        self.enterContext(patch.object(auto_weak_window, 'remaining',
                                       side_effect=lambda config, o: self.gaps.get(o.key)))
        self.batch = [self.make(i) for i in range(1, 5)]

    def make(self, ident, size=1, *, repair=False, member=None, gaps=0, installed=False, **flags):
        key = '3:'+str(ident)
        path = f'src/File{ident}.cpp'
        view = SimpleNamespace(root=self.root, pool_unit=key)
        plan = dict(profile=dict(program_sha256='program'), units={key: path}, **flags)
        sid = '4:'+str(ident)
        items = {sid: dict(address=ident*1000, size=size)}
        if repair:
            items['5:'+str(ident)] = dict(address=ident*1000+size, size=2)

        extra = '6:'+str(ident)
        if installed:
            items[extra] = dict(address=ident*1000+size+4, size=6)

        def rows(new):
            gained = new or not repair or member is not None
            facts = [f'unit {key} program']
            if gained:
                facts += ['checks function '+sid, 'binding '+sid]
            if installed:
                facts += ['checks function '+extra, 'binding '+extra]
            if new and member:
                facts += ['header_copies function '+member, 'binding '+member]
            return {s: dict(state='exact' if s == extra or gained and s == sid else 'different',
                            unit_state='incomplete', facts=facts, dependencies={},
                            object_sha256=('new' if new else 'old')+key, source_sha256='source')
                    for s in items}

        folder = auto_plan.folder(view)
        before, after = rows(False), rows(True)
        baseline = dict(plan=digest(plan), results=before)
        atomic_json(folder/'baseline.json', baseline)
        old = digest(baseline)
        atomic_json(folder/'checks'/(old+'.json'), baseline)
        snapshot = digest(dict(plan=digest(plan), results=after))
        hint = dict(object_sha256='new'+key, counts=dict(different=int(repair), missing=gaps, extra=0, unverified=0))
        state = dict(snapshot=snapshot, baseline=old, files={path: 'source'}, unit_counts={key: hint})
        if repair:
            trial = dict(status='accepted', owners=[key], symbol=sid, snapshot=snapshot,
                         before_snapshot=old, measured=digest(after))
            if member:
                trial['members'] = [member]
            state['type_trials'] = {'trial': trial}
        return auto_owners.Owner(view, state, plan, key, items, after)

    def select(self, entries, width=4):
        ready = [(o, self.root/(o.key+'.json')) for o in entries]
        with patch.object(auto_promote, '_pool', return_value=(ready, {'3:99': 'blocked'}, {})):
            selected, waiting = auto_promote._select(self.config, {}, {}, {}, self.desc, width, None, 4, None)
        self.assertEqual(waiting, {'3:99': 'blocked'})
        self.assertTrue(all(path == self.root/(o.key+'.json') for o, path in selected))
        return [o.key for o, _ in selected]

    def test_one_slot_weighs_actual_gain_against_remaining_checks(self):
        large = self.make(8, 900, repair=True, gaps=200)
        close = self.make(9, 500, repair=True, gaps=10)
        ordinary = [o.key for o in self.batch]
        entries = [*self.batch, large, close]
        self.assertEqual(self.select(entries), [*ordinary[:3], close.key])
        self.assertEqual(self.select(entries, 1), ordinary[:1])
        self.assertEqual(self.select(entries, 6), [o.key for o in entries])
        self.assertEqual(self.select([*self.batch[:3], large, close]), [*ordinary[:3], large.key])
        self.assertFalse((self.root/'results').exists())
        self.assertFalse((self.root/'src').exists())

    def test_previous_object_counts_do_not_win_and_ties_keep_order(self):
        a = self.make(5, 800, repair=True)
        a.state['unit_counts'][a.key]['object_sha256'] = 'another'
        b, c = [self.make(i, 100, repair=True) for i in (6, 7)]
        self.assertEqual(self.select([*self.batch, a, c, b])[-1], c.key)

    def test_new_binding_can_unlock_an_earlier_match(self):
        direct = self.make(5, 60, repair=True)
        binding = self.make(6, 200, repair=True, member='9:1')
        entries = [*self.batch, direct, binding]
        self.assertEqual(self.select(entries)[-1], direct.key)
        self.gaps[binding.key] = 0
        self.assertEqual(self.select(entries)[-1], binding.key)
        self.gaps[binding.key] = 1
        self.assertEqual(self.select([*self.batch, binding])[-1], self.batch[-1].key)
        self.gaps.clear()
        self.assertEqual(self.select([*self.batch, binding])[-1], binding.key)
        binding.state['type_trials']['trial']['members'] = ['9:2']
        self.assertEqual(self.select([*self.batch, binding])[-1], self.batch[-1].key)

    def test_complete_comparisons_console_and_supplier_groups_take_priority(self):
        repair = self.make(5, 60, repair=True)
        entries = [*self.batch, repair]
        first, second, third, last = self.batch
        self.gaps = {o.key: 0 for o in self.batch}
        ordinary = [o.key for o in self.batch]
        self.assertEqual(self.select(entries), ordinary)
        self.gaps.clear()
        last.rows['4:4']['unit_state'] = 'complete'
        self.assertEqual(self.select(entries), ordinary)
        last.rows['4:4']['unit_state'] = 'incomplete'
        self.gaps = {first.key: 2}
        self.assertEqual(self.select(entries), [second.key, third.key, last.key, first.key])
        self.gaps.clear()
        for owner in (first, second, third):
            owner.plan['console_family'] = True
        self.assertEqual(self.select(entries), ordinary)
        providers = [self.make(10+i, 7, repair=True) for i in range(4)]
        self.config.weak_groups = [(420, 'consumer', {str(i): {o.key} for i, o in enumerate(providers)},
                                    {o.key: 'new'+o.key for o in providers})]
        self.assertEqual(set(self.select([last, repair, *providers])), {o.key for o in providers})

    def test_covered_slots_and_provisional_owners_do_not_win(self):
        repair = self.make(5, 300, repair=True, installed=True)
        self.desc['units'][repair.key] = dict(bodies={'4:5': 'a', '5:5': 'b', '6:5': 'c'},
                                              partial={'5:5': 'different'})
        owners = [self.make(i, 80, repair=True, **{flag: True}) for i, flag in enumerate(
            ('provisional_owner', 'destructor_family', 'experiments', 'pilot'), 6)]
        self.assertEqual(self.select([*self.batch, repair, *owners]), [o.key for o in self.batch])
        self.desc['units'][repair.key]['partial'] = {'4:5': 'different'}
        self.assertEqual(self.select([*self.batch, repair]), [o.key for o in self.batch])
        self.desc['units'][repair.key]['partial'] = {'4:5': 'different', '5:5': 'different'}
        self.assertEqual(self.select([*self.batch, repair])[-1], repair.key)

    def test_stale_records_pauses_and_unfinished_batches_leave_ordinary_order(self):
        for i, change in enumerate((dict(status='rejected'), dict(snapshot='other'), dict(measured='other'),
                                    dict(owners=['3:99']), dict(before_snapshot='../invalid')), 10):
            with self.subTest(change=change):
                repair = self.make(i, 70, repair=True)
                repair.state['type_trials']['trial'].update(change)
                self.assertEqual(self.select([*self.batch, repair]), [o.key for o in self.batch])
        prior, paused, interrupted, pending = [self.make(i, 50, repair=True) for i in range(5, 9)]
        old = prior.state['type_trials']['trial']['before_snapshot']
        atomic_json(auto_plan.folder(prior.view)/'checks'/(old+'.json'), {})
        (auto_plan.folder(paused.view)/'pause').touch()
        interrupted.state['pending_type'] = {}
        pending.state['batch'] = dict(phase='unconfirmed')
        self.assertEqual(self.select([*self.batch, prior, paused, interrupted, pending]),
                         [o.key for o in self.batch])

    def test_repair_needs_one_bound_comparison_and_unchanged_files(self):
        missing, different, ambiguous, stale = [self.make(i, 50, repair=True) for i in range(5, 9)]
        missing.rows['4:5']['facts'].remove('binding 4:5')
        different.rows['5:6']['object_sha256'] = 'another'
        for owner in (missing, different):
            trial = owner.state['type_trials']['trial']
            trial['measured'] = digest(owner.rows)
            owner.state['snapshot'] = trial['snapshot'] = digest(dict(plan=digest(owner.plan), results=owner.rows))
        ambiguous.state['type_trials']['duplicate'] = ambiguous.state['type_trials']['trial'].copy()
        stale.state['files'][stale.path] = 'changed'
        self.assertEqual(self.select([*self.batch, missing, different, ambiguous, stale]),
                         [o.key for o in self.batch])

    def test_cached_failure_still_leaves_the_pool(self):
        repair = self.make(5, 50, repair=True)
        candidates = {o.key: o for o in [*self.batch, repair]}
        args = self.config, candidates, candidates, {}, self.desc, 4, None, 4, None
        selected, _ = auto_promote._select(*args)
        self.assertIs(selected[-1][0], repair)
        atomic_json(selected[-1][1], {})
        selected, waiting = auto_promote._select(*args)
        self.assertEqual({o.key for o, _ in selected}, {o.key for o in self.batch})
        self.assertIn('unchanged blocked trial', waiting[repair.key])

    def mapped(self):
        for owner in self.batch:
            self.desc['units'][owner.key] = dict(bodies=dict.fromkeys(owner.rows), partial={})
            owner.state['unit_counts'][owner.key]['counts']['missing'] = 40
        return [o.key for o in self.batch]

    def fresh(self, ident, gaps):
        owner = self.make(ident, 60, repair=True, gaps=gaps)
        del owner.state['type_trials']
        return owner

    def test_partial_with_no_open_slots_competes_on_both_measured_counts(self):
        order = self.mapped()
        a, b = self.fresh(5, 5), self.fresh(6, 6)
        self.assertEqual(self.select([*self.batch, a, b]), [order[0], a.key, b.key, order[3]])
        # Lower missing count alone is insufficient. Neither stale counts
        # nor identical counts give a new file the comparison.
        a.state['unit_counts'][a.key]['counts']['extra'] = 60
        b.state['unit_counts'][b.key]['object_sha256'] = 'another'
        c = self.fresh(7, 40)
        self.assertEqual(self.select([*self.batch, a, b, c]), order)
        self.assertEqual(self.select([*self.batch, a, b, c], 1), order[:1])

    def test_preserve_partial_upgrades_requested_providers_and_repair_opportunity(self):
        order = self.mapped()
        self.desc['units'][order[1]]['partial'] = {'4:2': 'different'}
        self.config.weak_providers = {order[2]: ['consumer']}
        fresh = self.fresh(5, 3)
        repair = self.make(6, 70, repair=True, gaps=6)
        self.assertEqual(self.select([*self.batch, fresh, repair]), [*order[:3], repair.key])
        self.assertEqual(self.select([*self.batch, fresh]), [*order[:3], fresh.key])

    def test_no_preference_for_unbound_unfinished_or_paused_candidates(self):
        order = self.mapped()
        a, b, c = [self.fresh(i, 2) for i in range(5, 8)]
        a.rows['4:5']['facts'].remove('binding 4:5')
        b.state['batch'] = dict(phase='unfinished')
        (auto_plan.folder(c.view)/'pause').touch()
        self.assertEqual(self.select([*self.batch, a, b, c]), order)
