"""Offline function prompt attribution and recovery without additional model calls."""
from hashlib import sha256
import json
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_experiment as experiment, auto_schedule, chat, comparison, http_chat, journal, loop, packets
from recon.config import ReconError
from test_http_chat import Response, completion
from test_loop import LoopFixture, answer


class Allocation(unittest.TestCase):
    def test_equal_ranges_and_repeatable_symbol_buckets(self):
        seen = {}
        for n in range(1500):
            record = experiment.assignment('a'*64, f'3:{n}', 10)
            self.assertEqual(record, experiment.assignment('a'*64, f'3:{n}', 10))
            seen[record['bucket']] = record['arm']
        self.assertEqual(list(map(seen.get, range(100))), ['treatment']*10+['control']*10+['ordinary']*80)
        for value in (True, -1, 51):
            with self.assertRaises(ReconError):
                experiment.assignment('a'*64, '3:1', value)

    def test_evidence_tracks_only_supplied_sections(self):
        hidden = '## Reference\n'+packets.fenced('## Unverified decompiler observations\n## Listing', 'cpp')
        dropped = '## Unverified decompiler observations\nOmitted due to the packet byte limit.\n'
        text = hidden+dropped+'## Declarations\n'+packets.fenced('// Partial header hints for Example', 'cpp')
        self.assertEqual(experiment.evidence(text),
                         dict(assembly=False, reference=True, ghidra=False, types=True, headers=True))
        supplied = '## Unverified decompiler observations\nObservation\n'+packets.fenced('return 0;', 'c')
        self.assertTrue(experiment.evidence(text+supplied)['ghidra'])

    def test_measure_graph_counts_without_treating_saved_jobs_or_retries(self):
        q = SimpleNamespace(view=SimpleNamespace(), interrupted=False, replay=[], retries={'3:1': 'changed'},
                            state=dict(finished={}), dispatched=0, deferred={},
                            plan=dict(profile=dict(program=experiment.PROGRAM)))
        graph = dict(callees=3, indirect=1, unresolved=1, truncated=False)
        q.policy = SimpleNamespace(graph={'3:1':graph, '3:2':graph}, direct={'3:1':set(), '3:2':{'3:8'}},
                                   owners=None, covered={'3:8':'3:4'})
        group = ('batch', [dict(symbol=sid) for sid in ('3:1', '3:2', '3:3')])
        work = (q, {}, group, 1)
        with patch.object(auto_schedule.auto, 'process', return_value={}) as process:
            auto_schedule._process(work, None)
            facts = process.call_args.args[0].automatic_prompt_facts
            self.assertEqual(facts['3:1'], dict(fresh=False, open_dependencies=4, indirect=1))
            self.assertEqual(facts['3:2'], dict(fresh=True, open_dependencies=3, indirect=1))
            self.assertEqual(facts['3:3'], dict(fresh=True, open_dependencies=None, indirect=None))
            q.replay = ['3:2']
            auto_schedule._process(work, None)
            self.assertFalse(process.call_args.args[0].automatic_prompt_facts['3:2']['fresh'])
        self.assertFalse(hasattr(q.view, 'automatic_prompt_facts'))


class Automatic(LoopFixture):
    def setUp(self):
        super().setUp()
        self.enterContext(patch.object(experiment, 'PROGRAM', 'test'))
        self.config.publication_pilot = False
        self.config.data['run']['prompt_experiment_percent'] = 10
        self.config.data['models']['direct']['effort'] = 'low'
        self.config.automatic_prompt_facts = {
            self.task['symbol']: dict(fresh=True, open_dependencies=3, indirect=1)}

    def automatic(self):
        with journal.run_lock(self.root):
            unit = comparison.Unit(self.config, self.task, pilot=True)
            unit.automatic_worker = True
            return loop._solve(self.config, self.task, unit, True, False, None, queue='automatic')

    def manifest(self):
        path, = (self.root/'state/manifests').glob('*.json')
        return json.loads(path.read_bytes())

    def test_treatment_is_frozen_before_send_and_stable_across_retry_and_recovery(self):
        self.sender.responses = [answer('{ return first(8); }'), answer('{ return first(7); }')]
        real = http_chat.send
        observed = []

        def send(*args, **kwargs):
            saved = self.manifest()
            record = saved['runs'][saved['chat_pending']['run']]
            self.assertEqual(record['status'], 'running')
            observed.append(record['prompt'])
            return real(*args, **kwargs)

        with patch.object(http_chat, 'send', side_effect=send):
            with patch.object(loop.Comparison, 'evaluate', side_effect=SystemExit), self.assertRaises(SystemExit):
                self.automatic()
            self.assertEqual(len(self.sender.calls), 1)
            self.config.data['run']['prompt_experiment_percent'] = 0
            self.config.automatic_prompt_facts.clear()
            self.assertEqual(self.automatic()['status'], 'exact')
            self.assertEqual(self.automatic()['status'], 'exact')
        self.assertEqual(len(self.sender.calls), 2)
        self.assertEqual(observed, [r['prompt'] for r in self.manifest()['runs']])
        for info, (sent, _) in zip(observed, self.sender.calls):
            body = json.loads(sent.data)
            text = ''.join(v['content'] for v in body['messages'])
            self.assertIn(experiment.TREATMENT, text)
            self.assertEqual(info['prompt_sha256'], sha256(text.encode()).hexdigest())
            self.assertEqual(info['effort'], body['reasoning_effort'])
            self.assertEqual((info['experiment'], info['arm'], info['percent']),
                             ('assembly-diff-v1', 'treatment', 10))
            self.assertEqual((info['open_dependencies'], info['indirect'], info['size']), (3, 1, 11))
            self.assertTrue(info['evidence']['assembly'])
            self.assertTrue(info['evidence']['types'])
            self.assertNotIn(self.secret, json.dumps(info))
            self.assertNotIn('return first', json.dumps(info))
        self.assertEqual(observed[0]['template_sha256'], observed[1]['template_sha256'])
        self.assertNotEqual(observed[0]['prompt_sha256'], observed[1]['prompt_sha256'])

    def test_control_uses_unchanged_rules_and_shared_template(self):
        self.config.data['run']['prompt_experiment_percent'] = 2
        self.sender.responses = [answer('{ return first(7); }')]
        self.automatic()
        manifest = self.manifest()
        control = manifest['runs'][0]['prompt']
        self.assertEqual(control['arm'], 'control')
        orig = chat.fixed_prefix(self.config, manifest)
        record = manifest['task'].pop('prompt_experiment')
        self.assertEqual(orig, chat.fixed_prefix(self.config, manifest))
        self.assertNotIn(experiment.TREATMENT, orig)
        for arm in ('ordinary', 'treatment'):
            other = experiment.observation(dict(record, arm=arm), {}, chat.RULES+chat.AUTO_RULE, '', '')
            self.assertEqual(control['template_sha256'], other['template_sha256'])
            self.assertEqual(control['variant_sha256'] == other['variant_sha256'], arm == 'ordinary')

    def test_ordinary_attempt_still_records_evidence(self):
        self.config.data['run'].pop('prompt_experiment_percent')
        self.sender.responses = [answer('{ return first(7); }')]
        self.automatic()
        info = self.manifest()['runs'][0]['prompt']
        self.assertEqual((info['arm'], info['percent']), ('ordinary', 0))
        self.assertTrue(info['evidence']['assembly'])

    def test_pilot_and_earned_retry_never_get_experimental_text(self):
        unit = SimpleNamespace(profile=self.profile, target=SimpleNamespace(size=11))
        for pilot, fresh in ((True, True), (False, False)):
            self.config.publication_pilot = pilot
            self.config.automatic_prompt_facts[self.task['symbol']]['fresh'] = fresh
            info = experiment.freeze(self.config, unit, self.task['symbol'])
            self.assertEqual((info['percent'], info['arm'], experiment.variant(info)), (0, 'ordinary', ''))

    def test_legacy_recovery_keeps_saved_budget_and_original_prompt(self):
        self.sender.responses = [answer('{ return first(8); }'), answer('{ return first(7); }')]
        with patch.object(experiment, 'PROGRAM', 'other'), patch.object(
                loop.Comparison, 'evaluate', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.automatic()
        self.assertEqual(self.automatic()['status'], 'exact')
        self.assertEqual(len(self.sender.calls), 2)
        self.assertFalse(any('prompt' in r for r in self.manifest()['runs']))
        self.assertNotIn('prompt_experiment', self.manifest()['task'])

    def test_escalation_keeps_the_arm_but_records_each_actual_effort(self):
        for config in (self.config.data, self.config.local):
            config['models']['alternate'] = dict(config['models']['direct'], effort='high')
        self.config.data['tiers']['large']['models'] = ['alternate']
        self.config.data['tiers']['small']['attempts'] = 1
        self.sender.responses = [answer('{ return first(8); }'), answer('{ return first(7); }')]
        self.assertEqual(self.automatic()['status'], 'exact')
        manifests = [json.loads(p.read_bytes()) for p in (self.root/'state/manifests').glob('*.json')]
        prompts = {m['tier']: m['runs'][0]['prompt'] for m in manifests}
        self.assertEqual({tier: info['effort'] for tier, info in prompts.items()},
                         {'small': 'low', 'large': 'high'})
        self.assertEqual({p['arm'] for p in prompts.values()}, {'treatment'})
        self.assertEqual(len({p['template_sha256'] for p in prompts.values()}), 1)
        self.assertEqual(len(self.sender.calls), 2)

    def test_design_header_request_keeps_original_instructions(self):
        self.config.data['tiers']['design'] = dict(models=['direct'], attempts=1, batch=1)
        self.sender.responses = [Response(completion('## F1\n```header\nstruct A;\n```\n')),
                                 answer('{ return first(7); }')]
        self.automatic()
        self.assertEqual(len(self.sender.calls), 2)
        manifests = [json.loads(p.read_bytes()) for p in (self.root/'state/manifests').glob('*.json')]
        design, = [m for m in manifests if m['tier'] == 'design']
        self.assertNotIn('prompt_experiment', design['task'])
        self.assertNotIn('prompt', design['runs'][0])
        sent = json.loads(self.sender.calls[1][0].data)
        self.assertNotIn(experiment.TREATMENT, sent['messages'][0]['content'])

    def test_manual_job_is_unchanged(self):
        self.sender.responses = [answer('{ return first(7); }')]
        self.solve(pilot=True)
        self.assertNotIn('prompt', self.manifest()['runs'][0])
