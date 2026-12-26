"""Rounds of the bulk stage with sessions of a stand-in client: a lost build host, sessions which end before a try,
the entries of a tier, the pause marker, the batch route beside sessions and the bounds of a round."""
from contextlib import nullcontext
import json
import sys
import threading
import time
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_advance, bulk, bulk_agent, bulk_batch, bulk_work, usage
from recon import workers as w
from recon.config import Config, ReconError
from test_bulk_agent import CLIENT, EDIT, HEADER, LOCAL, ORIGINAL, TRY, RoundCase, SessionCase, measured, table

ANSWER = 'FILE: A/F.cpp\n<<<<<<< SEARCH\n    return 1;\n=======\n    return 2;\n>>>>>>> REPLACE\n'
LOST = 'build_host: SSH exit 255: connection closed'
OVERLOADED = dict(type='system', subtype='api_retry', attempt=1, max_retries=10, retry_delay_ms=5000,
                  error_status=529, error='overloaded')


def scored(planner, job, changes, area):
    """A judge which accepts every reply and scores each function of its job."""
    return True, 'better', {r[1]: dict(after=100.0, difference='') for r in job['functions']}


def lost(*args):
    raise ReconError(LOST)


class Rounds(RoundCase):
    def run_round(self, config, jobs, report=measured, judge=scored, asked=(ANSWER, None, 'text-request'),
                  paused=lambda: False, plan=None, count=10, models=frozenset({'agent'}), gate=None,
                  align=lambda snapshot, planner: False, clock=time.monotonic):
        """advance() over the given jobs, with stand-ins for the build host and the text route. Return the result
        or the error of the pass, the planner, the ids of each call of the gate, and the stand-in of ask.

        align: the stand-in of each local step. clock: the clock of the pass."""
        plan = plan or self.Plan(self.root, jobs)
        plan.snapshot.scores = dict(u=[[r[1], r[2], r[3], 'different', r[4]] for j in jobs for r in j['functions']])
        config.automatic_models, config.parallel_jobs = models, 4
        config.automatic_remaining = lambda: count
        config.reserve_automatic_job = lambda identity, target: True
        accepted = []

        def accept(snapshot, items):
            accepted.append(sorted(i['id'] for i in items))
            return [i['id'] for i in items], {}
        with patch.object(bulk, 'measure', return_value=(plan.snapshot, dict(functions_exact=0, code_bytes_exact=0))), \
                patch.object(bulk_work, 'Planner', return_value=plan), \
                patch.object(bulk_work.bulk_lines, 'align', side_effect=align), \
                patch.object(bulk_work.bulk_counters, 'align', side_effect=align), \
                patch.object(bulk_work.bulk_join, 'align', side_effect=align), \
                patch.object(bulk_work.bulk_shared, 'align', side_effect=align), \
                patch.object(bulk_work.bulk_iostream, 'align', side_effect=align), \
                patch.object(bulk_work.bulk_context, 'align', side_effect=align), \
                patch.object(bulk_work.bulk_place, 'align', side_effect=align), \
                patch.object(auto_advance, '_paused', side_effect=lambda config: paused()), \
                patch.object(bulk, 'scoring', return_value=nullcontext()), \
                patch.object(bulk, 'accept', side_effect=gate or accept), patch.object(bulk_work, 'log'), \
                patch.object(bulk_work, 'judge', side_effect=judge), \
                patch.object(bulk_agent, 'report', side_effect=report), \
                patch.object(bulk_work, 'ask', **{'side_effect' if callable(asked) else 'return_value': asked}) as ask:
            try:
                result = bulk_work.advance(config, clock)
            except ReconError as error:
                result = error
        return result, plan, accepted, ask

    def marked(self, steps, *markers):
        """Session jobs with the given markers, then as many text jobs as steps[None] says, and the program of the
        stand-in client by marker."""
        steps = dict(steps)
        jobs = self.jobs(['session']*len(markers)+[None]*steps.pop(None, 0))
        for job, marker in zip(jobs, markers):
            job['text'] = job['text'].replace('SESSION', marker)
        self.program.write_text(json.dumps(steps))
        return jobs

    def kept(self):
        return json.loads((self.root/bulk_work.KEPT).read_text())

    def statuses(self, config):
        return sorted(r['status'] for r in usage.rows(config))


class Lost(Rounds):
    """A build host lost in one job of a round."""

    def test_the_answers_of_a_round_which_loses_the_build_host_are_evaluated_by_the_next_pass(self):
        config, _ = self.fixture()
        # Session A makes an accepted try and goes on working. The build host goes at the try of session B.
        jobs = self.marked({'SESSION-A': [EDIT, TRY, dict(sleep=30)], 'SESSION-B': [EDIT, TRY], None: 1},
                           'SESSION-A', 'SESSION-B')
        judged = threading.Event()

        def report(planner, job, changes, area):
            if job['target'] == 'match:1':
                judged.wait(10)
                raise ReconError(LOST)
            found = measured(planner, job, changes, area)
            judged.set()
            return found
        started = time.monotonic()
        result, plan, accepted, ask = self.run_round(config, jobs, report)
        self.assertIsInstance(result, ReconError)
        self.assertIn('SSH exit 255', str(result))
        # Session A ends at once, nothing reaches the gate, and no state gets a row.
        self.assertLess(time.monotonic()-started, 20)
        self.assertEqual((accepted, plan.notes), ([], []))
        self.assertEqual(self.statuses(config), ['failed', 'interrupted'])
        kept = self.kept()
        # The accepted try of session A and the text reply, each with its request.
        self.assertEqual(sorted((item['job']['target'], item['request'].startswith('bulk-')) for item in kept),
                         [('match:0', True), ('match:2', False)])
        self.assertEqual([item['answer'].count('return 2;') for item in kept], [1, 1])
        # The next pass evaluates and gates them before it sends or starts anything. Here it has nothing to send.
        # Both change the file of unit u, so the gate takes the first, and the second waits for the pass after.
        starts = len(self.marks('start'))
        result, plan, accepted, ask = self.run_round(config, jobs, plan=plan, count=0)
        self.assertEqual((result['status'], result['jobs'], result['accepted'], result['carried'], accepted,
                          ask.call_count), ('progress', 2, 1, 1, [[0]], 0))
        self.assertEqual([item['carried'] for item in self.kept()], [1])
        result, plan, accepted, ask = self.run_round(config, jobs, plan=plan, count=0)
        self.assertEqual((result['status'], result['jobs'], result['accepted'], accepted, ask.call_count),
                         ('progress', 1, 1, [[0]], 0))
        self.assertEqual(len(self.marks('start')), starts)
        self.assertFalse((self.root/bulk_work.KEPT).exists())
        self.assertEqual(sorted(t for t, *_ in plan.notes), ['match:f0', 'match:f2'])
        self.assertEqual({r['request'] for t in ('match:f0', 'match:f2') for r in plan.history[t]},
                         {item['request'] for item in kept})
        # An answer whose rows exist is not evaluated again.
        (self.root/bulk_work.KEPT).write_text(json.dumps(kept))
        result, plan, accepted, ask = self.run_round(config, jobs, plan=plan, count=0)
        self.assertEqual((result['jobs'], len(plan.notes), accepted), (0, 2, [[]]))

    def test_a_session_whose_later_try_loses_the_build_host_keeps_its_accepted_try(self):
        config, _ = self.fixture()
        jobs = self.marked({'SESSION': [EDIT, TRY, dict(edit=['work/A/F.cpp', 'return 2;', 'return 3;']), TRY]},
                           'SESSION')
        tries = []

        def report(planner, job, changes, area):
            tries.append(job['target'])
            if len(tries) > 1:
                raise ReconError(LOST)
            return measured(planner, job, changes, area)
        result, plan, accepted, _ = self.run_round(config, jobs, report, lost)
        self.assertIsInstance(result, ReconError)
        item, = self.kept()
        self.assertEqual((item['job']['target'], item['answer'].count('return 2;'), plan.notes), ('match:0', 1, []))

    def test_a_build_host_lost_at_the_gate_keeps_the_answers_which_the_judge_accepted(self):
        config, _ = self.fixture()
        result, plan, accepted, _ = self.run_round(config, self.jobs([None, None]), gate=lost)
        self.assertIsInstance(result, ReconError)
        self.assertEqual(sorted((item['job']['target'], item['request']) for item in self.kept()),
                         [('match:0', 'text-request'), ('match:1', 'text-request')])
        self.assertEqual(plan.notes, [])

    def test_answers_stay_kept_while_the_build_host_stays_lost(self):
        config, _ = self.fixture()
        kept = json.loads(json.dumps([dict(job=self.jobs([None])[0], answer=ANSWER, request='text-request')]))
        (self.root/bulk_work.KEPT).parent.mkdir(parents=True, exist_ok=True)
        (self.root/bulk_work.KEPT).write_text(json.dumps(kept))
        result, plan, accepted, ask = self.run_round(config, self.jobs([None]), judge=lost)
        self.assertIsInstance(result, ReconError)
        self.assertEqual((self.kept(), plan.notes, ask.call_count), (kept, [], 0))

    def test_a_kept_answer_whose_functions_are_gone_consumes_an_attempt(self):
        config, _ = self.fixture()
        job = self.jobs([None])[0]
        (self.root/bulk_work.KEPT).parent.mkdir(parents=True, exist_ok=True)
        (self.root/bulk_work.KEPT).write_text(json.dumps([dict(job=job, answer=ANSWER, request='text-request')]))
        other = dict(job, functions=[(1, 'other', 0x200, 20, 50.0, 's')])
        result, plan, accepted, _ = self.run_round(config, [other], count=0)
        self.assertEqual((result['jobs'], accepted), (1, [[]]))
        self.assertEqual([(t, o) for t, o, *_ in plan.notes],
                         [('match:f0', 'the source changed before this reply arrived')])


class Carried(Rounds):
    """Answers which did not go to the gate on their merits: one waited for another answer of its unit, or the gate
    refused it only because another accepted edit came first or because it could not try it alone."""

    @staticmethod
    def gate(reason, accepted=1):
        """A gate which accepts the first items it is given and refuses the others for the reason."""
        def accept(snapshot, items):
            ids = [i['id'] for i in items]
            return ids[:accepted], {n: reason for n in ids[accepted:]}
        return accept

    @staticmethod
    def answers(jobs, late=()):
        """A stand-in of ask whose answer to job n returns n+2 from function f or g of the file, so that the answers
        apply after each other, each with a request of its own. The answers to the jobs in late arrive last."""
        for n, job in enumerate(jobs):
            job['text'] += f'\njob {n}'

        def ask(view, tier, text):
            n = int(text.rsplit(' ', 1)[1])
            if n in late:
                time.sleep(.3)
            name = 'fg'[n]
            return (f'FILE: A/F.cpp\n<<<<<<< SEARCH\nint {name}()\n{{\n    return 1;\n=======\nint {name}()\n{{\n'
                    f'    return {n+2};\n>>>>>>> REPLACE\n', None, f'request-{n}')
        return ask

    def test_an_answer_which_waits_for_another_of_its_unit_writes_no_row_and_comes_again_without_a_request(self):
        config, _ = self.fixture()
        jobs = self.jobs([None, None])
        jobs[1]['value'] = .5
        result, plan, accepted, ask = self.run_round(config, jobs, asked=self.answers(jobs))
        # Both answers change the file of unit u. The one of more value goes to the gate alone.
        self.assertEqual((result['jobs'], result['accepted'], result['carried'], accepted, ask.call_count),
                         (2, 1, 1, [[0]], 2))
        self.assertEqual([t for t, *_ in plan.notes], ['match:f0'])
        item, = self.kept()
        self.assertEqual((item['job']['target'], item['carried'], item['request']), ('match:1', 1, 'request-1'))
        # The function waits for its answer: the selection leaves it to no other job.
        self.assertEqual(bulk_work.carried(config), {'match:f1'})
        # The next pass, in another process, tries it again before anything else. Here it sends nothing more.
        result, plan, accepted, ask = self.run_round(config, jobs, plan=plan, count=0)
        self.assertEqual((result['jobs'], result['accepted'], accepted, ask.call_count), (1, 1, [[0]], 0))
        self.assertEqual([t for t, *_ in plan.notes], ['match:f0', 'match:f1'])
        self.assertFalse((self.root/bulk_work.KEPT).exists())
        self.assertEqual(bulk_work.carried(config), set())

    def test_of_answers_of_equal_value_the_first_job_goes_to_the_gate(self):
        config, _ = self.fixture()
        jobs = self.jobs([None, None])
        # The answer to the first job arrives last.
        result, plan, accepted, _ = self.run_round(config, jobs, asked=self.answers(jobs, late={0}))
        self.assertEqual((accepted, [item['job']['target'] for item in self.kept()]), ([[0]], ['match:1']))

    def test_an_answer_carried_more_often_goes_to_the_gate_first(self):
        config, _ = self.fixture()
        jobs = self.jobs([None, None])
        answer = self.answers(jobs)
        kept = [dict(job=job, answer=answer(None, 'medium', job['text'])[0], request=f'request-{n}', carried=2-n)
                for n, job in enumerate(jobs)]
        jobs[1]['value'] = 5
        (self.root/bulk_work.KEPT).parent.mkdir(parents=True, exist_ok=True)
        (self.root/bulk_work.KEPT).write_text(json.dumps(kept))
        result, plan, accepted, _ = self.run_round(config, jobs, count=0)
        # The first was carried twice, the second of more value once.
        self.assertEqual((accepted, [(item['job']['target'], item['carried']) for item in self.kept()]),
                         ([[0]], [('match:1', 2)]))

    def test_an_answer_whose_blocks_overlap_an_accepted_edit_is_judged_again_from_its_answer(self):
        config, _ = self.fixture()
        jobs = self.jobs([None, None])
        answer = self.answers(jobs)
        plan = self.Plan(self.root, jobs)
        texts, gated = {'A/F.cpp': ORIGINAL, 'A/F.h': HEADER}, []
        plan.corpus.text = texts.get

        def gate(snapshot, items):
            """Accept every item and install its edits in the corpus."""
            gated.append(sorted(i['id'] for i in items))
            for item in items:
                for name, rows in item['changes'].items():
                    texts[name] = bulk.apply(texts[name], rows)[0]
            return [i['id'] for i in items], {}

        def judge(planner, job, changes, area):
            """As the trial does: blocks which do not apply fail before anything compiles."""
            failed = [n for n, rows in changes.items() if bulk.apply(planner.corpus.text(n), rows)[1]]
            if failed:
                raise ReconError('edit does not apply: '+'; '.join(n+': the search text does not occur' for n in failed))
            return scored(planner, job, changes, area)
        # Both answers change the body of f. The first goes to the gate, and the second waits without a row.
        result, plan, _, _ = self.run_round(config, jobs, plan=plan, judge=judge, gate=gate,
                                            asked=lambda view, tier, text: (
                                                answer(view, tier, text.replace('job 1', 'job 0'))[0], None, text[-5:]))
        self.assertEqual((result['carried'], gated, [t for t, *_ in plan.notes]), (1, [[0]], ['match:f0']))
        self.assertEqual([(item['job']['target'], item['carried']) for item in self.kept()], [('match:1', 1)])
        # The next pass judges its answer on the corpus which the first left. Its block searches for the body which
        # the first replaced, so nothing of it applies: the refusal is its row now, once.
        result, plan, _, ask = self.run_round(config, jobs, plan=plan, judge=judge, gate=gate, count=0)
        self.assertEqual((result['jobs'], result['accepted'], gated, ask.call_count), (1, 0, [[0], []], 0))
        self.assertEqual([(t, o.startswith('edit does not apply'), r) for t, o, _, r in plan.notes],
                         [('match:f0', False, 'job 0'), ('match:f1', True, 'job 1')])
        self.assertFalse((self.root/bulk_work.KEPT).exists())

    def test_an_answer_is_carried_a_bounded_number_of_times_and_then_refused(self):
        config, _ = self.fixture()
        reason = bulk_work.CONFLICTS[1]
        result, plan, _, _ = self.run_round(config, self.jobs([None]), gate=self.gate(reason, 0))
        self.assertEqual((result['carried'], plan.notes, self.kept()[0]['carried']), (1, [], 1))
        for carries in range(2, bulk_work.CARRIES+1):
            result, plan, _, _ = self.run_round(config, self.jobs([None]), plan=plan, count=0,
                                                gate=self.gate(reason, 0))
            self.assertEqual((result['carried'], plan.notes, self.kept()[0]['carried']), (1, [], carries))
        result, plan, _, _ = self.run_round(config, self.jobs([None]), plan=plan, count=0, gate=self.gate(reason, 0))
        self.assertEqual((result['carried'], [(t, o.endswith(reason)) for t, o, *_ in plan.notes]),
                         (0, [('match:f0', True)]))
        self.assertFalse((self.root/bulk_work.KEPT).exists())

    def test_another_refusal_writes_its_row_at_once(self):
        config, _ = self.fixture()
        reason = 'loses 1 exact functions or breaks 0 files'
        result, plan, _, _ = self.run_round(config, self.jobs([None]), gate=self.gate(reason, 0))
        self.assertEqual((result['carried'], [(t, o.split('. ', 1)[1]) for t, o, *_ in plan.notes]),
                         (0, [('match:f0', reason)]))
        self.assertFalse((self.root/bulk_work.KEPT).exists())

    def test_the_answers_which_wait_are_kept_before_the_first_row_is_written(self):
        config, _ = self.fixture()
        jobs = self.jobs([None, None])
        jobs[1]['value'] = .5
        seen = []
        plan = self.Plan(self.root, jobs)
        note = plan.note

        def noted(*args, **fields):
            seen.append([item['job']['target'] for item in self.kept()])
            note(*args, **fields)
        plan.note = noted
        self.run_round(config, jobs, plan=plan, asked=self.answers(jobs))
        self.assertEqual(seen, [['match:1']])

    def test_a_pass_which_tried_kept_answers_goes_on_to_its_requests(self):
        config, _ = self.fixture()
        job, other = self.jobs([None, None])
        (self.root/bulk_work.KEPT).parent.mkdir(parents=True, exist_ok=True)
        (self.root/bulk_work.KEPT).write_text(json.dumps([dict(job=job, answer=ANSWER, request='kept', carried=1)]))
        # The pass selects only the other job.
        result, plan, accepted, ask = self.run_round(config, [job, other], plan=self.Plan(self.root, [other]))
        self.assertEqual((result['status'], result['jobs'], result['accepted'], accepted, ask.call_count),
                         ('progress', 2, 2, [[0], [0]], 1))
        self.assertEqual([(t, r) for t, _, _, r in plan.notes], [('match:f0', 'kept'), ('match:f1', 'text-request')])


class Box(Rounds):
    """The time box of the local steps."""

    def test_the_local_steps_keep_a_time_box_only_while_the_pass_can_send(self):
        config, _ = self.fixture()
        now, seen = [1000.0], []

        def align(snapshot, planner):
            box = bulk_work.boxed(snapshot)
            seen.append((box.end, box.over()))
            now[0] += 60
            return False
        for case, count, paused in (('sends', 10, False), ('no requests left', 0, False), ('paused', 10, True)):
            with self.subTest(case=case):
                seen.clear()
                plan = self.Plan(self.root, self.jobs([None]))
                # The steps get the box through the configuration of the corpus.
                plan.corpus.config = config
                self.run_round(config, plan.jobs, plan=plan, count=count, paused=lambda: paused, align=align,
                               clock=lambda: now[0])
                start = now[0]-60*len(seen)
                if case == 'sends':
                    # Two steps fit into the box. The pass finds it over before the third, which does not start.
                    self.assertEqual(seen, [(start+bulk_work.LOCAL_SECONDS, False)]*2)
                else:
                    self.assertEqual(seen, [(None, False)]*(0 if paused else len(bulk_work.LOCAL_STEPS)))

    def test_a_held_tier_has_no_box(self):
        config, _ = self.fixture()
        plan = self.Plan(self.root, self.jobs([None]))
        plan.corpus.config, seen = config, []
        with patch.object(bulk_work, '_held', return_value=True), patch.object(bulk_work.time, 'sleep'):
            self.run_round(config, plan.jobs, plan=plan,
                           align=lambda snapshot, planner: seen.append(bulk_work.boxed(snapshot).end))
        self.assertEqual(seen, [None]*len(bulk_work.LOCAL_STEPS))

    def test_the_box_reads_only_the_clock_it_is_given(self):
        ticks = iter([5.0, 6.0, 125.0])
        box = bulk_work.Box(120, lambda: next(ticks))
        self.assertEqual((box.end, box.over(), box.over()), (125.0, False, True))
        self.assertFalse(bulk_work.Box(None, lambda: self.fail('no clock without seconds')).over())


class Turns(unittest.TestCase):
    """The order of the local steps: every step in an unbounded pass, in turn across bounded passes."""
    NAMES = ['bulk_lines', 'bulk_counters', 'bulk_join', 'bulk_shared', 'bulk_iostream', 'bulk_context', 'bulk_place']

    def setUp(self):
        import tempfile
        from pathlib import Path
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root)
        self.now, self.calls, self.paused = [0.0], [], False
        # The seconds each step takes and what it returns, by name.
        self.seconds, self.changes = dict.fromkeys(self.NAMES, 10.0), dict.fromkeys(self.NAMES, 0)

    def run_steps(self, seconds=None):
        """local_steps() under a box of these seconds, or without an end; the names of the steps and of the
        measurements in the order in which they ran."""
        del self.calls[:]

        def step(name):
            def align(snapshot, planner):
                self.calls.append(name)
                self.now[0] += self.seconds[name]
                return self.changes[name]
            return patch.object(getattr(bulk_work, name), 'align', side_effect=align)
        box = bulk_work.Box(seconds, lambda: self.now[0])
        with patch.object(bulk, 'measure', side_effect=lambda config: self.calls.append('measure') or ('s', 'b')), \
                patch.object(bulk_work, 'Planner', side_effect=lambda snapshot: 'p'), \
                patch.object(auto_advance, '_paused', side_effect=lambda config: self.paused), \
                step('bulk_lines'), step('bulk_counters'), step('bulk_join'), step('bulk_shared'), \
                step('bulk_iostream'), step('bulk_context'), step('bulk_place'):
            result = bulk_work.local_steps(self.config, 'snapshot', 'before', 'planner', box)
        self.assertIs(self.config.local_box, box)
        return result

    def turn(self):
        path = self.root/bulk_work.TURN
        return json.loads(path.read_text())['last'] if path.exists() else None

    def test_the_steps_are_the_seven_of_a_pass_in_their_order(self):
        self.assertEqual([s.__name__ for s in bulk_work.LOCAL_STEPS], ['recon.'+n for n in self.NAMES])

    def test_an_unbounded_pass_runs_every_step_in_order_and_starts_the_turn_anew(self):
        (self.root/bulk_work.TURN).parent.mkdir(parents=True)
        (self.root/bulk_work.TURN).write_text(json.dumps(dict(last='bulk_join')))
        self.seconds = dict.fromkeys(self.NAMES, 1000.0)
        self.changes['bulk_context'] = 1
        self.assertEqual(self.run_steps(), ('s', 'b', 'p'))
        # A step which changed something is measured before the next one.
        self.assertEqual(self.calls, self.NAMES[:6]+['measure', 'bulk_place'])
        self.assertIsNone(self.turn())
        # A bounded pass after it starts with the first step.
        self.changes['bulk_context'] = 0
        self.run_steps(1500)
        self.assertEqual((self.calls, self.turn()), (self.NAMES[:2], 'bulk_counters'))
        self.assertEqual(self.run_steps(None), ('snapshot', 'before', 'planner'))
        self.assertEqual(self.calls, self.NAMES)
        self.assertIsNone(self.turn())

    def test_the_next_bounded_pass_starts_after_the_step_which_started_last(self):
        self.seconds = dict.fromkeys(self.NAMES, 50.0)
        # Each pass starts the steps at 0, 50 and 100 seconds of its box of 120; the fourth would start after it.
        for expected in (self.NAMES[0:3], self.NAMES[3:6], self.NAMES[6:]+self.NAMES[:2], self.NAMES[2:5]):
            self.run_steps(120)
            self.assertEqual(self.calls, expected)
            self.assertEqual(self.turn(), expected[-1])

    def test_within_seven_bounded_passes_every_step_has_started(self):
        # The first step of each pass takes the whole box, so no second one starts.
        self.seconds = dict.fromkeys(self.NAMES, 500.0)
        started = []
        for _ in self.NAMES:
            self.run_steps(bulk_work.LOCAL_SECONDS)
            self.assertEqual(len(self.calls), 1)
            started += self.calls
        self.assertEqual(started, self.NAMES)
        self.run_steps(bulk_work.LOCAL_SECONDS)
        self.assertEqual(self.calls, ['bulk_lines'])

    def test_a_bounded_pass_starts_one_step_even_when_its_box_ended(self):
        self.run_steps(0)
        self.assertEqual((self.calls, self.turn()), (['bulk_lines'], 'bulk_lines'))
        self.run_steps(0)
        self.assertEqual((self.calls, self.turn()), (['bulk_counters'], 'bulk_counters'))

    def test_the_turn_is_written_before_the_step_starts(self):
        def fail(snapshot, planner):
            self.assertEqual(self.turn(), 'bulk_lines')
            raise ReconError('the step fails')
        with patch.object(bulk_work.bulk_lines, 'align', side_effect=fail), \
                patch.object(auto_advance, '_paused', return_value=False), self.assertRaises(ReconError):
            bulk_work.local_steps(self.config, 'snapshot', 'before', 'planner', bulk_work.Box(120, lambda: 0.))
        self.assertEqual(self.turn(), 'bulk_lines')
        self.run_steps(15)
        self.assertEqual(self.calls, ['bulk_counters', 'bulk_join'])

    def test_a_missing_or_broken_turn_file_means_the_first_step(self):
        path = self.root/bulk_work.TURN
        for data in (None, b'', b'{', b'\xff', b'[]', b'"bulk_join"', b'{}', b'{"last": "bulk_missing"}',
                     b'{"last": null}', b'{"last": ["bulk_join"]}', b'{"last": "recon.bulk_join"}'):
            with self.subTest(data=data):
                path.unlink(missing_ok=True)
                if data is not None:
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_bytes(data)
                self.run_steps(15)
                self.assertEqual(self.calls, ['bulk_lines', 'bulk_counters'])
                self.assertEqual(self.turn(), 'bulk_counters')

    def test_a_pause_holds_every_step_and_leaves_the_turn(self):
        self.run_steps(15)
        self.paused = True
        for seconds in (120, None):
            with self.subTest(seconds=seconds):
                self.assertEqual(self.run_steps(seconds), ('snapshot', 'before', 'planner'))
                self.assertEqual((self.calls, self.turn()), ([], 'bulk_counters'))
        self.paused = False
        self.run_steps(15)
        self.assertEqual(self.calls, ['bulk_join', 'bulk_shared'])


class Together(unittest.TestCase):
    """Two replies to one file which the judge accepts alone, but whose edits together undo what the first made
    exact. The gate refuses only the loss of functions which were exact before the round."""
    OLD = [['f0', 0x100, 100, 'different', 90.0], ['f1', 0x200, 100, 'different', 95.0]]
    # The scores of unit u by the replies applied: r1 makes f1 exact, r2 improves f0, and both together move the
    # registers of f1, which stops being exact.
    SCORES = {frozenset(): OLD,
              frozenset({'r1'}): [['f0', 0x100, 100, 'different', 90.0], ['f1', 0x200, 100, 'exact', 100.0]],
              frozenset({'r2'}): [['f0', 0x100, 100, 'different', 97.0], ['f1', 0x200, 100, 'different', 95.0]],
              frozenset({'r1', 'r2'}): [['f0', 0x100, 100, 'different', 97.0], ['f1', 0x200, 100, 'different', 96.0]]}
    TEXT = 'int f0() { return 0; }\nint f1() { return 1; }\n'
    R1 = {'a.cpp': [dict(old='return 1;', new='return 1 ;')]}
    R2 = {'a.cpp': [dict(old='return 0;', new='return 0 ;')]}

    def snapshot(self, applied):
        scores = dict(u=self.SCORES[applied])
        text = bulk.apply(self.TEXT, [e for name in sorted(applied) for e in getattr(self, name.upper())['a.cpp']])[0]
        corpus = SimpleNamespace(config=SimpleNamespace(root=self.root), text={'a.cpp': text}.get,
                                 closure=lambda name: {'src/a.cpp'})
        return SimpleNamespace(corpus=corpus, units=dict(u=dict(name='src/a.cpp', origin='reference')),
                               builds=dict(u=dict(status='ok', folder=self.root)), scores=scores,
                               exact=bulk.exact(scores), applied=applied)

    def which(self, snapshot, changes):
        """The replies whose edits the trial holds, with those which the snapshot holds."""
        rows = changes.get('a.cpp', [])
        return snapshot.applied | {n for n in ('r1', 'r2') if getattr(self, n.upper())['a.cpp'][0] in rows}

    def test_a_reply_cannot_undo_in_the_gate_what_another_reply_of_its_round_made_exact(self):
        import tempfile
        from pathlib import Path
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        tried, saved = [], []

        def trial(snapshot, changes, area, units=None, keep=False):
            applied = frozenset(self.which(snapshot, changes))
            tried.append(sorted(applied-snapshot.applied))
            builds = dict(u=dict(status='ok', folder=self.root))
            return dict(u=snapshot.units['u']), builds, dict(u=self.SCORES[applied])
        for module, name, value in ((bulk, 'trial', trial), (bulk, 'folder', lambda *a: self.root),
                                    (bulk, 'save_edits', lambda config, merged: saved.append(merged)),
                                    (bulk, 'log', lambda *a, **k: None), (bulk_work, 'log', lambda *a, **k: None),
                                    (bulk_work, '_tried', lambda *a: {}),
                                    (bulk_work.bulk_rules, 'added', lambda *a: None),
                                    (bulk_work.bulk_rules, 'structure', lambda *a: None)):
            self.enterContext(patch.object(module, name, value))
        rows = []
        planner = SimpleNamespace(snapshot=self.snapshot(frozenset()), spared=lambda key, row: False,
                                  note=lambda target, stamp, outcome, *a, **k: rows.append((target, outcome)))
        planner.corpus = planner.snapshot.corpus
        jobs = [dict(kind='match', target='match:u', unit='u', value=value, tier='small', step='text',
                     functions=[(1., name, address, 100, percentage, 's')])
                for value, name, address, percentage in ((2., 'f1', 0x200, 95.0), (1., 'f0', 0x100, 90.0))]
        current = bulk_work.Round(SimpleNamespace(root=self.root), planner, dict(functions_exact=0, code_bytes_exact=0))
        for n, (job, changes) in enumerate(zip(jobs, (self.R1, self.R2))):
            good, detail, _ = bulk_work.judge(planner, job, changes, self.root)
            self.assertTrue(good, detail)
            current.proposals.append((job['value'], dict(id=n, changes=changes), job, 'answer', f'r{n+1}', {}, {}))
        tried.clear()
        current.accept()
        # Only the first went to the gate. The second still applies after it and waits for the next pass.
        self.assertEqual((tried, [dict(m) for m in saved], current.result['accepted']), ([['r1']], [self.R1], 1))
        self.assertEqual([item['request'] for item in current.carried], ['r2'])
        # The next pass judges it on the corpus which the first left, and the judge protects what it made exact.
        planner.snapshot = self.snapshot(frozenset({'r1'}))
        self.assertEqual(bulk_work.judge(planner, jobs[1], self.R2, self.root)[:2],
                         (False, 'breaks functions which matched: f1'))


class Overlapping(unittest.TestCase):
    """Answers to one header, each better alone, whose blocks overlap: they share the block which makes a exact,
    and each has one of its own. The gate takes one, and the next passes judge the others again from their answers
    on the corpus which the accepted edits leave. A block which searches for text which an accepted edit replaced
    does not apply there and costs no compilation, and the rest of the answer is judged on its own. The judge,
    the reading of replies, the retry without the blocks which do not apply, the gate and the keeping of answers
    are the stage's own; the compiler is made up: a function is exact where its line holds /*ok*/, else at 60 %
    and 10 % more for each /*+*/."""
    HEADER = 'struct S {\n  int a() { return 1; }\n  int b() { return 2; }\n  int c() { return 3; }\n};\n'
    A, B, C = '  int a() { return 1; }', '  int b() { return 2; }', '  int c() { return 3; }'

    @staticmethod
    def block(old, marks):
        return f'FILE: h.h\n<<<<<<< SEARCH\n{old}\n=======\n{old.replace("; }", "; "+marks+" }")}\n>>>>>>> REPLACE\n'

    def answers(self):
        """(request, value, functions of its job, answer): X1 and X2 make a exact and b better, each in its own
        way; X3 makes c exact and X4 c better, both with the block of a."""
        exact = self.block(self.A, '/*ok*/')
        return [('X1', 4., 'ab', exact+self.block(self.B, '/*+*/')),
                ('X2', 3., 'ab', exact+self.block(self.B, '/*+*/ /*+*/')),
                ('X3', 2., 'ca', self.block(self.C, '/*ok*/')+exact),
                ('X4', 1., 'ca', self.block(self.C, '/*+*/')+exact)]

    def setUp(self):
        import tempfile
        from pathlib import Path
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.texts, self.history, self.rows, self.compiled = {'h.h': self.HEADER}, {}, [], 0
        for module, name, value in (
                (bulk, 'trial', self.trial), (bulk, 'save_edits', self.save),
                (bulk, 'measure', lambda config: (self.snapshot(), dict(functions_exact=0, code_bytes_exact=0))),
                (bulk, 'scoring', lambda config: nullcontext()), (bulk, 'log', lambda *a, **k: None),
                (bulk_work, 'log', lambda *a, **k: None), (bulk_work.bulk_rules, 'added', lambda *a: None),
                (bulk_work.bulk_rules, 'structure', lambda *a: None),
                (bulk_work, '_tried', lambda planner, job, path, rows: {
                    r[1]: dict(after=rows[r[1]][4], difference='') for r in job['functions'] if r[1] in rows}),
                (bulk_work, 'ask', lambda *a, **k: self.fail('a request'))):
            self.enterContext(patch.object(module, name, value))

    def scores(self, text):
        rows = []
        for n, name in enumerate('abc'):
            line = next(line for line in text.split('\n') if f'int {name}()' in line)
            rows.append([name, 0x100+0x10*n, 100, 'exact', 100.0] if '/*ok*/' in line else
                        [name, 0x100+0x10*n, 100, 'different', 60.0+10*line.count('/*+*/')])
        return rows

    def snapshot(self):
        corpus = SimpleNamespace(config=SimpleNamespace(root=self.root), text=self.texts.get, printed={},
                                 closure=lambda name, overlay=None: {'src/u.cpp', 'src/h.h'})
        scores = dict(u=self.scores(self.texts['h.h']))
        return SimpleNamespace(corpus=corpus, units=dict(u=dict(name='src/u.cpp', origin='reference')),
                               scores=scores, exact=bulk.exact(scores), builds=dict(u=dict(status='ok', folder=self.root)))

    def trial(self, snapshot, changes, area, units=None, *, keep=False):
        """As the trial does, blocks which do not apply fail before anything compiles."""
        texts, failed = dict(self.texts), []
        for name, rows in changes.items():
            text, stale = bulk.apply(texts.get(name), rows)
            if stale or text is None:
                failed.append(name+': the search text does not occur once')
            texts[name] = text
        if failed:
            raise ReconError('edit does not apply: '+'; '.join(sorted(failed)))
        self.compiled += 1
        return dict(u=snapshot.units['u']), dict(u=dict(status='ok', folder=self.root)), dict(u=self.scores(texts['h.h']))

    def save(self, config, merged):
        for name, rows in merged.items():
            self.texts[name] = bulk.apply(self.texts[name], rows)[0]

    def planner(self):
        snapshot = self.snapshot()

        def note(target, stamp, outcome, answer='', final=False, request=None, **fields):
            self.rows.append((target, request, outcome))
            self.history.setdefault(target, []).append(dict(stamp=stamp, outcome=outcome, request=request))

        def bodies(name, unit, several=False):
            return [('h.h', n, n) for n, line in enumerate(self.texts['h.h'].split('\n')) if f'int {name}()' in line]
        return SimpleNamespace(snapshot=snapshot, corpus=snapshot.corpus, history=self.history, path=None, note=note,
                               spared=lambda key, row: False, _bodies=bodies)

    def exact(self):
        return ''.join(r[0] for r in self.scores(self.texts['h.h']) if r[3] == 'exact')

    def passes(self):
        """The first pass judges the four answers; each later one judges the answers which wait. Returns per pass
        (accepted, carried, compilations, exact functions after it, the most times an answer waits)."""
        config = SimpleNamespace(root=self.root, parallel_jobs=1)
        before, passes = dict(functions_exact=0, code_bytes_exact=0), []
        planner = self.planner()
        current = bulk_work.Round(config, planner, before)
        for n, (request, value, names, answer) in enumerate(self.answers()):
            rows = {r[0]: r for r in planner.snapshot.scores['u']}
            job = dict(kind='match', target='match:u', unit='u', value=value, tier='small', step='text',
                       functions=[(value, f, rows[f][1], rows[f][2], rows[f][4], 's') for f in names])
            current.evaluate(n, job, answer, request)
        current.keep = lambda items: bulk_work._keep(config, items)
        current.accept()
        current.measure()
        result = current.result
        while True:
            kept = bulk_work._kept(config)
            passes.append((result['accepted'], result['carried'], self.compiled, self.exact(),
                           max((item['carried'] for item in kept), default=0)))
            if not kept or len(passes) > bulk_work.CARRIES+2:
                return passes
            self.compiled = 0
            result = bulk_work._resume(config, self.planner(), before)

    def test_the_next_passes_keep_the_gain_of_an_answer_which_overlaps_an_accepted_one(self):
        passes = self.passes()
        # X1 goes to the gate, the others wait. X2 has nothing left which applies: refused, without compiling.
        # X3 and X4 are better without the block of a; X3 goes first, and X4 waits again. Then nothing of X4
        # applies. Each answer leaves its rows once, and what one pass made exact stays exact.
        self.assertEqual(passes, [(1, 3, 5, 'a', 1), (1, 1, 3, 'ac', 2), (0, 0, 0, 'ac', 0)])
        self.assertEqual(len(self.rows), len({(t, r) for t, r, _ in self.rows}))
        self.assertEqual({(t, r): o.split('. ')[-1] if '%' in o else o[:19] for t, r, o in self.rows},
                         {('match:a', 'X1'): 'The reply was accepted.', ('match:b', 'X1'): 'The reply was accepted.',
                          ('match:a', 'X2'): 'edit does not apply', ('match:b', 'X2'): 'edit does not apply',
                          ('match:c', 'X3'): 'The reply was accepted.', ('match:a', 'X3'): 'edit does not apply',
                          ('match:c', 'X4'): 'edit does not apply', ('match:a', 'X4'): 'edit does not apply'})
        self.assertFalse((self.root/bulk_work.KEPT).exists())

    def test_an_answer_which_overlaps_waits_no_more_often_than_the_bound(self):
        with patch.object(bulk_work, 'CARRIES', 1):
            passes = self.passes()
        # X4 waits again in the second pass, beyond the bound: the verdict of the gate is the row of c, and a has
        # the row of the trial which left out its block.
        self.assertEqual(passes, [(1, 3, 5, 'a', 1), (1, 0, 3, 'ac', 0)])
        self.assertEqual(len(self.rows), len({(t, r) for t, r, _ in self.rows}))
        self.assertEqual({t: o.split('. ')[-1] if '%' in o else o[:19] for t, r, o in self.rows if r == 'X4'},
                         {'match:c': bulk_work.WAITS, 'match:a': 'edit does not apply'})
        self.assertFalse((self.root/bulk_work.KEPT).exists())


class Reads(unittest.TestCase):
    """Which proposals of a round go to the gate together: those whose files no unit of an earlier one reads, and
    whose units read no file which an earlier one changes."""

    def round(self, root, values):
        """A round of two proposals: p0 for unit u changes the header h.h which both units read, p1 for unit v
        changes v.cpp. values gives the value of each."""
        reads = {'src/u.cpp': {'src/u.cpp', 'src/h.h'}, 'src/v.cpp': {'src/v.cpp', 'src/h.h'}}
        corpus = SimpleNamespace(text={'h.h': 'int h;\n', 'v.cpp': 'int v;\n'}.get, closure=reads.get)
        snapshot = SimpleNamespace(corpus=corpus, units=dict(u=dict(name='src/u.cpp'), v=dict(name='src/v.cpp')))
        planner = SimpleNamespace(snapshot=snapshot, corpus=corpus, note=lambda *a, **k: None)
        current = bulk_work.Round(SimpleNamespace(root=root), planner, dict(functions_exact=0, code_bytes_exact=0))
        for n, (unit, name, value) in enumerate((('u', 'h.h', values[0]), ('v', 'v.cpp', values[1]))):
            job = dict(kind='match', target='match:'+unit, unit=unit, value=value, tier='small', step='text',
                       functions=[(1., 'f'+unit, 0x100*(n+1), 10, 50.0, 's')])
            changes = {name: [dict(old=f'int {name[0]};', new=f'int {name[0]}{n};')]}
            current.proposals.append((value, dict(id=n, changes=changes), job, 'answer', f'r{n}', {}, {}))
        return current

    def test_a_proposal_which_changes_a_header_of_another_unit_of_the_round_waits(self):
        import tempfile
        from pathlib import Path
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.enterContext(patch.object(bulk_work, 'log'))
        gated = []

        def gate(snapshot, items):
            gated.append([i['id'] for i in items])
            return [i['id'] for i in items], {}
        self.enterContext(patch.object(bulk, 'accept', side_effect=gate))
        # The header goes first: unit v reads what it changes. The header goes second: it changes what v reads.
        for values, first in (((2., 1.), 0), ((1., 2.), 1)):
            with self.subTest(values=values):
                gated.clear()
                current = self.round(root, values)
                current.accept()
                self.assertEqual((gated, [item['request'] for item in current.carried]), ([[first]], [f'r{1-first}']))


class Keep(unittest.TestCase):
    def test_an_answer_which_is_kept_already_is_kept_once(self):
        import tempfile
        from pathlib import Path
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        config = SimpleNamespace(root=root)
        (root/bulk_work.KEPT).parent.mkdir(parents=True)
        job = dict(kind='match', target='match:u', unit='u', functions=[(1., 'f', 0x100, 10, 50.0, 's')])
        item = dict(job=job, answer='a', request='r', carried=1)
        bulk_work._keep(config, [item])
        # A batch received again after its round stopped before its record was closed. A kept answer without
        # a request cannot be told from another one, so it is kept again.
        bulk_work._keep(config, [dict(item, carried=2), dict(item, request=None)])
        self.assertEqual([(i['request'], i['carried']) for i in json.loads((root/bulk_work.KEPT).read_text())],
                         [('r', 1), (None, 1)])
        bulk_work._keep(config, [], replace=True)
        self.assertFalse((root/bulk_work.KEPT).exists())


class Untried(SessionCase):
    """A session which ends before its first try leaves no row, like a text request without an answer."""

    def test_a_session_which_times_out_before_its_first_try_writes_no_row(self):
        config, view = self.fixture(time_limit=3)
        (answer, reason, identity), current, planner = self.session(view, [dict(emit=OVERLOADED), dict(sleep=30)])
        self.assertEqual((answer, reason, planner.notes), (None, 'response timeout', []))
        self.assertEqual(self.record(identity)['runs'][0]['status'], 'timeout')

    def test_a_client_which_fails_before_its_first_try_writes_no_row(self):
        config, view = self.fixture()
        (answer, reason, identity), current, planner = self.session(view, [dict(exit=1)])
        self.assertEqual((answer, reason, planner.notes), (None, 'response failed', []))
        self.assertEqual(self.record(identity)['runs'][0]['status'], 'failed')

    def test_a_session_which_fails_after_a_try_consumes_its_attempt(self):
        config, view = self.fixture()
        worse = dict(edit=['work/A/F.cpp', 'int f()\n{\n    return 1;', 'int f()\n{\n    return 3;'])
        (answer, reason, identity), current, planner = self.session(view, [worse, TRY, dict(exit=1)])
        self.assertEqual((answer, reason), (None, None))
        self.assertEqual(len(planner.notes), 1)

    def test_a_path_which_the_system_cannot_read_breaks_the_rules_of_the_folder(self):
        def unreadable():
            raise OSError(63, 'File name too long')
        with self.assertRaisesRegex(bulk_agent.Breach, 'File name too long'):
            bulk_agent.Session.inspect(SimpleNamespace(_inspect=unreadable))

    def test_a_limit_met_with_a_breach_of_the_folder_pauses_the_entry(self):
        config, view = self.fixture()
        retry = dict(OVERLOADED, error_status=429, error='rate_limit')
        (answer, reason, identity), current, planner = self.session(
            view, [dict(write=['notes.txt', 'x']), dict(emit=retry), dict(sleep=30)])
        self.assertEqual(self.record(identity)['runs'][0]['status'], 'refused')
        self.assertTrue(planner.notes[0][1].startswith('the session broke the rules of its folder'))
        # The service refused the client, so the entry waits as after any limit.
        self.assertIn('agent', w.scheduling(config)['pauses'])


class Settings(SessionCase):
    def test_a_wrong_folder_of_sessions_stops_the_settings_from_loading(self):
        self.fixture()
        local = self.root/'recon.local.toml'
        good = local.read_text()
        for table_, message in ((dict(folder='relative/path'), 'sessions.folder: expected an absolute path'),
                                (dict(folder=str(self.root/'state/sessions')), 'outside the checkout'),
                                (dict(folder=str(self.base), other=1), 'sessions: expected the folder key only')):
            with self.subTest(table=table_):
                local.write_text(good.replace(table('sessions', dict(folder=str(self.base))), table('sessions', table_)))
                with self.assertRaisesRegex(ReconError, message):
                    Config(self.root)
        # The committed settings hold no folder of this computer.
        local.write_text(good)
        committed = self.root/'recon.toml'
        committed.write_text(committed.read_text()+table('sessions', dict(folder=str(self.base))))
        with self.assertRaisesRegex(ReconError, 'sessions: set only in recon.local.toml'):
            Config(self.root)


class Report(unittest.TestCase):
    def test_the_messages_of_a_try_name_a_source_as_the_corpus_has_it(self):
        # The first line of the source names the file of its record, A/f.cpp, so the compiler reports that name.
        corpus = SimpleNamespace(printed={'A/F.cpp': 'A/f.cpp'})
        planner = SimpleNamespace(snapshot=SimpleNamespace(corpus=corpus, units=dict(u=dict(name='src/A/F.cpp'))))
        job = dict(kind='build', target='build:A/F.cpp', units=['u'])
        builds = dict(u=dict(status='failed', errors="A/f.cpp:3: error: `x' undeclared\nA/F.h:2: error: two\n"))
        with patch.object(bulk_agent.bulk_rules, 'added', return_value=''), \
                patch.object(bulk_work, 'judge', return_value=(False, 'does not compile')), \
                patch.object(bulk, 'trial', return_value=(None, builds, {})):
            found = bulk_agent.report(planner, job, {}, None)
        self.assertEqual([e.split(': ')[0] for e in found['units'][0]['errors']], ['A/F.cpp:3', 'A/F.h:2'])


class Entries(Rounds):
    def test_each_session_runs_on_the_entry_which_its_job_claimed(self):
        second = dict(kind='command', enabled=True, time_limit=30, efforts=['deep'], environment=['PATH'],
                      argv=[sys.executable, str(CLIENT), str(self.audit), str(self.program), '{model}', '{effort}',
                            '{prompt}'], **dict(LOCAL, model='second-model', parallel=1))
        config, _ = self.fixture(local=table('models.second', second), parallel=1,
                                 tier=dict(sessions=['agent', 'second']))
        jobs = self.marked({'SESSION': [dict(sleep=2), EDIT, TRY]}, 'SESSION', 'SESSION')
        result, plan, accepted, _ = self.run_round(config, jobs, models=frozenset({'agent', 'second'}))
        # Both made the same edit of the file of their unit. The gate takes the first, and the second waits
        # without a row for the next pass, which judges it on the corpus which the first leaves.
        self.assertEqual((result['jobs'], result['carried'], accepted), (2, 1, [[0]]))
        self.assertEqual([t for t, *_ in plan.notes], ['match:f0'])
        self.assertEqual([(item['job']['target'], item['carried']) for item in self.kept()], [('match:1', 1)])
        starts = sorted(self.marks('start'), key=lambda m: m['time'])
        ends = sorted(self.marks('end'), key=lambda m: m['time'])
        # Each entry took one session, and both ran at the same time.
        self.assertEqual(sorted(s['argv'][0] for s in starts), ['fixture-model', 'second-model'])
        self.assertLess(starts[1]['time'], ends[0]['time'])


class Bounds(Rounds):
    def test_a_round_holds_at_most_its_bound_of_session_jobs(self):
        config, _ = self.fixture()
        jobs = self.marked({'SESSION': [EDIT, TRY]}, 'SESSION', 'SESSION')
        with patch.object(bulk_work, 'OPEN_JOBS', 1):
            result, plan, accepted, _ = self.run_round(config, jobs)
        self.assertEqual((result['jobs'], result['remaining'], len(self.marks('start'))), (1, 1, 1))

    def test_a_text_request_without_an_answer_ends_no_session(self):
        config, _ = self.fixture()
        jobs = self.marked({'SESSION': [dict(sleep=2), EDIT, TRY], None: 2}, 'SESSION')
        # One text request at a time: the second sees that the first got no answer, and cancels the text round.
        with patch.object(bulk_work, 'OPEN_REQUESTS', 1):
            result, plan, accepted, ask = self.run_round(config, jobs, asked=(None, 'response failed', 'text-request'))
        self.assertEqual(ask.call_count, 1)
        # The session ran to its end and its try reached the gate. The pass names why the request got no answer.
        self.assertEqual((result['jobs'], result['accepted'], accepted, result['reason']),
                         (1, 1, [[0]], 'response failed'))
        self.assertEqual(self.statuses(config), ['completed'])

    def test_the_pause_marker_starts_no_request_and_a_running_session_runs_to_its_end(self):
        config, _ = self.fixture()
        jobs = self.marked({'SESSION': [dict(sleep=2), EDIT, TRY], None: 2}, 'SESSION')
        begun = time.monotonic()

        def ask(view, tier, text):
            time.sleep(1.5)
            return ANSWER, None, 'text-request'
        # The marker appears while the first text request and the session are open.
        with patch.object(bulk_work, 'OPEN_REQUESTS', 1):
            result, plan, accepted, asked = self.run_round(config, jobs, asked=ask,
                                                           paused=lambda: time.monotonic()-begun > 1)
        # The text answer still applies after the session's edit of the file of their unit, so it waits.
        self.assertEqual((asked.call_count, result['jobs'], result['carried'], accepted), (1, 2, 1, [[0]]))
        self.assertEqual(self.statuses(config), ['completed'])


class Batch(Rounds):
    """Text jobs of a tier with a batch route, beside sessions."""

    def route(self, config, job):
        return 'session' if job.get('step') == 'session' else ('batch',)

    def test_the_sessions_of_a_batch_pass_are_gated_before_the_batch_is_received(self):
        config, _ = self.fixture()
        jobs = self.marked({'SESSION': [EDIT, TRY], None: 1}, 'SESSION')
        order, accepted = [], []

        def send(view, items, reserve):
            order.append(('send', [i['job']['target'] for i in items]))
            return True, None

        def receive(config):
            order.append(('receive', len(self.marks('end')), list(accepted)))
            return dict(status='measured', jobs=3, accepted=0, remaining=0, gained_bytes=0, functions_exact=0,
                        code_bytes_exact=0)

        def gate(snapshot, items):
            accepted.append(sorted(i['id'] for i in items))
            return [i['id'] for i in items], {}
        with patch.object(bulk_work, '_route', side_effect=self.route), patch.object(bulk_batch, 'send', side_effect=send), \
                patch.object(bulk_work, '_receive', side_effect=receive):
            result, plan, _, ask = self.run_round(config, jobs, gate=gate)
        self.assertEqual(order, [('send', ['match:1']), ('receive', 1, [[0]])])
        self.assertEqual((result['jobs'], result['accepted'], result['status'], ask.call_count), (4, 1, 'progress', 0))

    def test_a_batch_pass_names_why_a_session_got_no_answer(self):
        config, _ = self.fixture()
        jobs = self.marked({'SESSION': [dict(result=dict(is_error=True, api_error_status=429, result='refused'))],
                            None: 1}, 'SESSION')
        receive = dict(status='measured', jobs=1, accepted=0, remaining=0, gained_bytes=0, functions_exact=0,
                       code_bytes_exact=0)
        with patch.object(bulk_work, '_route', side_effect=self.route), \
                patch.object(bulk_batch, 'send', return_value=(True, None)), \
                patch.object(bulk_work, '_receive', return_value=receive):
            result, *_ = self.run_round(config, jobs)
        self.assertEqual((result['status'], result['reason']), ('measured', 'response limited'))
        self.assertIn('agent', w.scheduling(config)['pauses'])


if __name__ == '__main__':
    unittest.main()
