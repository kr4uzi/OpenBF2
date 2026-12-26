"""Offline instruction retries keep a single bounded job and the original evidence."""
import json
from unittest.mock import patch

from recon import auto_experiment, auto_expression, auto_instruction_feedback as feedback, comparison, journal, loop
from recon.config import ReconError
from recon.util import atomic_json
from test_auto_instruction_feedback import ORIGINAL, SHIFTED
from test_http_chat import Response, completion
from test_loop import LoopFixture, answer


class GuidedLoop(LoopFixture):
    def setUp(self):
        super().setUp()
        self.config.publication_pilot = False
        self.tiers = self.config.data['tiers']
        self.tiers['small']['attempts'] = 5
        self.tiers['design'] = dict(models=['direct'], attempts=1, batch=1)
        self.enterContext(patch.object(auto_experiment, 'PROGRAM', 'test'))
        self.start = self.enterContext(patch.object(feedback, 'start', side_effect=lambda c, row:
            feedback.Guide(self.root, c.unit.unit, 'f', ORIGINAL, c.context)))
        self.dump = self.enterContext(patch.object(feedback.auto_instruction_input, 'instructions', return_value=SHIFTED))
        self.expression = self.enterContext(patch.object(auto_expression, 'propose', return_value=None))
        self.sender.responses = [answer('{ return first(8); }'), answer('{ return first(9); }')]

    def automatic(self, seed=None, *, guided=True):
        with journal.run_lock(self.root):
            unit = comparison.Unit(self.config, self.task, pilot=True)
            unit.automatic_worker = True
            unit.instruction_retry = guided
            if seed:
                unit.prior_body = (dict(prior='previous'), seed)
            return loop._solve(self.config, self.task, unit, True, False, None, queue='automatic')

    def test_seed_and_advice_precede_optional_context_without_changing_the_winner(self):
        with patch.object(comparison.Unit, 'cross_context', return_value='other hints\n', create=True):
            result = self.automatic(b'{ return first(6); }')
        self.assertEqual(result['status'], 'parked')
        self.assertTrue(result['instruction_feedback'])
        self.assertEqual(result['instruction_retry'], dict(
            baseline_percentage=result['baseline_percentage'],
            seed_percentage=result['reference']['evidence']['percentage'],
            alignment=feedback.auto_instruction_score.align(ORIGINAL, SHIFTED).score))
        self.assertGreater(result['instruction_retry']['seed_percentage'], 0)
        self.expression.assert_not_called()
        only, = result['runs']
        self.assertEqual((only['tier'], only['attempts']), ('small', 2))
        self.assertEqual(self.tiers['small']['attempts'], 5)
        self.assertEqual(result['retained'], 'source')
        packet = json.loads(self.sender.calls[0][0].data)['messages'][1]['content']
        labels = ['## Listing', 'first(0)', 'Instruction differences for current body',
                  'first(6)', 'Instruction differences for earlier candidate', 'other hints']
        positions = [packet.index(x) for x in labels]
        self.assertEqual(positions, sorted(positions))
        self.assertEqual(packet.count('Instruction alignment'), 2)
        self.assertEqual(len(self.sender.calls), 2)

    def test_ordinary_parked_job_has_feedback_marker(self):
        self.sender.responses = [Response(completion('## F1\n```header\nstruct A;\n```\n'))]
        self.tiers.pop('design')
        result = self.automatic(guided=False)
        self.assertEqual(result['status'], 'parked')
        self.assertTrue(result['instruction_feedback'])
        self.assertNotIn('instruction_retry', result)

    def test_no_design_escalation_for_header_request(self):
        self.sender.responses = [Response(completion('## F1\n```header\nstruct A;\n```\n'))]
        result = self.automatic()
        self.assertEqual(result['status'], 'parked')
        self.assertIn('struct A;', result['header_request'])
        self.assertEqual(len(self.sender.calls), 1)

    def test_replay_preserves_route_guidance_and_attempts_after_interrupt(self):
        self.config.data['run']['near_match_attempts'] = 6
        self.tiers['large'].update(models=['direct'], attempts=4)
        with patch.object(loop.Comparison, 'evaluate', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.automatic()
        self.start.side_effect = None
        self.start.return_value = None
        self.config.data['run']['near_match_attempts'] = 1
        self.tiers['large']['attempts'] = 1
        self.dump.reset_mock()
        result = self.automatic()
        only, = result['runs']
        self.assertEqual((only['tier'], only['attempts']), ('large', 2))
        self.assertTrue(result['instruction_feedback'])
        self.assertGreater(result['instruction_retry']['alignment'], 0)
        self.assertEqual(self.automatic(), result)
        self.assertEqual(len(self.sender.calls), 2)
        self.dump.assert_not_called()
        self.assertEqual(self.tiers['large']['attempts'], 1)

    def test_skip_non_http_routes_and_respect_lower_tier_limit(self):
        self.tiers['small']['models'] = ['agent']
        self.tiers['large'].update(models=['direct'], attempts=1)
        result = self.automatic()
        only, = result['runs']
        self.assertEqual((only['tier'], only['attempts']), ('large', 1))

    def test_no_request_without_actionable_feedback_space_or_http_tier(self):
        with patch.object(loop, 'preflight') as preflight:
            for rows in [[], ORIGINAL]:
                self.dump.return_value = rows
                self.assertEqual(self.automatic()['status'], 'parked')
            self.dump.return_value = SHIFTED
            with patch.dict(self.config.data['chat'], packet_bytes=10_000):
                self.task['pseudocode'] = 'x'*9900
                self.assertEqual(self.automatic()['status'], 'parked')
            self.task['pseudocode'] = 'call with integer'
            self.tiers['small']['models'] = ['agent']
            self.assertEqual(self.automatic()['status'], 'parked')
            preflight.assert_not_called()
        self.assertEqual(self.sender.calls, [])

    def test_exact_seed_still_requires_a_local_recheck_without_the_guide(self):
        self.start.side_effect = None
        self.start.return_value = None
        self.assertEqual(self.automatic()['status'], 'parked')
        result = self.automatic(b'{ return first(7); }')
        self.assertEqual(result['status'], 'exact')
        self.assertEqual(result['best'], result['reference']['evidence'])
        self.assertEqual(self.sender.calls, [])

    def test_corrupt_attempt_limit_cannot_add_requests(self):
        self.automatic()
        session, = (self.root/'state/loops').glob('?'*64+'.json')
        atomic_json(session, dict(json.loads(session.read_bytes()), instruction_attempts=3))
        with self.assertRaisesRegex(ReconError, 'invalid saved instruction retry'):
            self.automatic()
        self.assertEqual(len(self.sender.calls), 2)
