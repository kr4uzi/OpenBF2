"""The time of a bulk request of an entry which asks a reduced-price service tier.

The view of the bulk stage ends a request over an open connection after REPLY_SECONDS, but a request of such an
entry at the time limit of its entry, and the pause marker and a stopping coordinator end such a request between its
sends. Requests use the injected openers of test_http_chat and a clock which only the test advances. No test waits.
"""
import json
import time
from types import SimpleNamespace
from unittest.mock import patch

from recon import auto_advance, bulk_work, http_chat as h, lifetime, usage, workers as w
import test_bulk_batch
import test_http_tier
from test_http_chat import Opener, Response, completion
from test_http_tier import ANSWER, COST, Clock, busy, served

# A time limit of an entry with the tier, well above REPLY_SECONDS.
LIMIT = 1800
FRACTION = .5


class Requests(test_http_tier.Tier):
    """The entry direct on a capped key whose lost responses count at their hold, asked through the bulk view."""

    def setUp(self):
        super().setUp()
        self.paused = False
        self.enterContext(patch.object(auto_advance, '_paused', lambda config: self.paused))
        self.addCleanup(lifetime.stopping.clear)

    def bulk(self, tier=True):
        c = self.capped(self.fixture(tier=tier), lost=True)
        for models in (c.data['models'], c.local['models']):
            models['direct']['time_limit'] = LIMIT
        c.validate()
        # The supervisor approves the entries of parallel work.
        c.automatic_models = frozenset({'direct'})
        return c, bulk_work._views(c)

    def ask(self, view, *responses, clock=None):
        """(ask() of the small tier, opener, clock): waits advance the clock, nothing waits."""
        sender, clock = Opener(*responses), clock or Clock()
        with patch.object(h, 'make_opener', return_value=sender), patch.object(h.time, 'monotonic', clock.monotonic), \
                patch.object(h, 'wait_before', clock.wait), patch.object(h, 'jitter', return_value=.5):
            result = bulk_work.ask(view, 'small', 'bulk packet')
        return result, sender, clock

    def folders(self):
        return list((self.root/bulk_work.JOBS).glob('bulk-*'))

    def status(self, identity):
        """The status of the record of a request. Its usage row has none."""
        return json.loads((self.root/bulk_work.JOBS/identity/'request.json').read_bytes())['runs'][0]['status']

    def assert_nothing(self, c):
        """No row, no job folder, no unknown charge and no pause: the job waits for a later pass."""
        self.assertEqual((usage.rows(c), self.folders()), ([], []))
        self.assertIsNone(usage.budget_reason(c, 'direct'))
        self.assertNotIn('direct', w.scheduling(c)['pauses'])

    def test_the_view_keeps_the_time_limit_of_an_entry_with_the_tier_and_caps_the_other_http_entries(self):
        http = dict(kind='chat', transport='http')
        models = dict(reduced=dict(http, service_tier='flex', service_tier_price=FRACTION, time_limit=LIMIT),
                      quick=dict(http, service_tier='flex', service_tier_price=FRACTION, time_limit=200),
                      normal=dict(http, time_limit=1200), text=dict(kind='chat', transport='command', time_limit=LIMIT),
                      session=dict(kind='command', time_limit=LIMIT), bare={})
        config = SimpleNamespace(data=dict(models=models))
        view = bulk_work._views(config)
        self.assertEqual({n: m.get('time_limit') for n, m in view.data['models'].items()},
                         dict(reduced=LIMIT, quick=200, normal=bulk_work.REPLY_SECONDS,
                              text=bulk_work.REPLY_SECONDS, session=LIMIT, bare=None))
        # Command entries are as before: a command text entry ends after REPLY_SECONDS, a session keeps its time.
        self.assertEqual(view.data['models']['session'], models['session'])
        self.assertEqual(view.data['models']['text'], dict(models['text'], time_limit=bulk_work.REPLY_SECONDS))
        self.assertEqual(config.data['models']['normal']['time_limit'], 1200)
        # Without the tier the view is the one of before.
        c, view = self.bulk(tier=False)
        self.assertEqual(view.data['models']['direct'],
                         dict(c.data['models']['direct'], time_limit=bulk_work.REPLY_SECONDS))
        c, view = self.bulk()
        self.assertEqual(view.data['models']['direct'], c.data['models']['direct'])

    def test_a_reply_of_the_tier_after_more_than_reply_seconds_is_taken_at_the_price_of_the_tier_which_served(self):
        for count, (tier, cost) in enumerate((('flex', COST*FRACTION), ('default', COST)), 1):
            c, view = self.bulk()
            clock = Clock()

            def late(req):
                clock.now += bulk_work.REPLY_SECONDS+1
                return Response(served(tier, ANSWER))
            with self.subTest(served=tier):
                (answer, reason, identity), sender, _ = self.ask(view, late, clock=clock)
                self.assertEqual((answer, reason), (ANSWER, None))
                self.assertEqual([timeout for _, timeout in sender.calls], [LIMIT])
                rows = usage.rows(c)
                self.assertEqual(len(rows), count)
                row = rows[-1]
                self.assertEqual((row['id'], self.status(identity), row['service_tier'], row['service_tier_served']),
                                 (identity+'/0', 'completed', 'flex', tier))
                self.assertNotIn('cost_basis', row)
                self.assertAlmostEqual(row['cost'], cost)
                self.assertGreater(row['seconds'], bulk_work.REPLY_SECONDS)
                self.assertIsNone(usage.budget_reason(c, 'direct'))

    def test_a_send_after_a_refusal_for_capacity_fits_into_the_limit_of_the_entry(self):
        c, view = self.bulk()
        # After this delay more than half of the time limit of the entry is left, less than half of REPLY_SECONDS.
        delay = 400
        (answer, reason, identity), sender, clock = self.ask(
            view, busy({'retry-after-ms': str(delay*1000)}), Response(served('flex', ANSWER)))
        self.assertEqual((answer, reason), (ANSWER, None))
        self.assertEqual((clock.waits, [timeout for _, timeout in sender.calls]), ([delay], [LIMIT, LIMIT-delay]))
        row, = usage.rows(c)
        self.assertEqual((self.status(identity), row['service_tier_served']), ('completed', 'flex'))
        self.assertAlmostEqual(row['cost'], COST*FRACTION)
        self.assertNotIn('direct', w.scheduling(c)['pauses'])
        # A delay after which less than half of the time limit is left opens no further send.
        c, view = self.bulk()
        self.unpause(c)
        result, sender, clock = self.ask(view, busy({'retry-after-ms': str(int(LIMIT*h.TIER_TIME_SHARE+1)*1000)}),
                                         Response(served('flex', ANSWER)))
        self.assertEqual((result, len(sender.calls), clock.waits), ((None, 'response limited', None), 1, []))

    def test_the_pause_marker_ends_a_request_of_the_tier_between_its_sends_at_no_cost(self):
        c, view = self.bulk()

        def refused(req):
            # The pause marker appears while the first send is open.
            self.paused = True
            return busy({'retry-after-ms': '30000'})
        result, sender, clock = self.ask(view, refused, Response(served('flex', ANSWER)))
        self.assertEqual((result, len(sender.calls)), ((None, 'response budget', None), 1))
        self.assert_nothing(c)
        # A job of the entry which reaches its request after the pause marker sends nothing.
        result, sender, clock = self.ask(view, Response(served('flex', ANSWER)))
        self.assertEqual((result, sender.calls), ((None, bulk_work.STOPPED, None), []))
        self.assert_nothing(c)

    def test_a_stopping_coordinator_ends_a_request_of_the_tier_between_its_sends_and_starts_none(self):
        c, view = self.bulk()

        def refused(req):
            # The signal reaches the main thread only. This request runs in another one.
            lifetime.stopping.set()
            return busy({'retry-after-ms': '30000'})
        result, sender, clock = self.ask(view, refused, Response(served('flex', ANSWER)))
        self.assertEqual((result, len(sender.calls)), ((None, 'response budget', None), 1))
        self.assert_nothing(c)
        result, sender, clock = self.ask(view, Response(served('flex', ANSWER)))
        self.assertEqual((result, sender.calls), ((None, bulk_work.STOPPED, None), []))
        self.assert_nothing(c)

    def test_a_held_stage_ends_the_wait_before_the_next_send(self):
        c, view = self.bulk()
        self.paused = True
        started = time.monotonic()
        h.wait_before(view, 3)
        self.assertLess(time.monotonic()-started, 1)
        # A hold which comes during the wait ends it at the next look.
        self.paused = False
        looks = []

        def held(config):
            looks.append(1)
            return len(looks) > 2
        started = time.monotonic()
        with patch.object(auto_advance, '_paused', held), patch.object(h, 'HOLD_SECONDS', .01):
            h.wait_before(view, 3)
        self.assertLess(time.monotonic()-started, 1)
        self.assertEqual(len(looks), 3)
        # Other callers have no such hold and wait as before.
        with patch.object(h.time, 'sleep') as sleep:
            h.wait_before(c, 30)
        self.assertEqual([call.args for call in sleep.call_args_list], [(30,)])

    def test_an_entry_without_the_tier_is_asked_as_before(self):
        c, view = self.bulk(tier=False)
        self.paused = True
        clock = Clock()

        def late(req):
            clock.now += bulk_work.REPLY_SECONDS+1
            return Response(completion(ANSWER))
        # The pause marker holds a job before its request, as before. The request ends after REPLY_SECONDS and
        # counts at its hold.
        result, sender, _ = self.ask(view, late, clock=clock)
        self.assertEqual((result[:2], [timeout for _, timeout in sender.calls]),
                         ((None, 'response failed'), [bulk_work.REPLY_SECONDS]))
        row, = usage.rows(c)
        self.assertEqual((self.status(row['id'].removesuffix('/0')), row['cost_basis']),
                         ('failed', 'maximum, delivery unknown'))
        self.assertAlmostEqual(row['cost'], bulk_work._bound(c, 'direct', 'bulk packet'))


class Pass(test_bulk_batch.BatchCase):
    """A bulk pass over open connections of two entries with the tier and its time limit."""

    def setUp(self):
        super().setUp()
        for models in (self.config.data['models'], self.config.local['models']):
            for entry in models.values():
                for key in ('batch', 'batch_price', 'cache', 'headers'):
                    entry.pop(key)
                entry.update(protocol='chat-completions', service_tier='flex', service_tier_price=FRACTION,
                             time_limit=LIMIT)
        self.config.validate()

    def test_a_pass_waits_for_replies_of_the_tier_which_come_after_reply_seconds(self):
        clock = Clock()

        def late(req):
            clock.now += bulk_work.REPLY_SECONDS+1
            return Response(served('flex', test_bulk_batch.EDIT))
        with patch.object(h, 'make_opener', return_value=Opener(*(late for _ in range(4)))), \
                patch.object(h.time, 'monotonic', clock.monotonic), patch.object(h, 'wait_before', clock.wait):
            result = self.advance()
        self.assertEqual((result['status'], result['jobs'], result['accepted']), ('progress', 4, 4))
        rows = usage.rows(self.config)
        self.assertEqual([r['service_tier_served'] for r in rows], ['flex']*4)
        for row in rows:
            self.assertAlmostEqual(row['cost'], COST*FRACTION)
            self.assertNotIn('cost_basis', row)
        self.assertEqual(self.spending()['unknown_cost_requests'], 0)
