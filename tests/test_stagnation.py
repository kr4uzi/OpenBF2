"""Offline single-function attempts, including saved answers and old escalations."""
import json
from unittest.mock import patch

from recon import comparison, journal, loop, usage
from recon.util import atomic_json, digest
from test_http_chat import Response, completion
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

    def automatic(self):
        with journal.run_lock(self.root):
            unit = comparison.Unit(self.config, self.task, pilot=True)
            return loop._solve(self.config, self.task, unit, True, False, None, queue='test')

    def answers(self, *values):
        self.sender.responses = [answer('{ return first('+str(x)+'); }') for x in values]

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
