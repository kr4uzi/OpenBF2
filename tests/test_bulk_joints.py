"""The planner with its packets and its values together: the jobs which a group is cut into are valued, given their
entries and ordered by the measured yield; several jobs of one file go into one selection by value; an answer which
waits for a later pass leaves its record once; the exploring share and the jobs below the least value count the
jobs as they are cut; whether a pass can send, and so whether its local steps have a time box, follows the entries
of a tier; and the plan reports the jobs, the build jobs it cannot show and the answers which wait."""
from contextlib import nullcontext
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_advance, bulk, bulk_plan, bulk_work, bulk_yield, usage, workers
from recon.util import atomic_json, digest
import test_bulk
from test_bulk_value import ANSWER, TIERS, snapshot, tries

# A tier of two candidate entries whose jobs hold two functions.
PAIRS = dict(small=dict(models=['a', 'b'], max_code_bytes=512, attempts=3, batch=2),
             large=dict(models=['a'], attempts=3, batch=1))
# The same with one entry.
ONE = dict(small=dict(models=['a'], max_code_bytes=512, attempts=3, batch=2),
           large=dict(models=['a'], attempts=3, batch=1))


def rows(sizes, prefix='f', percentage=70.):
    return [[f'{prefix}{n}', 0x100*(n+1)+(0x10000 if prefix != 'f' else 0), size, 'different', percentage]
            for n, size in enumerate(sizes)]


def costs(*routes):
    return [dict(tier='small', step='text', route=route, input=1000, output=100) for route in routes]


def planner_of(scores, model, tiers=ONE, **fields):
    """A planner of the units of scores, {unit: rows}, each unit the file src/<unit>.cpp, with the model."""
    units = {k: dict(origin='reference', name=f'src/{k}.cpp', record='33:1') for k in scores}
    found = SimpleNamespace(scores=scores, units=units, exact={}, builds={k: dict(status='ok') for k in scores})
    planner = test_bulk.rules(snapshot=found, tiers=tiers, _absent={k: {} for k in scores}, **fields)
    planner.model = model
    return planner


class Cut(unittest.TestCase):
    """The jobs of one group are valued and get their entries as the measured yield gives them."""

    def test_each_job_of_a_group_has_the_value_of_its_functions_with_its_entry(self):
        model = bulk_yield.Model(tries(route='a', exact=2)+tries(route='b', exact=4), costs('a', 'b'))
        planner = planner_of(dict(u=rows((120, 110, 100, 90, 80))), model, PAIRS)
        jobs = planner.near()
        self.assertEqual([[r[1] for r in job['functions']] for job in jobs], [['f0', 'f1'], ['f2', 'f3'], ['f4']])
        for job in jobs:
            functions = bulk_yield.job_functions(job, planner.history)
            self.assertIn(job['entry'], ('a', 'b'))
            self.assertAlmostEqual(job['value'], model.value(functions, 'small', 'text', job['entry']))
            self.assertAlmostEqual(job['expected'], model.expected_bytes(functions, 'text', job['entry']))
            self.assertFalse(job['explore'])
        # Each function of each job went through the choice of an entry with the counter of the plan.
        self.assertEqual(sum(planner.planned.values()), 5)

    def test_the_jobs_of_one_file_go_into_one_selection_by_value(self):
        model = bulk_yield.Model(tries(route='a', exact=2), costs('a'))
        planner = planner_of(dict(u=rows((200, 190, 120, 110)), v=rows((240,), 'g')), model)
        chosen = planner.select(10)
        # The second job of u is worth less than the job of v, which goes between the two.
        self.assertEqual([(job['target'], [r[1] for r in job['functions']]) for job in chosen],
                         [('match:u', ['f0', 'f1']), ('match:v', ['g0']), ('match:u', ['f2', 'f3'])])
        self.assertEqual([job['value'] for job in chosen], sorted((job['value'] for job in chosen), reverse=True))

    def test_a_job_which_loses_a_function_keeps_the_share_of_its_other_functions(self):
        model = bulk_yield.Model(tries(route='a', exact=2), costs('a'))
        # f0 is a function of both units: the job of u holds it, and the job of v keeps its other function.
        planner = planner_of(dict(u=rows((200, 190)), v=rows((200, 100), 'g')), model)
        planner.snapshot.scores['v'][0][0], planner.snapshot.scores['v'][0][1] = 'f0', 0x100
        whole, = [job for job in planner.near() if job['unit'] == 'v']
        first, second = planner.select(10)
        self.assertEqual(([r[1] for r in first['functions']], [r[1] for r in second['functions']]),
                         (['f0', 'f1'], ['g1']))
        share = whole['functions'][1][0]/sum(r[0] for r in whole['functions'])
        self.assertAlmostEqual(second['value'], whole['value']*share)
        self.assertAlmostEqual(second['expected'], whole['expected']*share)


class Below(unittest.TestCase):
    """The classes which the plan leaves out count the jobs as the group is cut."""

    def test_each_job_below_the_least_value_counts_and_only_those_of_the_last_selection(self):
        model = bulk_yield.Model(tries(route='a', exact=2), costs('a'))
        planner = planner_of(dict(u=rows((120, 110, 100))), model)
        values = sorted(job['value'] for job in planner.near())
        planner.least = values[-1]*2
        self.assertEqual(planner.select(10), [])
        self.assertEqual(bulk_plan.left_out(planner)['jobs below the least value'],
                         dict(jobs=2, functions=3, bytes=330))
        # A lower least value admits the first job. The other job is the one which stays below it.
        planner.least = values[-1]
        self.assertEqual(len(planner.select(10)), 1)
        self.assertEqual(bulk_plan.left_out(planner)['jobs below the least value'],
                         dict(jobs=1, functions=1, bytes=100))
        planner.least = 0
        self.assertEqual(len(planner.select(10)), 2)
        self.assertNotIn('jobs below the least value', bulk_plan.left_out(planner))

    def test_a_group_cut_anew_counts_only_its_new_jobs_below_the_least_value(self):
        model = bulk_yield.Model(tries(route='a', exact=2), costs('a'))
        planner = planner_of(dict(u=rows((120, 110, 100))), model)
        planner.least = max(job['value'] for job in planner.near())*2
        self.assertEqual(planner.select(10), [])
        # Once f0 is exact the group is cut anew into one job of f1 and f2.
        planner.snapshot.exact[0x100] = 120
        self.assertEqual(planner.select(10), [])
        self.assertEqual(bulk_plan.left_out(planner)['jobs below the least value'],
                         dict(jobs=1, functions=2, bytes=210))

    def test_the_jobs_of_a_group_which_explore_take_the_places_of_the_exploring_share(self):
        model = bulk_yield.Model(tries(route='a', exact=2), costs('a'))
        planner = planner_of(dict(v=rows((250, 240, 230, 220, 210, 200, 190, 180, 170, 160), 'g'),
                                  u=rows((70, 70, 70, 70), percentage=10.)), model, explore=20)
        selected = planner.select(10)
        # The two jobs of u explore. Of less value than every job of v, the first takes the fifth place.
        self.assertEqual([(job['unit'], job['explore']) for job in selected],
                         [('v', False)]*4+[('u', True), ('v', False), ('u', True)])

    def test_the_exploring_jobs_of_a_group_take_the_share_and_the_free_places_each_with_its_tries(self):
        # The tries measure the cell of 65-256 bytes at 60-80 %, not the one at 0-40 %, which lacks all 30 tries.
        # The first job of u takes the share of the round, and the others the places which v leaves free.
        for judged, found in ((0, (1, 4, 3, 0)), (28, (1, 2, 1, 2))):
            with self.subTest(judged=judged):
                model = bulk_yield.Model(tries(route='a', exact=2)+tries(route='a', percentage=10., count=judged),
                                         costs('a'))
                planner = planner_of(dict(u=rows((120, 110, 100, 90, 80, 70), percentage=10.), v=rows((100,), 'g')),
                                     model, explore=5)
                selected = planner.select(10)
                self.assertEqual([job['explore'] for job in selected if job['unit'] == 'u'], [True]*3)
                first = bulk_plan.first_round(SimpleNamespace(), planner, selected)
                # Where the cell lacks two tries, the first job of u holds them, and each other job of u its own two.
                self.assertEqual((first['share'], first['jobs'], first['exploring'], first['held_back']), found)


class Records(unittest.TestCase):
    """An answer which waits for a later pass leaves its record when that pass decides it, once."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root, data=dict(tiers=TIERS), parallel_jobs=1)
        self.scores = [['f', 0x100, 40, 'different', 50.], ['g', 0x200, 60, 'different', 60.]]
        self.planner = self.new(snapshot(self.scores))
        self.jobs = [dict(kind='match', target='match:u', unit='u', tier='small', step='text', value=value, entry='b',
                          functions=[(1., name, address, size, percentage, digest([name, percentage]))])
                     for value, (name, address, size, _, percentage) in zip((2., 1.), self.scores)]
        self.tried = dict(f=dict(after=100., difference=''), g=dict(after=100., difference=''))
        self.enterContext(patch.object(bulk_work, 'log'))
        self.enterContext(patch.object(bulk, 'scoring', lambda config: nullcontext()))
        for identity in ('bulk-1', 'bulk-2'):
            atomic_json(self.root/bulk_work.JOBS/identity/'request.json', dict(tier='small', runs=[dict(
                model='b', input_tokens=1000, output_tokens=100, cost=0.01)]))

    def new(self, found):
        planner = test_bulk.rules(snapshot=found, tiers=TIERS)
        planner.path = bulk.folder(self.config)/'attempts.json'
        planner.corpus.closure = lambda name: {name}
        planner.corpus.config = self.config
        return planner

    def round(self, planner):
        current = bulk_work.Round(self.config, planner, dict(functions_exact=0, code_bytes_exact=0))
        current.keep = lambda items: bulk_work._keep(self.config, items)
        return current

    def records(self):
        return [(r['request'], r['target'], r['accepted'], r.get('exact'), r['state'])
                for r in bulk_yield._records(self.root)]

    def test_a_reply_which_waits_for_another_of_its_file_is_recorded_by_the_pass_which_accepts_it(self):
        current = self.round(self.planner)
        # Both replies reach the file of unit u: the one of more value goes to the gate, the other one waits.
        current.proposals += [(2., dict(id=0, changes={'a.cpp': [dict(old='x', new='y')]}), self.jobs[0], ANSWER,
                               'bulk-1', dict(f=self.tried['f']), {}),
                              (1., dict(id=1, changes={'b.h': [dict(old='x', new='z')]}), self.jobs[1],
                               ANSWER.replace('a.cpp', 'b.h'), 'bulk-2', dict(g=self.tried['g']), {})]
        with patch.object(bulk, 'accept', side_effect=lambda found, items: ([i['id'] for i in items], {})):
            current.accept()
        after = snapshot(self.scores, exact={0x100: 40})
        with patch.object(bulk, 'measure', return_value=(after, dict(functions_exact=1, code_bytes_exact=40))):
            self.assertEqual(current.measure()[0], after)
        self.assertEqual(self.records(), [('bulk-1', 'match:f', True, True, 'first')])
        kept, = json.loads((self.root/bulk_work.KEPT).read_bytes())
        self.assertEqual((kept['request'], kept['carried']), ('bulk-2', 1))
        self.assertEqual(bulk_work.carried(self.config), {'match:g'})
        # The next pass judges it without a request on the corpus which the first left, and records it once, with
        # the state of its request.
        planner = self.new(after)
        with patch.object(bulk_work, 'judge', return_value=(True, 'g 60.0% to 100.0%', dict(g=self.tried['g']))), \
                patch.object(bulk, 'accept', side_effect=lambda found, items: ([i['id'] for i in items], {})), \
                patch.object(bulk, 'measure', return_value=(snapshot(self.scores, exact={0x100: 40, 0x200: 60}),
                                                            dict(functions_exact=2, code_bytes_exact=100))):
            result = bulk_work._resume(self.config, planner, dict(functions_exact=1, code_bytes_exact=40))
        self.assertEqual((result['jobs'], result['accepted'], result['carried']), (1, 1, 0))
        self.assertEqual(self.records(), [('bulk-1', 'match:f', True, True, 'first'),
                                          ('bulk-2', 'match:g', True, True, 'first')])
        self.assertFalse((self.root/bulk_work.KEPT).exists())
        record = [r for r in bulk_yield._records(self.root) if r['request'] == 'bulk-2'][0]
        self.assertEqual((record['entry'], record['percentage'], record['stamp'], record['gated']),
                         ('b', 60., digest(['g', 60.]), True))

    def test_a_build_reply_which_waits_leaves_no_record_of_an_accepted_try(self):
        build = dict(kind='build', target='build:a.cpp', name='a.cpp', stamp='s', units=['u'], tier='large',
                     value=1., entry='a', held=40)
        current = self.round(self.planner)
        current.proposals += [(2., dict(id=0, changes={'a.cpp': [dict(old='x', new='y')]}), self.jobs[0], 'answer 1',
                               'bulk-1', dict(f=self.tried['f']), {}),
                              (1., dict(id=1, changes={'a.cpp': [dict(old='q', new='r')]}), build, 'answer 2',
                               'bulk-2', {}, {})]
        with patch.object(bulk, 'accept', side_effect=lambda found, items: ([i['id'] for i in items], {})), \
                patch.object(bulk, '_merge', return_value=({}, {}, [])):
            current.accept()
        with patch.object(bulk, 'measure', return_value=(snapshot(self.scores, exact={0x100: 40}),
                                                         dict(functions_exact=1, code_bytes_exact=40))):
            current.measure()
        self.assertEqual([(t, accepted) for _, t, accepted, *_ in self.records()], [('match:f', True)])
        self.assertEqual([item['job']['target'] for item in current.carried], ['build:a.cpp'])


class Sendable(unittest.TestCase):
    """A pass can send while any candidate entry of a tier takes a request; then its local steps have a box."""

    MODELS = dict(a=dict(kind='chat', key='k', price_input=3., price_output=15., batch=True),
                  b=dict(kind='chat', key='k', price_input=1., price_output=5.))

    def planner(self, bounded=()):
        config = SimpleNamespace(root=Path('/absent'), data=dict(models=self.MODELS, tiers=PAIRS),
                                 automatic_remaining=lambda: 5)
        for target, name, value in (
                (workers, 'scheduling', lambda config: dict(pauses={}, cursors={})),
                (usage, 'bound_reason', lambda config, name: 'bound' if name in bounded else None),
                (usage, 'budget_reason', lambda config, name: None),
                (auto_advance, '_paused', lambda config: False)):
            self.enterContext(patch.object(target, name, value))
        planner = planner_of(dict(u=rows((120, 110, 100))), bulk_yield.Model(tries(route='a', exact=2), costs('a')),
                             PAIRS)
        planner.corpus.config = config
        return config, planner

    def test_a_tier_whose_first_entry_reached_its_bound_sends_by_the_next(self):
        for bounded, sendable, entries in (((), True, {'a', 'b'}), (('a',), True, {'b'}), (('a', 'b'), False, None)):
            with self.subTest(bounded=bounded):
                config, planner = self.planner(bounded)
                self.assertEqual(bulk_work._sendable(config, planner), sendable)
                if entries:
                    self.assertLessEqual({job['entry'] for job in planner.select(10)}, entries)
                self.assertEqual(bulk_work.Box(bulk_work.LOCAL_SECONDS if sendable else None, lambda: 0.).end,
                                 bulk_work.LOCAL_SECONDS if sendable else None)

    def test_the_test_leaves_the_choice_of_entries_of_the_pass_as_it_would_be(self):
        config, planner = self.planner()
        self.assertTrue(bulk_work._sendable(config, planner))
        self.assertEqual(sum(planner.planned.values()), 0)
        _, fresh = self.planner()
        self.assertEqual([job['entry'] for job in planner.select(10)], [job['entry'] for job in fresh.select(10)])
        # b has no tries: it is explored by the jobs of the pass.
        self.assertEqual({job['entry'] for job in fresh.select(10)}, {'b'})


class Plan(unittest.TestCase):
    """The plan reports several jobs of one file, the build jobs which it cannot show and the answers which
    wait."""

    def test_the_plan_shows_the_cut_jobs_the_unshown_build_jobs_and_the_waiting_answers(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        config = SimpleNamespace(root=root)
        model = bulk_yield.Model(tries(route='a', exact=2), costs('a'))
        planner = planner_of(dict(u=rows((120, 110, 100, 90, 80))), model)
        found = planner.snapshot
        found.stale = 0
        found.units['w'] = dict(origin='reference', name='src/w.cpp', record='33:2')
        found.builds['w'] = dict(status='failed', errors='w.cpp:1: error: x\n')
        planner.weights = {'33:2': 500}
        planner.corpus.text = {'w.cpp': 'int w;\n', 'u.cpp': 'int u;\n'}.get
        planner.corpus.config.root = root
        planner.holds = lambda job: False
        planner.prune = planner.shown = lambda job: job
        # The answer to f4 waits for the next pass, so no job holds f4.
        atomic_json(root/bulk_work.KEPT, [dict(job=dict(kind='match', target='match:u', unit='u', functions=[
            (1., 'f4', 0x500, 80, 70., digest(['f4', 70.]))]), answer='a', request='bulk-9', carried=1)])
        with patch.object(bulk_plan, 'Measured', return_value=found), \
                patch.object(bulk_work, 'Planner', return_value=planner):
            report = bulk_plan.report(config)
        self.assertEqual(report['selectable'], {'match small text': 2})
        self.assertEqual(report['entries']['small text a']['functions'], 4)
        self.assertEqual(report['unshown'], dict(functions=0, bytes=0, builds=1, build_bytes=500))
        self.assertEqual(report['waiting'], dict(answers=1, targets=1))
        self.assertEqual(sum(report['requests'].values()), sum(r['requests'] for r in report['stock'].values()))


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
