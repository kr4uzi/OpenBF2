"""Offline single-function attempts, including saved answers and old escalations."""
import json
from unittest.mock import patch

from recon import auto, chat, comparison, http_chat, journal, loop, usage, workers
from recon.util import atomic_json, digest
from test_http_chat import Response, completion, messages
from test_loop import LoopFixture, answer


class Stagnation(LoopFixture):
    def setUp(self):
        super().setUp()
        tiers = self.config.data['tiers'] = {}
        for tier, bound in [('small', 128), ('medium', 512), ('large', None), ('design', None)]:
            for settings in (self.config.data, self.config.local):
                settings['models'][tier] = dict(settings['models']['direct'])
            tiers[tier] = dict(models=[tier], attempts=3, batch=1)
            if bound:
                tiers[tier]['max_code_bytes'] = bound
        self.config.validate()

    def automatic(self, *, bounded=False):
        with journal.run_lock(self.root):
            unit = comparison.Unit(self.config, self.task, pilot=True)
            if bounded:
                unit.automatic_worker = auto.Candidate.automatic_worker
            return loop._solve(self.config, self.task, unit, True, False, None, queue='test')

    def answers(self, *values):
        self.sender.responses = [answer('{ return first('+str(x)+'); }') for x in values]

    def test_retired_budget_route_keeps_recorded_results_without_a_new_send(self):
        self.config.publication_pilot = False
        self.config.data['run']['near_match_attempts'] = 6
        self.config.data['spending']['daily_limits']['fixture-key'] = 1e-9
        self.answers(9, 7)
        before = self.automatic(bounded=True)
        self.assertEqual(before['status'], 'budget')
        charges = usage.rows(self.config)
        self.config.data['tiers']['large']['models'] = ['medium']
        after = self.automatic(bounded=True)
        self.assertEqual(after['status'], 'parked')
        self.assertEqual(after['best'], before['best'])
        self.assertIn('retired', after['reason'])
        self.assertEqual(self.automatic(bounded=True), after)
        self.assertEqual(usage.rows(self.config), charges)
        self.assertEqual(len(self.sender.calls), 1)

    def test_near_match_keeps_its_large_tier_cap_across_interrupted_comparison(self):
        self.config.publication_pilot = False
        self.config.data['run']['near_match_attempts'] = 5
        self.answers(8, 9, 10, 11, 7)
        with patch.object(loop.Comparison, 'evaluate', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.automatic(bounded=True)
        self.assertEqual(self.config.data['tiers']['large']['attempts'], 3)
        del self.config.data['run']['near_match_attempts']
        result = self.automatic(bounded=True)
        self.assertGreaterEqual(result['baseline_percentage'], 80)
        self.assertEqual(result['status'], 'exact')
        only, = result['runs']
        self.assertEqual((only['tier'], only['attempts']), ('large', 5))
        self.assertEqual(self.automatic(bounded=True), result)
        self.assertEqual(len(self.sender.calls), 5)
        self.assertEqual(self.config.data['tiers']['large']['attempts'], 3)

    def test_near_match_does_not_reassign_a_pilot_or_reopen_a_saved_route(self):
        self.config.publication_pilot = True
        self.config.data['run']['near_match_attempts'] = 6
        self.answers(8, 9, 10, 7)
        with patch.object(loop.Comparison, 'evaluate', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.automatic(bounded=True)
        self.config.publication_pilot = False
        result = self.automatic(bounded=True)
        self.assertEqual([(r['tier'], r['attempts']) for r in result['runs']], [('small', 3), ('medium', 1)])
        self.assertEqual(len(self.sender.calls), 4)

    def test_near_threshold_requires_a_live_body_difference(self):
        for value in (None, 79.999, False, '90', 101):
            self.assertFalse(loop.near_match(dict(state='different', percentage=value)))
        for state in ('exact', 'unverified', 'failed'):
            self.assertFalse(loop.near_match(dict(state=state, percentage=100)))
        self.assertTrue(loop.near_match(dict(state='different', percentage=80)))

    def test_duplicate_and_different_spellings_stop_only_after_second_tier(self):
        # The fixture compiler emits the same object for all non-7 arguments.
        self.answers(8, 8, 9, 10, 10)
        report = self.automatic()
        self.assertEqual(report['status'], 'parked')
        self.assertEqual([r['attempts'] for r in report['runs']], [3, 2])
        self.assertEqual(report['stagnation']['candidates'], 3)
        self.assertEqual(report['stagnation']['tiers'], ['small', 'medium'])
        self.assertEqual(report['best']['candidate'], report['runs'][0]['evidence'][0]['candidate'])
        self.assertEqual(self.automatic(), report)
        self.assertEqual(len(self.sender.calls), 5)
        self.assertEqual(len(usage.rows(self.config)), 5)
        self.assertIn('first(0)', self.source.read_text())

    def test_first_match_after_four_repeats_is_kept(self):
        self.answers(8, 8, 8, 8, 7)
        report = self.automatic()
        self.assertEqual(report['status'], 'exact')
        self.assertNotIn('stagnation', report)
        self.assertEqual(len(self.sender.calls), 5)

    def test_manual_jobs_do_not_park(self):
        self.answers(8, 8, 8, 8, 8, 7)
        self.assertEqual(self.solve(pilot=True)['status'], 'exact')
        self.assertEqual(len(self.sender.calls), 6)

    def heavy(self):
        self.config.publication_pilot = False
        self.config.automatic_dependencies = {self.task['symbol']: 13}

    def test_expensive_identical_objects_park_after_recovering_second_answer(self):
        self.heavy()
        self.answers(8, 9, 7)
        original = loop.Comparison.evaluate

        def interrupt(compare, *args, **kwargs):
            if len(self.sender.calls) == 2:
                raise SystemExit
            return original(compare, *args, **kwargs)

        with patch.object(loop.Comparison, 'evaluate', interrupt), self.assertRaises(SystemExit):
            self.automatic(bounded=True)
        del self.config.automatic_dependencies
        result = self.automatic(bounded=True)
        self.assertEqual(result['status'], 'parked')
        signal = result['stagnation']
        self.assertEqual((signal['attempts'], signal['candidates'], signal['open_dependencies']), (2, 2, 13))
        self.assertEqual(result['best']['candidate'], result['runs'][0]['evidence'][0]['candidate'])
        self.assertEqual(self.automatic(bounded=True), result)
        self.assertEqual(len(self.sender.calls), 2)
        self.assertEqual(len(usage.rows(self.config)), 2)

    def test_expensive_duplicate_body_does_not_escalate_on_tier_boundary(self):
        self.heavy()
        self.answers(8, 8, 7)
        result = self.automatic(bounded=True)
        self.assertEqual(result['stagnation']['candidates'], 1)
        self.assertEqual(len(self.sender.calls), 2)

    def test_expensive_changed_object_keeps_the_match(self):
        self.heavy()
        self.answers(8, 7)
        self.assertEqual(self.automatic(bounded=True)['status'], 'exact')
        self.assertEqual(len(self.sender.calls), 2)

    def test_expensive_hint_never_retrofits_a_saved_session(self):
        self.answers(8, 9, 7)
        with patch.object(loop.Comparison, 'evaluate', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.automatic(bounded=True)
        self.heavy()
        self.assertEqual(self.automatic(bounded=True)['status'], 'exact')
        self.assertEqual(len(self.sender.calls), 3)

    def test_automatic_repeat_escalates_and_recovers_paid_answer_first(self):
        self.answers(8, 8, 7)
        original = loop.Comparison.evaluate

        def interrupt(compare, *args, **kwargs):
            if len(self.sender.calls) == 2:
                raise SystemExit
            return original(compare, *args, **kwargs)

        with patch.object(loop.Comparison, 'evaluate', interrupt), self.assertRaises(SystemExit):
            self.automatic(bounded=True)
        result = self.automatic(bounded=True)
        self.assertEqual(result['status'], 'exact')
        self.assertEqual([r['attempts'] for r in result['runs']], [2, 1])
        self.assertEqual(result['runs'][0]['reason'], chat.REPEATED)
        self.assertEqual(self.automatic(bounded=True), result)
        self.assertEqual(len(self.sender.calls), 3)
        self.assertEqual(len(usage.rows(self.config)), 3)

    def test_repeat_within_two_tiers_parks_only_same_body(self):
        # Different spellings compile to the same object. That alone must
        # not trigger the shorter duplicate-body rule.
        self.answers(8, 9, 8, 8, 8)
        result = self.automatic(bounded=True)
        self.assertEqual(result['reason'], chat.REPEATED)
        self.assertEqual(result['status'], 'parked')
        self.assertEqual([r['attempts'] for r in result['runs']], [3, 2])
        self.assertEqual(result['best']['candidate'], result['runs'][0]['evidence'][0]['candidate'])
        self.assertEqual(self.automatic(bounded=True), result)
        self.assertEqual(len(self.sender.calls), 5)

    def test_truncation_settles_once_preserves_best_and_stops_escalation(self):
        self.answers(8)
        self.sender.responses.append(Response(completion('partial', 'length')))
        original = workers.evaluate

        def interrupt(*args, **kwargs):
            if kwargs.get('missing'):
                raise SystemExit
            return original(*args, **kwargs)

        with patch.object(workers, 'evaluate', interrupt), self.assertRaises(SystemExit):
            self.automatic(bounded=True)
        result = self.automatic(bounded=True)
        self.assertEqual(result['status'], 'parked')
        self.assertEqual(result['reason'], chat.TRUNCATED)
        only, = result['runs']
        self.assertEqual(only['transports'], ['completed', 'truncated'])
        self.assertEqual(only['attempts'], 2)
        self.assertEqual(result['best']['candidate'], only['evidence'][0]['candidate'])
        self.assertEqual(self.automatic(bounded=True), result)
        self.assertEqual(len(self.sender.calls), 2)
        self.assertEqual(len(usage.rows(self.config)), 2)

    def test_automatic_request_and_hold_share_ceiling_without_changing_effort(self):
        settings = self.config.data['models']['small']
        settings.update(max_output_tokens=65536, effort='high')
        self.config.automatic_models = {'small', 'medium'}
        self.answers(8, 8, 7)
        with patch.object(chat, 'request_bound', wraps=usage.request_bound) as bound:
            result = self.automatic(bounded=True)
        self.assertEqual(result['status'], 'exact')
        sent = [json.loads(req.data) for req, _ in self.sender.calls]
        self.assertEqual([r['max_completion_tokens'] for r in sent], [49152, 49152, 1000])
        self.assertEqual([call.args[0]['max_output_tokens'] for call in bound.call_args_list],
                         [49152, 49152, 1000])
        self.assertEqual(sent[0]['reasoning_effort'], 'high')
        self.assertIn(chat.AUTO_RULE, sent[0]['messages'][0]['content'])
        self.assertEqual(settings['max_output_tokens'], 65536)

    def test_design_messages_truncation_keeps_header_request(self):
        version = http_chat.PROTOCOLS['messages']['version']
        self.config.data['models']['design'].update(
            protocol='messages', headers={version: '2000-01-01'}, max_output_tokens=65536, effort='high')
        self.sender.responses = [Response(completion('## F1\n```header\nstruct A;\n```\n')),
                                 Response(messages('partial', 'max_tokens'))]
        result = self.automatic(bounded=True)
        self.assertEqual(result['reason'], chat.TRUNCATED)
        self.assertIn('struct A', result['header_request'])
        sent = json.loads(self.sender.calls[1][0].data)
        self.assertEqual(sent['max_tokens'], 49152)
        self.assertEqual(sent['output_config'], dict(effort='high'))
        self.assertEqual(self.automatic(bounded=True), result)
        self.assertEqual(len(self.sender.calls), 2)

    def test_repetition_cannot_abandon_pending_stronger_tier(self):
        self.answers(8, 8, 8, 8, 7)
        original = loop.Comparison.evaluate

        def interrupt(compare, *args, **kwargs):
            if len(self.sender.calls) == 5:
                raise SystemExit
            return original(compare, *args, **kwargs)

        def repeat(compare, metadata, *, earlier_tier=False):
            return not earlier_tier and len(metadata['results']) == 2

        with (patch.object(loop.Comparison, 'repeated', repeat),
              patch.object(loop.Comparison, 'evaluate', interrupt), self.assertRaises(SystemExit)):
            self.automatic(bounded=True)
        result = self.automatic(bounded=True)
        self.assertEqual(result['status'], 'exact')
        self.assertEqual([r['attempts'] for r in result['runs']], [2, 2, 1])
        self.assertEqual(self.automatic(bounded=True), result)
        self.assertEqual(len(self.sender.calls), 5)
        self.assertEqual(len(usage.rows(self.config)), 5)

    def test_legacy_session_keeps_original_behavior_on_resume_and_escalation(self):
        for tier in ('small', 'medium'):
            self.config.data['models'][tier]['max_output_tokens'] = 65536
        self.answers(8, 8, 8, 7)
        with patch.object(loop.Comparison, 'evaluate', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.automatic()
        result = self.automatic(bounded=True)
        self.assertEqual(result['status'], 'exact')
        self.assertEqual([r['attempts'] for r in result['runs']], [3, 1])
        sent = [json.loads(req.data) for req, _ in self.sender.calls]
        self.assertEqual([r['max_completion_tokens'] for r in sent], [65536]*4)
        self.assertTrue(all(chat.AUTO_RULE not in r['messages'][0]['content'] for r in sent))

    def test_interrupted_paid_fifth_answer_is_recovered_before_decision(self):
        self.answers(8, 8, 8, 8, 8)
        original = loop.Comparison.evaluate

        def interrupt(compare, *args, **kwargs):
            if len(self.sender.calls) == 5:
                raise SystemExit
            return original(compare, *args, **kwargs)

        with patch.object(loop.Comparison, 'evaluate', interrupt), self.assertRaises(SystemExit):
            self.automatic()
        self.assertEqual(self.automatic()['stagnation']['attempts'], 5)
        self.assertEqual(len(self.sender.calls), 5)
        self.assertEqual(len(usage.rows(self.config)), 5)

    def test_preexisting_later_job_including_pending_answer_is_replayed(self):
        self.answers(8, 8, 8, 8, 8, 8, 7)
        original = loop.Comparison.evaluate

        def interrupt(compare, *args, **kwargs):
            if len(self.sender.calls) == 7:
                raise SystemExit
            return original(compare, *args, **kwargs)

        with (patch.object(loop.Comparison, 'stagnation', return_value=None),
              patch.object(loop.Comparison, 'evaluate', interrupt), self.assertRaises(SystemExit)):
            self.automatic()
        result = self.automatic()
        self.assertEqual(result['status'], 'exact')
        self.assertEqual(self.automatic(), result)
        self.assertEqual(len(self.sender.calls), 7)

    def test_header_and_truncation_do_not_count_as_no_progress(self):
        self.answers(8, 8, 8)
        self.sender.responses.extend([Response(completion('ignored', 'length')),
                                      Response(completion('## F1\n```header\nstruct A;\n```\n')),
                                      answer('{ return first(7); }')])
        report = self.automatic()
        self.assertEqual(report['status'], 'exact')
        self.assertEqual([r['tier'] for r in report['runs']], ['small', 'medium', 'large', 'design'])
        self.assertIn('struct A', report['header_request'])

    def test_same_percentage_alone_cannot_stop_a_job(self):
        self.answers(8, 8, 9, 10, 10)
        self.automatic()
        jobs = {d['tier']: d for p in (self.root/'state/manifests').glob('*.json')
                if (d := json.loads(p.read_bytes()))}
        metadata = jobs['medium']
        compare = object.__new__(loop.Comparison)
        compare.context = metadata['task']['context']
        compare.unit = comparison.Unit(self.config, self.task, pilot=True)
        compare.base = self.root/'state/comparisons'/compare.context
        compare.prior_attempts = loop._attempts(jobs['small'])
        self.assertIsNotNone(compare.stagnation(metadata))
        _, ev = compare.prior_attempts[-1]
        path = compare.base/ev['candidate']/'comparison.json'
        old = json.loads(path.read_bytes())
        for change in [dict(object_sha256='1'*64), dict(facts=[]), dict(diagnostics='another byte differs'),
                       dict(regressions=['lost verified data']), dict(state='exact')]:
            row = dict(old, **change)
            atomic_json(path, row)
            ev['report'] = digest(row)
            self.assertIsNone(compare.stagnation(metadata), change)
        atomic_json(path, old)
        self.assertIsNone(compare.stagnation(metadata))  # evidence no longer binds to the report
        ev['report'] = digest(old)
        ev['context'] = 'old'
        self.assertIsNone(compare.stagnation(metadata))
