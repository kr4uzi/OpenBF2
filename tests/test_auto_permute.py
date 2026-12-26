"""Local edits re-use the normal compiler and replay. No model or original is required."""
from copy import deepcopy
from hashlib import sha256
import threading
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto, auto_permute as permute, auto_schedule, auto_transform as transform, comparison
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest
import test_auto_recompile


def sha(data):
    return sha256(data).hexdigest()


class TransformTests(unittest.TestCase):
    def forms(self, body):
        variants = list(transform.variants(body))
        for variant in variants:
            self.assertEqual(variant.body.count(b'\n'), body.count(b'\n'))
            self.assertEqual(comparison.body_bytes(variant.body), variant.body)
        self.assertEqual(len(set(v.body for v in variants)), len(variants))
        return {v.body for v in variants}

    def test_complete_sites_and_no_comment_or_line_damage(self):
        self.assertIn(b'{ return !!m_ptr[2]; }', self.forms(b'{ return m_ptr[2] != 0; }'))
        self.assertIn(b'{ if (p) return 1; return 0; }', self.forms(b'{ return p ? 1 : 0; }'))
        self.assertIn(b'{ if (x != 0) return 1; }', self.forms(b'{ if (x) return 1; }'))
        self.assertIn(b'{ if (v[0] + v[1] > m) return true; }',
                      self.forms(b'{ if (v[1] + v[0] > m) return true; }'))
        self.assertIn(b'{ for (int i=0;i<32;i++) go(i); }',
                      self.forms(b'{ for (int i=0;i<32;++i) go(i); }'))
        self.assertIn(b'{ x = (int)value; }', self.forms(b'{ x = static_cast<int>(value); }'))
        multiline = b'{\n if (m_x\n != 0) return 1; // keep\n return 0;\n}'
        self.assertTrue(all(b'// keep\n' in b for b in self.forms(multiline)))
        for text in [b'{ BF_ASSERT(m_valid); if (m_x) f(); }', b'{ if (f()) go(); }',
                     b'{ if (x /* keep */ != 0) f(); }', b'{ if (p++) f(); }',
                     b'{ // if (p) f();\n trace("if (p)"); }', b'{ if (0) bad(); }']:
            self.assertFalse(self.forms(text))

    def test_verified_accessor_template_rebinds_only_recipient_tokens(self):
        donor = dict(owner='3:1', changes=[], forms=[], accessor={
            'family': 'set-bool', 'class': 'Foo', 'template': 'v'})
        library = transform.Library([donor])
        item = dict(unit='3:4', prototype='Bar::enable(bool)', symbol='3:6')
        body = b'{ m_active = enabled ? true : false; }'
        data = b'void Bar::enable(bool enabled) /* recon:slot_3_6 */ '+body+b' /* end:slot_3_6 */'
        proposal = transform.transfer(library, item, data, body)
        self.assertEqual(proposal.body, b'{ m_active = enabled; }')
        self.assertIsNone(transform.transfer(library, dict(item, unit='3:1'), data, body))
        self.assertIsNone(transform.transfer(library, item, data.replace(b'bool enabled', b'int enabled'), body))
        other = dict(donor, accessor={**donor['accessor'], 'template': '!!v'})
        self.assertIsNone(transform.transfer(transform.Library([donor, other]), item, data, body))


class SearchTests(unittest.TestCase):
    def setUp(self):
        f = self.fixture = test_auto_recompile.RecompileTests()
        f.setUp()
        self.addCleanup(f.doCleanups)
        self.image = f.image
        self.enterContext(patch.object(permute, 'Measurement', side_effect=lambda image: object()))
        f.candidates.return_value = []
        self.body = b'{ return m_flag != 0; }'
        self.text = b'bool A::getFlag() /* recon:slot_3_2 */ '+self.body+b' /* end:slot_3_2 */\n'
        atomic_bytes(f.folder/'current'/f.source, self.text)
        f.plan['description'] = {'units': {'3:1': dict(bodies={'3:2': 'slot_3_2'})}}
        f.plan['files'] = {f.source: sha(self.text)}
        f.item['prototype'] = 'A::getFlag()'
        f.state['files'][f.source] = sha(self.text)
        for row in f.rows.values():
            row.update(judge_state=row['state'], object_sha256='0'*64, source_sha256=sha(self.text))
            row['dependencies']['/checkout/'+f.source]['sha256'] = sha(self.text)
        f.rows['3:2']['percentage'] = 86
        self.snapshot()
        f.unit.program = f.plan['profile']['program']
        f.unit.body = lambda body=None: self.body if body is None else self.text.replace(self.body, body)
        f.measure.return_value = deepcopy(f.rows)
        f.policy.mapped = {}

    def snapshot(self):
        f = self.fixture
        base = dict(plan=digest(f.plan), results=f.rows)
        f.state.update(baseline=digest(base), snapshot=digest(base))
        atomic_json(f.folder/'plan.json', f.plan)
        atomic_json(f.folder/'baseline.json', base)
        atomic_json(f.folder/'checks'/(digest(base)+'.json'), base)
        f.save()

    def queue(self):
        f = self.fixture
        f.policy.scope = None
        q = f.queue()
        f.policy.scope = dict(f.plan['units'])
        return q

    def test_deterministic_search_exhausts_before_retry_and_keeps_stronger_body(self):
        f = self.fixture
        f.measure.return_value['3:2'].update(percentage=96, object_sha256='4'*64)
        trials = []
        for _ in range(5):
            trials += permute.run([self.queue()], self.image, 2)
        self.assertEqual(len(trials), 3)
        self.assertEqual(len({t['candidate'] for t in trials}), 3)
        self.assertTrue(all(t['status'] == 'rejected' for t in trials))
        self.assertEqual(f.measure.call_count, 3)
        self.assertEqual((f.folder/'current'/f.source).read_bytes(), self.text)
        q = self.queue()
        self.assertEqual(f.history, digest([q.state[k] for k in ('finished', 'retried')]))
        permute.seed(f.unit, q.state)
        self.assertIn(sha(f.unit.prior_body[1]), {t['candidate'] for t in trials})
        f.reserve.assert_not_called()
        f.rows['3:2']['object_sha256'] = '7'*64
        self.snapshot()
        self.assertEqual(len(permute.run([self.queue()], self.image, 1)), 1)

    def test_fresh_replay_required_before_any_source_change_and_rule_learning(self):
        f = self.fixture
        after = f.measure.return_value
        after['3:2'].update(state='exact', judge_state='exact', percentage=100,
                            facts=['a', 'binding 3:2', 'checks function 3:2'])
        q = self.queue()
        _, offers = permute.candidates([q])
        edit = f.unit.body(offers[0][1].rewrite.body)
        for row in after.values():
            row['source_sha256'] = sha(edit)
            row['dependencies']['/checkout/'+f.source]['sha256'] = sha(edit)
        atomic_bytes(f.folder/'baseline'/f.source, self.text)
        trial, = permute.run([q], self.image, 1)
        self.assertEqual(trial['status'], 'accepted')
        self.assertIn('measurement', f.measure.call_args_list[0].kwargs)
        self.assertNotIn('measurement', f.measure.call_args_list[1].kwargs)
        self.assertEqual((f.folder/'current'/f.source).read_bytes(), edit)
        self.assertFalse(permute.run([q], self.image, 1))
        registry = auto.read(f.view.root/'state/auto-transformations.json')
        self.assertEqual(registry['examples'][0]['changes'], [trial['type']])
        lib = transform.Library(registry['examples'])
        self.assertEqual(lib.rank('3:77', offers[0][1].rewrite)[0], 1)
        self.assertEqual(lib.rank('3:1', offers[0][1].rewrite)[0], 0)

    def test_no_spend_or_regression_on_pause_invalid_inputs_or_compile_failures(self):
        f = self.fixture
        q = self.queue()
        (f.folder/'pause').touch()
        self.assertFalse(permute.run([q], self.image, 2))
        (f.folder/'pause').unlink()
        q.policy.covered = {'3:2': '3:1'}
        self.assertFalse(permute.run([q], self.image, 2))
        q.policy.covered.clear()
        q.state['foreign'] = True
        with self.assertRaisesRegex(ReconError, 'checkpoint'):
            permute.run([q], self.image, 2)
        f.measure.assert_not_called()
        f.measure.side_effect = ReconError('compiler unavailable')
        with self.assertRaisesRegex(ReconError, 'unavailable'):
            permute.run([self.queue()], self.image, 2)
        self.assertNotIn('type_trials', self.queue().state)
        f.measure.side_effect = None
        f.measure.return_value['3:2'].update(state='exact', percentage=100)
        f.measure.return_value['3:3']['state'] = 'different'
        trial, = permute.run([self.queue()], self.image, 1)
        self.assertEqual(trial['status'], 'rejected')
        self.assertEqual((f.folder/'current'/f.source).read_bytes(), self.text)

    def test_parallel_compilation_is_disjoint_and_analysis_is_private(self):
        first = self.queue()
        second = object.__new__(auto_schedule.Queue)
        second.root, second.view = first.root/'other', first.view
        second.interrupted, second.replay = False, []
        second.plan = dict(first.plan, units={'3:4': 'src/B.cpp'})
        second.rows, second.policy = {'3:7': {}}, first.policy
        second.refresh = lambda: None
        first.view.compile_workers = 2
        order = [(0, None, first), (1, None, first), (2, None, second)]
        self.assertEqual(permute._wave(order, 2), ([order[0], order[2]], [order[1]]))
        barrier = threading.Barrier(2)
        seen = []

        def trial(q, image, proposal, analysis, library):
            seen.append(analysis)
            barrier.wait(timeout=3)
            return dict(status='accepted', symbol='example', type='fixture')

        with (patch.object(permute, 'candidates', return_value=(transform.Library([]), order)),
              patch.object(permute, '_check', side_effect=trial)):
            self.assertEqual(len(permute.run([first, second], self.image, 3)), 2)
        self.assertIsNot(seen[0], seen[1])

    def test_measured_saved_variant_is_tried_before_weaker_current_expression(self):
        f = self.fixture
        f.candidate.report = dict(state='different')
        f.candidate.dependencies = f.state['files']
        f.candidate.body = b'{ return m_other != 0; }'
        f.candidate.evidence['candidate'] = sha(f.candidate.body)
        f.candidates.return_value = [f.candidate]
        _, offers = permute.candidates([self.queue()])
        self.assertIn(b'm_other', offers[0][1].rewrite.body)
        f.candidate.dependencies = {f.source: 'changed'}
        _, offers = permute.candidates([self.queue()])
        self.assertNotIn(b'm_other', offers[0][1].rewrite.body)
