"""Stall exploration operates on existing file slots and never claims worker jobs."""
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from recon import auto_discover, auto_explore as explore, auto_plan


class Exploration(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(TemporaryDirectory())).resolve()
        self.c = SimpleNamespace(root=root, data=dict(run=dict(random_seed=37)), publication_pilot=False,
                                 attribution_pass=3, save_file_exploration=Mock())
        self.c.file_exploration = self.h = explore.start(self.c)
        self.policy = SimpleNamespace(owners=None, scope={}, mapped={}, partial={}, providers={}, profile={})
        self.keys = ['3:'+str(n) for n in range(1, 15)]
        self.drafts = {k: (dict(units={k: 'src/F'+k.split(':')[1]+'.cpp'}, profile={}, pilot=[],
                                remainder=[dict(symbol='3:70', size=12, address=100)]), {})
                       for k in self.keys}
        self.idle = dict(dispatched=0, accepted=[], production='current')

    def select(self, order, count=3):
        return explore.select(self.c, self.policy, order, self.drafts, count)

    def test_sustained_quiet_and_reproducible_without_replacement(self):
        for _ in range(explore.THRESHOLD):
            self.assertFalse(self.select(self.keys.copy()))
            explore.finish(self.h, self.idle)
        order = self.keys.copy()
        picks = self.select(order)
        self.assertEqual(picks, self.select(self.keys.copy()))
        self.assertNotEqual(order, self.keys)
        self.assertEqual(order[:3], list(picks))
        self.assertEqual(sorted(order), sorted(self.keys))
        self.assertEqual([r['arm'] for r in picks.values()], ['random', 'ranked', 'random'])
        self.assertEqual(picks[order[1]]['ranked_first'], order[1])
        for k, row in picks.items():
            explore.record(self.c, k, row, self.drafts[k][0], None if row['arm'] == 'ranked' else
                           {'3:70': dict(state='exact')})
        self.assertEqual(self.c.save_file_exploration.call_count, 3)
        remaining = order[3:]
        following = self.select(remaining, 1)
        self.assertEqual(following[remaining[0]]['arm'], 'ranked')
        self.assertTrue(picks.keys().isdisjoint(following))
        totals = explore.summary(self.h)
        self.assertEqual(totals['random']['bytes_per_file'], 12)
        self.assertEqual(totals['ranked']['bytes_per_file'], 0)
        self.assertEqual(totals['ranked']['compiled'], 0)
        explore.finish(self.h, dict(self.idle, dispatched=1))
        self.assertFalse(self.select(remaining))
        self.h['quiet'] = 7
        explore.finish(self.h, dict(self.idle, accepted=['3:4']))
        self.assertEqual(self.h['quiet'], 0)
        self.assertEqual(len(self.h['files']), 3)

    def test_reservations_scopes_pauses_and_priority_positions_never_move(self):
        self.h['quiet'] = 5
        self.policy.owners = set()
        self.assertFalse(self.select(self.keys))
        self.policy.owners = None
        self.c.publication_pilot = True
        self.assertFalse(self.select(self.keys))
        self.c.publication_pilot = False
        self.policy.providers['3:2'] = ['waiting']
        self.policy.mapped['3:3'] = {}
        self.policy.partial['3:4'] = {}
        self.policy.scope['3:5'] = 'another'
        self.drafts['3:6'][0]['console_family'] = '3:6'
        self.drafts['3:7'][0]['experiments'] = {'3:7': {}}
        path = auto_plan.folder(auto_discover.owner_view(self.c, '3:8'))
        path.mkdir(parents=True)
        (path/'plan.json').touch()
        self.drafts['3:9'][0]['pilot'] = ['3:8']
        with patch.object(auto_discover, 'RESERVED', {'3:1'}):
            order = self.keys.copy()
            choices = self.select(order, 12)
            self.assertEqual(order[:9], self.keys[:9])
            self.assertEqual(len(choices), 3)
        (path.parent.parent/'pause').touch()
        self.assertFalse(self.select(order))
        self.assertFalse(self.h['files'])

    def test_production_credit_requires_delivered_ranges_and_no_shared_alias(self):
        self.h['files'].update({'3:1': dict(number=4, arm='random'), '3:2': dict(number=2, arm='ranked')})
        event = dict(symbols={'3:55': dict(unit='3:1', address=100, size=6),
                              '3:56': dict(unit='3:2', address=110, size=10)},
                     new_symbols=['3:55', '3:56'], new_intervals=[(104, 115)])
        event['pass'] = 3
        self.assertEqual(explore.production(self.h, [event]), dict(random=0, ranked=5))
        event['pass'] = 4
        self.assertEqual(explore.production(self.h, [event]), dict(random=2, ranked=5))
        event['symbols']['3:56']['address'] = 104
        self.assertIsNone(explore.production(self.h, [event]))
        self.assertIsNone(explore.production(self.h, [dict(event, new_symbols=None)]))
        self.assertIsNone(explore.production(self.h, []))
