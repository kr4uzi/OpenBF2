"""Private rejection reuse must never substitute for production replay."""
from copy import deepcopy
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_owner_cache as cache, auto_owner_issues, auto_owner_slice, auto_owners, auto_promote as promote
from recon.util import atomic_json


class OwnerCache(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.view = SimpleNamespace(root=self.root)
        self.owner = self.make('3:2')
        self.live = {'src/F.h': b'header'}
        self.rules = ['proposal']
        self.desc = dict(units={})
        self.enterContext(patch.object(promote, '_rules', side_effect=lambda: (self.rules, 'storage', None)))

    def make(self, key):
        path = 'src/F'+key[-1]+'.cpp'
        sid = '3:1'+key[-1]
        spec = dict(options=['-O2'])
        mapping = dict(source=path, option_set='opt', bodies={sid: 'body'})
        item = dict(unit=key, symbol=sid, prototype='void f()')
        plan = dict(profile=dict(program_sha256='exe', identity='toolchain', spec=spec, judge_sha256='judge'),
                    description=dict(units={key: mapping}, option_sets=dict(opt=spec)), units={key: path},
                    pilot=[], remainder=[item])
        files = {path: 'cpp', 'src/F.h': 'header'}
        deps = {'/checkout/'+name: dict(path='/checkout/'+name, sha256=v) for name, v in files.items()}
        deps['/usr/include/stdlib.h'] = 'kit'
        rows = {sid: dict(state='exact', facts=['body'], dependencies=deps)}
        return auto_owners.Owner(self.view, dict(snapshot='snapshot', files=files), plan, key, {sid: item}, rows)

    def pool(self, limit=4, candidates=None):
        queue = candidates or {self.owner.key: self.owner}
        return promote._pool(self.view, queue, queue, auto_owners.hashes(self.live), self.desc, limit, {})[0]

    def reject(self, **fields):
        (_, path), = self.pool()
        detail = dict(source=self.owner.path, status='blocked', reason='no complete, regression-free owner',
                      exact=1, total=1, **fields)
        atomic_json(path, promote._rejection(self.owner, detail, self.desc, self.live, self.root))
        return path

    def test_constant_order_change_only_reopens_possible_existing_registry_merges(self):
        from recon import auto_headers
        from recon.util import file_hash
        rule = ['owner', file_hash(auto_headers.__file__), 'quality']
        self.assertEqual(rule[1], cache._ORDERED_HEADERS)
        path = self.root/'src/F.h'
        path.parent.mkdir()
        self.assertEqual(cache.order_rules(self.owner, {}, rule)[1], cache._SORTED_HEADERS)
        self.assertEqual(cache.order_rules(self.owner, auto_owners.hashes(self.live), rule), rule)
        for header, expected in ((b'struct A {};\n', cache._SORTED_HEADERS),
                                 (b'#ifndef F_H\n#define F_H\nnamespace n { const int A = 4; }\n#endif\n',
                                  cache._ORDERED_HEADERS)):
            path.write_bytes(header)
            live = auto_owners.hashes({'src/F.h': header})
            self.assertEqual(cache.order_rules(self.owner, live, rule)[1], expected)
            newer = ['owner', 'other', 'quality']
            self.assertEqual(cache.order_rules(self.owner, live, newer), newer)

    def test_only_this_unit_and_compiler_observed_inputs_select_a_retry(self):
        self.reject()
        self.owner.plan.update(parent='other discovery', seeds={'other': 'new'})
        self.owner.plan['description']['units']['3:8'] = dict(source='src/Other.cpp')
        self.owner.state.update(snapshot='next')
        self.owner.state['files']['src/Other.h'] = 'other'
        self.live['src/Other.h'] = b'changed'
        self.assertFalse(self.pool())
        self.assertTrue(self.pool(limit=3))
        for name in ('src/F.h', 'src/Shadow/F.h', 'src/stdlib.h'):
            with self.subTest(name=name), patch.dict(self.live, {name: b'new'}):
                self.assertTrue(self.pool())
        for field in ('identity', 'program_sha256', 'judge_sha256', 'spec'):
            with self.subTest(field=field), patch.dict(self.owner.plan['profile'], {field: 'new'}):
                self.assertTrue(self.pool())
        with patch.dict(self.owner.state['files'], {'src/F.h': 'other'}):
            self.assertTrue(self.pool())
        with patch.dict(self.owner.rows['3:12'], facts=['extra']):
            self.assertTrue(self.pool())
        with patch.dict(self.owner.items['3:12'], prototype='int f()'):
            self.assertTrue(self.pool())
        self.rules.append('changed')
        self.assertTrue(self.pool())

    def test_first_failure_does_not_invalidate_its_own_rule_pins(self):
        self.reject(missing_weak=['3:84'], trials=[dict(kind='weak-members')])
        with patch.object(auto_owner_issues, 'weak_binding', side_effect=AssertionError), \
             patch.object(auto_owner_slice, 'applicable', side_effect=AssertionError):
            self.assertFalse(self.pool())
        with patch.object(cache, 'file_hash', return_value='changed'):
            self.assertTrue(self.pool())

    def test_preexisting_repair_recognized_once_and_changed_rule_reopens(self):
        args = self.owner, auto_owners.hashes(self.live), 4, self.rules, 'storage', {}
        original = promote._partial_key(*args)
        path = self.root/'state/owners/blocked'/(original+'.json')
        atomic_json(path, dict(status='blocked', source=self.owner.path, missing_weak=['3:84'],
                               trials=[dict(kind='weak-members')]))
        # The receipt predates the new family proposal. Only the exact
        # implementation which produced that legacy trial may suppress it.
        old = cache._RECORDED['weak-members']
        with patch.object(auto_owner_slice, 'applicable', return_value=True):
            with patch.object(promote, 'file_hash', return_value=old):
                self.assertEqual(promote._inputs(*args)[2], original)
                self.assertFalse(self.pool())
            self.assertNotEqual(promote.file_hash(auto_owner_slice.__file__), old)
            self.assertNotEqual(promote._inputs(*args)[2], original)
            self.assertTrue(self.pool())

    def test_weak_and_foreign_providers_and_reconciled_inputs_reopen(self):
        self.live['src/Joined.h'] = b'additional dependency'
        deps = {'3:21'}
        with patch.object(promote.auto_partial, 'providers', return_value=deps):
            self.reject(reused=['src/Joined.h'], missing_weak=['3:22'],
                        trials=[dict(weak_differences=['3:21', '3:22'], missing_provider='3:8')])
            deps.add('3:99')
            self.assertFalse(self.pool())
            deps.remove('3:21')
            self.assertTrue(self.pool())
            deps.update(['3:21', '3:22'])
            self.assertTrue(self.pool())
            deps.remove('3:22')
            with patch.dict(self.desc['units'], {'3:8': dict(source='src/Other.cpp')}):
                self.assertTrue(self.pool())
            with patch.dict(self.live, {'src/Joined.h': b'edited'}):
                self.assertTrue(self.pool())

    def test_unchanged_mapping_still_observes_provider_content_and_runtime(self):
        self.desc['units']['3:8'] = dict(source='src/Provider.cpp')
        self.live['src/Provider.cpp'] = b'first'
        self.reject(trials=[dict(requires_joint_owner='3:8', object_sha256='object')])
        self.assertFalse(self.pool())
        with patch.dict(self.live, {'src/Provider.cpp': b'second'}):
            self.assertTrue(self.pool())
        with patch.dict(self.desc['units'], {promote.RUNTIME: dict(input='runtime.o')}):
            self.assertTrue(self.pool())

    def test_shared_provider_ranking_preserves_partial_and_console_precedence(self):
        lead = self.make('3:4')
        console = self.make('3:8')
        console.plan['console_family'] = console.key
        queue = {o.key: o for o in (self.owner, lead, console)}
        self.view.weak_yields = {self.owner.key: 12, lead.key: 240}
        requested = {self.owner.key: ['src/A.cpp', 'src/B.cpp'], lead.key: ['src/C.cpp']}
        def ready():
            rows, _, _ = promote._pool(self.view, queue, queue, {}, self.desc, 4, requested)
            return [owner.key for owner, _ in rows]
        self.assertEqual(ready(), [console.key, lead.key, self.owner.key])
        lead.rows['3:19'] = dict(lead.rows['3:14'], state='different')
        self.assertEqual(ready(), [console.key, self.owner.key, lead.key])

    def test_console_gets_an_early_trial_only_with_a_measured_body(self):
        family = self.make('3:9')
        family.plan['console_family'] = family.key
        queue = {o.key: o for o in (self.owner, family)}
        self.assertEqual([o.key for o, _ in self.pool(candidates=queue)], [family.key, self.owner.key])
        ready, _ = promote._shared(self.view, queue, self.live, self.desc, 4)
        self.assertEqual([o.key for o, _ in ready], [family.key])
        family.rows['3:19']['state'] = 'different'
        self.assertFalse(promote._shared(self.view, queue, self.live, self.desc, 4)[0])
        self.assertEqual([o.key for o, _ in self.pool(candidates=queue)], [self.owner.key])

    def test_module_rule_reopens_only_complete_console_trials_and_preserves_receipts(self):
        from recon import auto_binding_module, auto_binding_streams
        args = self.owner, auto_owners.hashes(self.live), 4, self.rules, 'storage', {}
        self.owner.plan.update(console_family=self.owner.key, revision='ref', reference='registry')
        filtered = self.make('3:4')
        filtered.plan.update(console_family=filtered.key, console_subset={'numbers': [1]})
        ordinary = self.make('3:7')

        def keys(owner):
            return promote._keys(owner, *args[1:])[0]

        pins = keys(self.owner).pins
        self.assertIn('console_module', pins)
        subset, plain = keys(filtered), keys(ordinary)
        self.assertNotIn('console_module', subset.pins)
        self.assertNotIn('console_module', plain.pins)
        prior = 'a368d4c92baa1f2bafa008773fe6e45d223b6ad26a31d692054bdd947060b47b'
        self.assertEqual(subset.pins['conversions'], prior)
        published = promote._partial_key(*args)
        self.reject()
        self.assertFalse(self.pool())
        real = promote.file_hash
        with patch.object(promote, 'file_hash', side_effect=lambda p:
                          'changed' if p == auto_binding_module.__file__ else real(p)):
            self.assertTrue(self.pool())
            self.assertEqual(keys(filtered), subset)
            self.assertEqual(keys(ordinary), plain)
            self.assertEqual(promote._partial_key(*args), published)
        with patch.object(promote, 'file_hash', side_effect=lambda p:
                          'changed' if p == auto_binding_streams.__file__ else real(p)):
            self.assertNotEqual(keys(filtered), subset)
        with patch.dict(self.owner.plan, revision='other'):
            self.assertTrue(self.pool())
        self.assertFalse(self.pool())
        self.desc['units'][self.owner.key] = dict(source=self.owner.path, partial={})
        with patch.object(promote.headers, '_receipts', return_value=[
                ('proof', dict(applied=True, partial_inputs={self.owner.key: published}))]):
            with patch.object(cache, 'inputs', side_effect=AssertionError):
                self.assertFalse(self.pool())

    def test_recovery_and_direct_checks_still_use_the_full_checkpoint(self):
        self.reject()
        self.assertFalse(self.pool())
        queue = {self.owner.key: self.owner}
        keys = {self.owner.key: deepcopy(self.owner.checkpoint)}
        proof = dict(owners=keys, order=list(keys))
        def select(unit, pending):
            return promote._select(self.view, queue, queue, self.live, self.desc, 1, unit, 4, pending)[0]
        self.assertEqual(select(self.owner.key, None), [(self.owner, None)])
        self.assertEqual(select(None, proof), [(self.owner, None)])
        self.owner.state['snapshot'] = 'new'
        with self.assertRaisesRegex(promote.ReconError, 'checkpoint changed'):
            select(None, proof)

    def test_stream_guard_reuses_only_unaffected_private_trials(self):
        def inputs():
            return promote._inputs(self.owner, auto_owners.hashes(self.live), 4, self.rules, 'storage', {})

        self.rules = [cache._PLAIN_GUARD, 'compiler']
        with patch.object(promote.auto_reconcile, 'pins', return_value={'reconciliation': cache._PLAIN_OVERLAY}):
            blocked = self.reject(trials=[dict(kind='source')])
        self.rules[0] = cache._STREAM_GUARD
        with patch.object(promote.auto_reconcile, 'pins', return_value={'reconciliation': cache._STREAM_OVERLAY}):
            self.assertFalse(self.pool())
            self.assertEqual(inputs().stamp, blocked.stem)
            # Publication and recovery identifiers are independent of aliases.
            args = self.owner, auto_owners.hashes(self.live), 4, self.rules, 'storage', {}
            with patch.object(cache, 'unaffected', side_effect=AssertionError):
                self.assertNotEqual(promote._partial_key(*args), blocked.stem)
            self.assertTrue(self.pool(limit=3))
            with patch.dict(self.owner.state['files'], {self.owner.path: 'other body'}):
                self.assertTrue(self.pool())
            with patch.dict(self.live, {'src/F.h': b'changed header'}):
                self.assertTrue(self.pool())
            self.rules[1] = 'new compiler'
            self.assertTrue(self.pool())
            self.rules[1] = 'compiler'
            self.rules[0] = 'changed owner rule'
            self.assertTrue(self.pool())
            self.rules[0] = cache._STREAM_GUARD
        with patch.object(promote.auto_reconcile, 'pins', return_value={'reconciliation': 'new rule'}):
            self.assertTrue(self.pool())

    def test_scoped_rejection_reopens_on_provider_change_and_prefers_current_receipt(self):
        self.rules = [cache._PLAIN_GUARD]
        deps = set()
        with patch.object(promote.auto_partial, 'providers', return_value=deps):
            blocked = self.reject(missing_weak=['3:77'], trials=[dict(weak_differences=['3:77'])])
            self.rules = [cache._STREAM_GUARD]
            self.assertFalse(self.pool())
            deps.add('3:77')
            (_, current), = self.pool()
            self.assertNotEqual(current, blocked)
            self.assertEqual(self.reject(trials=[]), current)
            args = self.owner, auto_owners.hashes(self.live), 4, self.rules, 'storage', {}
            self.assertFalse(self.pool())
            self.assertEqual(promote._inputs(*args).stamp, current.stem)
            deps.clear()
            self.assertFalse(self.pool())

    def test_stream_consumers_and_ambiguous_names_always_use_current_rules(self):
        for name in ('src/Core/Debug.h', 'src/Shadow/DEBUG.h'):
            with self.subTest(name=name), patch.dict(self.owner.dependencies, {
                    '/checkout/'+name: dict(path='/checkout/'+name, sha256='debug')}):
                self.rules = [cache._PLAIN_GUARD]
                self.reject()
                self.rules = [cache._STREAM_GUARD]
                self.assertTrue(self.pool())
        self.rules = [cache._PLAIN_GUARD]
        with patch.dict(self.owner.plan['units'], {self.owner.key: promote.auto_serialization.MAP}):
            self.reject()
            self.rules = [cache._STREAM_GUARD]
            self.assertTrue(self.pool())
        self.rules = [cache._PLAIN_GUARD]
        self.reject(reused=['src/Core/Debug.h'])
        self.rules = [cache._STREAM_GUARD]
        self.assertTrue(self.pool())

    def test_unrelated_guard_does_not_rescue_ambiguous_prior_evidence(self):
        self.rules = [cache._PLAIN_GUARD]
        path = self.reject()
        self.rules = [cache._STREAM_GUARD]
        self.assertFalse(self.pool())
        for fields in (dict(status='other'), dict(source='src/Other.cpp'), dict(observed_inputs=None),
                       dict(headers='src/Core/Debug.h'), dict(reused=[None])):
            with self.subTest(fields=fields):
                base = dict(status='blocked', source=self.owner.path, observed_inputs={})
                atomic_json(path, base | fields)
                self.assertTrue(self.pool())
        path.write_text('{')
        self.assertTrue(self.pool())
