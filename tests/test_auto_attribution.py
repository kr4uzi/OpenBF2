"""Production attribution must distinguish worker wins, publication and spending."""
from hashlib import sha256
import json
import unittest
from unittest.mock import patch

import test_auto_efficiency
from recon import auto_attribution as ledger, auto_attribution_report as stats, auto_supervise
from recon.config import Config, ReconError
from recon.util import atomic_bytes, atomic_json, digest
from support import RootCase


class Ledger(unittest.TestCase):
    claim = test_auto_efficiency.Efficiency.claim
    snapshot = test_auto_efficiency.Efficiency.snapshot

    def setUp(self):
        test_auto_efficiency.Efficiency.setUp(self)
        self.body = b'{ return 1; }\n'
        self.candidate = sha256(self.body).hexdigest()
        self.path = self.state/'comparisons'/self.sha/self.candidate
        atomic_bytes(self.path/'body', self.body)
        checked = dict(state='exact')
        atomic_json(self.path/'comparison.json', checked)
        self.best = dict(candidate=self.candidate, context=self.sha, report=digest(checked), state='exact')
        self.job = self.claim(self.parent, [dict(cost=5, started=101, tokens=17, model_value='fixture')],
                              outcome='exact', evidence=[self.best])
        self.run['finished'][self.sid].update(best=self.best, retained='worker')
        self.snapshot()
        self.state_data = auto_supervise._read(self.config.root/auto_supervise.RECORD)
        self.state_data['attribution'] = dict(run='a'*32, started=100, stopped=3700)

    def test_exact_body_uses_the_durable_checked_comparison(self):
        row, = ledger._rows(self.config, self.state_data)
        self.assertEqual(row['method'], 'worker')
        self.assertEqual(row['body_sha256'], sha256(self.body.strip()).hexdigest())
        self.assertNotIn('private-', json.dumps(row))
        atomic_bytes(self.path/'body', b'{ return 0; }')
        self.assertIsNone(ledger._rows(self.config, self.state_data)[0]['body_sha256'])
        atomic_bytes(self.path/'body', self.body)
        atomic_json(self.path/'comparison.json', dict(state='different'))
        self.assertEqual(ledger._rows(self.config, self.state_data)[0]['method'], 'unclassified')

    def test_settled_ledger_survives_queue_retirement_and_rejects_drift(self):
        ledger.checkpoint(self.config, self.state_data)
        before = ledger.report(self.config, state=self.state_data, symbols=[self.sid])
        self.assertEqual(before['claims'][0]['method'], 'worker')
        self.job.unlink()
        ledger.checkpoint(self.config, self.state_data)
        self.assertEqual(before, ledger.report(self.config, state=self.state_data, symbols=[self.sid]))
        path, = (self.state/'auto-attribution').glob('runs/*/claims/*.json')
        content = json.loads(path.read_bytes())
        content['row']['status'] = 'parked'
        atomic_json(path, content)
        self.assertEqual(ledger.report(self.config, state=self.state_data, compact=True)['status'], 'unavailable')
        with self.assertRaises(ReconError):
            ledger.report(self.config, state=self.state_data)

    def test_pending_is_never_frozen_or_assigned_zero_cost(self):
        self.run['finished'].clear()
        self.snapshot()
        job = json.loads(self.job.read_bytes())
        job['runs'][0]['status'] = 'running'
        atomic_json(self.job, job)
        ledger.checkpoint(self.config, self.state_data)
        self.assertFalse(list((self.state/'auto-attribution').glob('runs/*/claims/*.json')))
        report = ledger.report(self.config, state=self.state_data)
        self.assertEqual(report['window']['pending_requests'], 1)
        self.assertIsNone(report['window']['cost_usd'])
        self.assertIsNone(report['window']['new_exact_bytes'])

    def test_observer_error_cannot_repeat_a_publication(self):
        with patch.object(ledger, '_production', side_effect=RuntimeError), patch.object(ledger, 'log') as log:
            ledger.checkpoint(self.config, self.state_data)
            log.assert_called_once()

    def test_linked_ledgers_refused(self):
        (self.state/'auto-attribution').symlink_to(self.queue, target_is_directory=True)
        self.assertRaises(ReconError, ledger._rows, self.config, self.state_data, save=True)
        self.assertFalse((self.queue/'runs').exists())

    def test_old_protected_packets_can_supply_evidence_but_never_an_experiment_arm(self):
        body = b'## Listing\n```asm\nret\n```\n'
        name = 'packet/f/packet.md'
        packet = self.state/'jobs'/self.job.stem/name
        atomic_bytes(packet, body)
        job = json.loads(self.job.read_bytes())
        job['protected'][name] = sha256(body).hexdigest()
        atomic_json(self.job, job)
        result = ledger.report(self.config, state=self.state_data)
        self.assertIn('assembly', result['evidence'])
        self.assertFalse(result['experiment'])
        atomic_bytes(packet, b'changed')
        self.assertIn('unknown', ledger.report(self.config, state=self.state_data)['evidence'])


def worker(arm, sid, exact, *, size=48, cost=2, template='template'):
    prompt = dict(template_sha256=template, experiment='trial', arm=arm, percent=10, effort='medium',
                  evidence=dict(assembly=True), open_dependencies=2, indirect=0)
    request = dict(prompt=prompt, model='fixture', tier='small', http=True, started=101, tokens=10, seconds=4,
                   cost_usd=cost, status='completed', attempt=1, winner=exact)
    return dict(symbol=sid, unit='3:1', claim=sid, size=size, baseline=28, status='exact' if exact else 'parked',
                retry=False, method='worker' if exact else 'unclassified', requests=[request])


class Metrics(unittest.TestCase):
    def setUp(self):
        self.jobs = [worker('control', '3:2', False), worker('treatment', '3:3', True)]
        self.source = dict(claims=['3:3'], symbol='3:3', method='worker', address=100, size=48)
        self.event = dict(baseline=dict(inputs='before', bytes=8, functions=1), inputs='after',
                          new_symbols=['3:3'], new_intervals=[[100, 148]], new_bytes=48,
                          intervals=[[10, 18], [100, 148]], origins=[self.source,
                          dict(claims=[], symbol='3:1', method='reference', address=10, size=8)])
        self.reviews = [dict(http=True, status='completed', cost_usd=2)]

    def report(self):
        state = dict(claims={j['claim']: j['symbol'] for j in self.jobs}, attribution=dict(started=100))
        return stats.summarize(state, self.jobs, [self.event], [self.source], self.reviews, None, False, 3700)

    def test_cost_includes_failed_arm_and_reviews_without_cross_charging_individual_arms(self):
        result = self.report()
        self.assertEqual(result['window']['new_bytes_per_usd'], 8)
        self.assertEqual(result['window']['new_bytes_per_hour'], 48)
        self.assertEqual(result['window']['new_functions_per_hour'], 1)
        self.assertEqual(result['comparisons'][0]['exact_rate_difference'], 1)
        self.assertEqual(result['by_origin'], {'worker': {'functions': 1, 'bytes': 48}})
        groups = {r['arm']: r for r in result['experiment']}
        self.assertEqual(groups['control']['new_verified_bytes'], 0)
        self.assertEqual(groups['treatment']['new_bytes_per_usd'], 24)

    def test_escalation_spend_follows_arm_and_only_winning_model_gets_credit(self):
        case = self.jobs[1]['requests']
        case.insert(0, dict(case[0], winner=False, cost_usd=3, model='first'))
        report = self.report()
        arm, = [a for a in report['experiment'] if a['arm'] == 'treatment']
        self.assertEqual((arm['worker_exact'], arm['first_request_exact'], arm['cost_usd']), (1, 0, 5))
        self.assertEqual({m['model']: m['worker_exact'] for m in report['models']}, {'first': 0, 'fixture': 1})
        self.assertEqual(report['comparisons'], [])

    def test_only_matched_control_and_treatment_have_a_contrast(self):
        self.jobs.append(worker('treatment', '3:4', True, size=1024))
        self.jobs.append(worker('control', '3:5', False, size=1024, template='other'))
        self.jobs.append(worker('ordinary', '3:6', True))
        self.assertEqual(self.report()['comparisons'][0]['matched_per_arm'], 1)
        self.jobs[1]['retry'] = True
        self.assertEqual(self.report()['comparisons'], [])

    def test_alias_overlap_cannot_double_credit_any_worker(self):
        self.event['origins'].append(dict(self.source, symbol='3:4', address=130, size=18,
                                          method='mechanical', claims=[]))
        self.event['new_symbols'].append('3:4')
        result = self.report()
        self.assertEqual(result['by_origin']['worker']['bytes'], 30)
        self.assertEqual(result['by_origin']['unclassified']['bytes'], 18)
        self.assertEqual(result['window']['new_exact_bytes'], 48)
        self.assertEqual(sum(r['new_verified_bytes'] for r in result['prompts']), 30)

    def test_historical_charge_and_unpriced_current_cost(self):
        self.jobs.append(worker('ordinary', '3:9', False, cost=None))
        self.assertIsNone(self.report()['window']['new_bytes_per_usd'])
        self.jobs[-1]['requests'][0]['started'] = 1
        self.assertEqual(self.report()['window']['new_bytes_per_usd'], 8)

    def test_gap_in_evidence_has_no_rate(self):
        self.event['baseline'] = None
        self.assertIsNone(self.report()['window']['new_bytes_per_usd'])
        self.assertIsNone(self.report()['experiment'][0]['new_verified_bytes'])

    def test_first_publication_must_continue_the_recorded_baseline(self):
        first = dict(inputs='before', functions=1, bytes=8, program_sha256='fixture')
        state = dict(claims={'3:2': 1, '3:3': 1}, attribution=dict(started=100, baseline=first))
        self.event.update(program_sha256='fixture')
        def gains():
            return stats.summarize(state, self.jobs, [self.event], [], [], None, True, 400)['window']
        self.assertEqual(gains()['new_exact_bytes'], 48)
        first['inputs'] = 'another production tree'
        self.assertIsNone(gains()['new_exact_bytes'])


class PromptConfiguration(RootCase):
    def test_efficiency_reports_supervisor_state_without_failing_the_command(self):
        for status, reason in (('running', None), ('blocked', 'budget')):
            with self.subTest(status=status):
                auto_supervise._save(self.root/auto_supervise.RECORD, dict(
                    status=status, version=1, claims={}, dispatched=0, published=[], reason=reason))
                report = json.loads(self.cli('auto', 'efficiency', check=True).stdout)
                self.assertEqual((report['status'], report['stopped']), (status, reason))

    def test_allocation_bound_and_cli(self):
        local = self.root/'recon.local.toml'
        for value in ('-1', '51', 'true'):
            local.write_text('[run]\nprompt_experiment_percent='+value)
            with self.assertRaisesRegex(ReconError, 'prompt_experiment_percent'):
                Config(self.root)
        local.write_text('[run]\nprompt_experiment_percent=10')
        result = json.loads(self.cli('auto', 'attribution', '--symbol', '3:1', check=True).stdout)
        self.assertEqual(result, dict(claims=[], mapped=[], publications=[]))
