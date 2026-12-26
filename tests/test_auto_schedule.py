"""The scheduler only chooses work. Existing checkpoints still judge the original population."""
from hashlib import sha256
from pathlib import Path
import tempfile
import threading
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto, auto_discover, auto_extend, auto_plan, auto_promote, auto_refill, auto_schedule as schedule
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


class Schedule(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root, original=lambda _: self.root/'program')
        self.profile = dict(status='candidate', program='sample', program_sha256='a'*64, spec=dict(options=[]))
        self.policy = schedule.Policy(self.config, self.profile)
        self.enterContext(patch.object(auto_extend, 'log'))
        self.enterContext(patch.object(auto, 'log'))
        self.build = self.enterContext(patch.object(auto_plan, 'measure', side_effect=self.measure))
        self.calls = []
        self.job = self.enterContext(patch.object(auto, 'dispatch', side_effect=self.worker))

    def measure(self, config, plan, image, tree, selected, **kwargs):
        rows = auto.read(auto_plan.folder(config)/'baseline.json')['results']
        return {i['symbol']: rows[i['symbol']] for i in selected}

    def worker(self, config, plan, state, item, before):
        self.calls.append(item['symbol'])
        return dict(status='different', runs=[])

    def queue(self, groups, *, pool=False, batch=None, **state):
        view = (auto_discover.owner_view(self.config, groups[0][0]) if pool
                else auto_extend.extended(self.config))
        root = auto_plan.folder(view)
        items, rows, files, units = [], {}, {}, {}
        for key, headers, symbols in groups:
            source = units[key] = 'src/F'+key.split(':')[1]+'.cpp'
            inputs = {source: b'int f();', **headers}
            files.update(inputs)
            deps = {'/checkout/'+p: dict(path='/checkout/'+p, sha256=sha256(v).hexdigest())
                    for p, v in inputs.items()}
            deps['/usr/include/system.h'] = 'kit'
            if headers:
                deps['alias'] = deps['/checkout/'+next(iter(headers))]
            for sid, size in symbols:
                items.append(dict(unit=key, symbol=sid, size=size, address=len(items)+1, prototype='f()'))
                rows[sid] = dict(state='different', facts=[], dependencies=deps,
                                 source_sha256=deps['/checkout/'+source]['sha256'])
        for name, data in files.items():
            atomic_bytes(root/'baseline'/name, data)
        plan = dict(profile=self.profile, description={}, units=units, parent='test', seeds={}, pilot=[],
                    remainder=items, files={p: sha256(v).hexdigest() for p, v in files.items()})
        atomic_json(root/'plan.json', plan)
        atomic_json(root/'baseline.json', dict(plan=digest(plan), results=rows))
        _, saved = auto.initialize(view, plan)
        saved.update(checked=['baseline'], **state)
        if batch:
            saved['batch'] = dict(phase='batch-2', symbols=batch)
        atomic_json(root/'run.json', saved)
        return schedule.Queue(view, plan, saved, self.policy)

    def test_compiler_generated_variants_cannot_be_dispatched(self):
        queue = self.queue([('3:1', {}, [('3:11', 38)])], pool=True)
        queue.plan['destructor_family'] = dict(D0='3:10', D1='3:11', D2='3:12')
        queue.refresh()
        self.assertFalse(queue.ready)
        self.assertIn('full source comparison', queue.deferred['3:11'])

    def test_provisional_owners_are_local_only_even_with_refill_or_saved_batch(self):
        queue = self.queue([('3:1', {}, [('3:11', 38)])], pool=True)
        queue.plan['provisional_owner'] = '3:1'
        queue.policy.refill = {'3:11'}
        queue.refresh()
        self.assertFalse(queue.eligible())
        self.assertFalse(queue.retries)
        self.assertIn('local comparison', queue.deferred['3:11'])
        self.assertEqual(schedule.dispatch([queue], None, 1), (0, None))
        self.job.assert_not_called()
        queue.state['batch'] = dict(phase='batch-1', symbols=['3:11'])
        with self.assertRaisesRegex(ReconError, 'unexpected worker history'):
            queue.refresh()

    def test_distinct_queues_overlap_and_checkpoints_remain_independent(self):
        self.config.parallel_jobs = 3
        a = self.queue([('3:1', {}, [('3:11', 1), ('3:12', 2)])])
        b = self.queue([('3:2', {}, [('3:13', 3)])], pool=True)
        c = self.queue([('3:3', {}, [('3:14', 4)])], pool=True)
        both = threading.Barrier(2, timeout=5)

        def overlap(view, *args):
            both.wait()
            return self.worker(view, *args)

        self.job.side_effect = overlap
        self.assertEqual(schedule.dispatch([c, a, b], None, 2), (2, None))
        self.assertCountEqual(self.calls, ['3:11', '3:13'])
        self.assertEqual([q.dispatched for q in (a, b, c)], [1, 1, 0])
        for q in (a, b):
            self.assertEqual(q.state['checked'], ['baseline', 'batch-2'])
            self.assertEqual(auto.read(q.root/'run.json'), q.state)
            self.assertFalse(hasattr(q.view, 'automatic_cancelled'))
        self.assertNotIn('batch', c.state)
        self.job.side_effect = self.worker
        self.assertEqual(schedule.dispatch([c, a, b], None, 1), (1, None))
        self.assertEqual(self.calls[-1], '3:12')

    def test_error_drains_peer_then_recovers_incomplete_jobs_serially(self):
        self.config.parallel_jobs = 2
        a = self.queue([('3:1', {}, [('3:11', 1)])])
        b = self.queue([('3:2', {}, [('3:12', 2)])], pool=True)
        both = threading.Barrier(2, timeout=5)

        def interrupted(view, plan, state, item, before):
            both.wait()
            if item['symbol'] == '3:11':
                raise ReconError('connection lost')
            self.assertTrue(view.automatic_cancelled.wait(5))
            return dict(status='budget', symbol=item['symbol'], reason='worker interrupted', runs=[])

        self.job.side_effect = interrupted
        with self.assertRaisesRegex(ReconError, 'connection lost'):
            schedule.dispatch([a, b], None, 2)
        self.assertIn('active', auto.read(a.root/'run.json'))
        self.assertIn('paused', auto.read(b.root/'run.json'))
        for q in (a, b):
            q.refresh()
        self.job.side_effect = self.worker
        self.assertEqual(schedule.dispatch([a, b], None, 2), (2, None))
        self.assertEqual(self.calls, ['3:11', '3:12'])
        for call in self.job.call_args_list[-2:]:
            self.assertFalse(hasattr(call.args[0], 'automatic_cancelled'))

    def test_parallel_refuses_overlap_or_paused_peer_before_debit(self):
        self.config.parallel_jobs = 2
        a = self.queue([('3:1', {}, [('3:11', 1)])])
        b = self.queue([('3:2', {}, [('3:12', 2)])], pool=True)
        with self.assertRaisesRegex(ReconError, 'overlapping'):
            schedule.dispatch([a, a], None, 2)
        (b.root/'pause').touch()
        self.assertEqual(schedule.dispatch([a, b], None, 2), (0, 'pause file'))
        self.job.assert_not_called()
        self.assertNotIn('batch', a.state)

    def test_pause_during_procedure_preparation_preserves_unspent_batch(self):
        from recon import rea_queue
        self.config.local = dict(rea=dict(command=['unused']))
        queue = self.queue([('3:1', {}, [('3:11', 1), ('3:12', 2)])])
        calls = []
        queue.view.reserve_automatic_job = lambda plan, sid: calls.append(sid) or True

        def prepare(config, profile, rows, *, cancel, **kwargs):
            self.assertFalse(cancel())
            self.assertEqual([i['symbol'] for i in rows], ['3:11'])
            self.assertEqual(calls, [])
            (queue.root/'pause').touch()
            self.assertTrue(cancel())
            return dict(status='cancelled', counts={}, rows=[])

        with patch.object(rea_queue, 'prepare', side_effect=prepare):
            self.assertEqual(schedule.dispatch([queue], None, 1), (0, 'pause file'))
        self.job.assert_not_called()
        self.assertEqual(calls, [])
        self.assertEqual(queue.state['batch']['symbols'], ['3:11'])
        (queue.root/'pause').unlink()
        with patch.object(rea_queue, 'prepare', return_value=dict(
                status='ok', counts={'cached': 1}, rows=[dict(symbol='3:11')])) as prepared:
            self.assertEqual(schedule.dispatch([queue], None, 1), (1, None))
            prepared.assert_called_once()
        self.assertEqual(calls, ['3:11'])
        self.assertEqual(self.job.call_args.args[0].analysis_attempted, {'3:11'})

    def test_recovered_last_debit_replays_and_leaves_no_spurious_batch(self):
        self.config.parallel_jobs = 3
        self.config.automatic_remaining = lambda: 0
        a = self.queue([('3:1', {}, [('3:11', 1)])])
        b = self.queue([('3:2', {}, [('3:12', 2)])], pool=True,
                       batch=['3:12'], active=dict(symbol='3:12'))
        self.assertEqual(schedule.dispatch([a, b], None, 3), (1, None))
        self.assertEqual(self.calls, ['3:12'])
        self.assertNotIn('batch', a.state)
        self.assertEqual(b.state['checked'], ['baseline', 'batch-2'])

    def test_equal_cost_considers_consumers_across_queues(self):
        a = self.queue([('3:1', {'src/V.h': b'v'}, [('3:11', 80)]),
                        ('3:2', {'src/W.h': b'w'}, [('3:12', 10)])])
        b = self.queue([('3:3', {'src/V.h': b'v'}, [('3:13', 20)])], pool=True)
        a.plan['remainder'][0]['prototype'] = 'V::f()'
        schedule.rank_types([a, b])
        self.assertEqual(a.ready[0]['symbol'], '3:11')
        self.assertEqual(a.ready[0]['type_consumers'], 1)
        b.rows['3:13']['dependencies']['/checkout/src/V.h']['sha256'] = 'b'*64
        schedule.rank_types([a, b])
        self.assertEqual(a.ready[0]['symbol'], '3:12')

    def test_cross_queue_cost_and_limit_preserve_unstarted_work(self):
        a = self.queue([('3:1', {}, [('3:11', 80)]),
                        ('3:2', {'src/A.h': b'a', 'src/B.h': b'b'}, [('3:12', 10)])])
        b = self.queue([('3:3', {'src/C.h': b'c'}, [('3:13', 20)])], pool=True)
        self.assertEqual(schedule.dispatch([b, a], None, 2), (2, None))
        self.assertEqual(self.calls, ['3:11', '3:13'])
        self.assertEqual(a.state['batch']['symbols'], ['3:11'])
        self.assertEqual(a.state['checked'], ['baseline', 'batch-2'])
        self.assertEqual([r['symbol'] for r in a.ready], ['3:12'])
        self.assertEqual((a.dispatched, b.dispatched), (1, 1))
        self.assertEqual(schedule.dispatch([b, a], None, 1), (1, None))
        self.assertEqual(self.calls[-1], '3:12')

    def test_measured_queues_share_budget_in_production_order(self):
        a = self.queue([('3:1', {}, [('3:11', 80)]),
                        ('3:2', {'src/A.h': b'struct A {};', 'src/B.h': b'struct B {};'}, [('3:12', 1)])])
        b = self.queue([('3:3', {'src/C.h': b'struct C {};'}, [('3:13', 20)])], pool=True)
        catalog = dict(revision='pinned', parent='test', order=['3:3'], units={'3:3': dict(path='F3.cpp')}, summary={})
        drafts = {'3:3': (b.plan, {})}
        atomic_json(auto_discover.pool(self.config)/'catalog.json', catalog)
        scope = a.plan['units'] | b.plan['units']
        with patch.object(auto_discover, 'discover', return_value=(catalog, drafts, None)), \
                patch.object(auto_promote, '_registered', return_value=scope), patch.object(auto_discover, 'log'):
            preview = auto_discover.preview(self.config)
            self.assertEqual([i['symbol'] for i in preview['ready']], ['3:11', '3:13', '3:12'])
            self.assertEqual(auto.read(a.root/'run.json'), a.state)
            self.assertEqual(auto.read(b.root/'run.json'), b.state)
            self.job.assert_not_called()
            self.build.assert_not_called()
            local = auto_discover.run(self.config, 1, 2, continuation=True, production=True,
                                      before_workers=lambda: True)
            self.assertTrue(local['local_only'])
            self.job.assert_not_called()
            result = auto_discover.run(self.config, 1, 2, continuation=True, production=True)
            self.assertEqual(self.calls, ['3:11', '3:13'])
            self.assertEqual((result['dispatched'], result['continuation']['dispatched']), (1, 1))

    def test_verified_repairs_do_not_starve_unrelated_workers(self):
        self.config.publication_pilot = False
        self.config.class_service = SimpleNamespace(start=lambda: self.fail('unexpected class worker'))
        a = self.queue([('3:1', {}, [('3:11', 10)])])
        b = self.queue([('3:2', {}, [('3:12', 20)])], pool=True)
        catalog = dict(revision='pinned', parent='test', order=['3:2'], units={'3:2': dict(path='F2.cpp')}, summary={})
        drafts = {'3:2': (b.plan, {})}
        atomic_json(auto_discover.pool(self.config)/'catalog.json', catalog)
        self.enterContext(patch.object(auto_discover, 'discover', return_value=(catalog, drafts, None)))
        self.enterContext(patch.object(auto_promote, '_registered', return_value=a.plan['units'] | b.plan['units']))
        self.enterContext(patch('recon.auto_ledger.index', return_value={}))
        self.enterContext(patch('recon.auto_ledger.snapshot', return_value={}))
        self.enterContext(patch.object(auto_discover, '_providers'))
        self.enterContext(patch.object(auto_discover, '_family_replays',
                                       side_effect=lambda *args: [dict(status='accepted', unit='3:2')]))
        refill = self.enterContext(patch.object(auto_refill, 'replenish'))
        for step in ('auto_emission', 'auto_stream_header', 'auto_permute'):
            self.enterContext(patch('recon.' + step + '.run', return_value=[]))
        local = auto_discover.run(self.config, 1, 2, continuation=True, production=True, before_workers=lambda: True)
        self.assertTrue(local['local_only'])
        self.job.assert_not_called()
        result = auto_discover.run(self.config, 1, 2, continuation=True, production=True)
        self.assertEqual(self.calls, ['3:11'])
        self.assertEqual(result['continuation']['dispatched'], 1)
        self.assertIn('production comparison', result['deferred']['3:12'])
        refill.assert_not_called()

    def test_private_repair_holds_shared_files_and_callers_across_refresh(self):
        header = {'src/Shared.h': b'struct S {};'}
        changed = self.queue([('3:1', header, [('3:11', 10)])], pool=True)
        reader = self.queue([('3:2', header, [('3:12', 20)])], pool=True)
        caller = self.queue([('3:3', {}, [('3:13', 30)])], pool=True)
        other = self.queue([('3:4', {}, [('3:14', 40)])], pool=True)
        self.policy.direct = {'3:13': {'3:19'}}
        trial = dict(status='accepted', unit='3:1', members=['3:19'], headers=['src/Shared.h'])
        queues = [changed, reader, caller, other]
        self.assertTrue(schedule.hold_repairs(queues, [trial]))
        for q in queues:
            q.refresh()
        self.assertEqual([q.eligible() for q in queues], [False, False, False, True])
        with patch.object(auto, 'paused', return_value=True):
            self.assertEqual(schedule.dispatch(queues, None, 2), (0, 'pause file'))
        self.job.assert_not_called()
        self.assertEqual(schedule.dispatch(queues, None, 2), (1, None))
        self.assertEqual(self.calls, ['3:14'])
        self.assertTrue(schedule.Queue(changed.view, changed.plan, changed.state, self.policy).eligible())

    def test_recompile_backlog_precedes_fresh_reservations(self):
        a = self.queue([('3:1', {}, [('3:11', 80)])])
        catalog = dict(revision='pinned', parent='test', order=[], units={}, summary={})
        atomic_json(auto_discover.pool(self.config)/'catalog.json', catalog)
        with patch.object(auto_discover, 'discover', return_value=(catalog, {}, None)), \
                patch.object(auto_promote, '_registered', return_value=a.plan['units']), \
                patch('recon.auto_recompile.Replays') as replay:
            replay.return_value.pending = True
            replay.return_value.trials = [dict(kind='saved-body', status='rejected')]
            result = auto_discover.run(self.config, 1, 2, continuation=True, production=True)
            replay.return_value.run.assert_called_once()
            self.assertTrue(result['local_only'])
            self.assertEqual(result['repairs'], replay.return_value.trials)
            self.job.assert_not_called()
            self.assertNotIn('batch', auto.read(a.root/'run.json'))

    def test_edited_inputs_are_rechecked_before_another_batch_in_the_same_pass(self):
        q = self.queue([('3:1', {}, [('3:11', 1), ('3:12', 2)])])
        self.policy.scope = q.plan['units']
        self.policy.mapped = {}
        self.policy.owner = lambda *_: ({}, None)
        def recheck(queues, image):
            self.assertEqual(queues, [q])
            self.assertEqual(self.calls, ['3:11'])
            self.assertIn(q.state['batch']['phase'], q.state['checked'])
            self.policy.recompilations.pending = True
        self.policy.recompilations = SimpleNamespace(run=recheck, trials=[], pending=False)
        self.assertEqual(schedule.dispatch([q], None, 2), (1, None))
        self.assertEqual(self.calls, ['3:11'])

    def test_graph_prefers_low_fanout_and_reuse_when_independence_is_unknown(self):
        leaf = dict(truncated=False, callees=0, unresolved=0, indirect=0, callers=1, ghidra=False)
        base = dict(symbol='2:1', unresolved=0, headers=1, calls=0, size=1, remaining=2)
        preferred = schedule.rank(dict(base, graph=leaf))
        for worse in (None, dict(leaf, truncated=True), dict(leaf, callees=1),
                      dict(leaf, unresolved=1, indirect=1), dict(leaf, callers=0)):
            self.assertLess(preferred, schedule.rank(dict(base, graph=worse)))
        self.assertLess(schedule.rank(dict(base, graph=dict(leaf, ghidra=True))), preferred)
        self.assertLess(schedule.rank(dict(base, remaining=1)), preferred)

    def test_checked_independent_bodies_precede_ordinary_file_gaps(self):
        self.production('3:1', '3:2', '3:3')
        leaf = dict(truncated=False, callees=0, unresolved=0, indirect=0, callers=1, ghidra=False)
        self.policy.graph = {'3:11': leaf, '3:12': dict(leaf, callees=1), '3:13': dict(leaf, unresolved=1),
                             '3:21': dict(leaf, callees=1, ghidra=True)}
        self.policy.direct = {'3:11': set(), '3:12': {'3:42'}, '3:13': set(), '3:21': {'3:43'}}
        self.policy.covered = {'3:42': '3:4'}
        q = self.queue([('3:1', {}, [('3:11', 20), ('3:12', 40), ('3:13', 2)]),
                        ('3:2', {}, [('3:21', 1)]), ('3:3', {}, [('3:31', 8)])])
        self.assertEqual([i['symbol'] for i in q.ready], ['3:11', '3:12', '3:21', '3:31', '3:13'])
        first, _, short, *_ = q.ready
        for priority in [dict(issue_impact=1), dict(needed_by=['owner']), dict(retry='earned'), dict(unit_gaps=0)]:
            self.assertLess(schedule.rank(dict(short, **priority)), schedule.rank(first))
        self.assertLess(schedule.rank(first), schedule.rank(dict(first, remaining=2, headers=1)))
        self.assertEqual(schedule.dispatch([q], None, 1), (1, None))
        self.assertEqual(self.calls, ['3:11'])

    def test_shared_bytes_precede_waiter_count_within_dependency_groups(self):
        self.production('3:1', '3:2')
        queue = self.queue([('3:1', {}, [('3:11', 19)]), ('3:2', {}, [('3:12', 37)])])
        queue.view.issue_priority = {'3:11': 6, '3:12': 2}
        queue.view.issue_bytes = {'3:11': 100, '3:12': 500}
        for seed in (None, 42):
            self.policy.random_seed = seed
            queue.refresh()
            larger, smaller = queue.ready
            self.assertEqual((larger['symbol'], larger['issue_impact'], larger['issue_bytes']), ('3:12', 2, 500))
            self.assertLess(schedule.rank(smaller), schedule.rank(dict(larger, issue_bytes=100)))
        simpler = dict(smaller, sample=dict(smaller['sample'], group=0))
        self.assertLess(schedule.rank(simpler), schedule.rank(larger))

    def test_independence_needs_complete_graph_and_every_proven_neighbour(self):
        leaf = dict(truncated=False, callees=0, unresolved=0, indirect=0, callers=0, ghidra=False)
        self.policy.direct = {'3:11': frozenset()}
        for extra in [dict(truncated=True), dict(unresolved=1), dict(indirect=1), dict(callees=1)]:
            self.policy.graph = {'3:11': dict(leaf, **extra)}
            self.assertFalse(schedule.independent(self.policy, '3:11'))
        self.policy.graph = {'3:11': dict(leaf, callees=2)}
        self.policy.direct = {'3:11': {'3:12', '3:13'}}
        self.policy.covered = {'3:12': '3:1'}
        self.assertFalse(schedule.independent(self.policy, '3:11'))
        self.assertTrue(schedule.independent(self.policy, '3:11', [dict(symbol='3:13')]))
        self.policy.direct = {}
        self.assertFalse(schedule.independent(self.policy, '3:11'))

    def test_header_reuse_outranks_size_and_call_cost_breaks_ties(self):
        self.policy.live = {'src/A.h': sha256(b'a').hexdigest(), 'src/B.h': sha256(b'b').hexdigest()}
        self.policy.calls = {'3:10': 0, '3:12': 3, '3:13': 0}
        q = self.queue([('3:1', {'src/A.h': b'changed'}, [('3:10', 10)]),
                        ('3:2', {'src/A.h': b'a', 'src/B.h': b'b'}, [('3:11', 1), ('3:12', 15), ('3:13', 60)])])
        self.assertEqual([(i['symbol'], i['unresolved'], i['headers']) for i in q.ready],
                         [('3:13', 0, 2), ('3:12', 0, 2), ('3:11', 0, 2), ('3:10', 1, 1)])

    def test_saved_batch_replays_skipped_symbols_and_reconsiders_stale_evidence(self):
        self.policy.covered = {'3:11': '3:1', '3:13': '3:1', '3:12': '3:9'}
        batch = ['3:13', '3:12', '3:11']
        q = self.queue([('3:1', {}, [(s, 11) for s in batch])], batch=batch)
        self.assertEqual(schedule.dispatch([q], None, 3), (1, None))
        self.assertEqual(self.calls, ['3:12'])
        self.assertEqual(q.state['batch']['symbols'], batch)
        self.assertEqual(set(q.state['finished']), {'3:12'})
        self.assertEqual(len(self.build.call_args.args[4]), 3)
        self.assertEqual(auto.status(q.view)['remainder']['pending'], 2)
        self.assertFalse(q.eligible())
        self.policy.covered.clear()
        q.refresh()
        self.assertEqual(schedule.dispatch([q], None, 1), (1, None))
        self.assertEqual(self.calls, ['3:12', '3:11'])

    def test_all_deferred_replayed_once_and_no_admission_starvation(self):
        self.policy.covered = {'3:11': '3:1'}
        q = self.queue([('3:1', {}, [('3:11', 12)])], pool=True, batch=['3:11'])
        self.assertEqual(schedule.dispatch([q], None, 1), (0, None))
        self.assertEqual(q.state['checked'], ['baseline', 'batch-2'])
        self.assertEqual(q.state['finished'], {})
        self.job.assert_not_called()
        self.build.assert_called_once()
        draft = dict(units={'3:2': 'src/New.cpp'}, files={'src/New.cpp': 'sha'})
        order, _ = auto_discover._queues(self.config, dict(order=['3:1', '3:2']),
                                         {'3:1': (q.plan, {}), '3:2': (draft, {})}, self.policy)
        self.assertEqual(order, ['3:2'])

    def test_interrupted_work_precedes_new_work_and_budget_stops_both(self):
        self.config.parallel_jobs = 3
        self.policy.covered = {'3:11': '3:1'}
        a = self.queue([('3:1', {'src/A.h': b'a'}, [('3:11', 24)])], pool=True,
                       batch=['3:11'], active=dict(symbol='3:11'))
        b = self.queue([('3:2', {}, [('3:12', 1)])])
        self.job.side_effect = None
        self.job.return_value = dict(status='budget', symbol='3:11', reason='budget', runs=[])
        self.assertEqual(schedule.dispatch([b, a], None, 2), (0, 'budget'))
        self.assertEqual(self.job.call_args.args[3]['symbol'], '3:11')
        self.job.assert_called_once()
        self.assertNotIn('batch', b.state)
        self.assertIn('paused', auto.read(a.root/'run.json'))

    def test_automatic_header_conflict_reconsidered_after_inputs_change(self):
        atomic_bytes(self.root/'src/A.h', b'struct Different {};')
        with patch.object(auto_promote, '_registered', return_value={'3:1': 'src/F1.cpp'}):
            self.policy = schedule.Policy(self.config, self.profile, production=True)
            q = self.queue([('3:1', {'src/A.h': b'struct A {};'}, [('3:11', 2)]),
                            ('3:2', {}, [('3:12', 4)])])
            self.assertIn('header conflicts', q.deferred['3:11'])
            self.assertIn('outside registered', q.deferred['3:12'])
            self.assertEqual(schedule.dispatch([q], None, 1), (0, None))
            atomic_bytes(self.root/'src/A.h', b'struct A {};')
            fresh = schedule.Queue(q.view, q.plan, q.state, schedule.Policy(self.config, self.profile, production=True))
            self.assertEqual(fresh.ready[0]['unresolved'], 0)
            self.assertEqual(schedule.dispatch([fresh], None, 1), (1, None))
            self.assertEqual(self.calls, ['3:11'])

    def test_pause_and_stale_baseline_prevent_dispatch(self):
        q = self.queue([('3:1', {}, [('3:11', 10)])])
        (q.root/'pause').touch()
        self.assertEqual(schedule.dispatch([q], None, 1), (0, 'pause file'))
        with self.assertRaisesRegex(ReconError, 'scheduling inputs'):
            schedule.Queue(q.view, q.plan, dict(q.state, baseline='bad'), self.policy)
        self.job.assert_not_called()

    def test_durable_budget_checked_before_job_and_checkpoint_replayed(self):
        q = self.queue([('3:1', {}, [('3:11', 1), ('3:12', 2)])])
        q.view.reserve_automatic_job = lambda plan, symbol: symbol == '3:11'
        self.assertEqual(schedule.dispatch([q], None, 2), (1, 'supervisor function limit'))
        self.assertEqual(self.calls, ['3:11'])
        self.assertNotIn('active', auto.read(q.root/'run.json'))
        q.view.reserve_automatic_job = lambda plan, symbol: True
        self.assertEqual(schedule.dispatch([q], None, 1), (1, None))
        self.assertEqual(self.calls, ['3:11', '3:12'])

    def test_distinct_named_callees_and_indirect_sites_require_a_unique_listing(self):
        db = SimpleNamespace(execute=lambda *args: [('id',)])
        item = dict(symbol='3:9', unit='3:1', address=123, size=10, prototype='f()')
        row = dict(symbol_table=3, symbol_index=9, unit_table=3, unit_index=1, name='f',
                   size=10, prototype='f()', listing=dict(inside_instruction_jumps=[], callees=['f', 'a', 'a'],
                   instructions=[dict(mnemonic='call', operands='*%eax')]))
        with patch.object(schedule.disasm, 'read_function', return_value=row):
            self.assertEqual(schedule.call_cost(db, item), 2)
            self.assertIsNone(schedule.call_cost(db, dict(item, size=11)))
            db.execute = lambda *args: [('one',), ('two',)]
            self.assertIsNone(schedule.call_cost(db, item))

    def test_retry_only_once_after_relevant_change_with_its_own_budget(self):
        from recon import auto_blockers
        q = self.queue([('3:1', {'src/F.h': b'changed'}, [('3:11', 10)])])
        item = q.plan['remainder'][0]
        prior = auto_blockers.evidence(self.config, q.plan, item, q.rows['3:11'], {})
        old = dict(status='parked', runs=[], worker_inputs=prior)
        q.state['finished']['3:11'] = old
        q.refresh()
        self.assertFalse(q.ready)
        self.assertEqual(q.blockers['3:11']['kind'], 'body')
        prior['headers'] = 'f'*64
        atomic_json(q.root/'run.json', q.state)
        q.refresh()
        self.assertIn('headers', q.ready[0]['retry'])
        claims = []
        def reserve(plan, sid, stamp):
            claims.append(stamp)
            return len(claims) > 1
        q.view.reserve_automatic_job = reserve
        self.assertEqual(schedule.dispatch([q], None, 1), (0, 'supervisor function limit'))
        self.assertEqual(auto.read(q.root/'run.json')['finished']['3:11'], old)
        self.job.side_effect = [dict(status='budget', symbol='3:11', reason='budget', runs=[]),
                                dict(status='parked', runs=[], worker_inputs=prior)]
        with patch('recon.auto_repair.repair', side_effect=lambda c, p, i, s, r, n: (r, [])):
            self.assertEqual(schedule.dispatch([q], None, 1), (0, 'budget'))
            self.assertEqual(schedule.dispatch([q], None, 1), (1, None))
        self.assertEqual(len(claims), 3)
        self.assertEqual(len(set(claims)), 1)
        self.assertNotEqual(claims[0], digest(q.plan))
        self.assertEqual(q.state['retried']['3:11']['report'], old)
        self.assertFalse(q.eligible())
        self.assertEqual(self.job.call_count, 2)

    def test_new_callees_reopen_bounded_retries_with_stable_queues_after_interruptions(self):
        from recon import auto_blockers, auto_retries
        q = self.queue([('3:1', {}, [('3:11', 19)])])
        sid = '3:11'
        q.view.exact_callees = {sid: []}
        q.view.issue_owners = {}
        reservations = []
        def reserve(plan, symbol, key):
            reservations.append(key)
            if len(reservations) == 2:
                raise KeyboardInterrupt
            return True
        q.view.reserve_automatic_job = reserve

        def worker(*_):
            item = q.plan['remainder'][0]
            inputs = auto_blockers.evidence(q.view, q.plan, item, q.rows[sid], {})
            job = dict(attempts=1, tier='small', tokens=8, cost=1, unknown_token_runs=0, unknown_cost_runs=0)
            return dict(symbol=sid, status='parked', runs=[job], worker_inputs=inputs)
        q.state['finished'][sid] = worker()
        atomic_json(q.root/'run.json', q.state)
        self.job.side_effect = worker
        for i in range(auto_retries.LIMIT + 1):
            q.view.exact_callees[sid].append(dict(symbol=f'4:{i+1}', declaration='int f();'))
            with patch('recon.auto_emission.held', return_value={sid: 0}):
                q.refresh()
                self.assertFalse(q.ready)
                self.assertEqual(schedule.dispatch([q], None, 1), (0, None))
            q.refresh()
            if i == auto_retries.LIMIT:
                self.assertFalse(q.eligible())
                break
            self.assertEqual(q.ready[0]['retry'], 'new exact direct callee declaration')
            if i == 1:
                with self.assertRaises(KeyboardInterrupt):
                    schedule.dispatch([q], None, 1)
                q = schedule.Queue(q.view, q.plan, auto.read(q.root/'run.json'), q.policy)
                self.job.side_effect = [dict(status='budget', symbol=sid, reason='budget', runs=[])]
                self.assertEqual(schedule.dispatch([q], None, 1), (0, 'budget'))
                self.job.side_effect = worker
                q = schedule.Queue(q.view, q.plan, auto.read(q.root/'run.json'), q.policy)
            self.assertEqual(schedule.dispatch([q], None, 1), (1, None))
            self.assertFalse(q.eligible())
            self.assertEqual(auto.status(q.view)['remainder']['known_cost'], i+2)
        self.assertEqual(len(set(reservations)), auto_retries.LIMIT)
        self.assertEqual(reservations[1:4], [reservations[1]]*3)
        self.assertEqual(len(list(auto_retries.reports(q.state, sid))), auto_retries.LIMIT+1)

    def test_provider_precedes_ordinary_cost_and_replay_precedes_provider(self):
        self.policy.providers = {'3:1': ['src/Consumer.cpp']}
        provider = self.queue([('3:1', {'src/H.h': b'h'}, [('3:10', 100)])], pool=True)
        regular = self.queue([('3:2', {}, [('3:11', 3)])], pool=True)
        interrupted = self.queue([('3:3', {}, [('3:12', 30)])], pool=True, batch=['3:12'])
        self.assertEqual(schedule.dispatch([regular, provider, interrupted], None, 3), (3, None))
        self.assertEqual(self.calls, ['3:12', '3:10', '3:11'])

    def production(self, *keys):
        scope = {k: 'src/F'+k.split(':')[1]+'.cpp' for k in keys}
        with patch.object(auto_promote, '_registered', return_value=scope):
            self.policy = schedule.Policy(self.config, self.profile, production=True)
        return scope

    def partial(self, pending):
        units = {'3:1': dict(kind='source', name='F1.cpp', source='src/F1.cpp',
                             bodies={'3:11': 'slot_3_11', '3:12': 'slot_3_12'}, partial=pending),
                 '3:2': dict(kind='source', name='F2.cpp', source='src/F2.cpp',
                             bodies={'3:20': 'slot_3_20', '3:21': 'slot_3_21'})}
        atomic_json(schedule.build.description_path(self.config, auto_plan.PROGRAM),
                    dict(version=1, units=units, defaults={}, option_sets={}))

    def test_partial_keeps_unfinished_slots_without_holds_or_retries_for_verified_peers(self):
        self.partial({'3:12': 'different'})
        with patch.object(schedule.auto_published, 'covered', return_value={'3:11': '3:1', '3:20': '3:2'}):
            self.production('3:1', '3:2')
        self.assertEqual(set(self.policy.partial), {'3:1'})
        self.assertEqual(set(self.policy.mapped), {'3:2'})
        old = dict(status='parked', runs=[], worker_inputs={'headers': 'changed'})
        q = self.queue([('3:1', {}, [('3:11', 4), ('3:12', 1)]), ('3:2', {}, [('3:20', 4), ('3:21', 5)])],
                       finished={'3:11': old})
        self.assertEqual(q.deferred, {'3:11': 'verified in production', '3:20': 'verified in production'})
        self.assertFalse(q.holds or q.blockers or q.retries)
        self.assertEqual([(r['symbol'], r['remaining']) for r in q.ready], [('3:21', 0), ('3:12', 1)])
        self.assertEqual(schedule.dispatch([q], None, 2), (2, None))
        self.assertEqual(self.calls, ['3:21', '3:12'])

    def test_empty_partial_marker_neither_proves_coverage_nor_earns_a_retry(self):
        from recon import auto_blockers
        self.partial({})
        self.production('3:1')
        q = self.queue([('3:1', {}, [('3:11', 1), ('3:12', 2)])])
        prior = auto_blockers.evidence(q.view, q.plan, q.plan['remainder'][0], q.rows['3:11'], {})
        q.state['finished']['3:11'] = dict(status='parked', runs=[], worker_inputs=prior)
        q.refresh()
        self.assertFalse(q.retries or self.policy.covered)
        self.assertEqual(q.ready[0]['remaining'], 2)
        self.assertEqual(q.ready[0]['parked_siblings'], ['3:11'])
        self.policy.partial['3:1']['source'] = 'src/Other.cpp'
        q.refresh()
        self.assertFalse(q.ready)
        self.assertIn('registered path', q.deferred['3:12'])

    def stalled(self):
        self.production('3:1', '3:2')
        parked = dict(status='parked', runs=[])
        q = self.queue([('3:1', {}, [('3:11', 3), ('3:12', 4), ('3:13', 90), ('3:14', 8)])],
                       finished={'3:11': parked, '3:12': parked})
        self.policy.direct = {s: frozenset() for s in q.rows}
        self.policy.graph = {s: dict(ghidra=False, truncated=False, callers=0, callees=0,
                                     indirect=0, unresolved=0, accesses=0) for s in q.rows}
        self.assertFalse(q.eligible())
        return q

    def test_refill_offers_one_fresh_body_per_stalled_owner_without_reopening_failures(self):
        q = self.stalled()
        before = auto.read(q.root/'run.json')
        self.assertEqual(auto_refill.replenish(self.policy, [q]), {'3:14': '3:1'})
        self.assertEqual(auto.read(q.root/'run.json'), before)
        self.assertTrue(q.ready[0]['refill'])
        self.assertFalse(q.ready[0]['retry'])
        self.assertEqual(schedule.dispatch([q], None, 2), (1, None))
        self.assertEqual(self.calls, ['3:14'])
        self.assertFalse(q.eligible())
        self.assertEqual(q.state['finished']['3:11'], before['finished']['3:11'])
        self.assertNotIn('retried', q.state)

    def test_replacing_a_withdrawn_offer_keeps_its_parked_dependencies(self):
        from recon import auto_emission
        q = self.stalled()
        other = self.queue([('3:2', {}, [('3:21', 12)])], pool=True,
                           finished={'3:21': dict(status='parked', runs=[])})
        self.policy.emission_budget = auto_emission.Budget(probes=0)
        self.policy.refill_offers = {'3:21': '3:2'}
        self.policy.direct['3:14'] = {'3:21'}
        self.assertTrue(auto_refill.replace([q, other], object()))
        self.assertEqual(self.policy.refill_offers, {'3:21': '3:2', '3:13': '3:1'})
        self.assertEqual([r['symbol'] for r in q.ready], ['3:13'])

    def test_sampled_refill_broadens_only_the_complexity_cutoff(self):
        q = self.stalled()
        for graph in self.policy.graph.values():
            graph.update(callees=5, unresolved=3, indirect=2)
        self.assertFalse(auto_refill.replenish(self.policy, [q]))
        self.policy.random_seed = 0
        self.policy.direct['3:13'] = {'3:11'}
        self.policy.graph['3:14']['truncated'] = True
        self.assertFalse(auto_refill.replenish(self.policy, [q]))
        self.policy.graph['3:14']['truncated'] = False
        with patch.object(self.policy, 'owner', return_value=({}, 'header conflicts')):
            self.assertFalse(auto_refill.replenish(self.policy, [q]))
        self.policy.refill = set()
        q.refresh()
        self.assertEqual(auto_refill.replenish(self.policy, [q]), {'3:14': '3:1'})
        self.assertEqual(q.ready[0]['sample']['pending'], 8)
        self.assertEqual(schedule.dispatch([q], None, 3), (1, None))
        self.assertEqual(self.calls, ['3:14'])
        self.assertFalse(auto_refill.replenish(self.policy, [q]))

    def test_stalled_file_yields_until_an_independent_or_close_sibling_is_available(self):
        q = self.stalled()
        self.policy.random_seed = 0
        sid = '3:14'
        for failed in ('3:11', '3:12', '3:13'):
            q.state['finished'][failed] = dict(status='parked', runs=[], baseline_percentage=7,
                                               best=dict(percentage=8))
            q.rows[failed]['percentage'] = 7
        q.rows[sid]['percentage'] = 10
        self.policy.graph[sid].update(callees=1)
        self.policy.direct[sid] = {'3:98'}
        q.refresh()
        self.assertFalse(auto_refill.replenish(self.policy, [q]))
        self.assertIn('low-scoring', q.deferred[sid])
        self.assertFalse(auto_refill._low_yield(q, '3:2'))
        q.state['finished']['3:13']['best']['percentage'] = 16
        self.assertFalse(auto_refill._low_yield(q, '3:1'))
        q.state['finished']['3:13']['best']['percentage'] = 8
        for near in (True, False):
            self.policy.refill = set()
            q.rows[sid]['percentage'] = 85 if near else 10
            if not near:
                self.policy.covered['3:98'] = '3:2'
            q.refresh()
            self.assertEqual(auto_refill.replenish(self.policy, [q]), {sid: '3:1'})

    def test_close_baselines_lead_in_both_modes_without_bypassing_coverage_or_fallback(self):
        self.production('3:1', '3:2')
        q = self.queue([('3:1', {}, [('3:11', 1)]), ('3:2', {}, [('3:22', 900), ('3:23', 1)])])
        self.policy.graph = {'3:11': dict(truncated=False, unresolved=0, indirect=0, callees=0,
                                          callers=0, ghidra=True)}
        self.policy.graph['3:22'] = dict(self.policy.graph['3:11'])
        self.policy.direct = {'3:11': set(), '3:22': set()}
        q.rows['3:11']['percentage'] = 79.99
        q.rows['3:22']['percentage'] = 80
        self.policy.covered['3:23'] = '3:2'
        q.rows['3:23']['percentage'] = 99
        for seed in (None, 0):
            self.policy.random_seed = seed
            self.policy.near_match_attempts = 0
            q.refresh()
            self.assertEqual(q.ready[0]['symbol'], '3:11')
            self.policy.near_match_attempts = 6
            q.refresh()
            close, ordinary = q.ready
            self.assertEqual((close['symbol'], close['near_match_attempts']), ('3:22', 6))
            self.assertNotIn('near_match_attempts', ordinary)
            self.assertIn('3:23', q.deferred)
            fallback = dict(close, parked_siblings=['3:20'], baseline_percentage=80)
            self.assertLess(schedule.rank(ordinary), schedule.rank(fallback))

    def test_sampled_dependency_group_precedes_a_close_sibling(self):
        self.production('3:1')
        self.policy.near_match_attempts = 6
        self.policy.graph = {sid: dict(truncated=False, unresolved=0, indirect=0, callees=n,
                                       callers=0, ghidra=True) for sid, n in [('3:11', 0), ('3:12', 1)]}
        self.policy.direct = {'3:11': set(), '3:12': {'3:99'}}
        q = self.queue([('3:1', {}, [('3:11', 42), ('3:12', 1318)])])
        q.rows['3:12']['percentage'] = 94
        for seed, first in ((None, '3:12'), (0, '3:11'), (8, '3:11')):
            self.policy.random_seed = seed
            q.refresh()
            self.assertEqual(q.ready[0]['symbol'], first)
            close = next(row for row in q.ready if row['symbol'] == '3:12')
            self.assertEqual(close['near_match_attempts'], 6)

    def test_sampled_refill_prefers_the_independent_sibling_before_a_close_match(self):
        q = self.stalled()
        self.policy.near_match_attempts = 6
        q.rows['3:13']['percentage'] = 93
        self.policy.graph['3:13']['callees'] = 1
        self.policy.direct['3:13'] = {'3:99'}
        for seed, first in ((None, '3:13'), (0, '3:14')):
            self.policy.random_seed = seed
            self.policy.refill = set()
            q.refresh()
            self.assertEqual(auto_refill.replenish(self.policy, [q]), {first: '3:1'})

    def test_close_refill_still_needs_an_independent_offer(self):
        q = self.stalled()
        self.policy.near_match_attempts = 6
        q.rows['3:13']['percentage'] = 82
        for seed in (None, 8):
            self.policy.random_seed = seed
            for direct, expected in ((set(), '3:13'), ({'3:11'}, '3:14')):
                self.policy.direct['3:13'] = direct
                self.policy.refill = set()
                q.refresh()
                self.assertEqual(auto_refill.replenish(self.policy, [q]), {expected: '3:1'})

    def test_sampling_ranks_verified_leaves_first_and_counts_only_open_edges(self):
        self.production('3:1', '3:2', '3:3')
        self.policy.random_seed = 8
        self.policy.covered = {'3:77': '3:7'}
        self.policy.direct = {'3:11': {'3:77', '3:78'}, '3:22': set()}
        leaf = dict(ghidra=False, truncated=False, callers=99, callees=2, indirect=0, unresolved=0)
        self.policy.graph = {'3:11': leaf, '3:22': dict(leaf, callers=0, callees=0, unresolved=1)}
        q = self.queue([('3:1', {}, [('3:11', 900)]), ('3:2', {}, [('3:22', 9)]),
                        ('3:3', {}, [('3:33', 1)])])
        q.view.exact_callees = {'3:11': [dict(symbol='3:78')]}
        q.view.issue_priority = {'3:33': 1000, '3:22': 999}
        q.refresh()
        self.assertEqual([r['symbol'] for r in q.ready], ['3:11', '3:22', '3:33'])
        self.assertEqual([r['sample']['pending'] for r in q.ready], [0, 1, None])
        self.assertEqual(schedule.sample_body(self.policy, q.ready[0])['pending'], 1)
        self.assertTrue(q.ready[0]['independent'])

    def test_file_draws_are_stable_independent_of_sibling_count_and_seeded(self):
        self.production('3:1', '3:2')
        q = self.queue([('3:1', {}, [('3:11', 50), ('3:12', 50)]), ('3:2', {}, [('3:22', 50)])])
        draws = set()
        for seed in range(12):
            self.policy.random_seed = seed
            q.refresh()
            first = [dict(i) for i in q.ready]
            draws.add(first[0]['unit'])
            q.refresh()
            self.assertEqual(q.ready, first)
            siblings = [i for i in first if i['unit'] == '3:1']
            self.assertEqual(siblings[0]['sample']['file'], siblings[1]['sample']['file'])
            single = dict(siblings[0])
            schedule.sample_files(self.policy, [single], {}, {})
            self.assertEqual(single, siblings[0])
        self.assertEqual(draws, {'3:1', '3:2'})
        # A saved batch remains authoritative even with a different draw.
        sid = q.ready[-1]['symbol']
        q.state['batch'] = dict(phase='batch-2', symbols=[sid])
        atomic_json(q.root/'run.json', q.state)
        q.refresh()
        self.assertEqual(schedule.dispatch([q], None, 1), (1, None))
        self.assertEqual(self.calls, [sid])

    def test_header_survey_only_discounts_identical_compiler_inputs(self):
        self.policy.random_seed = 0
        files = {'src/A.cpp': 'cpp', 'src/A.h': 'new', 'src/B.h': 'live', 'src/C.h': 'other'}
        self.policy.live = {'src/B.h': 'live'}
        self.policy.observed_headers = dict(files, **{'src/C.h': 'old'})
        self.assertEqual(schedule.observed_headers(self.policy, 'src/A.cpp', files), 1)
        baseline = dict(unit='3:1', symbol='3:2', size=48, unresolved=2)
        checked = dict(baseline, compiled_headers=1)
        for row in (baseline, checked):
            schedule.sample_files(self.policy, [row], {}, {})
        self.assertLess(schedule.rank(checked), schedule.rank(baseline))
        self.assertEqual(checked['unresolved'], 2)
        self.assertIsNone(checked['sample']['pending'])

    def test_refill_yields_to_ordinary_work_and_cannot_override_other_gates(self):
        q = self.stalled()
        other = self.queue([('3:2', {}, [('3:20', 5)])], pool=True)
        self.assertFalse(auto_refill.replenish(self.policy, [q, other]))
        self.policy.direct['3:14'] = {'3:11'}
        self.policy.graph['3:13']['truncated'] = True
        self.assertFalse(auto_refill.replenish(self.policy, [q]))
        self.policy.graph['3:13'].update(truncated=False, unresolved=2, indirect=2)
        self.assertFalse(auto_refill.replenish(self.policy, [q]))
        self.policy.direct['3:14'] = set()
        with patch.object(self.policy, 'owner', return_value=({}, 'header conflicts')):
            self.assertFalse(auto_refill.replenish(self.policy, [q]))
        self.assertFalse(q.ready)
        self.assertEqual(q.deferred['3:14'], 'header conflicts')

    def test_short_measured_sibling_can_have_an_indirect_call_but_no_parked_edge(self):
        q = self.stalled()
        item = q.plan['remainder'][-1]
        sid = item['symbol']
        graph = self.policy.graph[sid]
        graph.update(unresolved=1, indirect=1, callees=2)
        row = q.rows[sid]

        def eligible():
            return auto_refill._candidate(self.policy, q, item, {'3:11', '3:12'})

        self.assertIsNone(eligible())
        row['percentage'] = 10
        self.assertTrue(eligible())
        self.policy.direct[sid] = {'3:11'}
        self.assertIsNone(eligible())
        self.policy.direct[sid] = set()
        graph.update(indirect=2, unresolved=2)
        self.assertIsNone(eligible())
        graph.update(ghidra=True)
        self.assertTrue(eligible())
        graph.update(ghidra=False)
        row['percentage'] = 25
        self.assertTrue(eligible())
        for key in ('truncated', 'callees', 'unresolved', 'indirect'):
            with patch.dict(graph, {key: True if key == 'truncated' else 3}):
                self.assertIsNone(eligible())
        with patch.dict(item, size=513):
            self.assertIsNone(eligible())
        with patch.dict(q.state['finished'], {sid: dict(status='parked')}):
            self.assertIsNone(eligible())
        self.assertEqual(auto_refill.replenish(self.policy, [q]), {'3:13': '3:1'})

    def parked_caller(self):
        q = self.stalled()
        q.state['finished']['3:11'] = dict(status='parked', symbol='3:11', runs=[])
        atomic_json(q.root/'run.json', q.state)
        q.refresh()
        self.policy.direct.update({'3:13': {'3:11'}, '3:14': {'3:11'}})
        for sid in ('3:13', '3:14'):
            self.policy.graph[sid].update(callees=1, unresolved=1, indirect=1)
            q.rows[sid]['percentage'] = 85
        return q

    def test_last_resort_caller_dispatches_once_and_leaves_parked_sibling_alone(self):
        q = self.parked_caller()
        before = auto.read(q.root/'run.json')
        self.assertEqual(auto_refill.replenish(self.policy, [q]), {'3:14': '3:1'})
        self.assertEqual(q.ready[0]['symbol'], '3:14')
        self.assertFalse(q.ready[0]['independent'])
        self.assertEqual(schedule.dispatch([q], None, 2), (1, None))
        self.assertEqual(self.calls, ['3:14'])
        self.assertEqual(q.state['finished']['3:11'], before['finished']['3:11'])
        self.assertNotIn('retried', q.state)
        self.assertFalse(auto_refill.replenish(self.policy, [q]))

    def test_last_resort_caller_honours_content_owner_and_graph_constraints(self):
        q = self.parked_caller()
        self.policy.graph['3:13']['truncated'] = True
        graph = self.policy.graph['3:14']
        for field in (dict(truncated=True), dict(unresolved=2), dict(callees=2)):
            with patch.dict(graph, field):
                self.assertFalse(auto_refill.replenish(self.policy, [q]))
        with patch.dict(q.rows['3:14'], percentage=70):
            self.assertFalse(auto_refill.replenish(self.policy, [q]))
        for kind in ('type', 'dependency', 'data', 'dispatch'):
            with patch.dict(q.blockers['3:11'], kind=kind):
                self.assertFalse(auto_refill.replenish(self.policy, [q]))
        with patch.dict(q.state['finished']['3:11'], header_request='declaration needed'):
            self.assertFalse(auto_refill.replenish(self.policy, [q]))
        with patch.object(self.policy, 'owner', return_value=({}, 'header conflicts')):
            self.assertFalse(auto_refill.replenish(self.policy, [q]))
        self.assertEqual(q.deferred['3:14'], 'header conflicts')
        self.assertFalse(self.policy.refill)

    def test_short_caller_needs_resolved_sites_and_non_stalled_file(self):
        q = self.parked_caller()
        self.policy.graph['3:13']['truncated'] = True
        self.policy.graph['3:14'].update(unresolved=0, indirect=0)
        q.rows['3:14']['percentage'] = 25
        with patch.object(auto_refill, '_low_yield', return_value=True):
            self.assertFalse(auto_refill.replenish(self.policy, [q]))
        q.refresh()
        self.assertEqual(auto_refill.replenish(self.policy, [q]), {'3:14': '3:1'})

    def test_ordinary_refill_precedes_a_caller_of_another_stalled_file(self):
        q = self.parked_caller()
        other = self.queue([('3:2', {}, [('3:23', 50)])], pool=True,
                           finished={'3:23': dict(symbol='3:23', status='parked', runs=[])})
        self.policy.direct['3:13'] = {'3:23'}
        self.policy.direct['3:14'] = set()
        self.assertEqual(auto_refill.replenish(self.policy, [q, other]), {'3:14': '3:1'})
        self.policy.graph['3:14']['truncated'] = True
        self.policy.refill.clear()
        q.refresh()
        self.assertEqual(auto_refill.replenish(self.policy, [q, other]), {'3:13': '3:1'})

    def test_refill_dispatches_short_body_once_and_preserves_earlier_attempts(self):
        q = self.stalled()
        self.policy.graph['3:13']['truncated'] = True
        self.policy.graph['3:14'].update(unresolved=1, indirect=1, callees=1)
        q.rows['3:14']['percentage'] = 12.5
        self.assertEqual(auto_refill.replenish(self.policy, [q]), {'3:14': '3:1'})
        self.assertEqual(schedule.dispatch([q], None, 3), (1, None))
        self.assertEqual(self.calls, ['3:14'])
        self.assertFalse(auto_refill.replenish(self.policy, [q]))

    def test_bind_checks_the_actual_signature_snapshot_and_compiled_headers(self):
        self.production('3:1', '3:2')
        caller = self.queue([('3:1', {}, [('3:11', 3)])], pool=True)
        q = self.queue([('3:2', {}, [('3:12', 4)])], pool=True)
        self.policy.direct = {'3:11': frozenset(['3:12'])}
        q.plan['description']['units'] = {'3:2': dict(bodies={'3:12': 'target'})}
        src = b'int B::index() /* recon:target */ {return 7;} /* end:target */'
        tree = q.root/'current'
        for path, data in [('src/F2.cpp', src), ('src/Header.h', b'body')]:
            atomic_bytes(tree/path, data)
            q.state['files'][path] = sha256(data).hexdigest()
        deps = auto_refill.build.dependency_hashes(tree, ['/checkout/src/F2.cpp', '/checkout/src/Header.h'])
        q.rows['3:12'].update(state='exact', source_sha256=sha256(src).hexdigest(), dependencies=deps)
        q.state['snapshot'] = 'measured'

        def hints():
            auto_refill.bind(self.policy, [q, caller])
            return auto_refill.hints(caller.view, caller.plan['remainder'][0])
        self.assertIn('int B::index();', hints())
        self.assertNotIn('return 7', hints())
        q.plan['experiments'] = {'3:2': {}}
        self.assertFalse(hints())
        q.plan.pop('experiments')
        self.assertTrue(hints())
        atomic_bytes(tree/'src/Header.h', b'edited')
        self.assertFalse(hints())
        atomic_bytes(tree/'src/Header.h', b'body')
        self.assertTrue(hints())
        atomic_bytes(tree/'src/F2.cpp', src.replace(b'index', b'other'))
        self.assertFalse(hints())

    def test_retry_needs_an_actual_new_callee_and_can_only_be_earned_once(self):
        from recon import auto_blockers
        q = self.queue([('3:1', {}, [('3:11', 20)])])
        item = q.plan['remainder'][0]
        sid = item['symbol']
        q.view.exact_callees = {sid: []}
        prior = auto_blockers.evidence(q.view, q.plan, item, q.rows[sid], {})
        old = dict(status='parked', runs=[], worker_inputs=prior)
        q.state['finished'][sid] = old
        q.refresh()
        self.assertFalse(q.ready)
        q.view.exact_callees[sid] = [dict(symbol='3:45', unit='3:4', declaration='int B::index();')]
        q.refresh()
        self.assertIn('callee', q.ready[0]['retry'])
        self.assertIn('int B::index();', auto_refill.hints(q.view, item))
        prior['callees'] = ['3:45']
        q.refresh()
        self.assertFalse(q.ready)
        prior['callees'] = ['3:46']
        q.refresh()
        self.assertFalse(q.ready)
        del prior['callees']
        q.refresh()
        self.assertFalse(q.ready)
        prior['callees'] = []
        old['header_request'] = 'missing a separate declaration'
        q.refresh()
        self.assertFalse(q.ready)
        old.pop('header_request')
        q.state['retried'] = {sid: {}}
        q.refresh()
        self.assertFalse(q.ready)

    def test_completion_precedes_header_cost_and_accounts_for_whole_unit_checks(self):
        self.production('3:1', '3:2')
        queue = self.queue([('3:1', {}, [('3:11', 1), ('3:12', 2)]),
                            ('3:2', {'src/V.h': b'struct V {};'}, [('3:13', 90)])])
        self.assertEqual(queue.ready[0]['symbol'], '3:13')
        same = dict(queue.ready[0])
        hint = dict(object_sha256='current', counts=dict(different=3, unverified=10, extra=2, missing=1, exact=80))
        costs = schedule.completion([dict(state='different', object_sha256='current')], hint=hint)
        stale = schedule.completion([dict(state='different', object_sha256='previous')], hint=hint)
        self.assertIsNone(stale['unit_gaps'])
        self.assertIsNone(same['unit_gaps'])
        self.assertIsNone(schedule.completion([dict(state='different')], hint={'counts': {}})['unit_gaps'])
        complete = dict(state='exact', object_sha256='current')
        self.assertIsNone(schedule.completion([complete], hint=dict(hint, counts=None))['unit_gaps'])
        hint['counts'] = dict(different=0, unverified=0, extra=0, missing=0)
        self.assertEqual(schedule.completion([complete], hint=hint)['unit_gaps'], 0)
        self.assertEqual(costs, dict(remaining=1, unverified=0, unit_gaps=15))
        self.assertLess(schedule.rank(same | costs), schedule.rank(same))
        self.assertLess(schedule.gap_rank({'unit_gaps': 0}), schedule.gap_rank(stale))
        self.assertLess(schedule.rank(same | schedule.completion([], mapped=True)), schedule.rank(same))

    def test_parked_sibling_waits_for_repair_even_in_a_serial_batch(self):
        self.production('3:1', '3:2')
        queue = self.queue([('3:1', {}, [('3:11', 1), ('3:12', 2)]),
                            ('3:2', {}, [('3:13', 3), ('3:14', 4)])])
        self.job.return_value = dict(status='parked', runs=[], header_request='missing declaration')
        self.job.side_effect = None
        with patch('recon.auto_repair.repair', side_effect=lambda c, p, i, s, r, n: (r, [])):
            self.assertEqual(schedule.dispatch([queue], None, 3), (2, None))
        self.assertEqual([call.args[3]['symbol'] for call in self.job.call_args_list], ['3:11', '3:13'])
        self.assertEqual(set(queue.deferred), {'3:12', '3:14'})
        self.assertFalse(queue.eligible())
        # A successful isolated repair can leave the old job report in place.
        rows = dict(queue.rows)
        rows['3:11'] = dict(rows['3:11'], state='exact')
        with patch.object(auto, 'latest', return_value=rows):
            queue.refresh()
        self.assertEqual([i['symbol'] for i in queue.ready], ['3:12'])

    def test_parked_fallback_one_fresh_claim_per_owner_and_two_unresolved_stop_it(self):
        self.production('3:1')
        old = dict(status='parked', runs=[])
        q = self.queue([('3:1', {}, [('3:11', 1), ('3:12', 3), ('3:13', 7), ('3:14', 9)])],
                       finished={'3:11': old})
        self.assertEqual(q.ready[0]['parked_siblings'], ['3:11'])
        claims = []
        q.view.reserve_automatic_job = lambda plan, sid: claims.append(sid) or True
        self.assertEqual(schedule.dispatch([q], None, 3), (1, None))
        self.assertEqual(claims, ['3:12'])
        self.assertEqual(set(q.deferred), {'3:13', '3:14'})
        q = schedule.Queue(q.view, q.plan, q.state, self.policy)
        self.job.side_effect = None
        self.job.return_value = dict(status='parked', runs=[])
        with patch('recon.auto_repair.repair', side_effect=lambda c, p, i, s, r, n: (r, [])):
            self.assertEqual(schedule.dispatch([q], None, 2), (1, None))
        self.assertEqual(claims, ['3:12', '3:13'])
        self.assertEqual(q.state['finished']['3:11'], old)
        self.assertNotIn('retried', q.state)
        q = schedule.Queue(q.view, q.plan, q.state, self.policy)
        self.assertFalse(q.eligible())
        self.assertIn('3:14', q.deferred)

    def test_fallback_follows_ordinary_work_and_providers_precede_other_siblings(self):
        self.config.parallel_jobs = 3
        self.production('3:1', '3:2', '3:3')
        self.policy.providers = {'3:1': ['src/Other.cpp']}
        old = dict(status='parked', runs=[])
        provider = self.queue([('3:1', {}, [('3:11', 5), ('3:12', 20), ('3:13', 80)])],
                              finished={'3:11': old})
        sibling = self.queue([('3:2', {}, [('3:21', 1), ('3:22', 1)])], pool=True,
                             finished={'3:21': old})
        ordinary = self.queue([('3:3', {}, [('3:31', 300)])], pool=True)
        self.assertEqual(schedule._select([ordinary, provider, sibling], 3, False), [ordinary])
        self.assertEqual(schedule.dispatch([sibling, provider, ordinary], None, 2), (2, None))
        self.assertEqual(self.calls, ['3:31', '3:12'])
        self.assertNotIn('batch', sibling.state)

    def test_fallback_uses_corroboration_and_measured_closeness_at_equal_owner_cost(self):
        self.production('3:1')
        q = self.queue([('3:1', {}, [('3:11', 1), ('3:12', 2), ('3:13', 3), ('3:14', 4)])],
                       finished={'3:11': dict(status='parked', runs=[])})
        rows = dict(q.rows)
        rows['3:13'] = dict(rows['3:13'], percentage=94.5)
        with patch.object(auto, 'latest', return_value=rows):
            q.refresh()
            self.assertEqual(q.ready[0]['symbol'], '3:13')
            def support(view, evidence, item):
                return dict(correspondence='high' if item['symbol'] == '3:14' else None, type_evidence=False)
            with patch.object(schedule.auto_evidence, 'strength', side_effect=support):
                q.refresh()
        self.assertEqual([r['symbol'] for r in q.ready], ['3:14', '3:13', '3:12'])

    def test_owner_filter_preserves_interrupted_batch_and_excludes_other_fresh_claims(self):
        scope = self.production('3:1', '3:2')
        with patch.object(auto_promote, '_registered', return_value=scope):
            self.policy = schedule.Policy(self.config, self.profile, production=True, owners={'3:2'})
        q = self.queue([('3:1', {}, [('3:11', 1), ('3:12', 1), ('3:13', 1)]),
                        ('3:2', {}, [('3:21', 10)])],
                       batch=['3:12'], active=dict(symbol='3:12'),
                       finished={'3:11': dict(status='parked', runs=[])})
        self.assertEqual(schedule.dispatch([q], None, 3), (2, None))
        self.assertEqual(self.calls, ['3:12', '3:21'])
        self.assertIn('outside selected', q.deferred['3:13'])
        self.policy.owners = set()
        q = schedule.Queue(q.view, q.plan, q.state, self.policy)
        self.assertFalse(q.eligible())

    def test_fallback_keeps_owner_gate_and_resumes_its_original_debit_after_pause(self):
        self.production('3:1')
        q = self.queue([('3:1', {}, [('3:11', 1), ('3:12', 2), ('3:13', 3)]),
                        ('3:2', {}, [('3:21', 1), ('3:22', 5)])],
                       finished={sid: dict(status='parked', runs=[]) for sid in ('3:11', '3:21')})
        self.assertIn('outside registered', q.deferred['3:22'])
        claims = set()
        q.view.reserve_automatic_job = lambda plan, sid: claims.add((digest(plan), sid)) or True
        self.job.side_effect = [dict(status='budget', reason='budget', symbol='3:12', runs=[]),
                                dict(status='different', runs=[])]
        self.assertEqual(schedule.dispatch([q], None, 2), (0, 'budget'))
        self.policy.owners = set()
        q = schedule.Queue(q.view, q.plan, auto.read(q.root/'run.json'), self.policy)
        self.assertEqual(schedule.dispatch([q], None, 2), (1, None))
        self.assertEqual(claims, {(digest(q.plan), '3:12')})
        self.assertEqual(set(q.state['finished']), {'3:11', '3:12', '3:21'})
        self.assertNotIn('retried', q.state)

    def test_weak_yield_orders_existing_local_repairs_and_preserves_recovery(self):
        self.production('3:1', '3:2', '3:3')
        self.policy.providers = {'3:1': ['src/M.cpp', 'src/N.cpp'], '3:2': ['src/B.cpp']}
        self.policy.weak_yields = {'3:1': 40, '3:2': 200}
        measured = {k: self.queue([(k, {}, [(s, 2)])], pool=True)
                    for k, s in [('3:1', '3:11'), ('3:2', '3:12')]}
        self.assertLess(measured['3:2'].priority(), measured['3:1'].priority())
        earlier = self.queue([('3:3', {}, [('3:13', 4)])], pool=True, batch=['3:13'])
        self.assertLess(earlier.priority(), measured['3:2'].priority())
        tasks = auto_discover._prerequisites(measured, self.policy)
        self.assertEqual([task['unit'] for task in tasks], ['3:2', '3:1'])
        with patch('recon.auto_repair.prerequisite', return_value=dict(status='rejected')) as attempt:
            trials = auto_discover._repair(measured, tasks, object(), 1)
        self.assertEqual(trials, [dict(unit='3:2', status='rejected')])
        attempt.assert_called_once()
        self.job.assert_not_called()

    def test_parked_provider_gets_a_declaration_trial_without_a_paid_job(self):
        self.production('3:1', '3:2')
        self.policy.providers = {'3:2': ['src/F1.cpp']}
        measured = {}
        for key, sid in [('3:1', '3:11'), ('3:2', '3:12')]:
            report = dict(status='parked', runs=[], header_request='missing declaration')
            measured[key] = self.queue([(key, {}, [(sid, 2)])], pool=True, finished={sid: report})
        tasks = auto_discover._prerequisites(measured, self.policy)
        self.assertEqual(tasks[0]['unit'], '3:2')
        self.assertEqual(tasks[1]['providers'], ['3:2'])
        with patch('recon.auto_repair.prerequisite', return_value=dict(status='rejected')) as attempt:
            trials = auto_discover._repair(measured, tasks, object(), 1)
        self.assertEqual(trials, [dict(unit='3:2', status='rejected')])
        self.assertTrue(attempt.call_args.kwargs['requests'])
        attempt.assert_called_once()
        self.job.assert_not_called()

    def test_pool_measures_new_files_while_all_eligible_queues_compete(self):
        scope = self.production('3:1', '3:2', '3:3')
        a = self.queue([('3:1', {}, [('3:11', 80), ('3:12', 90)])])
        b = self.queue([('3:2', {}, [('3:13', 20)])], pool=True)
        c = self.queue([('3:3', {}, [('3:14', 10)])], pool=True)
        # The third queue is a frozen draft awaiting its first baseline check.
        (c.root/'run.json').unlink()
        catalog = dict(revision='pinned', parent='test', order=['3:2', '3:3'],
                       units={k: dict(path=scope[k]) for k in ['3:2', '3:3']}, summary={})
        drafts = {'3:2': (b.plan, {}), '3:3': (c.plan, {})}
        with (patch.object(auto_discover, 'discover', return_value=(catalog, drafts, None)),
              patch.object(auto_promote, '_registered', return_value=scope), patch.object(auto_discover, 'log')):
            result = auto_discover.run(self.config, 1, 2, continuation=True, production=True)
        self.assertEqual(result['selected'], ['3:3'])
        self.assertEqual(self.calls, ['3:14', '3:13'])
        self.assertEqual(result['dispatched'], 2)
        self.assertEqual(result['continuation']['dispatched'], 0)

    def test_blockers_and_data_only_dispatch(self):
        from recon import auto_blockers
        for reason, kind in [('vtable calls', 'dispatch'), ('header conflicts', 'type'),
                             ('missing compiler dependencies', 'dependency'), ('experimental compiler settings', 'compiler'),
                             ('.rodata string', 'data'), ('', 'body')]:
            self.assertEqual(auto_blockers.classify(reason)['kind'], kind)
        best = dict(state='unverified', percentage=100,
                    diagnostics='uninitialised data: requires unit verification')
        self.assertTrue(auto_blockers.data_only(best))
        self.assertFalse(auto_blockers.data_only(dict(best, percentage=98)))
        self.assertFalse(auto_blockers.data_only(dict(best, state='different')))
        q = self.queue([('3:1', {}, [('3:11', 20)])], finished={
            '3:11': dict(status='parked', best=best, runs=[], worker_inputs={'headers': 'old'})})
        self.assertEqual(q.blockers['3:11']['kind'], 'data')
        self.assertFalse(q.ready)
