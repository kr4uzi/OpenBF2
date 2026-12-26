"""Recheck a saved implementation without reopening or charging its job."""
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto, auto_plan, auto_recompile as replay, auto_saved, auto_schedule, comparison
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


def sha(data):
    return sha256(data).hexdigest()


class RecompileTests(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.view = SimpleNamespace(root=root, pool_unit='3:1')
        folder = self.folder = auto_plan.folder(self.view)
        self.image = SimpleNamespace(data=b'original')
        self.enterContext(patch('match.measurement.Measurement', return_value=object()))
        self.enterContext(patch('recon.build.judge_hash', return_value='judge'))
        profile = dict(program=auto_plan.PROGRAM, program_sha256=sha(self.image.data), judge_sha256='judge')
        self.source = 'src/A.cpp'
        self.header = 'src/A.h'
        self.text = b'int f() /* recon:f */ { return 1; } /* end:f */'
        self.body = b'{ return 2; }'
        self.generated = self.text.replace(b'return 1', b'return 2')
        for path, data in [(self.source, self.text), (self.header, b'new'), ('src/unused.h', b'unused')]:
            atomic_bytes(folder/'current'/path, data)
        files = comparison.source_inputs(folder/'current')
        self.item = dict(symbol='3:2', unit='3:1', prototype='f()', size=19)
        sibling = dict(self.item, symbol='3:3', prototype='g()')
        self.plan = dict(profile=profile, description={'unit': 'A'}, units={'3:1': self.source},
                         pilot=[], remainder=[self.item, sibling])
        dep = {'/checkout/'+name: dict(path='/checkout/'+name, sha256=files[name])
               for name in (self.source, self.header)}
        row = dict(state='different', percentage=26, facts=['a'], dependencies=dep, source_sha256=files[self.source])
        self.rows = {'3:2': row, '3:3': dict(row, state='exact', percentage=100)}
        base = dict(plan=digest(self.plan), results=self.rows)
        parked = dict(status='parked', symbol='3:2', runs=[])
        self.state = dict(files=files, baseline=digest(base), snapshot=digest(base), checked=['baseline'],
                          finished={'3:2': parked}, retried={'3:2': dict(report=deepcopy(parked), queue='old')})
        atomic_json(folder/'plan.json', self.plan)
        atomic_json(folder/'baseline.json', base)
        atomic_json(folder/'checks'/(digest(base)+'.json'), base)
        self.save()
        self.policy = SimpleNamespace(profile=profile, owners=None, covered={}, scope=None, evidence={},
                                      graph={}, calls={}, providers={}, index=lambda _: None)
        self.candidate = SimpleNamespace(body=self.body, evidence=dict(context='old', candidate=sha(self.body)),
                                         inputs=files | {self.header: sha(b'old')},
                                         dependencies={k: files[k] for k in (self.source, self.header)},
                                         missing=(), percentage=92)
        self.candidates = self.enterContext(patch.object(auto_saved, 'candidates', return_value=[self.candidate]))
        self.unit = SimpleNamespace(source=self.source, inputs=files, identity=dict(judge='judge'),
                                    body=lambda body: self.generated, check_inputs=lambda: None,
                                    config=self.view, plan=self.plan, item=self.item, before=row)
        self.enterContext(patch.object(auto, 'Candidate', return_value=self.unit))
        self.measure = self.enterContext(patch.object(auto_plan, 'measure', return_value=deepcopy(self.rows)))
        self.reserve = self.enterContext(patch.object(auto, 'dispatch', side_effect=AssertionError('paid')))
        self.history = digest([self.state[k] for k in ('finished', 'retried')])

    def save(self):
        atomic_json(self.folder/'run.json', self.state)

    def queue(self):
        return auto_schedule.Queue(self.view, self.plan, auto.read(self.folder/'run.json'), self.policy)

    def sweep(self, limit=1, queue=None):
        value = replay.Replays(limit)
        value.run([queue or self.queue()], self.image)
        self.reserve.assert_not_called()
        state = auto.read(self.folder/'run.json')
        self.assertEqual(self.history, digest([state[k] for k in ('finished', 'retried')]))
        return value

    def test_exhausted_job_is_rechecked_once_per_observed_revision(self):
        first = self.sweep()
        self.assertEqual(first.summary(), dict(attempted=1, accepted=0, pending=False))
        self.assertEqual(first.trials[0]['changed'], [self.header])
        self.assertEqual(self.sweep().trials, [])
        self.assertEqual(self.measure.call_count, 1)
        self.assertEqual(self.measure.call_args.args[4], self.plan['remainder'])
        self.assertEqual(self.measure.call_args.kwargs['replacements'], {self.source: self.generated})
        q = self.queue()
        q.state['files'][self.header] = sha(b'newer')
        q.rows['3:2']['dependencies']['/checkout/'+self.header]['sha256'] = sha(b'newer')
        self.assertEqual(len(list(replay._pending(q))), 1)

    def test_unrelated_change_no_replay_missing_header_now_present(self):
        self.candidate.inputs[self.header] = sha(b'new')
        self.candidate.inputs.pop('src/unused.h')
        self.assertFalse(self.sweep().trials)
        self.candidate.missing = ('unused.h',)
        self.assertEqual(self.sweep().trials[0]['changed'], ['src/unused.h'])

    def test_updated_source_and_conditional_include(self):
        self.candidate.inputs.update({self.source: sha(b'old source'), self.header: sha(b'new')})
        extra = '/checkout/src/unused.h'
        self.measure.return_value['3:2']['dependencies'][extra] = dict(path=extra, sha256=sha(b'unused'))
        self.assertEqual(self.sweep().trials[0]['changed'], [self.source])
        self.assertFalse(self.sweep().trials)
        q = self.queue()
        q.state['files']['src/unused.h'] = sha(b'updated')
        self.assertEqual(len(list(replay._pending(q))), 1)

    def test_checked_exact_source_integrates_without_rewriting_history(self):
        self.measure.return_value['3:2'].update(state='exact', percentage=100)
        trial, = self.sweep().trials
        self.assertEqual(trial['status'], 'accepted')
        self.assertEqual(self.measure.call_count, 2)
        self.assertIn('measurement', self.measure.call_args_list[0].kwargs)
        self.assertNotIn('measurement', self.measure.call_args_list[1].kwargs)
        self.assertEqual((self.folder/'current'/self.source).read_bytes(), self.generated)
        self.assertEqual(self.queue().rows['3:2']['state'], 'exact')
        self.assertFalse(self.sweep().trials)

    def test_regression_or_unstable_recheck_cannot_install(self):
        after = self.measure.return_value
        after['3:2'].update(state='exact', percentage=100)
        after['3:3']['state'] = 'different'
        self.assertEqual(self.sweep().trials[0]['status'], 'rejected')
        after['3:3']['state'] = 'exact'
        self.save()
        self.measure.side_effect = [after, self.rows]
        with self.assertRaisesRegex(ReconError, 'did not reproduce'):
            self.sweep()
        self.assertEqual((self.folder/'current'/self.source).read_bytes(), self.text)

    def test_pause_limits_recovery_and_stale_state(self):
        self.assertTrue(self.sweep(0).pending)
        (self.folder/'pause').touch()
        self.assertTrue(self.sweep().pending)
        (self.folder/'pause').unlink()
        q = self.queue()
        q.interrupted = True
        self.assertFalse(self.sweep(queue=q).trials)
        q.interrupted, q.replay = False, ['3:2']
        self.assertFalse(self.sweep(queue=q).trials)
        q.replay = []
        self.policy.covered = {'3:2': '3:1'}
        self.assertFalse(self.sweep(queue=q).trials)
        self.policy.covered.clear()
        q.state['foreign'] = True
        with self.assertRaisesRegex(ReconError, 'checkpoint'):
            self.sweep(queue=q)
        self.measure.assert_not_called()

    def test_compiler_rejection_remembered_but_unavailable_host_retries(self):
        self.measure.side_effect = ReconError('compiler unavailable')
        with self.assertRaisesRegex(ReconError, 'unavailable'):
            self.sweep()
        self.measure.side_effect = comparison.CompileError('compiler exit 1')
        self.assertEqual(self.sweep().trials[0]['reason'], 'compiler exit 1')
        self.assertFalse(self.sweep().trials)

    def test_only_a_fresh_improved_replay_is_offered_to_an_earned_retry(self):
        self.measure.return_value['3:2']['percentage'] = 95
        self.sweep()
        replay.seed(self.unit, self.queue().state)
        self.assertEqual(self.unit.prior_body[1], self.body)
        del self.unit.prior_body
        self.candidate.inputs[self.header] = sha(b'new')
        replay.seed(self.unit, self.queue().state)
        self.assertFalse(hasattr(self.unit, 'prior_body'))

    def test_only_a_new_header_and_better_current_replay_reopen_a_second_paid_retry(self):
        from recon import auto_blockers
        self.measure.return_value['3:2']['percentage'] = 95
        self.sweep()
        q = self.queue()
        sid = self.item['symbol']
        row = dict(q.rows[sid], judge_state='different')
        current = auto_blockers.evidence(self.view, self.plan, self.item, row, {})
        latest = q.state['finished'][sid]
        previous = q.state['retried'][sid]
        previous.update(reason='changed compiler-observed headers')
        latest.update(strongest=dict(percentage=92), worker_inputs=dict(current, headers='1'*64))
        previous['report'].update(strongest=dict(percentage=83), worker_inputs=dict(current, headers='2'*64))
        args = (self.view, self.plan, self.item, row, q.state, {})
        self.assertIn('improved saved body', auto_blockers.retry(*args))
        trial, = q.state['type_trials'].values()
        for owner, changes in [(latest, dict(worker_inputs=current)),
                               (previous['report'], dict(worker_inputs=current)),
                               (previous['report'], dict(strongest=dict(percentage=95))),
                               (trial, dict(preserved=False)), (trial, dict(percentage=92)),
                               (trial, dict(candidate=sha(b'unrelated'))),
                               (row, dict(source_sha256=sha(b'stale'))),
                               (row, dict(regressions=['lost prior function']))]:
            with self.subTest(changes=changes), patch.dict(owner, changes):
                self.assertIsNone(auto_blockers.retry(*args))
        q.state['type_trials'] = {}
        self.assertIsNone(auto_blockers.retry(*args))
        self.reserve.assert_not_called()

    def file_queue(self, *, measured=26):
        """Install two editable peers alongside a parked candidate and measure it once."""
        self.view.attribution_run = 'run'
        self.view.attribution_pass = 4
        self.plan['remainder'].append(dict(self.item, symbol='3:4', prototype='h()'))
        slots = {i['symbol']: 'slot_'+i['symbol'].replace(':', '_') for i in self.plan['remainder']}
        self.plan['description'] = {'units': {'3:1': dict(bodies=slots)}}
        source = b'\n'.join(f'int {n}() /* recon:slot_3_{i} */ {{ return {i}; }} /* end:slot_3_{i} */'.encode()
                            for i, n in enumerate('fgh', 2))
        source = source.replace(b'return 2;', b'return 1;')
        atomic_bytes(self.folder/'current'/self.source, source)
        self.rows['3:3'] = dict(self.rows['3:2'], state='unverified')
        self.rows['3:4'] = dict(self.rows['3:3'])
        self.state['files'][self.source] = sha(source)
        self.candidate.inputs[self.source] = sha(source)
        self.unit.inputs = self.state['files']
        for row in self.rows.values():
            row['source_sha256'] = sha(source)
            row['dependencies']['/checkout/'+self.source]['sha256'] = sha(source)
        base = dict(plan=digest(self.plan), results=self.rows)
        self.state.update(baseline=digest(base), snapshot=digest(base))
        atomic_json(self.folder/'plan.json', self.plan)
        atomic_json(self.folder/'baseline.json', base)
        atomic_json(self.folder/'checks'/(digest(base)+'.json'), base)
        self.save()
        self.measure.return_value = deepcopy(self.rows)
        self.measure.return_value['3:2']['percentage'] = measured
        self.sweep()
        return self.queue()

    def edit(self, q, replay_pass, index, *, header=False, declaration=False):
        item = self.plan['remainder'][index-2]
        replay_pass.capture([(q, q.rows, ('batch', [item]), 1)])
        file = self.folder/'current'/self.source
        text = file.read_bytes().replace(f'return {index};'.encode(), b'return 42;')
        if declaration:
            text = b'int helper();\n'+text
        atomic_bytes(file, text)
        if header:
            atomic_bytes(self.folder/'current'/self.header, b'newest')
        q.state['files'] = comparison.source_inputs(self.folder/'current')
        self.unit.inputs = q.state['files']
        rows = deepcopy(q.rows)
        rows[item['symbol']].update(state='exact', percentage=100)
        for row in rows.values():
            row['source_sha256'] = sha(text)
            for name in (self.source, self.header):
                row['dependencies']['/checkout/'+name]['sha256'] = q.state['files'][name]
        data = dict(plan=digest(self.plan), results=rows)
        stamp = q.state['snapshot'] = digest(data)
        atomic_json(self.folder/'checks'/(stamp+'.json'), data)
        atomic_json(self.folder/'run.json', q.state)
        q.refresh()
        self.measure.return_value = deepcopy(rows)
        replay_pass.run([q], self.image)

    def test_sibling_edits_collapse_to_latest_and_flush_before_idle(self):
        q = self.file_queue()
        first = replay.Replays(1, self.view)
        self.edit(q, first, 3)
        self.assertEqual(first.summary(), dict(attempted=0, accepted=0, pending=False, deferred=1))
        self.view.attribution_pass += 1
        second = replay.Replays(1, self.view)
        second.run([q], self.image)
        self.edit(q, second, 4)
        self.assertEqual(self.measure.call_count, 1)
        self.assertEqual(len(q.state['type_trials']), 1)
        key = next(replay._pending(q))[0][-1]
        second.flush([q], self.image)
        self.assertFalse(second.deferred)
        self.assertIn(key, q.state['type_trials'])
        self.assertEqual(self.measure.call_count, 2)
        self.assertEqual(self.measure.call_args.args[4], self.plan['remainder'])
        self.assertFalse(list(replay._pending(q)))
        self.reserve.assert_not_called()

    def test_deadline_cannot_be_renewed_by_another_sibling(self):
        q = self.file_queue()
        self.edit(q, replay.Replays(1, self.view), 3)
        self.view.attribution_pass += 1
        self.edit(q, replay.Replays(1, self.view), 4)
        self.view.attribution_pass += 1
        replay.Replays(1, self.view).run([q], self.image)
        self.assertEqual(self.measure.call_count, 2)
        self.assertFalse(list(replay._pending(q)))

    def test_new_header_is_immediate_even_after_a_sibling_edit(self):
        q = self.file_queue()
        current = replay.Replays(1, self.view)
        self.edit(q, current, 3)
        self.assertTrue(current.deferred)
        self.edit(q, current, 4, header=True)
        self.assertFalse(current.deferred)
        self.assertEqual(self.measure.call_count, 2)

    def test_declaration_change_is_immediate(self):
        q = self.file_queue()
        self.edit(q, replay.Replays(1, self.view), 3, declaration=True)
        self.assertEqual(self.measure.call_count, 2)

    def test_close_replay_is_immediate(self):
        q = self.file_queue(measured=90)
        self.edit(q, replay.Replays(1, self.view), 3)
        self.assertEqual(self.measure.call_count, 2)

    def test_new_candidate_skips_hold(self):
        q = self.file_queue()
        self.candidate.body = b'{ return 3; }'
        self.candidate.evidence['candidate'] = sha(self.candidate.body)
        self.edit(q, replay.Replays(1, self.view), 3)
        self.assertEqual(self.measure.call_count, 2)

    def test_budget_and_restart_do_not_consume_deferred_work(self):
        q = self.file_queue()
        current = replay.Replays(0, self.view)
        self.edit(q, current, 3)
        current.flush([q], self.image)
        self.assertTrue(current.pending)
        self.assertEqual(self.measure.call_count, 1)
        del self.view._sibling_replays
        replay.Replays(1, self.view).run([q], self.image)
        self.assertEqual(self.measure.call_count, 2)

    def test_refill_cannot_reserve_a_worker_before_held_replay(self):
        q = self.file_queue()
        current = self.policy.recompilations = replay.Replays(0, self.view)
        self.edit(q, current, 3)
        q.ready = [dict(self.item, retry='fresh evidence', unresolved=0, calls=0, headers=0)]
        self.assertEqual(auto_schedule.dispatch([q], self.image, 1), (0, None))
        self.assertTrue(current.pending)
        self.reserve.assert_not_called()

    def test_coalesced_replay_must_reproduce_a_win_before_acceptance(self):
        q = self.file_queue()
        current = replay.Replays(1, self.view)
        self.edit(q, current, 3)
        original = (self.folder/'current'/self.source).read_bytes()
        self.unit.body = lambda body: original.replace(b'{ return 1; }', body)
        self.measure.return_value['3:2'].update(state='exact', percentage=100)
        current.flush([q], self.image)
        self.assertEqual(self.measure.call_count, 3)
        self.assertEqual(current.summary()['accepted'], 1)
        self.assertEqual(self.queue().rows['3:2']['state'], 'exact')
        self.reserve.assert_not_called()
