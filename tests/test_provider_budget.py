"""Local HTTP allowance policies with synthetic, injected responses only."""
import time
from datetime import datetime
from unittest.mock import patch
from urllib.error import URLError

from recon import chat, http_chat, usage, workers
from recon.config import Config, ReconError
from support import RootCase
import test_http_chat
from test_http_chat import Opener, Response, completion


class ProviderBudgetTests(RootCase):
    def managed(self):
        (self.root/'recon.local.toml').write_text(
            '[spending]\nprovider_managed = ["fixture-key"]\n[spending.daily_limits]\ndisabled = 0\n')
        return test_http_chat.HttpTests.fixture(self)

    def test_local_only_even_if_overridden(self):
        self.configure('[spending]\nprovider_managed = ["committed"]')
        with self.assertRaisesRegex(ReconError, 'only in recon.local.toml'):
            self.managed()

    def test_cumulative_allowance_requires_local_date_and_positive_cap(self):
        overlay = self.root/'recon.local.toml'
        policy = '[spending.daily_limits]\noff=0\npaid=1\n[spending.cumulative_since]\n'
        for line in ('off="2000-01-01"', 'absent="2000-01-01"', 'paid=2000-01-01',
                     'paid="2000-02-31"', 'paid="20000101"', 'paid="9999-12-31"'):
            overlay.write_text(policy+line)
            with self.subTest(line=line), self.assertRaisesRegex(ReconError, 'spending.cumulative_since'):
                Config(self.root)
        overlay.write_text(policy+'paid="2000-01-01"')
        self.configure('[spending.cumulative_since]\npaid="2000-01-01"')
        with self.assertRaisesRegex(ReconError, 'only in recon.local.toml'):
            Config(self.root)

    def test_cumulative_allowance_counts_since_inclusive_and_keeps_other_keys_daily(self):
        (self.root/'recon.local.toml').write_text(
            '[spending.daily_limits]\nfixture-key=1\nother=1\n'
            '[spending.cumulative_since]\nfixture-key="2000-01-02"\n')
        config = test_http_chat.HttpTests.fixture(self)
        ledger = [dict(id=str(n), key_name=key, day=day, cost=cost) for n, (key, day, cost) in enumerate((
            ('fixture-key', '2000-01-01', None), ('fixture-key', '2000-01-02', .75),
            ('fixture-key', '2000-01-03', .25), ('other', '2000-01-02', 1), ('other', '2000-01-03', .5)))]
        midnight = datetime.fromisoformat('2000-01-03T00:00:00Z').timestamp()
        with patch.object(usage.time, 'time', return_value=midnight), patch.object(usage, 'rows', return_value=ledger):
            report = usage.spending(config)['keys']
            self.assertEqual(report['fixture-key']['since'], '2000-01-02')
            self.assertEqual(report['fixture-key']['cost'], 1)
            self.assertEqual(report['fixture-key']['unknown_cost_requests'], 0)
            self.assertEqual(report['other']['cost'], .5)
            reason = usage.budget_reason(config, 'direct')
            self.assertIn('limit', reason)
            self.assertNotIn('next day', reason)
            ledger[1]['cost'] = None
            self.assertIn('unknown', usage.budget_reason(config, 'direct'))

    def test_cutoff_is_shared_across_routes_and_does_not_reset_at_midnight(self):
        stamp = '2026-04-05T00:00:00+02:00'
        stop = datetime.fromisoformat(stamp).timestamp()
        for policy in ('[spending.daily_limits]\nfixture-key=4', '[spending]\nprovider_managed=["fixture-key"]'):
            (self.root/'recon.local.toml').write_text(
                f'{policy}\n[spending.stop_at]\nfixture-key="{stamp}"\n')
            c = test_http_chat.HttpTests.fixture(self)
            c.data['models']['other'] = dict(c.data['models']['direct'])
            sender = Opener(Response(completion()))
            with patch.object(usage.time, 'time', return_value=stop-1):
                self.assertIsNone(usage.budget_reason(c, 'direct'))
            for when in (stop, stop+86400):
                with patch.object(usage.time, 'time', return_value=when):
                    self.assertIn('cutoff', usage.budget_reason(c, 'other'))
                    self.assertEqual(http_chat.check(c, 'direct', opener=sender)['status'], 'budget')
            self.assertFalse(sender.calls)

    def test_cutoff_requires_a_local_known_key_and_explicit_time_zone(self):
        for limit in ('off = "2026-01-01"', 'off = "invalid"', 'off = 1', 'other = "2026-01-01T00:00:00Z"'):
            (self.root/'recon.local.toml').write_text('[spending.daily_limits]\noff=0\n[spending.stop_at]\n'+limit)
            with self.assertRaisesRegex(ReconError, 'spending.stop_at'):
                Config(self.root)
        self.configure('[spending.stop_at]\noff="2026-01-01T00:00:00Z"')
        with self.assertRaisesRegex(ReconError, 'only in recon.local.toml'):
            Config(self.root)

    def test_retry_cannot_cross_the_spending_cutoff(self):
        config = self.managed()
        stop = '2026-04-05T00:00:00Z'
        for settings in (config.local, config.data):
            settings['spending']['stop_at'] = {'fixture-key': stop}
        config.validate()
        sender = Opener(Response({}, 503), Response(completion()))
        when = datetime.fromisoformat(stop).timestamp()
        with patch.object(usage.time, 'time', return_value=when-1) as now, \
                patch.object(http_chat.time, 'sleep', side_effect=lambda _: setattr(now, 'return_value', when)):
            result, _ = http_chat.send(config, 'direct', 'rules', 'packet', opener=sender)
        self.assertEqual(result['status'], 'budget')
        self.assertIn('cutoff', result['reason'])
        self.assertEqual(len(sender.calls), 1)

    def test_unique_plain_labels_disjoint_from_all_limits(self):
        for value in ('true', '"one"', '[1]', '["x", "x"]', '[""]', '["some key"]', '["a/b"]',
                      '["off"]', '["capped"]'):
            (self.root/'recon.local.toml').write_text(
                f'[spending]\nprovider_managed = {value}\n[spending.daily_limits]\noff = 0\ncapped = 1\n')
            with self.subTest(value=value), self.assertRaisesRegex(ReconError, 'spending.provider_managed'):
                Config(self.root)

    def test_only_named_key_allowed_and_other_pilot_requirements_remain(self):
        config = self.managed()
        usage.require_budget(config, 'direct')
        for key in ('absent', 'disabled'):
            with patch.dict(config.data['models']['direct'], key=key), self.assertRaisesRegex(ReconError, 'spending'):
                usage.require_budget(config, 'direct')
        with patch.dict(config.local['models']['direct'], price_input=0, price_output=0, price_cached=0), \
                self.assertRaisesRegex(ReconError, 'prices'):
            usage.require_budget(config, 'direct')
        with patch.dict(config.data['models']['direct'], max_output_tokens=None), \
                self.assertRaisesRegex(ReconError, 'max_output_tokens'):
            usage.require_budget(config, 'direct')

    def test_known_costs_accumulate_without_a_local_limit(self):
        config = self.managed()
        sender = Opener(Response(completion()), Response(completion()))
        for settings in (config.local, config.data):
            settings['models']['direct']['price_input'] = 20_000
        config.validate()
        for _ in range(2):
            self.assertEqual(http_chat.check(config, 'direct', opener=sender)['status'], 'completed')
        spent = usage.spending(config)['keys']['fixture-key']
        self.assertEqual(len(sender.calls), 2)
        self.assertTrue(spent['provider_managed'])
        self.assertNotIn('limit', spent)
        self.assertAlmostEqual(spent['cost'], 2*(70*20_000+30*.5+20*6)/1e6)
        self.assertEqual(usage.summary(config)['direct']['tokens'], 240)
        self.assertIsNone(usage.budget_reason(config, 'direct'))

    def test_lost_response_stops_retries_and_other_entries_using_same_key(self):
        config = self.managed()
        sender = Opener(URLError('offline'), Response(completion()))
        with patch.object(http_chat.time, 'sleep') as sleep:
            failed = http_chat.check(config, 'direct', opener=sender)
        sleep.assert_not_called()
        self.assertTrue(failed['delivery_uncertain'])
        self.assertTrue(usage.rows(config)[0]['delivery_uncertain'])
        for settings in (config.local, config.data):
            settings['models']['other'] = dict(settings['models']['direct'])
        self.assertEqual(http_chat.check(config, 'other', opener=sender)['status'], 'budget')
        self.assertEqual(len(sender.calls), 1)
        with patch.object(usage.time, 'time', return_value=time.time()+86400):
            self.assertIsNone(usage.budget_reason(config, 'other'))

    def test_missing_usage_blocks_another_pilot_request(self):
        config = self.managed()
        folder = workers.create_job(config, 'small', ['f'], trial=True, task='fixture', packet_text='offline')
        answer = '## F1\n```cpp\n{ return 0; }\n```\n'
        sender = Opener(Response(completion(answer, counts=False)), Response(completion()))
        with patch.object(http_chat, 'make_opener', return_value=sender):
            result = chat.run_chat(config, 'small', 'direct', folder,
                                   lambda *a: dict(state='different', percentage=50, diagnostics='fixture'))
        self.assertEqual((result['status'], len(sender.calls)), ('budget', 1))
        self.assertIn('unknown', result['reason'])
        self.assertEqual(usage.spending(config)['keys']['fixture-key']['unknown_cost_requests'], 1)
