"""The bulk stage by measured value: records of tries, the capped class, values per cost, the offer without cuts,
the exploring share, the choice of entries and the plan which reports them."""
from collections import Counter
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import bulk, bulk_agent, bulk_capped, bulk_plan, bulk_work, bulk_yield, usage, workers
from recon.util import atomic_json, digest
import test_bulk
import test_bulk_batch


ANSWER = 'FILE: a.cpp\n<<<<<<< SEARCH\nx\n=======\ny\n>>>>>>> REPLACE\n'
TIERS = dict(small=dict(models=['a', 'b'], max_code_bytes=128, attempts=3, batch=8),
             large=dict(models=['a'], attempts=3, batch=1))


def tries(route='a', size=100, percentage=70, exact=1, count=200, state='first', step='text'):
    """Judged tries of one cell, every exact-th of them exact."""
    return [dict(size=size, percentage=percentage, recorded=True, state=state, step=step, route=route, tier='small',
                 judged=True, exact=n % exact == 0, input=1000, output=100) for n in range(count)]


def snapshot(rows, exact=None):
    return SimpleNamespace(scores=dict(u=rows), units=dict(u=dict(origin='reference', name='src/a.cpp', record='33:1')),
                           exact=exact or {}, builds=dict(u=dict(status='ok')))


class Records(unittest.TestCase):
    """Each function of each request leaves a record with the measure of its round, which the model reads."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root, data=dict(tiers=TIERS))
        rows = [['f', 0x100, 40, 'different', 50.], ['g', 0x200, 60, 'different', 60.]]
        self.planner = test_bulk.rules(snapshot=snapshot(rows), tiers=TIERS)
        self.planner.path = bulk.folder(self.config)/'attempts.json'
        # The gate reads the files of a job's units.
        self.planner.corpus.closure = lambda name: {name}
        self.job = dict(kind='match', target='match:u', unit='u', tier='small', step='text', value=1., entry='b',
                        functions=[(1., 'f', 0x100, 40, 50., digest(['f', 50.])),
                                   (1., 'g', 0x200, 60, 60., digest(['g', 60.]))])
        self.tried = dict(f=dict(after=50., difference='-a\n+b'), g=dict(after=100., difference=''))
        self.enterContext(patch.object(bulk_work, 'log'))
        for identity in ('bulk-1', 'bulk-2', 'bulk-3'):
            atomic_json(self.root/bulk_work.JOBS/identity/'request.json', dict(tier='small', runs=[dict(
                model='b', input_tokens=1000, output_tokens=100, cost=0.01)]))

    def round(self):
        return bulk_work.Round(self.config, self.planner, dict(functions_exact=0, code_bytes_exact=0))

    def lines(self):
        """The lines of the records file as written."""
        path = self.root/'state/bulk/tries.jsonl'
        return [json.loads(line) for line in path.read_text().splitlines()] if path.is_file() else []

    def merged(self):
        """The records as the model reads them: the lines of one request and target merged."""
        return bulk_yield._records(self.root)

    def test_each_function_of_a_request_leaves_the_facts_of_its_round(self):
        current = self.round()
        with patch.object(bulk_work, 'judge', return_value=(False, 'f 50.0% to 50.0%, g 60.0% to 100.0%', self.tried)):
            current.evaluate(0, self.job, ANSWER, request='bulk-1')
        # The verdict is written at once, before the gate and the measure.
        self.assertEqual([(r['name'], r['measured'], 'exact' in r) for r in self.lines()],
                         [('f', False, False), ('g', False, False)])
        current.measure()
        f, g = self.merged()
        self.assertEqual({k: f[k] for k in ('request', 'usage', 'entry', 'tier', 'step', 'name', 'address', 'size',
                                            'percentage', 'stamp', 'state', 'judged', 'after', 'accepted', 'exact',
                                            'gated', 'input_tokens', 'output_tokens', 'cost')},
                         dict(request='bulk-1', usage='bulk-1/0', entry='b', tier='small', step='text', name='f',
                              address=0x100, size=40, percentage=50., stamp=digest(['f', 50.]), state='first',
                              judged=True, after=50., accepted=False, exact=False, gated=True, input_tokens=1000,
                              output_tokens=100, cost=0.01))
        self.assertEqual((g['name'], g['after']), ('g', 100.))
        self.assertEqual(len(self.lines()), 4)

    def test_an_accepted_reply_is_exact_after_the_measure_and_the_model_reads_the_records(self):
        current = self.round()
        with patch.object(bulk_work, 'judge', return_value=(True, 'f 50.0% to 50.0%, g 60.0% to 100.0%', self.tried)):
            current.evaluate(0, self.job, ANSWER, request='bulk-1')
        with patch.object(bulk, 'accept', return_value=([0], {})):
            current.accept()
        after = snapshot([], exact={0x200: 60})
        with patch.object(bulk, 'measure', return_value=(after, dict(functions_exact=1, code_bytes_exact=60))):
            current.measure()
        f, g = self.merged()
        self.assertEqual([(r['name'], r['accepted'], r['exact'], r['measured']) for r in (f, g)],
                         [('f', True, False, True), ('g', True, True, True)])
        # The usage row and the rows of the stage: the records stand for the rows of their request.
        (self.root/'state').mkdir(exist_ok=True)
        (self.root/'state/usage.jsonl').write_text(json.dumps(dict(
            id='bulk-1/0', model='b', tier='small', kind='chat', input_tokens=1000, output_tokens=100, cost=0.01,
            tokens=1100, seconds=1)) + '\n')
        atomic_json(self.planner.path, self.planner.history)
        requests, found, joins, _ = bulk_yield.records(self.root, sizes={})
        self.assertEqual([(t['name'], t['route'], t['size'], t['percentage'], t['judged'], t['exact'], t['origin'])
                          for t in found],
                         [('f', 'b', 40, 50., True, False, 'record'), ('g', 'b', 60, 60., True, True, 'record')])
        self.assertEqual(joins['row: its request has records'], 2)
        model = bulk_yield.Model(found, requests)
        self.assertEqual(model.cells[('1-64', 'first', 'text', 'b', '40-60')], [1, 1, 0, 0])
        self.assertEqual(model.cells[('1-64', 'first', 'text', 'b', '60-80')], [1, 1, 1, 60])

    def test_an_accepted_try_of_a_round_which_ended_before_its_measure_is_read_from_the_ledger(self):
        current = self.round()
        with patch.object(bulk_work, 'judge', return_value=(True, 'f 50.0% to 50.0%, g 60.0% to 100.0%', self.tried)):
            current.evaluate(0, self.job, ANSWER, request='bulk-1')
        with patch.object(bulk, 'accept', return_value=([0], {})):
            current.accept()
        # The measure loses the build host: the records of the verdicts stay, without the line of the measure.
        from recon.config import ReconError
        with patch.object(bulk, 'measure', side_effect=ReconError('build_host lost')), self.assertRaises(ReconError):
            current.measure()
        self.assertEqual([(r['name'], r['accepted'], 'exact' in r) for r in self.merged()],
                         [('f', True, False), ('g', True, False)])
        (self.root/'state/usage.jsonl').write_text(json.dumps(dict(
            id='bulk-1/0', model='b', tier='small', kind='chat', input_tokens=1000, output_tokens=100, cost=0.01,
            tokens=1100, seconds=1)) + '\n')
        (self.root/'results/bulk').mkdir(parents=True)
        (self.root/'results/bulk/functions.csv').write_text('address,size\n0x200,60\n')
        _, found, _, _ = bulk_yield.records(self.root, sizes={})
        self.assertEqual([(t['name'], t['exact']) for t in found], [('f', False), ('g', True)])

    def test_a_kept_reply_leaves_its_record_once(self):
        current = self.round()
        with patch.object(bulk_work, 'judge', return_value=(True, 'g 60.0% to 100.0%', self.tried)):
            current.evaluate(0, self.job, ANSWER, request='bulk-2')
        # The build host was lost before the gate: the proposal waits, and so does its record.
        self.assertEqual(self.lines(), [])
        again = self.round()
        with patch.object(bulk_work, 'judge', return_value=(False, 'g 60.0% to 100.0%', self.tried)):
            bulk_work._again(again, 0, self.job, ANSWER, 'bulk-2')
            # A second evaluation of the same answer finds its rows and leaves nothing.
            bulk_work._again(again, 0, self.job, ANSWER, 'bulk-2')
        again.measure()
        self.assertEqual([r['name'] for r in self.merged()], ['f', 'g'])
        # A line which a process wrote twice counts once.
        path = self.root/'state/bulk/tries.jsonl'
        path.write_text(path.read_text()*2)
        self.assertEqual(len(bulk_yield._records(self.root)), 2)

    def test_a_request_without_an_answer_leaves_records_but_no_row(self):
        current = self.round()
        current.unanswered(self.job, 'response failed: errored', 'bulk-3')
        current.unanswered(self.job, 'no request', None)
        current.measure()
        self.assertEqual([(r['name'], r['judged'], r['reason']) for r in self.merged()],
                         [('f', False, 'response failed: errored'), ('g', False, 'response failed: errored')])
        self.assertEqual(self.planner.history, {})

    def test_a_round_keeps_the_records_of_its_unanswered_requests_and_those_of_a_lost_build_host(self):
        from contextlib import nullcontext
        from recon import auto_advance
        from recon.config import ReconError
        self.config.reserve_automatic_job = lambda plan, target: True
        view = bulk_work._views(SimpleNamespace(root=self.root, data=dict(models={}), parallel_jobs=1,
                                                reserve_automatic_job=self.config.reserve_automatic_job))
        view.root, view.data = self.root, self.config.data
        self.planner.prompt = lambda job: 'text '+job['target']
        jobs = [dict(self.job, target=f'match:u{n}') for n in range(3)]

        def run(answers, verdicts):
            answers, verdicts = iter(answers), iter(verdicts)

            def judged(*args):
                verdict = next(verdicts)
                if isinstance(verdict, Exception):
                    raise verdict
                return verdict
            current = self.round()
            with patch.object(bulk_work, 'ask', side_effect=lambda *a, **k: next(answers)), \
                    patch.object(bulk_work, 'judge', side_effect=judged), \
                    patch.object(bulk, 'accept', return_value=([], {})), \
                    patch.object(bulk, 'scoring', lambda config: nullcontext()), \
                    patch.object(auto_advance, '_paused', return_value=False):
                return bulk_work._ask(view, current, jobs)
        rejected = (False, 'f 50.0% to 50.0%, g 60.0% to 100.0%', self.tried)
        # A request without an answer ends the round, which is gated and measured.
        self.assertEqual(run([(ANSWER, None, 'bulk-1'), (None, 'response failed', 'bulk-3')], [rejected]),
                         ['response failed'])
        self.assertEqual([(r['request'], r['name'], r['judged'], r.get('gated')) for r in self.merged()],
                         [('bulk-1', 'f', True, True), ('bulk-1', 'g', True, True),
                          ('bulk-3', 'f', False, True), ('bulk-3', 'g', False, True)])
        self.assertEqual(self.merged()[2]['reason'], 'response failed')
        # A lost build host ends the round before its gate: the records of its verdicts stay.
        (self.root/'state/bulk/tries.jsonl').unlink()
        with self.assertRaisesRegex(ReconError, 'build_host'):
            run([(ANSWER, None, 'bulk-1'), (ANSWER, None, 'bulk-2')], [rejected, ReconError('build_host lost')])
        self.assertEqual([(r['request'], r['name'], r['judged'], 'gated' in r) for r in self.merged()],
                         [('bulk-1', 'f', True, False), ('bulk-1', 'g', True, False)])
        # The answer which met the lost build host waits for the next pass, and so does its record.
        kept, = json.loads((self.root/bulk_work.KEPT).read_bytes())
        self.assertEqual(kept['request'], 'bulk-2')

    def test_an_accepted_build_reply_records_what_its_units_gained(self):
        job = dict(kind='build', target='build:a.cpp', name='a.cpp', stamp='s', units=['u'], tier='large', value=1.,
                   entry='a', held=100)
        self.planner.snapshot = snapshot([['f', 0x100, 40, 'different', 50.]])
        current = self.round()
        current.proposals.append((1., dict(id=0, changes={}), job, 'answer', 'bulk-1', {}, {}))
        with patch.object(bulk, 'accept', return_value=([0], {})):
            current.accept()
        after = snapshot([['f', 0x100, 40, 'exact', 100.]], exact={0x100: 40})
        with patch.object(bulk, 'measure', return_value=(after, dict(functions_exact=1, code_bytes_exact=40))):
            current.measure()
        record, = self.merged()
        self.assertEqual((record['target'], record['accepted'], record['judged'], record['gain']),
                         ('build:a.cpp', True, True, 40))
        # Its request left no rows and is accepted, but its records state its try: it is not placed again.
        (self.root/'state/usage.jsonl').write_text(json.dumps(dict(
            id='bulk-1/0', model='a', tier='large', kind='chat', input_tokens=1000, output_tokens=100, cost=0.01,
            tokens=1100, seconds=1)) + '\n')
        atomic_json(self.root/bulk_work.JOBS/'bulk-1/answer.json', dict(reply=dict(answer=ANSWER)))
        _, found, joins, _ = bulk_yield.records(self.root, sizes={})
        self.assertEqual([(t['target'], t['origin'], t['gain']) for t in found], [('build:a.cpp', 'record', 40)])
        self.assertEqual(joins, {'request: with records': 1})

    def test_a_planner_which_keeps_its_rows_in_memory_writes_no_records(self):
        self.planner.path = None
        current = self.round()
        current.unanswered(self.job, 'response failed', 'bulk-3')
        current.measure()
        self.assertFalse((self.root/'state/bulk/tries.jsonl').exists())


class Capped(unittest.TestCase):
    """The functions which the rule of the judge caps get no request, and the plan only reads their class."""

    def test_a_member_is_not_offered(self):
        rows = [['f', 0x100, 40, 'unverified', 98.], ['g', 0x200, 40, 'different', 60.]]
        planner = test_bulk.rules(snapshot=snapshot(rows), _absent=dict(u={}))
        capped = planner.capped = bulk_capped.Capped(planner.snapshot, None)
        capped.units = dict(u=dict(f=0x100))
        self.assertEqual([r[1] for r in planner.candidates()], ['g'])
        self.assertEqual(sorted(r[1] for j in planner.near() for r in j['functions']), ['g'])
        self.assertEqual(bulk_plan.left_out(planner), {'capped by the rule of the judge': dict(functions=1, bytes=40)})

    def test_the_planner_of_the_plan_judges_nothing_and_names_what_the_cache_lacks(self):
        rows = [['f', 0x100, 40, 'unverified', 98.]]
        planner = test_bulk.rules(snapshot=snapshot(rows), _absent=dict(u={}))
        folder = Path(self.enterContext(tempfile.TemporaryDirectory()))
        planner.capped = bulk_capped.Capped(planner.snapshot, None, folder)
        with patch.object(bulk_capped, 'members', side_effect=AssertionError('judged')):
            self.assertEqual(planner.members('u'), {})
        self.assertEqual((planner.capped.missing, list(folder.iterdir())), ({'u'}, []))
        self.assertEqual(bulk_plan.left_out(planner)['units whose class the cache does not hold'], dict(units=1))

    def test_the_model_leaves_out_the_tries_of_members(self):
        found = [dict(t, address=0x100) for t in tries(exact=1, count=50)]+[dict(t, address=0x200)
                                                                           for t in tries(exact=10**6, count=50)]
        everything, without = bulk_yield.Model(found), bulk_yield.Model(found, excluded={0x100})
        self.assertEqual((len(everything.tries), len(without.tries)), (100, 50))
        self.assertLess(without.chance(100, 70, 'first', 'text', 'a'), everything.chance(100, 70, 'first', 'text', 'a'))


class Value(unittest.TestCase):
    """A job is worth its expected exact bytes per million weighted tokens with its chosen entry."""

    def planner(self, rows, **fields):
        return test_bulk.rules(snapshot=snapshot(rows), tiers=TIERS, _absent=dict(u={}), **fields)

    def test_a_function_is_worth_its_size_times_its_chance(self):
        planner = self.planner([['f', 0x100, 100, 'different', 70.], ['g', 0x200, 100, 'different', 20.]])
        planner.model = bulk_yield.Model(tries(route='a', exact=2)+tries(route='b', exact=2))
        offered = {r[1]: r[0] for rows in planner.offer().values() for _, _, r in rows}
        self.assertAlmostEqual(offered['f'], 100*planner.model.chance(100, 70., 'first', 'text', 'a'))
        self.assertAlmostEqual(offered['g'], 100*planner.model.chance(100, 20., 'first', 'text', 'a'))
        job, = planner.near()
        functions = bulk_yield.job_functions(job, planner.history)
        self.assertIn(job['entry'], ('a', 'b'))
        self.assertAlmostEqual(job['value'], planner.model.value(functions, 'small', 'text', job['entry']))
        self.assertAlmostEqual(job['expected'], planner.model.expected_bytes(functions, 'text', job['entry']))
        self.assertAlmostEqual(job['cost'], planner.model.expected_cost('small', 'text', job['entry']))

    def test_a_job_costs_what_requests_of_its_size_cost(self):
        planner = test_bulk.rules(snapshot=snapshot([['f', 0x100, 100, 'different', 70.],
                                                     ['g', 0x200, 90, 'different', 60.]]),
                                  tiers=dict(TIERS, small=dict(TIERS['small'], models=['a'])), _absent=dict(u={}))
        found = [dict(t, request=f'r{n}', size=95) for n, t in enumerate(tries(route='a', exact=2, count=100))]
        requests = [dict(id=f'r{n}', tier='small', step='text', route='a', input=1000, output=100+n*10)
                    for n in range(100)]
        planner.model = bulk_yield.Model(found+[dict(t, request='big', size=2000) for t in tries(count=1)],
                                         requests+[dict(id='big', tier='small', step='text', route='a', input=9000,
                                                        output=5000)])
        job, = planner.near()
        self.assertEqual(job['entry'], 'a')
        self.assertAlmostEqual(job['cost'], planner.model.expected_cost('small', 'text', 'a', size=190))
        self.assertNotAlmostEqual(job['cost'], planner.model.expected_cost('small', 'text', 'a'))

    def test_a_round_which_accepted_replies_judges_the_capped_class_of_its_measure(self):
        self.enterContext(patch.object(bulk_work, 'log'))
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        planner = self.planner([['f', 0x100, 100, 'different', 70.]])
        planner.path = root/'attempts.json'
        planner.capped = bulk_capped.Capped(planner.snapshot, Path('/absent'), root)
        current = bulk_work.Round(SimpleNamespace(root=root, data=dict(tiers=TIERS)), planner,
                                  dict(functions_exact=0, code_bytes_exact=0))
        current.result['accepted'] = 1
        after = snapshot([['f', 0x100, 100, 'different', 80.]])
        loaded = []
        with patch.object(bulk, 'measure', return_value=(after, dict(functions_exact=0, code_bytes_exact=0))), \
                patch.object(bulk_capped.Capped, 'load', lambda self, keys: loaded.append((self.snapshot, keys))):
            current.measure()
            self.assertEqual(loaded, [])
            with patch.object(bulk, '_shared', object()):
                current.measure()
        self.assertEqual(loaded, [(after, ['u'])])

    def test_a_build_job_is_worth_the_shrunk_gain_of_the_build_tries_per_cost(self):
        builds = [dict(size=None, state='first', step='build', route='a', judged=True, gain=gain)
                  for gain in (0, 0, 0, 400)]
        model = bulk_yield.Model(builds, [dict(tier='large', step='build', route='a', input=10000, output=2000)])
        rate = (400+bulk_yield.K*100)/(4+bulk_yield.K)
        self.assertAlmostEqual(model.build_bytes('a'), rate)
        self.assertAlmostEqual(model.build_bytes('a', held=30), 30)
        self.assertAlmostEqual(model.build_value('large', 'a', 500), rate/((10000+5*2000)/1e6))

    def test_a_build_target_at_its_bound_is_reported_with_what_its_units_hold_back(self):
        snapshot = SimpleNamespace(builds=dict(u=dict(status='failed', errors='a.cpp:3: error: x')), scores={},
                                   units=dict(u=dict(origin='reference', record='33:1', name='src/a.cpp')), exact={})
        text = 'int a;\n'
        planner = test_bulk.rules(snapshot=snapshot, weights={'33:1': 700}, corpus=SimpleNamespace(
            text={'a.cpp': text}.get, config=SimpleNamespace(data={}), printed={}))
        stamp = digest([text, 'build', __import__('recon.bulk_build', fromlist=['RULE']).RULE])
        planner.history = {'build:a.cpp': [dict(stamp=stamp, outcome='0 of 1 files progressed.', answer='')]}
        self.assertEqual(len(planner.blockers()), 1)
        self.assertEqual(planner.bounded, {})
        planner.history['build:a.cpp'].append(dict(stamp=stamp, outcome='0 of 1 files progressed.', answer=''))
        self.assertEqual(planner.blockers(), [])
        self.assertEqual(planner.bounded, {'build:a.cpp': (1, 700)})
        self.assertEqual(bulk_plan.left_out(planner)['build targets at their bound'], dict(jobs=1, units=1, bytes=700))

    def test_a_build_target_goes_out_twice_at_one_state(self):
        planner = SimpleNamespace(history={'build:a.cpp': [dict(stamp='s')]*2, 'match:f': [dict(stamp='s')]*2})
        self.assertFalse(bulk_work.Planner.allowed(planner, 'build:a.cpp', 's'))
        self.assertTrue(bulk_work.Planner.allowed(planner, 'match:f', 's'))
        self.assertTrue(bulk_work.Planner.allowed(planner, 'build:a.cpp', 't'))


class Offer(unittest.TestCase):
    """Neither a percentage nor a size is cut; a least value ends the offer; exploring jobs get a share."""

    def test_large_and_far_functions_are_offered(self):
        rows = [['f', 0x100, 5000, 'different', 10.], ['g', 0x200, 20, 'different', 5.]]
        planner = test_bulk.rules(snapshot=snapshot(rows), _absent=dict(u={}))
        self.assertEqual(sorted(r[1] for j in planner.near() for r in j['functions']), ['f', 'g'])

    def test_the_least_value_ends_the_offer(self):
        rows = [['f', 0x100, 100, 'different', 70.]]
        planner = test_bulk.rules(snapshot=snapshot(rows), tiers=TIERS, _absent=dict(u={}))
        planner.model = bulk_yield.Model(tries(route='a', exact=2), [dict(tier='small', step='text', route='a',
                                                                         input=1000, output=100)])
        job, = planner.near()
        planner.least = job['value']*2
        self.assertEqual(planner.near(), [])
        self.assertEqual(planner.below, {('match:u', 'text', bulk_work._key('f', 0x100, False)): (1, 100)})
        self.assertEqual(bulk_plan.left_out(planner)['jobs below the least value'], dict(jobs=1, functions=1, bytes=100))
        planner.least = job['value']
        self.assertEqual(len(planner.near()), 1)
        self.assertEqual(planner.below, {})

    def test_exploring_jobs_take_every_fifth_place_best_first(self):
        jobs = [dict(target=f'm{n}', value=100-n, explore=False) for n in range(10)]
        jobs += [dict(target=f'e{n}', value=50-n, explore=True) for n in range(3)]
        planner = SimpleNamespace(explore=20)
        self.assertEqual([j['target'] for j in bulk_work.order(planner, jobs)],
                         ['m0', 'm1', 'm2', 'm3', 'e0', 'm4', 'm5', 'm6', 'm7', 'e1', 'm8', 'm9', 'e2'])
        planner.explore = 0
        self.assertEqual([j['target'] for j in bulk_work.order(planner, jobs)][-3:], ['e0', 'e1', 'e2'])
        # Jobs which no planner valued keep the order of their values.
        self.assertEqual([j['target'] for j in bulk_work.order(planner, [dict(target='x', value=1),
                                                                         dict(target='y', value=2)])], ['y', 'x'])

    def test_the_exploring_places_go_to_the_best_job_of_each_cell_first(self):
        jobs = [dict(target=f'm{n}', value=100-n, explore=False) for n in range(12)]
        jobs += [dict(target='a0', value=60, explore=True, cell='3001+ 0-40'),
                 dict(target='a1', value=59, explore=True, cell='3001+ 0-40'),
                 dict(target='b0', value=5, explore=True, cell='1-64 0-40')]
        self.assertEqual([j['target'] for j in bulk_work.order(SimpleNamespace(explore=20), jobs)
                          if j['explore']], ['a0', 'b0', 'a1'])

    def test_a_job_explores_where_its_bytes_lie_in_cells_with_few_judged_tries(self):
        rows = [['f', 0x100, 100, 'different', 70.], ['g', 0x200, 20, 'different', 10.]]
        planner = test_bulk.rules(snapshot=snapshot(rows), tiers=TIERS, _absent=dict(u={}))
        planner.model = bulk_yield.Model(tries(route='a', exact=2))
        self.assertEqual(planner.model.explored(100, 70.), 200)
        self.assertEqual(planner.model.explored(20, 10.), 0)
        job, = planner.near()
        # f's cell is measured and holds most of the expected bytes.
        self.assertFalse(job['explore'])
        planner = test_bulk.rules(snapshot=snapshot(rows[1:]), tiers=TIERS, _absent=dict(u={}))
        planner.model = bulk_yield.Model(tries(route='a', exact=2))
        job, = planner.near()
        self.assertEqual((job['explore'], job['cell']), (True, '1-64 0-40'))


class Entries(unittest.TestCase):
    """The entry of a job is chosen by measurement among the available entries of one capacity."""

    def config(self, models, tiers, paused=(), bounded=(), spent=()):
        config = SimpleNamespace(root=Path('/absent'), data=dict(models=models, tiers=tiers))
        for target, name, value in (
                (workers, 'scheduling', lambda config: dict(pauses={n: dict(until=4e9) for n in paused}, cursors={})),
                (usage, 'bound_reason', lambda config, name: 'bound' if name in bounded else None),
                (usage, 'budget_reason', lambda config, name: 'spent' if name in spent else None)):
            self.enterContext(patch.object(target, name, value))
        return config

    MODELS = dict(paid=dict(kind='chat', key='k', price_input=3., price_output=15.),
                  other=dict(kind='chat', key='k', price_input=1., price_output=5., batch=True, batch_price=.5),
                  free=dict(kind='chat', transport='command'),
                  spare=dict(kind='chat', transport='command', weight_input=2, weight_output=4))

    def test_the_candidates_share_the_capacity_of_the_first_available_entry(self):
        config = self.config(self.MODELS, dict(t=dict(models=['paid', 'other', 'free'])))
        self.assertEqual(bulk_work.choosable(config, ['paid', 'other', 'free']), ['paid', 'other'])
        self.assertEqual(bulk_work.choosable(config, ['free', 'paid']), ['free'])

    def test_a_paid_entry_at_its_bound_does_not_hold_the_tier(self):
        tiers = dict(t=dict(models=['paid', 'free']))
        config = self.config(self.MODELS, tiers, bounded={'paid'})
        self.assertEqual(bulk_work.choosable(config, ['paid', 'free']), ['free'])
        self.assertFalse(bulk_work._held(config, dict(tier='t', step='text')))
        self.assertEqual(bulk_work._entry(config, dict(tier='t')), 'free')
        config = self.config(self.MODELS, tiers, bounded={'paid'}, paused={'free'})
        self.assertTrue(bulk_work._held(config, dict(tier='t', step='text')))
        # An entry whose key cannot spend leaves its place to one which can, while one exists.
        config = self.config(self.MODELS, tiers, spent={'paid'})
        self.assertEqual(bulk_work.choosable(config, ['paid', 'free']), ['free'])
        config = self.config(self.MODELS, dict(t=dict(models=['paid'])), spent={'paid'})
        self.assertEqual(bulk_work.choosable(config, ['paid']), ['paid'])

    def test_one_entry_per_tier_is_the_choice_as_before(self):
        config = self.config(self.MODELS, dict(t=dict(models=['free'], batch=8, attempts=3)))
        planner = test_bulk.rules(snapshot=snapshot([['f', 0x100, 40, 'different', 70.]]), _absent=dict(u={}))
        planner.corpus.config = config
        planner.tier = lambda size: 't'
        job, = planner.near()
        self.assertEqual(job['entry'], 'free')

    def test_the_weights_are_prices_or_local_relative_weights(self):
        config = self.config(self.MODELS, {})
        self.assertEqual(bulk_work.weights(config), dict(paid=(3., 15.), other=(.5, 2.5), free=(1., 5.),
                                                         spare=(2, 4)))

    def test_the_weights_are_numbers_of_the_local_file(self):
        from recon.config import ReconError
        import sys
        local = dict(model='made-up-model', effort='deep', parallel=4, daily_requests=800)
        tiers = dict(large=dict(models=['text'], attempts=3, batch=1))

        def entry(**fields):
            return dict(kind='chat', transport='command', enabled=True, time_limit=60, efforts=['deep'],
                        argv=[sys.executable, '{model}', '{effort}'], stdin=True, answer='json', answer_key='result',
                        error_key='is_error', tokens_keys=['tokens'], limit_pattern='LIMIT', **local, **fields)
        for field, value, own in (('weight_input', -1, True), ('weight_output', 'x', True), ('weight_input', 2, False)):
            with self.subTest(field=field, value=value), self.assertRaisesRegex(
                    ReconError, f'{field}: set a number of at least 0 in the local file only'):
                workers.validate(dict(text=entry(**{field: value})), tiers,
                                 dict(models=dict(text=dict(local, **({field: value} if own else {})))))
        workers.validate(dict(text=entry(weight_input=2.5)), tiers, dict(models=dict(text=dict(local, weight_input=2.5))))

    def test_a_second_candidate_gets_its_exploring_share(self):
        rows = [[f'f{n}', 0x100*(n+1), 100, 'different', 70.] for n in range(40)]
        scores = {f'u{n}': [row] for n, row in enumerate(rows)}
        units = {k: dict(origin='reference', name=f'src/{k}.cpp') for k in scores}
        planner = test_bulk.rules(snapshot=SimpleNamespace(scores=scores, units=units, exact={}), tiers=TIERS,
                                  _absent={k: {} for k in scores})
        planner.model = bulk_yield.Model(tries(route='a', exact=2, count=400))
        chosen = Counter(job['entry'] for job in planner.near())
        # b has no tries in the cell: it is explored until its planned tries reach the bound of exploration. Its
        # planned tries are no measure, so then a, the measured one, takes the other jobs.
        self.assertEqual(chosen['b'], bulk_yield.EXPLORE)
        self.assertEqual(sum(chosen.values()), 40)
        self.assertEqual(planner.planned[('65-256', 'first', 'text', 'b')], chosen['b'])

    def test_ask_takes_the_chosen_entry_first_and_falls_back_to_the_others(self):
        config = SimpleNamespace(data=dict(models=dict(a=dict(kind='chat', transport='command'),
                                                       b=dict(kind='chat', transport='command')),
                                           tiers=dict(t=dict(models=['a', 'b']))))
        asked = []

        def command(config, tier, name, text):
            asked.append(name)
            return (None, bulk_work.PAUSED, False, None) if name == 'b' else ('answer', None, True, 'bulk-1')
        with patch.object(bulk_work, '_command', command):
            self.assertEqual(bulk_work.ask(config, 't', 'text', entry='b'), ('answer', None, 'bulk-1'))
            self.assertEqual(bulk_work.ask(config, 't', 'text'), ('answer', None, 'bulk-1'))
        self.assertEqual(asked, ['b', 'a', 'a'])

    def test_a_session_is_claimed_on_the_chosen_entry(self):
        config = SimpleNamespace(data=dict(tiers=dict(t=dict(sessions=['s1', 's2']))))
        free = dict(s1=1, s2=1)
        self.assertEqual(bulk_agent.claim(config, free, 't', 's2'), 's2')
        self.assertEqual(bulk_agent.claim(config, free, 't', 's2'), 's1')
        self.assertIsNone(bulk_agent.claim(config, free, 't'))


class MixedBatch(test_bulk_batch.BatchCase):
    """One batch holds jobs of several entries of one route, each sent with its own entry."""

    def test_the_jobs_of_one_route_go_in_one_batch_each_with_its_entry(self):
        self.config.data['tiers']['small']['models'] = ['direct', 'deep']

        class Chosen(test_bulk_batch.Planner):
            def select(self, count, held=None):
                jobs = [job for job in super().select(count, held) if job['kind'] == 'match']
                for n, job in enumerate(jobs):
                    job['entry'] = ('direct', 'deep')[n % 2]
                return jobs
        with patch.object(bulk_work, 'Planner', Chosen):
            self.assertEqual(self.advance()['jobs'], 3)
        batch, = self.service.posts()
        settings = self.config.data['models']
        self.assertEqual([r['params']['model'] for r in batch],
                         [settings['direct']['model'], settings['deep']['model'], settings['direct']['model']])


class ExploringShare(test_bulk_batch.BatchCase):
    """While measured jobs compete for the places of a round, its exploring jobs take their share of them. The
    places which the measured jobs leave free go to exploring jobs too, each cell up to the tries which it lacks
    to be measured, with the open ones counted."""

    @staticmethod
    def exploring(lacks, percent=20):
        """The planner of the fixture whose match jobs uf1 and uf2 explore, at the given share, and whose cell of
        their functions lacks this many judged tries."""
        class Exploring(test_bulk_batch.Planner):
            def select(self, count, held=None):
                jobs = super().select(count, held)
                self.explore = percent
                self.model = bulk_yield.Model(tries(size=10, percentage=90., count=bulk_yield.EXPLORE-lacks))
                for job in jobs:
                    job['explore'] = job['kind'] == 'match' and job['target'] != 'match:uf0'
                return jobs
        return Exploring

    def pass_of(self, lacks, percent=20):
        """One pass of at most five requests over the fixture: (jobs of its batch, claims, jobs, remaining)."""
        self.capacity = 5
        self.assertEqual(bulk_work.explorers(SimpleNamespace(explore=20), 5), 1)
        with patch.object(bulk_work, 'Planner', self.exploring(lacks, percent)):
            result = self.advance()
        batch, = self.service.posts()
        return len(batch), self.claims, result['jobs'], result['remaining']

    def test_a_round_gives_the_places_which_the_measured_jobs_leave_to_exploring_jobs(self):
        # The share of the round takes uf1, and uf2 takes a place which the measured jobs leave free.
        self.assertEqual(self.pass_of(bulk_yield.EXPLORE),
                         (4, ['match:uf0', 'match:uf1', 'build:b.h', 'match:uf2'], 4, 0))

    def test_the_tries_of_measured_jobs_count_in_the_cells_of_exploring_ones(self):
        # The function of uf0 lies in the cell of the others: of the two tries which the cell lacks uf0 holds one
        # and uf1 the other, so uf2 waits for their replies.
        self.assertEqual(self.pass_of(2), (3, ['match:uf0', 'match:uf1', 'build:b.h'], 3, 1))

    def test_a_pass_with_a_share_of_0_sends_no_exploring_job(self):
        self.assertEqual(self.pass_of(bulk_yield.EXPLORE, 0), (2, ['match:uf0', 'build:b.h'], 2, 2))

    CELLS = {'65-256 0-40': (100, 26), '1-64 0-40': (10, 0), '257-1024 0-40': (300, 28)}

    def stock(self, cells, measured=0, value=100.):
        """Jobs of the plan: measured ones, then exploring ones. cells: [(cell, jobs, functions of each)]."""
        jobs, address = [], 0x1000
        for n in range(measured):
            jobs.append(dict(kind='match', target=f'match:m{n}', tier='small', expected=1., value=value+50-n,
                             explore=False, functions=[(1., f'm{n}', address+n, 100, 70., 's')]))
        for cell, count, functions in cells:
            size = self.CELLS[cell][0]
            for n in range(count):
                address += 0x100
                jobs.append(dict(kind='match', target=f'match:{cell}:{n}', tier='small', expected=2., value=value-n,
                                 explore=True, cell=cell,
                                 functions=[(1., f'e{address+k}', address+k, size, 20., 's') for k in range(functions)]))
        return jobs

    def planner(self, percent=20):
        model = bulk_yield.Model([t for size, count in self.CELLS.values()
                                  for t in tries(size=size, percentage=20., count=count)]+tries(size=100, percentage=70.))
        return SimpleNamespace(explore=percent, yield_model=lambda: model)

    @staticmethod
    def open_tries(planner, jobs, waiting=()):
        """{cell: (open tries, tries which it lacks)} after the jobs and the waiting ones."""
        cells = bulk_work.Exploring(planner, waiting)
        for job in jobs:
            cells.add(job)
        return {cell: (count, cells.lacks[cell]) for cell, count in cells.open.items()}

    def round(self, planner, jobs, config=None):
        """The first round of the plan over the jobs in their order, and the jobs which it takes."""
        taken = []

        class Taking(bulk_work.Exploring):
            def __init__(self, planner, waiting=()):
                super().__init__(planner, waiting)
                self.taken = taken

            def add(self, job):
                getattr(self, 'taken', []).append(job)
                super().add(job)
        with patch.object(bulk_work, 'Exploring', Taking):
            found = bulk_plan.first_round(config or SimpleNamespace(), planner, bulk_work.order(planner, jobs))
        return found, taken

    def test_a_stock_of_exploring_jobs_alone_fills_the_round_up_to_the_bounds_of_its_cells(self):
        planner = self.planner()
        jobs = self.stock([('65-256 0-40', 10, 1), ('1-64 0-40', 5, 8), ('257-1024 0-40', 2, 3)])
        found, taken = self.round(planner, jobs)
        # The cells lack 4, 30 and 2 tries. A job of 3 functions is taken where its cell has no open try, else a
        # cell which lacks fewer tries than its jobs hold would never be asked; nothing more goes there.
        self.assertEqual(Counter(j.get('cell') for j in taken), {'65-256 0-40': 4, '1-64 0-40': 3, '257-1024 0-40': 1})
        self.assertEqual(self.open_tries(planner, taken), {'65-256 0-40': (4, 4), '1-64 0-40': (24, 30),
                                                           '257-1024 0-40': (3, 2)})
        self.assertEqual(found, dict(places=bulk_work.OPEN_JOBS, share=4, jobs=8, exploring=8, expected=16.,
                                     exploring_expected=16., held_back=9))
        # The same stock gives the same round.
        self.assertEqual(self.round(planner, jobs), (found, taken))

    def test_a_cell_never_holds_more_open_tries_than_it_lacks(self):
        planner = self.planner()
        jobs = self.stock([('65-256 0-40', 10, 1), ('1-64 0-40', 5, 3)], measured=3)
        found, taken = self.round(planner, jobs)
        self.assertEqual(self.open_tries(planner, taken), {'65-256 0-40': (4, 4), '1-64 0-40': (15, 30)})
        self.assertEqual((found['jobs'], found['exploring']), (12, 9))
        # The answers which wait to be judged again hold open tries of their cells.
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        waiting = self.stock([('65-256 0-40', 1, 3)])[0]
        atomic_json(root/bulk_work.KEPT, [dict(job=waiting, answer='a', request='r', carried=1)])
        found, taken = self.round(planner, jobs, SimpleNamespace(root=root))
        self.assertEqual(Counter(j.get('cell') for j in taken)['65-256 0-40'], 1)
        self.assertEqual(self.open_tries(planner, taken, [waiting])['65-256 0-40'], (4, 4))
        for n in range(1, len(taken)+1):
            # At no point of the round does a cell hold more than it lacks.
            self.assertTrue(all(o <= lack for o, lack in self.open_tries(planner, taken[:n], [waiting]).values()))

    def test_with_enough_measured_jobs_the_exploring_share_stays_its_percentage(self):
        planner = self.planner()
        jobs = self.stock([('1-64 0-40', 30, 1)], measured=30)
        found, taken = self.round(planner, jobs)
        self.assertEqual((found['jobs'], found['exploring'], found['share'], found['held_back']), (24, 4, 4, 0))
        # Every fifth place, as the order puts them.
        self.assertEqual([n for n, j in enumerate(taken) if j['explore']], [4, 9, 14, 19])
        planner = SimpleNamespace(explore=50, yield_model=planner.yield_model)
        self.assertEqual(self.round(planner, jobs)[0]['exploring'], 12)

    def test_a_share_of_0_sends_no_exploring_job(self):
        planner = self.planner(0)
        jobs = self.stock([('1-64 0-40', 30, 1)], measured=3)
        found, taken = self.round(planner, jobs)
        self.assertEqual((found['jobs'], found['exploring'], found['share']), (3, 0, 0))
        self.assertFalse(any(j['explore'] for j in taken))

    def test_the_plan_takes_its_first_round_with_its_share_and_the_free_places(self):
        jobs = [dict(kind='match', target=f'm{n}', tier='small', expected=1., explore=False) for n in range(3)]
        jobs += [dict(kind='match', target=f'e{n}', tier='small', expected=2., explore=True) for n in range(30)]
        planner = SimpleNamespace(explore=20)
        found = bulk_plan.first_round(SimpleNamespace(), planner, jobs)
        # Jobs without functions hold no tries, so no cell bounds them.
        self.assertEqual(found, dict(places=bulk_work.OPEN_JOBS, share=4, jobs=24, exploring=21, expected=45.,
                                     exploring_expected=42., held_back=0))

    def test_the_share_of_a_round(self):
        self.assertEqual([bulk_work.explorers(SimpleNamespace(explore=e), n) for e, n in
                          ((20, 24), (20, 96), (20, 3), (0, 24), (100, 24))], [4, 19, 1, 0, 24])


class FailedBatch(test_bulk_batch.BatchCase):
    """A batch request which brought no answer and cost nothing leaves its record, as an open one does."""

    def test_an_expired_or_refused_request_leaves_its_record(self):
        results = [test_bulk_batch.succeeded(), test_bulk_batch.errored('api_error'), dict(type='expired'),
                   test_bulk_batch.succeeded()]
        self.service.outcomes = lambda number, name: results[number]
        self.advance()
        records = {r['target']: r for r in bulk_yield._records(self.root)}
        self.assertEqual(sorted(records), ['build:b.h', 'match:f0', 'match:f1', 'match:f2'])
        self.assertEqual([(records[t]['judged'], records[t]['cost']) for t in ('match:f1', 'match:f2')],
                         [(False, 0), (False, 0)])
        self.assertEqual({t for t, r in records.items() if r.get('gated')}, set(records))


class Plan(unittest.TestCase):
    """The plan reports requests, functions, bytes, expected bytes and cost per tier, step and entry."""

    def test_the_plan_reports_entries_heads_bands_and_what_it_leaves_out(self):
        planner = test_bulk.Plan.planner(SimpleNamespace(), dict(TIERS, small=dict(TIERS['small'], max_code_bytes=99)))
        planner.model = bulk_yield.Model(tries(route='a', size=50, percentage=50, exact=2))
        with patch.object(bulk_plan, 'Measured', return_value=planner.snapshot), \
                patch.object(bulk_work, 'Planner', return_value=planner):
            report = bulk_plan.report(SimpleNamespace())
        self.assertEqual(set(report['entries']), {'small text a', 'small text b'} & set(report['entries']))
        self.assertTrue(report['entries'])
        row = next(iter(report['entries'].values()))
        self.assertEqual(set(row), {'requests', 'functions', 'bytes', 'expected', 'cost', 'exploring'})
        self.assertEqual(set(report['heads']), {'100', '200'})
        self.assertIn('name which the original does not hold', report['left_out'])
        self.assertEqual(sum(r['requests'] for r in report['stock'].values()),
                         sum(report['requests'].values()))
        self.assertEqual((report['least'], report['explore_percent']), (0, 20))
        # The first round takes its share of exploring jobs; the fixture has no recorded percentage.
        self.assertEqual(set(report['round']), {'places', 'share', 'jobs', 'exploring', 'expected',
                                                'exploring_expected', 'held_back'})
        self.assertEqual((report['round']['places'], report['round']['share']), (bulk_work.OPEN_JOBS, 4))
        self.assertLessEqual(report['round']['exploring'], report['round']['share'])
        self.assertEqual(report['percentages'], dict(recorded=200, tries=200))


# The expectations of this file are written for a round of 24 jobs over six open connections.
def setUpModule():
    from unittest import mock
    from recon import bulk_work as work
    global _ROUND
    _ROUND = [mock.patch.object(work, 'OPEN_JOBS', 24), mock.patch.object(work, 'OPEN_REQUESTS', 6)]
    for one in _ROUND:
        one.start()


def tearDownModule():
    for one in _ROUND:
        one.stop()


if __name__ == '__main__':
    unittest.main()
