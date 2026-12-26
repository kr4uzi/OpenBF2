from collections import Counter
import json
import os
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import bulk_yield
from recon.util import digest


def attempt(size=50, percentage=None, state='first', step='text', route='route-a', tier='small', judged=True,
            exact=False, recorded=False, request_input=1000.0, request_output=100.0):
    return dict(size=size, percentage=percentage, recorded=recorded, state=state, step=step, route=route,
                tier=tier, judged=judged, exact=exact, input=request_input, output=request_output)


def request(tier='small', step='text', route='route-a', input=1000.0, output=100.0):
    return dict(tier=tier, step=step, route=route, input=input, output=output)


def shrunk(hits, n, parent, k):
    return (hits+k*parent)/(n+k)


class Chain(unittest.TestCase):
    def test_each_cell_is_shrunk_towards_its_parent(self):
        tries = ([attempt(size=50, exact=n < 5) for n in range(10)]
                 + [attempt(size=100, exact=False) for _ in range(10)])
        model = bulk_yield.Model(tries, k=10)
        root = 5/20
        band = shrunk(5, 10, root, 10)
        both = shrunk(5, 10, band, 10)
        # The route's cell starts from the estimate of its size band and try state times the route's factor.
        second = shrunk(0, 10, band, 10)
        factor = (5+bulk_yield.ROUTE_K)/(10*both+10*shrunk(0, 10, second, 10)+bulk_yield.ROUTE_K)
        self.assertAlmostEqual(model.factor('route-a'), factor)
        routed = shrunk(5, 10, both*factor, 10)
        unknown = shrunk(5, 10, routed, 10)
        # The tries state no percentage, so they lie in the unknown band, below the route.
        self.assertAlmostEqual(model.chance(50, None, 'first', 'text', 'route-a'), unknown)
        self.assertAlmostEqual(model.chance(60, None, 'first', 'text', 'route-a'), unknown)
        # A size band shrinks towards the band below it.
        self.assertAlmostEqual(model.chance(100, None, 'first', 'text', 'route-a'),
                               shrunk(0, 10, shrunk(0, 10, factor*shrunk(0, 10, second, 10), 10), 10))

    def test_an_unmeasured_cell_takes_the_estimate_of_its_parent(self):
        tries = [attempt(size=50, exact=n < 3) for n in range(10)]
        model = bulk_yield.Model(tries, k=5)
        root = 3/10
        band = shrunk(3, 10, root, 5)
        both = shrunk(3, 10, band, 5)
        routed = shrunk(3, 10, both*model.factor('route-a'), 5)
        # A route without tries has the factor 1.
        self.assertEqual(model.factor('route-b'), 1.0)
        # Another percentage band; another step or route; another try state.
        self.assertAlmostEqual(model.chance(50, 50.0, 'first', 'text', 'route-a'), routed)
        self.assertAlmostEqual(model.chance(50, 50.0, 'first', 'informed', 'route-b'), both)
        self.assertAlmostEqual(model.chance(50, None, 'judged', 'text', 'route-a'), band)
        # Size bands without tries take the estimate of the nearest band below them which has tries.
        self.assertAlmostEqual(model.chance(2000, None, 'first', 'text', 'route-a'), band)
        self.assertAlmostEqual(model.chance(5000, 99.0, 'judged', 'session', 'route-z'), band)
        # A function without a size has a band of its own below all tries.
        self.assertAlmostEqual(model.chance(None, None, 'first', 'text', 'route-a'), root)

    def test_a_large_band_with_few_tries_follows_the_band_below_it(self):
        # Bands as the stored history fills them, one try above 3000 bytes.
        layout = (('1-64', 40, 100, 20), ('65-256', 150, 200, 22), ('257-1024', 600, 130, 4),
                  ('1025-3000', 2000, 180, 4), ('3001+', 4000, 1, 0))
        tries = [attempt(size=size, exact=n < hits) for _, size, count, hits in layout for n in range(count)]
        model = bulk_yield.Model(tries, k=10)
        rate = 50/611
        for _, _, count, hits in layout[:3]:
            rate = shrunk(hits, count, rate, 10)
        # Each band shrinks towards the band below it, and the band above 3000 bytes counts in the one below it.
        band = shrunk(4, 181, rate, 10)
        self.assertAlmostEqual(model.chance(2000, None, 'judged', 'text', 'route-a'), band*model.factor('route-a'))
        self.assertNotIn(('3001+',), model.cells)
        for size in (3001, 6000):
            self.assertEqual(model.chance(size, 70.0, 'first', 'text', 'route-a'),
                             model.chance(3000, 70.0, 'first', 'text', 'route-a'))
        self.assertEqual(model.measured(6000, 'first', 'text', 'route-a'), (181, 181))
        self.assertEqual(bulk_yield.size_band(6000), '3001+')

    def test_the_route_counts_for_queries_with_a_percentage(self):
        # Tries as the stored history holds them: no percentage which counts. A route none of whose replies
        # was judged, and which costs less, against one which made a quarter of its functions exact.
        tries = ([attempt(size=100, route='cheap', judged=False) for _ in range(bulk_yield.EXPLORE_TRIES)]
                 + [attempt(size=100, route='good', exact=n < 10) for n in range(40)])
        requests = [request(route='cheap', input=5000, output=500)]*30+[request(route='good', input=8000,
                                                                                 output=800)]*30
        model = bulk_yield.Model(tries, requests, k=10)
        job = [(100, 70.0, 'first'), (80, 55.0, 'first')]
        self.assertGreater(model.chance(100, 70.0, 'first', 'text', 'good'),
                           5*model.chance(100, 70.0, 'first', 'text', 'cheap'))
        self.assertGreater(model.value(job, 'small', 'text', 'good'), model.value(job, 'small', 'text', 'cheap'))
        chosen = Counter(model.choose(f'job-{n}', job, 'small', 'text', ['cheap', 'good']) for n in range(200))
        self.assertEqual(chosen['cheap'], sum(bulk_yield._hashed(f'job-{n}') % 20 == 0 for n in range(200)))

    def test_a_route_which_keeps_failing_is_found_out_from_all_its_cells(self):
        # Two routes as the history holds them, then a new one with a few tries in each of many cells and no
        # exact one. Each of its cells alone is barely measured, all of them together are.
        tries = [attempt(size=size, state=state, route='old', exact=n % 5 == 0)
                 for size in (40, 150, 600) for state in bulk_yield.STATES for n in range(100)]
        tries += [attempt(size=size, state=state, route='new') for size in (40, 150, 600)
                  for state in bulk_yield.STATES for _ in range(8)]
        model = bulk_yield.Model(tries)
        self.assertLess(model.factor('new'), .2)
        self.assertAlmostEqual(model.factor('old'), 1, delta=.1)
        # Also in a cell where it has no try at all.
        for state in bulk_yield.STATES:
            self.assertLess(model.chance(2000, None, state, 'text', 'new'),
                            .3*model.chance(2000, None, state, 'text', 'old'))

    def test_a_function_of_a_borrowed_band_counts_at_most_the_largest_size_of_that_band(self):
        model = bulk_yield.Model([attempt(size=2000, exact=n < 2) for n in range(40)])
        chance = model.chance(2000, None, 'first', 'text', 'route-a')
        self.assertAlmostEqual(model.expected(2000, None, 'first', 'text', 'route-a'), 2000*chance)
        for size in (3001, 90000):
            self.assertAlmostEqual(model.expected(size, None, 'first', 'text', 'route-a'), 3000*chance)
        self.assertAlmostEqual(model.expected_bytes([(90000, None, 'first'), (2000, None, 'first')], 'text',
                                                    'route-a'), 5000*chance)

    def test_the_cost_of_a_request_grows_with_the_bytes_of_its_functions(self):
        tries, requests = [], []
        for n, (size, output) in enumerate([(100, 1000)]*40+[(2000, 3000)]*40):
            tries.append(dict(attempt(size=size), request=f'r{n}'))
            requests.append(dict(request(output=output), id=f'r{n}'))
        model = bulk_yield.Model(tries, requests, k=10)
        mean = model.tokens('small', 'text', 'route-a')
        self.assertAlmostEqual(mean[1], 2000)
        self.assertAlmostEqual(model.tokens('small', 'text', 'route-a', 100)[1], (40*1000+10*2000)/50)
        self.assertAlmostEqual(model.tokens('small', 'text', 'route-a', 1500)[1], (40*3000+10*2000)/50)
        # A band without requests has the mean of the cell.
        self.assertEqual(model.tokens('small', 'text', 'route-a', 9000), mean)
        job = [(2000, None, 'first')]
        self.assertAlmostEqual(model.value(job, 'small', 'text', 'route-a'),
                               model.expected_bytes(job, 'text', 'route-a')/(model.expected_cost(
                                   'small', 'text', 'route-a', size=2000)/1e6))

    def test_a_percentage_counts_only_where_the_record_states_it(self):
        tries = ([attempt(percentage=50.0, recorded=True, exact=True) for _ in range(4)]
                 + [attempt(percentage=90.0, recorded=True) for _ in range(4)]
                 + [attempt(percentage=50.0, recorded=False) for _ in range(4)])
        model = bulk_yield.Model(tries, k=1)
        self.assertGreater(model.chance(50, 50.0, 'first', 'text', 'route-a'),
                           model.chance(50, 90.0, 'first', 'text', 'route-a'))
        # Unrecorded percentages lie in the unknown band, unless the caller counts every stated one.
        self.assertEqual(model.cells['1-64', 'first', 'text', 'route-a', bulk_yield.UNKNOWN][0], 4)
        every = bulk_yield.Model(tries, k=1, recorded=False)
        self.assertEqual(every.cells['1-64', 'first', 'text', 'route-a', '40-60'][0], 8)

    def test_the_judged_chance_and_the_expected_bytes(self):
        tries = [attempt(size=40, judged=n < 6, exact=n < 2) for n in range(8)]
        model = bulk_yield.Model(tries, k=0)
        self.assertAlmostEqual(model.judged_chance(40, None, 'first', 'text', 'route-a'), 6/8)
        self.assertAlmostEqual(model.chance(40, None, 'first', 'text', 'route-a'), 2/8)
        self.assertAlmostEqual(model.expected_bytes([(40, None, 'first'), (20, None, 'first'), (None, None, 'first')],
                                                    'text', 'route-a'), 60*2/8)

    def test_without_a_pseudo_count_an_unmeasured_cell_still_takes_its_parent(self):
        model = bulk_yield.Model([attempt(size=40, exact=n < 1) for n in range(4)], [request()], k=0)
        self.assertAlmostEqual(model.chance(40, 70.0, 'judged', 'session', 'route-z'), 1/4)
        self.assertEqual(model.tokens('large', 'text', 'route-z'), (1000.0, 100.0))
        self.assertEqual(bulk_yield.Model(k=0).chance(40, None, 'first', 'text', 'route-a'), 0.0)

    def test_the_bands(self):
        self.assertEqual([bulk_yield.size_band(s) for s in (1, 64, 65, 256, 257, 1024, 1025, 3000, 3001, None)],
                         ['1-64', '1-64', '65-256', '65-256', '257-1024', '257-1024', '1025-3000', '1025-3000',
                          '3001+', '?'])
        self.assertEqual([bulk_yield.percent_band(p) for p in (0, 39.9, 40, 59.9, 60, 80, 94.9, 95, 99.99, None,
                                                                float('nan'))],
                         ['0-40', '0-40', '40-60', '40-60', '60-80', '80-95', '80-95', '95-100', '95-100', '?', '?'])

    def test_the_try_state_of_a_function(self):
        rows = [dict(stamp='a', outcome='no replacement in the reply', answer='x'),
                dict(stamp='b', outcome='F 50.0% to 40.0%', answer='y'),
                dict(stamp='c', outcome='the instructions agree', answer='', final=True)]
        self.assertEqual(bulk_yield.state(rows, 'a'), 'unjudged')
        self.assertEqual(bulk_yield.state(rows, 'b'), 'judged')
        self.assertEqual(bulk_yield.state(rows, 'c'), 'first')
        self.assertEqual(bulk_yield.state(rows, 'd'), 'first')
        rows.append(dict(stamp='a', outcome='a reason', answer='', judged=True))
        self.assertEqual(bulk_yield.state(rows, 'a'), 'judged')

    def test_the_functions_of_a_planner_job(self):
        job = dict(kind='match', unit='reference:1', local=['h'],
                   functions=[(9.0, 'f', 0x1000, 40, 50.0, 's1'), (3.0, 'h', 0x3100, 24, 70.0, 's3')])
        history = {'match:f': [dict(stamp='s1', outcome='no replacement in the reply', answer='x')],
                   'match:h': [dict(stamp='s3', outcome='h 70.0% to 70.0%', answer='y')]}
        # The local function has the rows of its own address.
        self.assertEqual(bulk_yield.job_functions(job, history), [(40, 50.0, 'unjudged'), (24, 70.0, 'first')])


class Invert(unittest.TestCase):
    def test_a_stamp_gives_the_percentage_of_its_state(self):
        for name, size, equal, denominator in (('f', 40, 20, 40), ('_ZN1A1fEv', 300, 211, 300),
                                               ('g', 37, 0, 37), ('h', 64, 63, 64+bulk_yield.SPAN)):
            value = round(100*equal/denominator, 6)
            self.assertEqual(bulk_yield.invert(name, size, digest([name, value])), value)

    def test_a_stamp_which_is_no_percentage_of_the_size_gives_none(self):
        self.assertIsNone(bulk_yield.invert('h', 64, digest(['h', round(100*10/(64+bulk_yield.SPAN+1), 6)])))
        self.assertIsNone(bulk_yield.invert('f', 40, 's1'))
        self.assertIsNone(bulk_yield.invert('f', None, digest(['f', 50.0])))


class Costs(unittest.TestCase):
    def test_the_cost_of_a_cell_is_shrunk_towards_its_tier(self):
        requests = ([request(route='route-a', input=1000, output=100)]*10
                    + [request(route='route-b', input=3000, output=300)]*10
                    + [request(tier='large', route='route-c', input=9000, output=900)]*10)
        model = bulk_yield.Model((), requests, k=10)
        tier = (2000, 200)
        self.assertEqual(model.tokens('small', 'text', 'route-a'), ((10000+10*tier[0])/20, (1000+10*tier[1])/20))
        # An unmeasured route takes the tier's mean, an unmeasured tier the mean of all requests.
        self.assertEqual(model.tokens('small', 'informed', 'route-c'), tier)
        self.assertEqual(model.tokens('medium', 'text', 'route-a'), (130000/30, 13000/30))
        cost = model.expected_cost('small', 'text', 'route-a', {'route-a': (2, 10)})
        a = model.tokens('small', 'text', 'route-a')
        self.assertAlmostEqual(cost, a[0]*2+a[1]*10)
        self.assertAlmostEqual(model.expected_cost('small', 'text', 'route-b'), sum(
            x*w for x, w in zip(model.tokens('small', 'text', 'route-b'), bulk_yield.WEIGHTS)))

    def test_the_value_is_bytes_per_million_weighted_tokens(self):
        tries = [attempt(size=100, exact=n < 1) for n in range(4)]
        model = bulk_yield.Model(tries, [request(input=8000, output=400)], k=0)
        bytes_ = model.expected_bytes([(100, None, 'first')], 'text', 'route-a')
        self.assertAlmostEqual(bytes_, 25)
        self.assertAlmostEqual(model.value([(100, None, 'first')], 'small', 'text', 'route-a'),
                               25/((8000+5*400)/1e6))

    def test_a_route_weighed_at_nothing_ranks_its_jobs_by_their_bytes(self):
        tries = [attempt(size=100, exact=n < 1) for n in range(4)]
        model = bulk_yield.Model(tries, [request(input=8000, output=400)], k=0)
        free = {'route-a': (0, 0)}
        one = model.value([(100, None, 'first')], 'small', 'text', 'route-a', free)
        self.assertAlmostEqual(one, 25/(bulk_yield.LEAST_COST/1e6))
        self.assertAlmostEqual(model.value([(100, None, 'first')]*2, 'small', 'text', 'route-a', free), 2*one)
        self.assertGreater(one, model.value([(100, None, 'first')], 'small', 'text', 'route-a'))
        self.assertTrue(bulk_yield.offered(one, 1))
        for weights in ((-1, 5), (float('nan'), 5), (1,)):
            with self.assertRaises(ValueError):
                model.value([(100, None, 'first')], 'small', 'text', 'route-a', {'route-a': weights})

    def test_rows_without_both_counts_fall_back_to_a_split_total_and_to_seconds(self):
        rows = [dict(id='1', tier='small', route='http', input_tokens=800, output_tokens=200, tokens=1000, seconds=9),
                dict(id='2', tier='small', route='cli', input_tokens=None, output_tokens=None, tokens=2000,
                     seconds=20),
                dict(id='3', tier='small', route='cli', input_tokens=None, output_tokens=None, tokens=None,
                     seconds=5),
                dict(id='4', tier='small', route='other', input_tokens=None, output_tokens=None, tokens=None,
                     seconds=0)]
        bulk_yield._costs(rows)
        self.assertEqual([r['basis'] for r in rows], ['tokens', 'total', 'seconds', 'none'])
        self.assertAlmostEqual(rows[1]['input'], 1600)
        self.assertAlmostEqual(rows[1]['output'], 400)
        # 100 tokens per second of its route.
        self.assertAlmostEqual(rows[2]['input']+rows[2]['output'], 500)
        self.assertIsNone(rows[3]['input'])


class Choice(unittest.TestCase):
    JOB = [(50, 50.0, 'first')]

    def model(self, a=(0, 0), b=(0, 0), a_exact=0, b_exact=0, size=50, extra=(), costs=None):
        """route-a and route-b with (tries, judged) and exact tries of functions of this size, first on their
        state, in the text step."""
        tries = list(extra)
        for route, (count, judged), exact in (('route-a', a, a_exact), ('route-b', b, b_exact)):
            tries += [attempt(size=size, route=route, judged=n < judged, exact=n < exact) for n in range(count)]
        return bulk_yield.Model(tries, costs or [request(route='route-a'), request(route='route-b')], k=1)

    def keys(self, wanted, count=1):
        """Keys whose stable hash sends their job to the second route, or not."""
        found = [f'job-{n}' for n in range(500) if (bulk_yield._hashed(f'job-{n}') % bulk_yield.RUNNER_UP == 0)
                 == wanted]
        return found[:count]

    def choose(self, model, key='job-1', job=None, routes=('route-a', 'route-b'), **kwargs):
        return model.choose(key, job or self.JOB, 'small', 'text', list(routes), **kwargs)

    def test_a_route_with_few_judged_tries_is_explored_first(self):
        self.assertEqual(self.choose(self.model(a=(40, 35), b=(10, 10))), 'route-b')
        # Both unexplored: the fewest tries, not the fewest judged tries, and the first on a tie.
        self.assertEqual(self.choose(self.model(a=(12, 10), b=(5, 5))), 'route-b')
        self.assertEqual(self.choose(self.model(a=(20, 5), b=(10, 9))), 'route-b')
        self.assertEqual(self.choose(self.model(), routes=['route-b', 'route-a']), 'route-b')
        self.assertEqual(self.choose(self.model()), 'route-a')

    def test_the_bound_of_exploration_counts_judged_tries(self):
        key, = self.keys(False)
        # route-a has as many tries as route-b, but only 20 of them judged: it is still explored.
        model = self.model(a=(40, 20), b=(40, 40), b_exact=20)
        self.assertEqual(self.choose(model, key), 'route-a')
        self.assertEqual(model.measured(50, 'first', 'text', 'route-a'), (40, 20))

    def test_a_route_whose_replies_are_rarely_judged_ends_its_exploration(self):
        model = self.model(a=(40, 40), b=(bulk_yield.EXPLORE_TRIES, 3), a_exact=10)
        key, = self.keys(False)
        self.assertEqual(self.choose(model, key), 'route-a')

    def test_exploration_is_counted_in_the_cells_of_the_job(self):
        # Both routes are explored on small functions, route-b on large ones only by route-a's tries.
        large = [attempt(size=800, route='route-a', judged=True) for _ in range(40)]
        model = self.model(a=(40, 40), b=(40, 40), a_exact=2, b_exact=20, extra=large)
        key, = self.keys(False)
        self.assertEqual(self.choose(model, key), 'route-b')
        self.assertEqual(self.choose(model, key, job=[(800, 70.0, 'first')]), 'route-b')
        self.assertEqual(model.measured(800, 'first', 'text', 'route-b'), (0, 0))
        # A route explored in another state of the same band is not explored in this one.
        self.assertEqual(self.choose(model, key, job=[(50, 50.0, 'judged')], routes=['route-a', 'route-b']),
                         'route-a')
        # A job explores while at least half of its functions lie in unexplored cells.
        model = self.model(a=(40, 40), b=(40, 40), a_exact=20, b_exact=2, extra=large)
        self.assertEqual(self.choose(model, key, job=[(50, 50.0, 'first'), (800, 70.0, 'first')]), 'route-b')
        self.assertEqual(self.choose(model, key, job=[(50, 50.0, 'first'), (60, 50.0, 'first'), (800, 70.0, 'first')]),
                         'route-a')

    def test_after_exploration_the_best_value_and_one_job_in_twenty_the_runner_up(self):
        model = self.model(a=(40, 40), b=(40, 40), a_exact=2, b_exact=20)
        job = self.JOB
        self.assertGreater(model.value(job, 'small', 'text', 'route-b'), model.value(job, 'small', 'text', 'route-a'))
        best, = self.keys(False)
        second, = self.keys(True)
        self.assertEqual(self.choose(model, best), 'route-b')
        self.assertEqual(self.choose(model, second), 'route-a')
        # One in twenty, and the same answer for the same key every time.
        chosen = Counter(self.choose(model, f'job-{n}') for n in range(2000))
        self.assertEqual(chosen['route-a'], sum(bulk_yield._hashed(f'job-{n}') % 20 == 0 for n in range(2000)))
        self.assertTrue(70 < chosen['route-a'] < 130)
        self.assertEqual({self.choose(model, second) for _ in range(5)}, {'route-a'})

    def test_the_hash_is_the_same_in_every_process(self):
        self.assertEqual(bulk_yield._hashed('job-1'), 174151894793320618)

    def test_the_runner_up_is_the_second_best(self):
        third = [attempt(route='route-c', judged=True, exact=n < 10) for n in range(40)]
        model = self.model(a=(40, 40), b=(40, 40), a_exact=2, b_exact=20, extra=third,
                           costs=[request(route=r) for r in ('route-a', 'route-b', 'route-c')])
        values = {r: model.value(self.JOB, 'small', 'text', r) for r in ('route-a', 'route-b', 'route-c')}
        self.assertGreater(values['route-b'], values['route-c'])
        self.assertGreater(values['route-c'], values['route-a'])
        second, = self.keys(True)
        best, = self.keys(False)
        routes = ['route-a', 'route-b', 'route-c']
        self.assertEqual(self.choose(model, second, routes=routes), 'route-c')
        self.assertEqual(self.choose(model, best, routes=routes), 'route-b')

    def test_equal_values_go_to_the_cheaper_route(self):
        builds = ([attempt(size=None, step='build', route='route-a') for _ in range(40)]
                  + [attempt(size=None, step='build', route='route-b') for _ in range(40)])
        model = bulk_yield.Model(builds, [request(tier='large', step='build', route='route-a', input=9000),
                                          request(tier='large', step='build', route='route-b', input=3000)], k=1)
        key, = self.keys(False)
        self.assertEqual(model.choose(key, [], 'large', 'build', ['route-a', 'route-b']), 'route-b')
        self.assertEqual(model.measured(None, 'first', 'build', 'route-a'), (40, 40))
        # An unexplored build route is explored first.
        self.assertEqual(model.choose(key, [], 'large', 'build', ['route-a', 'route-b', 'route-c']), 'route-c')

    def test_a_plan_spreads_its_exploration_over_the_routes(self):
        model = self.model()
        planned = Counter()
        job = [(50, 50.0, 'first'), (60, 50.0, 'first')]
        routes = [self.choose(model, f'job-{n}', job=job, planned=planned) for n in range(6)]
        self.assertEqual(routes, ['route-a', 'route-b']*3)
        self.assertEqual(planned, Counter({('1-64', 'first', 'text', 'route-a'): 6,
                                           ('1-64', 'first', 'text', 'route-b'): 6}))

    def test_planned_tries_count_as_judged(self):
        model = self.model(a=(bulk_yield.EXPLORE-1, bulk_yield.EXPLORE-1), b=(40, 40), b_exact=20)
        key, = self.keys(False)
        self.assertEqual(self.choose(model, key), 'route-a')
        planned = Counter({('1-64', 'first', 'text', 'route-a'): 1})
        self.assertEqual(self.choose(model, key, planned=planned), 'route-b')
        self.assertEqual(planned[('1-64', 'first', 'text', 'route-b')], 1)

    def test_planned_tries_end_exploration_but_are_no_measure(self):
        cell = ('1-64', 'first', 'text')
        explored = Counter({cell+('route-b',): bulk_yield.EXPLORE})
        # route-b, explored by the plan alone, does not compete with the measured route-a, not even as runner-up.
        model = self.model(a=(40, 40), a_exact=2)
        self.assertEqual({self.choose(model, f'job-{n}', planned=Counter(explored)) for n in range(60)}, {'route-a'})
        # While no candidate is measured, the first takes the job.
        model = self.model(a=(10, 10), a_exact=9)
        explored[cell+('route-a',)] = bulk_yield.EXPLORE
        self.assertEqual(self.choose(model, routes=['route-b', 'route-a'], planned=Counter(explored)), 'route-b')

    def test_one_candidate_is_the_choice(self):
        self.assertEqual(self.choose(self.model(), 'job', job=[(50, None, 'first')], routes=['route-c']), 'route-c')


class Floor(unittest.TestCase):
    def test_jobs_below_the_floor_are_not_offered(self):
        self.assertFalse(bulk_yield.offered(99.9, 100))
        self.assertTrue(bulk_yield.offered(100, 100))
        self.assertTrue(bulk_yield.offered(0.0, 0))
        self.assertTrue(bulk_yield.offered(5.0, 0))


class Empty(unittest.TestCase):
    def test_an_empty_history_estimates_nothing(self):
        model = bulk_yield.Model()
        self.assertEqual(model.chance(50, 50.0, 'first', 'text', 'route-a'), 0.0)
        self.assertEqual(model.tokens('small', 'text', 'route-a'), (0.0, 0.0))
        self.assertEqual(model.value([(50, 50.0, 'first')], 'small', 'text', 'route-a'), 0.0)
        self.assertEqual(model.choose('job', [(50, 50.0, 'first')], 'small', 'text', ['route-b', 'route-a']),
                         'route-b')
        self.assertEqual(model.table(), [])
        self.assertIn('0 tries', model.report())

    def test_a_checkout_without_records_has_none(self):
        with tempfile.TemporaryDirectory() as folder:
            requests, tries, joins, facts = bulk_yield.records(folder, sizes={})
            self.assertEqual((requests, tries, joins, facts), ([], [], {}, {'requests': {}, 'stamps': {}}))
            self.assertEqual(bulk_yield.load(folder).tries, [])


class Checkout:
    """A made-up checkout: usage rows, job folders, rows, the ledger and the accepted edits."""

    def __init__(self, root):
        self.root = Path(root)
        self.usage, self.history = [], {}

    def ask(self, identity, route='route-a', tier='small', answer='', tokens=(1000, 100), seconds=5.0):
        row = dict(id=identity+'/0', model=route, model_value='made-up', tier=tier, kind='chat', functions=[],
                   exact_functions=0, tokens=sum(tokens) if tokens else None, seconds=seconds, trial=False)
        if tokens:
            row.update(input_tokens=tokens[0], output_tokens=tokens[1], cost=0.01, key_name='key')
        self.usage.append(row)
        folder = self.root/'state/auto-classes/jobs'/identity
        folder.mkdir(parents=True, exist_ok=True)
        (folder/'request.json').write_text(json.dumps(dict(tier=tier, runs=[])))
        if answer is not None:
            (folder/'answer.json').write_text(json.dumps(dict(receipt='r', reply=dict(answer=answer))))

    def note(self, target, stamp, outcome, answer='', **fields):
        self.history.setdefault(target, []).append(dict(stamp=stamp, outcome=outcome, answer=answer[:4000], **fields))

    def write(self, exact=(), edits=None):
        (self.root/'state/bulk').mkdir(parents=True, exist_ok=True)
        (self.root/'state/usage.jsonl').write_text(''.join(json.dumps(r)+'\n' for r in self.usage))
        (self.root/'state/bulk/attempts.json').write_text(json.dumps(self.history))
        (self.root/'results/bulk').mkdir(parents=True, exist_ok=True)
        (self.root/'results/bulk/functions.csv').write_text(
            'name,address,size,unit,source,object_sha256\n'
            + ''.join(f'{name},0x{address:08x},{size},33:1,reference:src/a.cpp,0\n' for name, address, size in exact))
        for name, pairs in (edits or {}).items():
            path = self.root/'results/bulk/edits'/(name+'.json')
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(json.dumps(dict(version=1, edits=[dict(old=o, new=n) for o, n in pairs])))


REPLY = 'FILE: a.cpp\n<<<<<<< SEARCH\nint f() { return 1; }\n=======\nint f() { return 2; }\n>>>>>>> REPLACE\n'
SIZES = {'f': [(0x1000, 40)], 'g': [(0x2000, 300)], 'h': [(0x3000, 20), (0x3100, 24)]}


def planner(text, functions):
    """A planner with one unit a.cpp whose functions lie at the given lines."""
    unit = dict(origin='reference', name='src/a.cpp')
    snapshot = SimpleNamespace(units={'reference:1': unit},
                               scores={'reference:1': [(n, a, s, 'different', p) for n, a, s, p, _ in functions]},
                               corpus=SimpleNamespace(text=lambda name: text if name == 'a.cpp' else None))
    lines = {n: span for n, _, _, _, span in functions}
    return SimpleNamespace(snapshot=snapshot, locals=set(),
                           _bodies=lambda name, unit: [('a.cpp', *lines[name])] if name in lines else [])


class Join(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.checkout = Checkout(self.folder.name)
        bulk_yield._MEMO.clear()

    def tearDown(self):
        self.folder.cleanup()
        bulk_yield._MEMO.clear()

    def test_rows_join_their_requests_by_id_and_by_reply(self):
        c = self.checkout
        c.ask('bulk-1', answer='reply one')
        c.ask('bulk-2', answer='reply two', route='route-b')
        c.ask('bulk-3', answer=None)
        c.ask('bulk-4', answer='the same reply')
        c.ask('bulk-5', answer='the same reply')
        c.ask('bulk-6', answer='x'*5000)
        c.note('match:f', 's1', 'no replacement in the reply', 'reply one')
        c.note('match:g', 's2', 'g 50.0% to 40.0%', 'reply one')
        c.note('match:f', 's1', 'f 62.0% to 62.0%', 'reply two', request='bulk-2')
        c.note('match:f', 's1', 'the reply exceeded the output limit, send fewer and smaller blocks', '')
        c.note('match:g', 's2', 'no replacement in the reply', 'a reply which no folder holds')
        c.note('match:g', 's2', 'no replacement in the reply', 'the same reply')
        # A row keeps the first 4000 characters of a longer reply.
        c.note('match:h@3100', 's6', 'no replacement in the reply', 'x'*5000)
        c.note('match:h@3100', 's3', 'the instructions agree', '', final=True)
        c.note('counter:x', 's4', 'no unique declaration', '', final=True)
        c.note('lines:y', 's5', 'no unique place')
        c.write()
        requests, tries, joins, _ = bulk_yield.records(c.root, sizes=SIZES)
        self.assertEqual(joins, {'row: answer text': 3, 'row: request id': 1, 'row: final, no request': 2,
                                 'row: local step, no request': 1, 'request: with rows': 3,
                                 'request without rows: no answer': 1, 'request without rows: no blocks': 2,
                                 'row not joined: no request id and no answer': 1,
                                 'row not joined: answer of no stored reply': 1,
                                 'row not joined: answer of several replies': 1})
        found = {(t['request'], t['target']): t for t in tries}
        self.assertEqual(set(found), {('bulk-1', 'match:f'), ('bulk-1', 'match:g'), ('bulk-2', 'match:f'),
                                      ('bulk-6', 'match:h@3100')})
        one, two = found['bulk-1', 'match:f'], found['bulk-2', 'match:f']
        self.assertEqual((one['state'], one['judged'], one['size'], one['route']), ('first', False, 40, 'route-a'))
        self.assertEqual((two['state'], two['judged'], two['percentage'], two['route']),
                         ('unjudged', True, 62.0, 'route-b'))
        self.assertEqual(found['bulk-6', 'match:h@3100']['size'], 24)
        # The state of an unjudged row takes the percentage of a judged row of the same state.
        self.assertEqual(one['percentage'], 62.0)
        self.assertEqual(found['bulk-1', 'match:g']['percentage'], 50.0)
        # Older rows record no percentage whatever the outcome.
        self.assertFalse(any(t['recorded'] for t in tries))
        # Tokens of a request are shared by its tries.
        self.assertEqual((one['input'], one['output']), (500, 50))
        self.assertEqual([r['functions'] for r in requests], [2, 1, 0, 0, 0, 1])

    def test_a_final_row_is_no_earlier_try(self):
        c = self.checkout
        c.ask('bulk-1', answer='reply one')
        c.note('match:f', 's1', 'only registers differ', '', final=True)
        c.note('match:f', 's1', 'no replacement in the reply', 'reply one')
        c.write()
        _, tries, _, _ = bulk_yield.records(c.root, sizes=SIZES)
        self.assertEqual([t['state'] for t in tries], ['first'])

    def test_an_accepted_row_is_exact_when_its_function_is_exact_now_and_no_later_try_exists(self):
        c = self.checkout
        c.ask('bulk-1', answer='reply one')
        c.ask('bulk-2', answer='reply two')
        f, g, g2 = digest(['f', 50.0]), digest(['g', 50.0]), digest(['g', round(100*211/300, 6)])
        c.note('match:f', f, 'F 50.0% to 100.0%. The reply was accepted.', 'reply one', request='bulk-1',
               step='text', judged=True, after=100.0)
        c.note('match:g', g, 'G 50.0% to 100.0%. The reply was accepted.', 'reply one', request='bulk-1',
               step='text', judged=True, after=100.0)
        c.note('match:g', g2, 'g 70.3% to 80.0%. The reply was accepted.', 'reply two', request='bulk-2',
               step='informed', judged=True, after=80.0)
        c.write(exact=[('f', 0x1000, 40), ('g', 0x2000, 300)])
        _, tries, _, _ = bulk_yield.records(c.root, sizes=SIZES)
        found = {(t['request'], t['target']): t for t in tries}
        self.assertTrue(found['bulk-1', 'match:f']['exact'])
        self.assertEqual((found['bulk-1', 'match:f']['recorded'], found['bulk-1', 'match:f']['percentage']),
                         (True, 50.0))
        # g is exact, but a later try came after the first one, and that one did not reach 100 %.
        self.assertFalse(found['bulk-1', 'match:g']['exact'])
        self.assertFalse(found['bulk-2', 'match:g']['exact'])
        self.assertEqual(found['bulk-2', 'match:g']['step'], 'informed')
        # The stamp gives the percentage, the outcome only its first decimal.
        self.assertEqual(found['bulk-2', 'match:g']['percentage'], 70.333333)

    def test_rows_of_unjudged_replies_take_their_percentage_from_their_stamp(self):
        # As the present code writes rows: 60 functions at 50 %, 12 of them made exact, 28 replies judged
        # without a gain, 20 replies not judged, whose rows state no percentage.
        c = self.checkout
        sizes = {}
        for n in range(60):
            name, stamp = f'f{n}', digest([f'f{n}', 50.0])
            sizes[name] = [(0x1000+16*n, 40)]
            c.ask(f'bulk-{n}', answer=f'reply {n}')
            if n < 12:
                c.note('match:'+name, stamp, f'{name} 50.0% to 100.0%. The reply was accepted.', f'reply {n}',
                       request=f'bulk-{n}', step='text', judged=True, after=100.0)
            elif n < 40:
                c.note('match:'+name, stamp, f'{name} 50.0% to 50.0%. The functions of the file together did not '
                       'get better.', f'reply {n}', request=f'bulk-{n}', step='text', judged=True, after=50.0)
            else:
                c.note('match:'+name, stamp, 'no replacement in the reply', f'reply {n}', request=f'bulk-{n}',
                       step='text', judged=False)
        c.ask('bulk-60', answer='reply 60')
        sizes['f60'] = [(0x2000, 40)]
        c.note('match:f60', 'not a stamp of f60', 'no replacement in the reply', 'reply 60', request='bulk-60',
               step='text', judged=False)
        c.write(exact=[(f'f{n}', 0x1000+16*n, 40) for n in range(12)])
        _, tries, _, facts = bulk_yield.records(c.root, sizes=sizes)
        recorded = [t for t in tries if t['recorded']]
        self.assertEqual((len(tries), len(recorded), {t['percentage'] for t in recorded}), (61, 60, {50.0}))
        self.assertIsNone(next(t for t in tries if t['request'] == 'bulk-60')['percentage'])
        model = bulk_yield.Model(tries, k=0)
        self.assertAlmostEqual(model.chance(40, 50.0, 'first', 'text', 'route-a'), 12/60)
        self.assertEqual(facts['stamps']['match:f0 '+digest(['f0', 50.0])], 50.0)
        self.assertIsNone(facts['stamps']['match:f60 not a stamp of f60'])

    def test_an_accepted_reply_without_rows_is_placed_in_the_present_source(self):
        c = self.checkout
        c.ask('bulk-1', answer='reply one')
        c.ask('bulk-2', answer=REPLY)
        c.ask('bulk-3', answer=REPLY.replace('a.cpp', 'b.cpp'), tier='large')
        c.ask('bulk-4', answer='no blocks here')
        c.ask('bulk-5', answer=REPLY.replace('return 2', 'return 3'))
        c.note('match:f', digest(['f', 50.0]), 'f 50.0% to 40.0%', 'reply one')
        c.write(exact=[('f', 0x1000, 40)], edits={'a.cpp': [('int f() { return 1; }\n', 'int f() { return 2; }\n')],
                                                   'b.cpp': [('int f() { return 1; }\n', 'int f() { return 2; }\n')]})
        requests, tries, joins, facts = bulk_yield.records(c.root, sizes=SIZES)
        self.assertEqual(joins['request without rows: accepted, not placed (no planner)'], 1)
        self.assertEqual(joins['request without rows: accepted, build tier'], 1)
        self.assertEqual(joins['request without rows: no blocks'], 1)
        self.assertEqual(joins['request without rows: reply not among accepted edits'], 1)
        text = 'int x;\nint f() { return 2; }\n\n\n\n\nint g() { return 0; }\n'
        place = planner(text, [('f', 0x1000, 40, 100.0, (1, 1)), ('g', 0x2000, 300, 70.0, (6, 6))])
        requests, tries, joins, facts = bulk_yield.records(c.root, place, sizes=SIZES, facts=facts)
        self.assertEqual(joins['request without rows: accepted, placed'], 1)
        placed = [t for t in tries if t['origin'] == 'placed']
        self.assertEqual([(t['target'], t['state'], t['percentage'], t['exact'], t['judged']) for t in placed],
                         [('match:f', 'judged', 50.0, True, True)])
        # Without committed ledgers the ledger of now decides; with them, the windows of the request.
        fact = facts['requests']['bulk-2']
        self.assertEqual(fact['placed'][0][5:], [None, None])
        fact['placed'][0][5:] = [True, True]
        _, again, _, _ = bulk_yield.records(c.root, sizes=SIZES, facts=facts)
        self.assertFalse(next(t for t in again if t['origin'] == 'placed')['exact'])
        fact['placed'][0][5:] = [False, False]
        _, again, _, _ = bulk_yield.records(c.root, sizes=SIZES, facts=facts)
        self.assertFalse(next(t for t in again if t['origin'] == 'placed')['exact'])
        fact['placed'][0][5:] = [None, None]
        build = [t for t in tries if t['request'] == 'bulk-3']
        self.assertEqual([(t['step'], t['judged']) for t in build], [('build', True)])
        self.assertEqual(fact['placed'], [['match:f', 'f', 0x1000, 40, 'reference:1', None, None]])
        self.assertEqual([r['step'] for r in requests], ['text', 'text', 'build', 'text', 'text'])

    def test_a_placed_try_follows_the_latest_earlier_try_of_its_function(self):
        c = self.checkout
        s1 = digest(['f', 50.0])
        second = REPLY.replace('return 1', 'return 0').replace('return 2', 'return 2 ')
        third = REPLY.replace('return 1', 'return 5').replace('return 2', 'return 2  ')
        # bulk-1 accepted, bulk-2 a judged row on s1, bulk-3 accepted, bulk-4 accepted, bulk-5 an unjudged row on
        # s1 again, bulk-6 accepted.
        c.ask('bulk-1', answer=REPLY)
        c.ask('bulk-2', answer='reply two')
        c.ask('bulk-3', answer=second)
        c.ask('bulk-4', answer=third)
        c.ask('bulk-5', answer='reply five')
        c.ask('bulk-6', answer=REPLY.replace('a.cpp', 'a.cpp').replace('return 1', 'return 6')
              .replace('return 2', 'return 2   '))
        c.note('match:f', s1, 'f 50.0% to 40.0%', 'reply two')
        c.note('match:f', s1, 'no replacement in the reply', 'reply five')
        news = ['int f() { return 2; }\n', 'int f() { return 2 ; }\n', 'int f() { return 2  ; }\n',
                'int f() { return 2   ; }\n']
        olds = ['int f() { return 1; }\n', 'int f() { return 0; }\n', 'int f() { return 5; }\n',
                'int f() { return 6; }\n']
        c.write(edits={'a.cpp': list(zip(olds, news))})
        text = 'int x;\n'+''.join(news)
        place = planner(text, [('f', 0x1000, 40, 70.0, (1, 4))])
        _, tries, _, _ = bulk_yield.records(c.root, place, sizes=SIZES)
        states = [(t['request'], t['origin'], t['state'], t['stamp']) for t in tries]
        self.assertEqual(states, [('bulk-1', 'placed', 'first', None), ('bulk-2', 'row', 'first', s1),
                                  ('bulk-3', 'placed', 'judged', s1), ('bulk-4', 'placed', 'first', None),
                                  ('bulk-5', 'row', 'judged', s1), ('bulk-6', 'placed', 'judged', s1)])


class Window(unittest.TestCase):
    def test_the_committed_ledgers_around_a_request(self):
        committed = [(100, {1}), (200, {1, 2}), (300, {1, 2, 3})]
        self.assertEqual(bulk_yield._window(committed, 150, 2), [False, True])
        self.assertEqual(bulk_yield._window(committed, 150, 1), [True, True])
        self.assertEqual(bulk_yield._window(committed, 150, 3), [False, False])
        self.assertEqual(bulk_yield._window(committed, 50, 1), [None, True])
        self.assertEqual(bulk_yield._window(committed, 300, 3), [True, None])
        self.assertEqual(bulk_yield._window(committed, None, 3), [None, None])
        self.assertEqual(bulk_yield._window([], 150, 3), [None, None])

    def test_a_folder_outside_git_has_no_committed_ledgers(self):
        with tempfile.TemporaryDirectory() as folder:
            self.assertEqual(bulk_yield._committed(folder), [])


class Cache(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.checkout = Checkout(self.folder.name)
        bulk_yield._MEMO.clear()
        c = self.checkout
        c.ask('bulk-1', answer='reply one')
        c.note('match:f', 's1', 'F 50.0% to 40.0%', 'reply one')
        c.write()
        self.calls = 0
        original = bulk_yield.records

        def counted(*args, **kwargs):
            self.calls += 1
            return original(*args, sizes=SIZES, **{k: v for k, v in kwargs.items() if k != 'sizes'})
        bulk_yield.records = counted
        self.addCleanup(setattr, bulk_yield, 'records', original)

    def tearDown(self):
        self.folder.cleanup()
        bulk_yield._MEMO.clear()

    def test_unchanged_files_are_read_once(self):
        root = self.checkout.root
        first = bulk_yield.inputs(root)
        self.assertTrue((root/bulk_yield.CACHE).is_file())
        self.assertEqual(bulk_yield.inputs(root), first)
        bulk_yield._MEMO.clear()
        # Another process reads the cache file.
        self.assertEqual(bulk_yield.inputs(root), first)
        self.assertEqual(self.calls, 1)
        self.assertEqual(len(bulk_yield.load(root).tries), 1)

    def test_a_changed_history_is_read_again_and_keeps_what_the_job_folders_gave(self):
        root, c = self.checkout.root, self.checkout
        bulk_yield.inputs(root)
        os.remove(root/'state/auto-classes/jobs/bulk-1/answer.json')
        c.ask('bulk-2', answer='reply two')
        c.note('match:g', 's2', 'G 70.0% to 70.0%', 'reply two')
        c.write()
        requests, tries, joins = bulk_yield.inputs(root)
        self.assertEqual(self.calls, 2)
        # The first reply is known by its digest, so its row still joins.
        self.assertEqual(sorted(t['request'] for t in tries), ['bulk-1', 'bulk-2'])
        self.assertEqual(joins['row: answer text'], 2)

    def test_a_stamp_is_inverted_once(self):
        root, c = self.checkout.root, self.checkout
        c.ask('bulk-2', answer='reply two')
        c.note('match:f', digest(['f', 25.0]), 'no replacement in the reply', 'reply two', request='bulk-2',
               step='text', judged=False)
        c.write()
        calls = []
        original = bulk_yield.invert

        def counted(*args):
            calls.append(args)
            return original(*args)
        bulk_yield.invert = counted
        self.addCleanup(setattr, bulk_yield, 'invert', original)
        _, tries, _ = bulk_yield.inputs(root)
        self.assertEqual([t['percentage'] for t in tries if t['recorded']], [25.0])
        c.ask('bulk-3', answer='reply three')
        c.note('match:g', 's3', 'G 70.0% to 70.0%', 'reply three')
        c.write()
        bulk_yield.inputs(root)
        self.assertEqual((self.calls, len(calls)), (2, 1))

    def test_an_edit_replaced_in_a_subfolder_changes_the_signature(self):
        root = self.checkout.root
        folder = root/'results/bulk/edits/Game/Objects'
        folder.mkdir(parents=True)
        (folder/'a.cpp.json').write_text('{"version": 1, "edits": []}')
        os.utime(folder, ns=(10**9, 10**9))
        before = bulk_yield._signature(root)
        (folder/'a.cpp.json.new').write_text('{"version": 1, "edits": [{"old": "x", "new": "y"}]}')
        os.replace(folder/'a.cpp.json.new', folder/'a.cpp.json')
        self.assertNotEqual(bulk_yield._signature(root), before)

    def test_a_planner_places_what_the_cache_could_not(self):
        root, c = self.checkout.root, self.checkout
        c.ask('bulk-2', answer=REPLY)
        c.write(edits={'a.cpp': [('int f() { return 1; }\n', 'int f() { return 2; }\n')]})
        _, tries, _ = bulk_yield.inputs(root)
        self.assertFalse(any(t['origin'] == 'placed' for t in tries))
        place = planner('int f() { return 2; }\n', [('f', 0x1000, 40, 100.0, (0, 0))])
        _, tries, _ = bulk_yield.inputs(root, place)
        self.assertEqual([t['target'] for t in tries if t['origin'] == 'placed'], ['match:f'])
        self.assertEqual(self.calls, 2)
        bulk_yield._MEMO.clear()
        bulk_yield.inputs(root, place)
        self.assertEqual(self.calls, 2)


class Report(unittest.TestCase):
    def test_the_table_fits_its_lines(self):
        tries = [attempt(size=size, state=state, route=f'route-{n}', exact=size < 100)
                 for size in (10, 100, 500, 2000) for state in bulk_yield.STATES for n in range(8)]
        tries.append(attempt(size=None, step='build', route='route-x', exact=False))
        requests = [dict(request(route=f'route-{n}'), functions=1) for n in range(8)]
        requests.append(dict(request(route='route-0', input=30000, output=0), functions=0))
        model = bulk_yield.Model(tries, requests)
        text = model.report(joins={'row: request id': 3})
        self.assertLessEqual(len(text.splitlines()), bulk_yield.LINES)
        self.assertIn('more cells', text)
        self.assertIn('Requests without tries: 1, 0.03 M of 0.04 M weighted tokens', text)
        rows = model.table()
        self.assertEqual(sum(r['tries'] for r in rows), len(tries))
        first = next(r for r in rows if r['band'] == '1-64' and r['state'] == 'first' and r['route'] == 'route-0')
        self.assertEqual((first['tries'], first['exact'], first['bytes']), (1, 1, 10))
        self.assertAlmostEqual(first['yield_'], 10/((1000+5*100)/1e6))
        self.assertEqual(rows[-1]['step'], 'build')



class Gains(unittest.TestCase):
    """The exact bytes which build tries gained, from the committed ledgers around them."""

    def test_an_accepted_build_reply_gains_the_sources_it_made_compile_shared_with_the_others_of_its_time(self):
        ledgers = [(100, {1: (10, 'Game/A.cpp')}),
                   (200, {1: (10, 'Game/A.cpp'), 2: (40, 'Game/B.cpp'), 3: (20, 'Game/C.cpp')}),
                   (300, {1: (10, 'Game/A.cpp'), 2: (40, 'Game/B.cpp'), 3: (20, 'Game/C.cpp'), 4: (8, 'Game/D.cpp')})]
        starts = {'r1': 150, 'r2': 160, 'r3': 170, 'r4': 50, 'r5': 350, 'r6': 250}
        builds = [dict(request='r1', target=None, accepted=True), dict(request='r2', target=None, accepted=True),
                  dict(request='r3', target='build:Game/C.h', accepted=False),
                  dict(request='r4', target=None, accepted=True), dict(request='r5', target=None, accepted=True),
                  dict(request='r6', target=None, accepted=True)]
        facts = dict(r1=dict(files=['Game/B.cpp']), r2=dict(files=['Game/B.cpp', 'Game/C.h']),
                     r4=dict(files=['Game/A.cpp']), r5=dict(files=['Game/D.cpp']), r6=dict(files=['Game/E.cpp']))
        with patch.object(bulk_yield, '_ledgers', return_value=ledgers), \
                patch.object(bulk_yield, '_started', lambda root, identity: starts[identity]):
            bulk_yield._gains(Path('/absent'), builds, facts)
        # B.cpp goes to both replies which name it, C.cpp to the one which names its header; a rejected reply
        # gained nothing; before the first and after the last ledger nothing is measured; E.cpp did not compile.
        self.assertEqual([t['gain'] for t in builds], [20, 40, 0, None, None, 0])

    def test_the_source_of_a_ledger_row_is_its_corpus_name(self):
        self.assertEqual(bulk_yield._source('reference:src/Game/A.cpp'), 'Game/A.cpp')
        self.assertEqual(bulk_yield._source(''), '')

    def test_the_records_file_belongs_to_the_signature_and_the_plan_writes_no_cache(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            before = bulk_yield._signature(root)
            (root/'state/bulk').mkdir(parents=True)
            (root/bulk_yield.RECORDS).write_text('{}\n')
            self.assertNotEqual(bulk_yield._signature(root), before)
            bulk_yield._MEMO.clear()
            self.addCleanup(bulk_yield._MEMO.clear)
            bulk_yield.load(root, write=False)
            self.assertFalse((root/bulk_yield.CACHE).exists())
            bulk_yield._MEMO.clear()
            bulk_yield.load(root)
            self.assertTrue((root/bulk_yield.CACHE).exists())


if __name__ == '__main__':
    unittest.main()
