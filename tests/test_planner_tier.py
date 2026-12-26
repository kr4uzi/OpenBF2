"""The measured yield weighs an entry with a reduced-price service tier at the price of that tier."""
from pathlib import Path
from types import SimpleNamespace
import unittest

from recon import bulk_work, bulk_yield


def requests(route, count=50):
    return [dict(id='bulk-'+route+str(n), tier='small', step='text', route=route, input=1000, output=100)
            for n in range(count)]


class Tier(unittest.TestCase):
    MODELS = dict(normal=dict(kind='chat', key='k', protocol='chat-completions', price_input=2., price_output=8.),
                  tiered=dict(kind='chat', key='k', protocol='chat-completions', price_input=2., price_output=8.,
                              service_tier='flex', service_tier_price=.5),
                  priced=dict(kind='chat', key='k', protocol='chat-completions', price_input=2., price_output=8.,
                              service_tier_price=.5),
                  batched=dict(kind='chat', key='k', protocol='messages', price_input=2., price_output=8.,
                               batch=True, batch_price=.25))

    def test_an_entry_which_asks_the_tier_weighs_at_its_price(self):
        config = SimpleNamespace(root=Path('/absent'), data=dict(models=self.MODELS, tiers={}))
        self.assertEqual(bulk_work.weights(config), dict(normal=(2., 8.), tiered=(1., 4.), priced=(2., 8.),
                                                         batched=(.5, 2.)))

    def test_the_same_tokens_of_the_tier_cost_half_as_much(self):
        config = SimpleNamespace(root=Path('/absent'), data=dict(models=self.MODELS, tiers={}))
        weights = bulk_work.weights(config)
        model = bulk_yield.Model(requests=requests('normal')+requests('tiered'))
        normal, tiered = (model.expected_cost('small', 'text', route, weights) for route in ('normal', 'tiered'))
        self.assertAlmostEqual(normal, 1000*2.+100*8.)
        self.assertAlmostEqual(tiered, normal/2)


if __name__ == '__main__':
    unittest.main()
