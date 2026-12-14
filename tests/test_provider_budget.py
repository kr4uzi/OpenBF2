"""Local HTTP allowance policies with synthetic, injected responses only."""
import time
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
