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
