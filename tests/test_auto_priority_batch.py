"""Use the configured owner allowance once across both production priorities."""
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import (auto, auto_advance as advance, auto_discover, auto_extend, auto_owner_batch, auto_owners as owners,
                   auto_plan, auto_promote as promote, auto_supervise, build, ownership_profile)
from recon.config import ReconError
from recon.util import atomic_json, digest, file_hash


class PriorityBatch(unittest.TestCase):
    """Exercise routing, queue checks, owner ranking and rejection receipts with no compiler."""

    def setUp(self):
        self.root = Path(self.enterContext(TemporaryDirectory())).resolve()
        image = self.root/'image'
        image.write_bytes(b'program')
        self.config = SimpleNamespace(root=self.root, original=lambda _: image, publication_pilot=False,
                                      data=dict(run=dict(workers_first=True)))
        self.profile = dict(status='validated', program=owners.PROGRAM, pins={},
                            program_sha256=file_hash(image), judge_sha256=build.judge_hash())
        self.desc = dict(version=1, units={}, defaults={}, option_sets={})
        atomic_json(self.root/owners.MAPPING, self.desc)
        self.scope = {}
        self.order = []
        self.queue(auto_extend.extended(self.config), [], {})
        self.enterContext(patch.object(ownership_profile, 'run', return_value=dict(status='validated', winner='1')))
        self.select = self.enterContext(patch.object(ownership_profile, 'select', return_value=self.profile))
        self.enterContext(patch.object(promote.ELF, 'read', return_value=SimpleNamespace(data=image.read_bytes())))
        self.enterContext(patch.object(promote, '_guard'))
        self.register = self.enterContext(patch.object(promote, '_registered', return_value=self.scope))
        self.providers = self.enterContext(patch.object(promote.auto_coverage, 'providers', return_value={}))
        self.enterContext(patch.dict(promote.auto_reconcile._OUT_OF_LINE, {'src/H.h': ('prior', None)}))
        self.enterContext(patch.object(advance.auto_evidence, 'ensure', return_value=None))
        self.enterContext(patch('recon.auto_console_queue.run', return_value=dict(status='measured')))
        self.enterContext(patch('recon.auto_templates.run', return_value=dict(status='idle')))
        self.workers = self.enterContext(patch.object(auto_discover, 'run', return_value=dict(dispatched=2)))
        self.attempt = self.enterContext(patch.object(owners, 'attempt', side_effect=self.reject))
        self.install = self.enterContext(patch.object(promote, 'install', return_value='receipt'))

    def queue(self, view, items, rows, **options):
        folder = auto_plan.folder(view)
        paths = {i['unit']: self.scope[i['unit']] for i in items}
        records = {k: dict(source=p, option_set='opt') for k, p in paths.items()}
        mapping = dict(units=records, option_sets=dict(opt={}))
        plan = dict(profile=self.profile, units=paths, pilot=[], remainder=items, description=mapping, **options)
        base = dict(plan=digest(plan), results=rows)
        atomic_json(folder/'plan.json', plan)
        atomic_json(folder/'baseline.json', base)
        atomic_json(folder/'checks'/(digest(base)+'.json'), base)
        atomic_json(folder/'current'/owners.MAPPING, mapping)
        atomic_json(folder/'run.json', dict(snapshot=digest(base), baseline=digest(base), files={}, finished={}))

    def add(self, n, *, shared=False, **options):
        key, sid = f'3:{n}', f'4:{n}'
        self.order.append(key)
        self.scope[key] = f'src/File{n}.cpp'
        item = dict(unit=key, symbol=sid, address=100*n, size=n)
        deps = {'header': dict(path='/checkout/src/H.h', sha256='prior')} if shared else {}
        row = dict(state='exact', object_sha256='object'+key, dependencies=deps)
        self.queue(auto_discover.owner_view(self.config, key), [item], {sid: row}, **options)
        units = {k: dict(path=self.scope[k]) for k in self.order}
        atomic_json(auto_discover.pool(self.config)/'catalog.json', dict(order=self.order, units=units, summary={}))
        return key

    def reject(self, config, image, owner, live, desc, profile, scope, limit, detail, **options):
        self.assertEqual(limit, advance.COMPLETION_TRIALS)
        if owner.dependencies:
            raise ReconError('owner: header conflicts in shared declaration')
        detail['trials'] = [dict(kind='source')]
        raise ReconError('no complete, regression-free owner')

    def run_pass(self, units):
        return advance.run(self.config, units, 5, publish=True, require_validated=True)

    def test_worker_first_header_conflict_leaves_three_ranked_trials_in_the_same_batch(self):
        first = self.add(1, shared=True)
        a, b, _, _, large = [self.add(i) for i in range(2, 7)]
        self.config.weak_groups = [(100, 'consumer', {'x': {a}, 'y': {b}}, {k: 'object'+k for k in (a, b)})]
        with patch.object(owners, 'candidates', wraps=owners.candidates) as scan, \
                patch.object(promote, '_keys', wraps=promote._keys) as keys:
            result = self.run_pass(4)
        scan.assert_called_once()
        self.register.assert_called_once()
        self.select.assert_called_once()
        self.providers.assert_called_once()
        self.assertEqual(sorted(c.args[0].key for c in keys.call_args_list), self.order)
        self.assertNotIn('before_workers', self.workers.call_args.kwargs)
        row = auto_supervise._report(result)
        self.assertEqual((row['dispatched'], row['production'], row['accepted']), (2, 'blocked', []))
        self.assertEqual(list(row['owners']), [first, a, b, large])
        self.assertEqual(row['owner_trials'], {first: 0, a: 1, b: 1, large: 1})
        self.assertTrue(result['production']['local_rejections'])
        self.install.assert_not_called()
        # With no new shared work, normal symbol checks and ordinary promotion run as before.
        with patch.object(advance, '_changes', wraps=advance._changes) as symbols:
            again = self.run_pass(4)['production']
        self.assertEqual(symbols.call_count, len(self.order)+1)
        self.assertEqual(set(again['owners']), set(self.order)-row['owners'].keys())
        self.assertEqual(set(again['deferred']), set(row['owners']))

    def test_shared_first_remains_local_only_and_preserves_a_single_ordered_publication(self):
        self.config.data['run']['workers_first'] = False
        self.config.compile_workers = 4
        ordinary, first = self.add(1), self.add(2, shared=True)

        def stage(config, image, owner, live, desc, *args, **kwargs):
            return {}, dict(desc, units=desc['units'] | {owner.key: {}})

        def replay(config, image, baseline, live, desc, accepted, *args, **kwargs):
            return live, desc, accepted, [dict(unit=k, after={}) for k in accepted], {}

        self.attempt.side_effect = stage
        with patch.object(promote, '_replay_batch', side_effect=replay) as joint, \
                patch.object(auto_owner_batch, 'screen', side_effect=AssertionError):
            result = self.run_pass(4)
        self.workers.assert_not_called()
        self.assertEqual((result['dispatched'], result['pool']), (0, dict(local_only=True)))
        self.assertEqual(result['production']['accepted'], [first, ordinary])
        joint.assert_called_once()
        self.install.assert_called_once()
        proof = self.install.call_args.args[-1]
        self.assertEqual(proof['order'], [first, ordinary])
        self.assertIn(first, self.attempt.call_args.args[4]['units'])
        # A pending installation owns its original order, even after the
        # allowance shrinks and a new higher priority file becomes available.
        intent = self.root/'results/headers/owners-pending.json'
        atomic_json(intent, proof)
        self.add(3, console_family='3:3')
        self.install.reset_mock()
        with patch.object(promote, '_replay_batch', side_effect=replay), \
                patch.object(promote, '_preselect', side_effect=AssertionError):
            recovered = self.run_pass(1)
        self.workers.assert_not_called()
        self.install.assert_called_once()
        self.assertEqual(self.install.call_args.args[1], intent)
        self.assertEqual(self.install.call_args.args[-1], proof)
        self.assertEqual(recovered['production']['accepted'], proof['order'])

    def test_only_screen_ordinary_files_together_after_rejecting_the_header(self):
        first = self.add(1, shared=True)
        others = [self.add(i) for i in range(2, 5)]
        self.config.compile_workers = 4

        def screen(config, image, batch, *args):
            self.attempt.assert_called_once()
            self.assertEqual([o.key for o in batch], others)
            return {o.key: auto_owner_batch.Trial(error=ReconError('no complete, regression-free owner'))
                    for o in batch}

        with patch.object(auto_owner_batch, 'screen', side_effect=screen) as preview:
            result = self.run_pass(4)['production']
        preview.assert_called_once()
        self.assertEqual(list(result['owners']), [first, *others])
        self.assertTrue(result['local_rejections'])

    def test_no_reselection_of_cached_or_unregistered_owners(self):
        old = self.add(1, shared=True)
        self.assertEqual(list(self.run_pass(1)['production']['owners']), [old])
        fresh = self.add(2, shared=True)
        ordinary = self.add(3)
        wrong = self.add(4, shared=True)
        missing = self.add(5)
        self.scope[wrong] = 'src/Other.cpp'
        del self.scope[missing]
        with patch.object(promote, '_keys', wraps=promote._keys) as keys:
            result = self.run_pass(5)['production']
        self.assertEqual(list(result['owners']), [fresh, ordinary])
        self.assertTrue(result['deferred'][old].startswith('unchanged blocked trial'))
        self.assertEqual(sum(c.args[0].key == old for c in keys.call_args_list), 1)

    def test_full_priority_and_pilot_never_run_a_global_search(self):
        self.add(1)
        first, console = self.add(2, shared=True), self.add(3, console_family='3:3')
        self.assertEqual(list(self.run_pass(1)['production']['owners']), [console])
        self.config.publication_pilot = True
        result = self.run_pass(4)
        self.assertEqual(list(result['production']['owners']), [first])
        self.assertTrue(result['pool']['local_only'])
        self.providers.assert_not_called()

    def test_infrastructure_error_never_falls_through_to_an_ordinary_trial(self):
        first = self.add(1, shared=True)
        self.add(2)
        self.attempt.side_effect = ReconError('build_host: SSH exit 255: unavailable')
        result = self.run_pass(3)['production']
        self.assertEqual(list(result['owners']), [first])
        self.assertEqual(result['reason'], str(self.attempt.side_effect))
        self.assertFalse(advance._allow_workers(result))
        self.install.assert_not_called()

    def test_queue_stop_prevents_any_production_work(self):
        self.add(1, shared=True)
        self.add(2)
        self.workers.return_value = dict(dispatched=1, stopped='budget')
        result = self.run_pass(4)
        self.assertEqual((result['dispatched'], result['stopped']), (1, 'budget'))
        self.assertNotIn('production', result)
        self.register.assert_not_called()
        self.attempt.assert_not_called()

    def test_recheck_each_ordinary_checkpoint_before_comparison(self):
        self.add(1, shared=True)
        other = self.add(2)
        self.add(3)

        def change(*args, **kwargs):
            path = auto_plan.folder(auto_discover.owner_view(self.config, other))/'run.json'
            atomic_json(path, dict(auto.read(path), pending={}))
            self.reject(*args, **kwargs)

        self.attempt.side_effect = change
        result = self.run_pass(3)['production']
        self.assertIn('queue changed', result['reason'])
        self.assertFalse(advance._allow_workers(result))
        self.attempt.assert_called_once()
        self.install.assert_not_called()
