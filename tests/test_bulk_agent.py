"""Agent sessions as the route of bulk jobs: settings, folder, tries, confinement, accounting and the round."""
from concurrent.futures import ThreadPoolExecutor
from contextlib import nullcontext
import copy
import inspect
import json
import os
from pathlib import Path
import random
import subprocess
import sys
import tempfile
import threading
import time
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_advance, bulk, bulk_agent, bulk_work, usage
from recon import workers as w
from recon.config import Config, ReconError
from recon.util import atomic_json
from support import RootCase
import test_worker_config

CLIENT = Path(__file__).with_name('session_client.py')
ORIGINAL = 'int f()\n{\n    return 1;\n}\n\nint g()\n{\n    return 1;\n}\n'
HEADER = '#pragma once\nint f();\n'
LOCAL = dict(model='fixture-model', effort='deep', parallel=4, daily_requests=50)


def table(name, values):
    return f'[{name}]\n'+''.join(f'{key} = {json.dumps(value)}\n' for key, value in values.items())


class Settings(RootCase):
    fixture_config = test_worker_config.WorkerConfigTests.fixture

    def fixture(self):
        c = self.fixture_config()
        c.local['models']['third'] = dict(model='fixture-model', effort='deep', parallel=2, daily_requests=10)
        c.data['models']['third'] = dict(c.data['models']['first'], environment=['HOME', 'PATH'],
                                         **c.local['models']['third'])
        c.data['tiers']['medium'].update(sessions=['third'], tries=4, try_seconds=60)
        c.validate()
        return c

    def test_a_tier_names_bounded_command_entries_as_its_sessions(self):
        c = self.fixture()
        self.assertTrue(w.bounded_session(c.data['models']['third']))
        self.assertFalse(w.bounded_session(c.data['models']['first']))
        self.assertFalse(w.bounded_session(dict(c.data['models']['third'], kind='chat')))
        for field, value, message in [
                ('sessions', [], 'medium.sessions: expected existing enabled command models'),
                ('sessions', 'third', 'sessions: expected existing enabled command models'),
                ('sessions', ['absent'], 'sessions: expected'), ('sessions', ['third', 'third'], 'sessions: expected'),
                ('sessions', [3], 'sessions: expected'), ('sessions', [['third']], 'sessions: expected'),
                ('sessions', ['first'], 'sessions: expected'),
                ('tries', 0, r'medium.tries: expected integer in 1\.\.100'), ('tries', 101, 'tries: expected'),
                ('tries', True, 'tries: expected'), ('try_seconds', 0, 'medium.try_seconds: expected positive'),
                ('try_seconds', 86401, 'try_seconds: expected'), ('try_seconds', '60', 'try_seconds: expected'),
                ('other', 1, 'medium: unknown keys')]:
            tiers = copy.deepcopy(c.data['tiers'])
            tiers['medium'][field] = value
            with self.subTest(field=field, value=value), self.assertRaisesRegex(ReconError, message):
                w.validate(c.data['models'], tiers, c.local)
        for change in ('environment', 'parallel', 'daily_requests', 'enabled'):
            models = copy.deepcopy(c.data['models'])
            if change == 'enabled':
                models['third']['enabled'] = False
            else:
                del models['third'][change]
            local = copy.deepcopy(c.local)
            local['models']['third'].pop(change, None)
            with self.subTest(change=change), self.assertRaisesRegex(ReconError, 'medium.sessions: expected'):
                w.validate(models, c.data['tiers'], local)

    def test_the_transport_policy_holds_for_the_session_entries_of_a_tier(self):
        c = self.fixture()
        c.data['tiers'] = dict(medium=dict(c.data['tiers']['medium'], models=['first']))
        checked = []
        with patch.object(w, 'require_transport', side_effect=lambda config, name: checked.append(name)):
            c.validate()
        self.assertEqual(checked, ['first', 'third'])
        c.data.setdefault('run', {})['http_only'] = True
        with self.assertRaisesRegex(ReconError, 'models.third: command workers forbidden by run.http_only'):
            w.require_transport(c, 'third')

    def test_the_bounds_of_a_session_entry_are_local_values(self):
        c = self.fixture()
        models = copy.deepcopy(c.data['models'])
        models['third']['parallel'] = 3
        with self.assertRaisesRegex(ReconError, r'third.parallel: set an integer in 1\.\.16 in the local file only'):
            w.validate(models, c.data['tiers'], c.local)


class Replies(unittest.TestCase):
    def check(self, old, new):
        rows = bulk_agent.derive(old, new)
        self.assertIsNotNone(rows)
        self.assertEqual(bulk.apply(old, rows), (new, []))
        for row in rows:
            self.assertTrue(row['old'].strip())
            self.assertEqual(old.find(row['old']), old.rfind(row['old']))
            self.assertNotEqual(row['old'], row['new'])
        self.assertEqual(bulk_work.parse(bulk_agent.render({'A/F.cpp': rows})), {'A/F.cpp': rows})
        return rows

    def test_context_grows_until_the_searched_text_occurs_once(self):
        rows = self.check(ORIGINAL, ORIGINAL.replace('int g()\n{\n    return 1;', 'int g()\n{\n    return 2;'))
        self.assertEqual(rows, [dict(old='int g()\n{\n    return 1;\n}\n', new='int g()\n{\n    return 2;\n}\n')])

    def test_changes_whose_context_meets_are_joined_and_others_stay_apart(self):
        text = ''.join(f'line {n}\n' for n in range(40))
        near = text.replace('line 10\n', 'ten\n').replace('line 11\n', 'eleven\n').replace('line 30\n', 'thirty\n')
        self.assertEqual(len(self.check(text, near)), 2)
        repeated = 'x\n'*6+'a\n'+'x\n'*6
        self.check(repeated, repeated.replace('a\n', 'b\n', 1).replace('x\nx\nx\nx\nx\nx\n', 'y\n', 1))

    def test_insertions_deletions_and_the_ends_of_a_file(self):
        self.check(ORIGINAL, 'int e();\n'+ORIGINAL)
        self.check(ORIGINAL, ORIGINAL+'int h();\n')
        self.check(ORIGINAL, ORIGINAL.replace('\nint g()\n{\n    return 1;\n}\n', ''))
        self.check(ORIGINAL, ORIGINAL.replace('\n\n', '\n\n\n\n'))

    def test_a_last_line_without_a_line_end_is_never_part_of_a_grown_block(self):
        rows = self.check('a\nb\na\nb', 'a\nb\nc\nb')
        self.assertEqual(rows, [dict(old='b\na\n', new='b\nc\n')])
        # A change of that line has no block: its searched text would end without a line end.
        rows = bulk_agent.derive('a\nb', 'a\nc')
        self.assertNotEqual(bulk_work.parse(bulk_agent.render({'A/F.cpp': rows})), {'A/F.cpp': rows})

    def test_a_text_without_unique_lines_has_no_rows(self):
        self.assertIsNone(bulk_agent.derive('', 'new\n'))
        self.assertIsNone(bulk_agent.derive('\n\n', '\n\nx\n'))

    def test_random_edits_become_rows_which_reproduce_them(self):
        generator = random.Random(7)
        words = ['a\n', 'b\n', '{\n', '}\n', '\n', 'return 1;\n', 'x = y;\n']
        for case in range(400):
            old = ''.join(generator.choice(words) for _ in range(generator.randint(1, 30)))
            lines = old.splitlines(keepends=True)
            for _ in range(generator.randint(1, 4)):
                at = generator.randint(0, len(lines))
                action = generator.choice(('insert', 'delete', 'replace'))
                if action == 'insert':
                    lines.insert(at, generator.choice(words+['new\n']))
                elif lines and at < len(lines):
                    if action == 'delete':
                        del lines[at]
                    else:
                        lines[at] = generator.choice(words+['changed\n'])
            new = ''.join(lines)
            if new == old:
                continue
            rows = bulk_agent.derive(old, new)
            with self.subTest(case=case):
                if rows is not None:
                    self.assertEqual(bulk.apply(old, rows), (new, []))
                    self.assertTrue(all(r['old'].strip() and old.find(r['old']) == old.rfind(r['old']) for r in rows))
                else:
                    # Only a blank text has no part which occurs once.
                    self.assertFalse(old.strip())


class Script(unittest.TestCase):
    def setUp(self):
        self.folder = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        (self.folder/'try').mkdir()
        script = self.folder/'try.sh'
        script.write_text(bulk_agent.TRY.format(tries=2, wait=2))
        script.chmod(0o500)

    def call(self):
        return subprocess.Popen(['./try.sh'], cwd=self.folder, stdout=subprocess.PIPE, text=True)

    def answer(self, number, text):
        (self.folder/'try'/str(number)/'result.txt').write_text(text)

    def test_calls_at_the_same_time_take_one_number_and_a_later_call_picks_up_a_pending_try(self):
        calls = [self.call() for _ in range(4)]
        deadline = time.monotonic()+10
        while not (self.folder/'try/1').is_dir():
            self.assertLess(time.monotonic(), deadline)
            time.sleep(.02)
        self.answer(1, 'first\n')
        self.assertEqual([c.communicate(timeout=10)[0] for c in calls], ['first\n']*4)
        self.assertEqual(sorted(p.name for p in (self.folder/'try').iterdir()), ['1'])
        started = time.monotonic()
        waiting = self.call()
        output = waiting.communicate(timeout=10)[0]
        self.assertEqual(waiting.returncode, 3)
        self.assertIn('Try 2 is still being judged. Run ./try.sh again', output)
        self.assertLess(time.monotonic()-started, 6)
        again = self.call()
        time.sleep(.5)
        self.answer(2, 'second\n')
        self.assertEqual(again.communicate(timeout=10)[0], 'second\n')
        self.assertEqual(sorted(p.name for p in (self.folder/'try').iterdir()), ['1', '2'])
        over = self.call()
        self.assertEqual(over.communicate(timeout=10)[0], 'All 2 tries are used. Write your note in answer.md.\n')
        self.assertEqual(over.returncode, 4)

    def test_the_committed_wait_stays_below_the_limit_of_a_command(self):
        self.assertLess(bulk_agent.WAIT_SECONDS+10, 120)


class Events(unittest.TestCase):
    def test_a_refusal_is_read_from_structured_fields_only(self):
        refusal = bulk_agent.refusal
        for event in (dict(type='system', subtype='api_retry', error='rate_limit', error_status=429),
                      dict(type='system', subtype='api_retry', error='billing_error', error_status=400),
                      dict(type='system', subtype='api_retry', error='unknown', usage_limit=dict(resets_at=1)),
                      dict(type='rate_limit_event', rate_limit_info=dict(status='rejected', resetsAt=1)),
                      dict(type='result', is_error=True, api_error_status=429, result='limit')):
            with self.subTest(event=event):
                self.assertTrue(refusal(event))
        for event in (dict(type='system', subtype='api_retry', error='overloaded', error_status=529),
                      dict(type='rate_limit_event', rate_limit_info=dict(status='allowed', overageStatus='rejected')),
                      dict(type='rate_limit_event', rate_limit_info=dict(status='allowed_warning')),
                      dict(type='result', is_error=True, api_error_status=404, result='rate limit'),
                      dict(type='user', message=dict(content='usage limit reached, rate limit, try limit reached')),
                      dict(type='assistant', error='rate_limit'), 'rate limit', None):
            with self.subTest(event=event):
                self.assertIsNone(refusal(event))

    def test_the_log_is_read_line_by_line_where_the_last_read_ended(self):
        path = Path(self.enterContext(tempfile.TemporaryDirectory()))/'log.txt'
        events = bulk_agent.Events(path)
        path.write_bytes(b'{"type": "user", "text": "rate limit"}\n{"type": "rate_limit_event", ')
        self.assertIsNone(events.refusal())
        with path.open('ab') as stream:
            stream.write(b'"rate_limit_info": {"status": "rejected"}}\n')
        self.assertEqual(events.refusal(), 'the service limits the client: rejected')
        self.assertIsNone(events.refusal())
        with patch.object(w, 'MAX_LIMIT_BYTES', 64), path.open('ab') as stream:
            stream.write(b'{"type": "user", "text": "'+b'x'*200)
            self.assertIsNone(events.refusal())
            stream.write(b'"}\n{"type": "result", "is_error": true, "api_error_status": 529}\n')
            stream.flush()
            self.assertEqual(events.refusal(), 'the service refuses: status 529')

    def test_the_result_line_gives_turns_usage_cost_and_denials(self):
        line = dict(type='result', num_turns=7, total_cost_usd=.25, usage=dict(
            input_tokens=1, cache_creation_input_tokens=2, cache_read_input_tokens=3, output_tokens=4),
            modelUsage={'m': dict(inputTokens=1, outputTokens=4, costUSD=.25, contextWindow=9)},
            permission_denials=[dict(tool_name='Bash', tool_input=dict(command='git status'))])
        found = bulk_agent.outcome(b'noise\n'+json.dumps(dict(type='user')).encode()+b'\n'
                                   + json.dumps(line).encode()+b'\n')
        self.assertEqual(found, dict(turns=7, tokens=10, usage={'m': dict(inputTokens=1, outputTokens=4)},
                                     reported_cost=.25, denials=[dict(tool='Bash', input='{"command": "git status"}')],
                                     refusal=None))
        self.assertEqual(bulk_agent.outcome(b'no result\n'), {})
        self.assertEqual(bulk_agent.outcome(json.dumps(dict(type='result', usage='many')).encode())['tokens'], None)


class Plan:
    """A planner of one job over a corpus of three files."""
    def __init__(self, root, texts):
        corpus = SimpleNamespace(config=SimpleNamespace(data={}), text=texts.get, path=lambda name: root/'tree'/name,
                                 closure=lambda name, overlay=None: {'src/A/F.cpp', 'src/A/F.h', 'include/sys.h'})
        self.corpus, self.notes, self.history = corpus, [], {}
        self.snapshot = SimpleNamespace(corpus=corpus, units=dict(u=dict(name='src/A/F.cpp')))

    def note(self, target, stamp, outcome, answer='', final=False, request=None, **fields):
        self.notes.append((target, outcome, answer, request))
        self.history.setdefault(target, []).append(dict(outcome=outcome, request=request, **fields))


def measured(planner, job, changes, area):
    """A judge which accepts a body returning 2, the more often the better."""
    text = bulk.apply(planner.corpus.text('A/F.cpp'), changes.get('A/F.cpp', []))[0]
    count = text.count('return 2;')
    after, difference = (100.0, '') if count else (50.0, '-movl\n+movl')
    return dict(good=count > 0, detail=f'{count} bodies return 2', total=count, units=[],
                functions=[dict(name='_Z1fv', size=20, before=50.0, after=after,
                                state='exact' if count else 'different', difference=difference)],
                tried={'_Z1fv': dict(after=after, difference=difference)})


class SessionCase(RootCase):
    def setUp(self):
        super().setUp()
        self.audit = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.base = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.program = self.audit/'program.json'
        (self.root/'tree/include').mkdir(parents=True)
        (self.root/'tree/include/sys.h').write_text('typedef int word;\n')
        self.enterContext(patch.object(bulk_agent, 'POLL_SECONDS', .05))
        self.enterContext(patch.object(bulk_agent, 'WAIT_SECONDS', 3))
        self.enterContext(patch.object(bulk_agent, 'log'))

    def fixture(self, local=None, tier=None, **entry):
        model = dict(kind='command', enabled=True, time_limit=30, efforts=['deep'], environment=['PATH'],
                     argv=[sys.executable, str(CLIENT), str(self.audit), str(self.program), '{model}', '{effort}',
                           '{prompt}'], **LOCAL)
        model.update(entry)
        self.configure(extra=table('tiers.medium', dict(dict(models=['agent'], attempts=3, batch=1, sessions=['agent'],
                                                             tries=3, try_seconds=60), **(tier or {}))))
        (self.root/'recon.local.toml').write_text(table('models.agent', model) + table('run', dict(parallel_jobs=4))
                                                  + table('sessions', dict(folder=str(self.base))) + (local or ''))
        config = Config(self.root)
        view = bulk_work._views(config)
        view.automatic_models = frozenset({'agent'})
        return config, view

    def job(self, marker):
        planner = Plan(self.root, {'A/F.cpp': ORIGINAL, 'A/F.h': HEADER})
        text = f'{marker}\n\n'+bulk_work._show(planner.corpus, 'A/F.cpp', [1])
        job = dict(kind='match', target='match:u', unit='u', tier='medium', step='session', value=1,
                   functions=[(1, '_Z1fv', 0x100, 20, 50.0, 's')])
        return planner, job, text

    def session(self, view, steps, marker='TASK-MARK', report=measured, number=0):
        self.program.write_text(json.dumps({marker: steps}))
        planner, job, text = self.job(marker)
        current = bulk_work.Round(view, planner, dict(functions_exact=0, code_bytes_exact=0))
        with patch.object(bulk_agent, 'report', side_effect=report):
            value = bulk_agent.session(view, current, number, job, text)
        return value, current, planner

    def record(self, identity):
        return json.loads((self.root/bulk_work.JOBS/identity/'request.json').read_text())

    def marks(self, name):
        return [json.loads(p.read_text()) for p in sorted(self.audit.glob(name+'-*'))]


TRY = {'try': True}
EDIT = dict(edit=['work/A/F.cpp', 'int f()\n{\n    return 1;', 'int f()\n{\n    return 2;'])
WORSE = dict(edit=['work/A/F.cpp', 'int f()\n{\n    return 1;', 'int f()\n{\n    return 3;'])
BETTER = dict(edit=['work/A/F.cpp', 'int f()\n{\n    return 3;', 'int f()\n{\n    return 2;'])


class Sessions(SessionCase):
    def test_a_session_improves_through_tries_and_its_best_try_becomes_blocks(self):
        config, view = self.fixture()
        steps = [WORSE, TRY, BETTER, TRY, dict(edit=['work/A/F.cpp', 'return 2;', 'return 4;']),
                 dict(answer='Done.\nNEED: A/F.h: declare f inline\n')]
        (answer, reason, identity), current, planner = self.session(view, steps)
        self.assertIsNone(reason)
        changes = bulk_work.parse(answer)
        self.assertEqual(bulk.apply(ORIGINAL, changes['A/F.cpp'])[0], ORIGINAL.replace('return 1;', 'return 2;', 1))
        self.assertTrue(answer.startswith('NEED: A/F.h: declare f inline\nTry 2 of an agent session.\n'))
        self.assertEqual((planner.notes, current.result['jobs']), ([], 0))
        tries = self.marks('end')[0]['tries']
        self.assertTrue(tries[0]['output'].startswith('Try 1 of 3: the judge does not accept it.\n'
                                                      'Judge: 0 bodies return 2\n'))
        self.assertIn('-movl\n+movl', tries[0]['output'])
        self.assertTrue(tries[1]['output'].startswith('Try 2 of 3: the judge accepts it, it is better than the corpus.'))
        self.assertIn('Function f (_Z1fv), 20 bytes: 50.0% before, 100.0% now, exact.', tries[1]['output'])
        run, = self.record(identity)['runs']
        self.assertEqual({k: run[k] for k in ('kind', 'status', 'tries', 'best', 'turns', 'tokens', 'reported_cost',
                                              'needs', 'denials', 'target')},
                         dict(kind='session', status='completed', tries=2, best=2, turns=6, tokens=26,
                              reported_cost=.01, needs=['A/F.h: declare f inline'], denials=[], target='match:u'))
        self.assertEqual(run['usage'], {'stand-in': dict(inputTokens=3, outputTokens=11, cacheReadInputTokens=7,
                                                         cacheCreationInputTokens=5)})
        self.assertEqual(run['percentages'], [dict(name='_Z1fv', before=50.0, after=100.0)])
        self.assertTrue((self.root/bulk_work.JOBS/identity/'log.txt').is_file())
        row, = usage.rows(config)
        self.assertEqual((row['id'], row['kind'], row['status'], row['tokens'], row['day']),
                         (identity+'/0', 'session', 'completed', 26, usage.day()))
        self.assertEqual(usage.requests_today(config, 'agent'), 1)
        # The folder lay outside the checkout and is gone.
        start, = self.marks('start')
        self.assertEqual(Path(start['cwd']), self.base/identity)
        self.assertEqual(list(self.base.iterdir()), [])

    def test_the_folder_holds_the_task_copies_packet_and_script(self):
        config, view = self.fixture()
        seen = {}

        def look(planner, job, changes, area):
            folder = self.base/next(p.name for p in self.base.iterdir())
            seen.update({p.relative_to(folder).as_posix(): (p.stat().st_mode & 0o777)
                         for p in folder.rglob('*') if p.is_file()})
            seen['task'] = (folder/'TASK.md').read_text()
            seen['bound'] = planner.snapshot.corpus.config.data['container']['timeout']
            return measured(planner, job, changes, area)
        self.session(view, [EDIT, TRY], report=look)
        self.assertEqual({k: v for k, v in seen.items() if k not in ('task', 'bound', 'work/A/F.cpp')},
                         {'TASK.md': 0o444, 'try.sh': 0o500, 'packet/src/A/F.h': 0o444, 'packet/include/sys.h': 0o444})
        self.assertIn('work/A/F.cpp', seen)
        self.assertIn('This session has\n  3 tries', seen['task'])
        self.assertIn('TASK-MARK\n\nFILE: A/F.cpp\n```\n'+ORIGINAL, seen['task'])
        self.assertIn('g++ 3.3.6', seen['task'])
        self.assertNotIn('Reply with replacements only', seen['task'])
        self.assertEqual(seen['bound'], 60)

    def test_a_try_refused_by_the_rule_check_is_no_better_try(self):
        config, view = self.fixture()
        steps = [dict(edit=['work/A/F.cpp', '    return 1;', '    __asm__("nop");\n    return 1;']), TRY]
        (answer, reason, identity), current, planner = self.session(view, steps, report=bulk_agent.report)
        self.assertEqual((answer, reason), (None, None))
        (target, outcome, saved, request), = planner.notes
        self.assertEqual((target, request, current.result['jobs']), ('match:_Z1fv', identity, 1))
        self.assertTrue(outcome.startswith('no try was better than the corpus: rule: inline assembler `__asm__`'),
                        outcome)
        self.assertIn('__asm__("nop");', bulk_work.parse(saved)['A/F.cpp'][0]['new'])
        self.assertIn('Judge: rule: inline assembler', self.marks('end')[0]['tries'][0]['output'])

    def test_a_session_whose_last_try_was_judged_has_the_judge_s_percentages_as_outcome(self):
        config, view = self.fixture()

        def judged(planner, job, changes, area):
            return dict(measured(planner, job, changes, area), good=False, detail='f 50.0% to 40.0%',
                        tried={'_Z1fv': dict(after=40.0, difference='-movl\n+addl')})
        (answer, reason, identity), current, planner = self.session(view, [EDIT, TRY], report=judged)
        (target, outcome, saved, request), = planner.notes
        self.assertEqual((answer, reason, outcome, request),
                         (None, None, 'f 50.0% to 40.0%. The functions of the file together did not get better.',
                          identity))
        self.assertIn('return 2;', saved)
        # The row is one of the session step, judged with the listing of the try.
        row, = planner.history[target]
        self.assertEqual({k: row[k] for k in ('step', 'judged', 'after', 'difference')},
                         dict(step='session', judged=True, after=40.0, difference='-movl\n+addl'))
        last = dict(number=1, functions=[], detail='does not compile: A/F.cpp:3: error')
        self.assertEqual(bulk_agent._outcome([last]), 'no try was better than the corpus: '+last['detail'])
        self.assertEqual(bulk_agent._outcome([dict(last, functions=[1], detail='rule: x')]),
                         'no try was better than the corpus: rule: x')

    def test_a_session_without_a_try_is_a_rejected_attempt(self):
        config, view = self.fixture()
        (answer, reason, identity), current, planner = self.session(view, [EDIT])
        self.assertEqual((answer, reason, planner.notes[0][1]),
                         (None, None, 'no try was better than the corpus: the session made no try'))
        # The row closes the state: it is one of the session step, without a judged try.
        row, = planner.history[planner.notes[0][0]]
        self.assertEqual((row['step'], row['judged'], row['request']), ('session', False, identity))

    def test_a_rejected_session_is_noted_as_the_round_notes_a_rejected_reply(self):
        own = list(inspect.signature(bulk_agent._reject).parameters)
        self.assertEqual(own[1:], list(inspect.signature(bulk_work.Round.reject).parameters)[1:len(own)])
        self.assertEqual(bulk_agent.ROUTE, bulk_work.STEPS[-1])

    def test_a_broken_rule_of_the_folder_ends_the_session_without_result(self):
        cases = [('task', [dict(chmod=['TASK.md', '644']), dict(write=['TASK.md', 'mine'])], 'changed or removed file: TASK.md'),
                 ('script', [dict(chmod=['try.sh', '700']), dict(write=['try.sh', '#!/bin/sh\n'])], 'file: try.sh'),
                 ('packet', [dict(chmod=['packet/src/A', '755']), dict(chmod=['packet/src/A/F.h', '644']),
                             dict(write=['packet/src/A/F.h', 'int f();\n'])], 'file: packet/src/A/F.h'),
                 ('added', [dict(chmod=['packet/include', '755']), dict(write=['packet/include/new.h', ''])],
                  'a file outside work/: packet/include/new.h'),
                 ('outside', [EDIT, dict(write=['notes.txt', 'x'])], 'a file outside work/: notes.txt'),
                 ('folder', [dict(mkdir='extra')], 'a directory outside work/: extra'),
                 ('filled', [dict(mkdir='.git'), dict(write=['.git/config', ''])], 'a directory outside work/: .git'),
                 ('nested', [dict(chmod=['packet/include', '755']), dict(mkdir='packet/include/.git')],
                  'a directory outside work/: packet/include/.git'),
                 ('link', [dict(link=['work/outside', '/etc'])], 'a link: work/outside'),
                 ('dangling', [dict(link=['work/F.h', 'absent'])], 'a link: work/F.h'),
                 ('size', [dict(write=['work/big.txt', 'x'*2048])], 'a file of unreasonable size: work/big.txt'),
                 ('order', [dict(mkdir='try/2')], 'tries out of order: 2'),
                 ('forged', [dict(write=['try/1/result.txt', 'Try 1: exact\n'])], 'result'),
                 ('result', [EDIT, TRY, dict(chmod=['try/1/result.txt', '644']),
                             dict(write=['try/1/result.txt', 'exact\n'])], 'a changed result of try 1')]
        for name, steps, reason in cases:
            config, view = self.fixture()
            with self.subTest(name=name), patch.object(bulk_agent, 'FILE_BYTES', 1024):
                (answer, refused, identity), current, planner = self.session(view, steps, marker=name)
                self.assertEqual((answer, refused), (None, None))
                (_, outcome, saved, request), = planner.notes
                self.assertEqual((outcome.split(': ', 1)[0], saved, request),
                                 ('the session broke the rules of its folder', '', identity))
                self.assertIn(reason, outcome)
                self.assertEqual(self.record(identity)['runs'][0]['status'], 'refused')
                self.assertEqual(list(self.base.iterdir()), [])

    def test_empty_sandbox_directories_at_the_top_of_the_folder_break_no_rule(self):
        config, view = self.fixture()
        made = [dict(mkdir=name) for name in sorted(bulk_agent.SANDBOX_DIRECTORIES)]
        (answer, reason, identity), current, planner = self.session(view, made+[EDIT, TRY])
        self.assertIsNone(reason)
        self.assertIn('return 2;', bulk_work.parse(answer)['A/F.cpp'][0]['new'])
        self.assertEqual(planner.notes, [])
        self.assertEqual(list(self.base.iterdir()), [])

    def test_a_hard_link_into_the_folder_is_refused(self):
        config, view = self.fixture()
        planner, job, text = self.job('TASK-MARK')
        current = bulk_work.Round(view, planner, dict(functions_exact=0, code_bytes_exact=0))
        session = bulk_agent.Session(view, current, 0, job, text, self.base/'probe', self.root/'record')
        session.create()
        self.assertEqual(session.inspect(), 0)
        os.link(session.path/'work/A/F.cpp', session.path/'work/copy.cpp')
        with self.assertRaisesRegex(bulk_agent.Breach, 'not a regular file without other links: work/'):
            session.inspect()
        session.remove()
        self.assertFalse(session.path.exists())

    RETRY = dict(type='system', subtype='api_retry', attempt=1, max_retries=10, retry_delay_ms=5000,
                 error_status=429, error='rate_limit')

    def test_a_refusal_of_the_service_ends_the_session_at_once_and_uses_no_attempt(self):
        config, view = self.fixture()
        started = time.monotonic()
        (answer, reason, identity), current, planner = self.session(view, [WORSE, TRY, dict(emit=self.RETRY),
                                                                           dict(sleep=60)])
        self.assertLess(time.monotonic()-started, 20)
        self.assertEqual((answer, reason, planner.notes, current.result['jobs']), (None, 'response limited', [], 0))
        run, = self.record(identity)['runs']
        self.assertEqual((run['status'], run['reason'], run['tries']),
                         ('limited', 'the service refuses: rate_limit (429)', 1))
        self.assertEqual(w.scheduling(config)['pauses']['agent']['count'], 1)
        # The paused entry starts no other session.
        (answer, reason, identity), _, _ = self.session(view, [EDIT, TRY])
        self.assertEqual((answer, reason, identity, len(self.marks('start'))), (None, bulk_work.PAUSED, None, 1))

    def test_a_session_ended_by_a_limit_keeps_its_accepted_try(self):
        for name, steps in (('judged', [EDIT, TRY]), ('asked', [EDIT, dict(mkdir='try/1')])):
            config, view = self.fixture()
            with self.subTest(name=name):
                (answer, reason, identity), current, planner = self.session(
                    view, steps+[dict(emit=self.RETRY), dict(sleep=60)], marker=name)
                self.assertIsNone(reason)
                self.assertIn('return 2;', bulk_work.parse(answer)['A/F.cpp'][0]['new'])
                self.assertEqual((planner.notes, self.record(identity)['runs'][0]['status']), ([], 'limited'))
                # The entry stays paused.
                schedule = w.scheduling(config)
                self.assertIn('agent', schedule['pauses'])
                schedule['pauses'].clear()
                atomic_json(w.schedule_path(config), schedule)

    def test_a_refusal_in_the_result_line_pauses_the_entry(self):
        config, view = self.fixture()
        (answer, reason, identity), _, planner = self.session(view, [dict(result=dict(
            is_error=True, api_error_status=429, result='You have hit your limit'))])
        self.assertEqual((answer, reason, planner.notes), (None, 'response limited', []))
        self.assertIn('agent', w.scheduling(config)['pauses'])

    def test_a_session_beyond_the_time_limit_keeps_its_best_try(self):
        config, view = self.fixture(time_limit=4)
        (answer, reason, identity), _, _ = self.session(view, [EDIT, TRY, dict(sleep=60)])
        self.assertEqual(self.record(identity)['runs'][0]['status'], 'timeout')
        self.assertIn('return 2;', bulk_work.parse(answer)['A/F.cpp'][0]['new'])

    def test_the_tries_of_a_session_are_bounded(self):
        config, view = self.fixture(tier=dict(tries=1))
        (answer, reason, identity), _, _ = self.session(view, [EDIT, TRY, TRY])
        first, second = self.marks('end')[0]['tries']
        self.assertIn('That was the last try.', first['output'])
        self.assertEqual((second['status'], second['output']), (4, 'All 1 tries are used. Write your note in answer.md.\n'))
        self.assertEqual(self.record(identity)['runs'][0]['tries'], 1)

    def test_a_compilation_beyond_its_bound_ends_the_try_and_a_lost_host_ends_the_round(self):
        config, view = self.fixture()

        def slow(*arguments):
            raise ReconError('build_host: SSH operation timed out')
        (answer, reason, identity), _, planner = self.session(view, [EDIT, TRY], report=slow)
        self.assertEqual(planner.notes[0][1],
                         'no try was better than the corpus: a compilation took longer than the bound of a try')

        def lost(*arguments):
            raise ReconError('build_host: SSH exit 255: connection closed')
        with self.assertRaisesRegex(ReconError, 'SSH exit 255'):
            self.session(view, [EDIT, TRY], report=lost)
        identity = sorted((self.root/bulk_work.JOBS).iterdir(), key=lambda p: p.stat().st_mtime)[-1].name
        self.assertEqual(self.record(identity)['runs'][0]['status'], 'failed')
        self.assertEqual((len(usage.rows(config)), list(self.base.iterdir())), (2, []))

    def test_the_client_gets_the_listed_environment_and_nothing_else(self):
        config, view = self.fixture(environment=['PATH', 'RECON_FIXTURE_SHOWN'])
        with patch.dict(os.environ, RECON_FIXTURE_SHOWN='shown', RECON_FIXTURE_HIDDEN='hidden'):
            self.session(view, [EDIT])
        start, = self.marks('start')
        self.assertLessEqual(set(start['environment']),
                             {'PATH', 'RECON_FIXTURE_SHOWN', 'TMPDIR', '__CF_USER_TEXT_ENCODING', 'LC_CTYPE'})
        self.assertIn('RECON_FIXTURE_SHOWN', start['environment'])
        self.assertEqual(start['argv'], ['fixture-model', 'deep', 'Read TASK.md and follow its job protocol.'])

    def test_one_session_is_one_request_of_its_entry(self):
        config, view = self.fixture(parallel=1, daily_requests=2)
        steps = [dict(sleep=.5)]
        self.program.write_text(json.dumps({'TASK-MARK': steps}))

        def one(number):
            planner, job, text = self.job('TASK-MARK')
            current = bulk_work.Round(view, planner, dict(functions_exact=0, code_bytes_exact=0))
            return bulk_agent.session(view, current, number, job, text)
        with ThreadPoolExecutor(3) as pool:
            results = list(pool.map(one, range(3)))
        self.assertEqual(sorted(str(r[1]) for r in results), ['None', 'None', bulk_work.PAUSED])
        starts, ends = self.marks('start'), self.marks('end')
        self.assertEqual(len(starts), 2)
        first, second = sorted(starts, key=lambda m: m['time'])
        self.assertGreaterEqual(second['time'], min(e['time'] for e in ends))
        self.assertEqual(usage.requests_today(config, 'agent'), 2)
        self.assertEqual(bulk_agent.capacity(config, ['agent', 'agent']), {})
        config, view = self.fixture(parallel=3, daily_requests=4)
        self.assertEqual(bulk_agent.capacity(config, ['agent']), {'agent': 2})
        self.assertEqual(bulk_agent.capacity(config), {'agent': 2})
        # An entry which the pass may not use, or which is paused, takes none.
        view.automatic_models = frozenset({'other'})
        self.assertEqual(bulk_agent.capacity(view), {})
        w.pause(config, 'agent', started=time.time())
        self.assertEqual(bulk_agent.capacity(config), {})
        free = {'agent': 1}
        self.assertEqual((bulk_agent.claim(config, free, 'medium'), bulk_agent.claim(config, free, 'medium')),
                         ('agent', None))

    def test_a_cancelled_round_ends_its_session_without_an_attempt(self):
        config, view = self.fixture()
        threading.Timer(1, view.automatic_cancelled.set).start()
        (answer, reason, identity), _, planner = self.session(view, [dict(sleep=60)])
        self.assertEqual((answer, reason, planner.notes), (None, 'response interrupted', []))
        self.assertEqual(self.record(identity)['runs'][0]['status'], 'interrupted')

    def test_an_interrupted_session_is_settled_and_its_folder_removed_by_recover(self):
        config, view = self.fixture()
        identity = 'bulk-'+'0'*32
        folder = self.base/identity
        (folder/'packet/src').mkdir(parents=True)
        (folder/'packet/src/F.h').write_text('x')
        os.chmod(folder/'packet/src', 0o555)
        run = dict(model='agent', kind='session', started=time.time(), day=usage.day(), status='running',
                   functions=[], exact_functions=0, seconds=0, folder=str(folder))
        path = self.root/bulk_work.JOBS/identity/'request.json'
        path.parent.mkdir(parents=True)
        path.write_text(json.dumps(dict(tier='medium', runs=[run], chat_pending=dict(run=0, receipt='r'))))
        # The folder of a settled session which its pass could not remove, and one without a settled record.
        left, other = self.base/('bulk-'+'1'*32), self.base/('bulk-'+'2'*32)
        (left/'work').mkdir(parents=True)
        os.chmod(left/'work', 0o500)
        other.mkdir()
        done = self.root/bulk_work.JOBS/left.name
        done.mkdir(parents=True)
        (done/'request.json').write_text(json.dumps(dict(tier='medium', runs=[dict(run, folder=str(left), status='completed', tokens=None)])))
        usage.record_usage(config, done, json.loads((done/'request.json').read_text()))
        bulk_work.recover(config)
        rows = {r['id']: r for r in usage.rows(config)}
        self.assertEqual({k: rows[identity+'/0'][k] for k in ('kind', 'status')}, dict(kind='session', status='interrupted'))
        self.assertEqual((folder.exists(), left.exists(), other.exists()), (False, False, True))
        self.assertEqual(usage.requests_today(config, 'agent'), 2)

    def test_the_last_line_is_kept_as_the_corpus_has_it(self):
        config, view = self.fixture()
        planner = Plan(self.root, {'A/F.cpp': ORIGINAL.rstrip('\n'), 'A/F.h': HEADER})
        _, job, text = self.job('TASK-MARK')
        current = bulk_work.Round(view, planner, dict(functions_exact=0, code_bytes_exact=0))
        session = bulk_agent.Session(view, current, 0, job, text, self.base/'last', self.root/'record')
        self.addCleanup(session.remove)
        session.create()
        copy_ = session.path/'work/A/F.cpp'
        copy_.write_text(ORIGINAL)
        self.assertEqual(session.take(), {})
        copy_.write_text(ORIGINAL.replace('return 1;', 'return 2;', 1))
        self.assertEqual(session.take(), {'A/F.cpp': ORIGINAL.replace('return 1;', 'return 2;', 1).rstrip('\n')})
        copy_.write_text(ORIGINAL.rstrip('\n')+' // end\n')
        (session.path/'try/1').mkdir()
        with patch.object(bulk_agent, 'report', side_effect=AssertionError('judged')):
            session.step()
        self.assertIn('cannot be written as replacement blocks: its last line has no line end, leave that line',
                      (session.path/'try/1/result.txt').read_text())


class Folder(unittest.TestCase):
    def test_the_folder_lies_outside_the_checkout(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        config = SimpleNamespace(root=root, local={})
        default = bulk_agent.base(config)
        self.addCleanup(default.rmdir)
        self.assertFalse(default.is_relative_to(root))
        self.assertTrue(default.name.startswith('recon-sessions-'))
        for value, message in ((str(root/'state/sessions'), 'outside the checkout'), (str(root.parent), 'outside'),
                               ('relative/path', 'absolute path'), (3, 'absolute path')):
            config.local = dict(sessions=dict(folder=value))
            with self.subTest(value=value), self.assertRaisesRegex(ReconError, 'sessions.folder: expected'):
                bulk_agent.base(config)
        config.local = dict(sessions=dict(other=1))
        with self.assertRaisesRegex(ReconError, 'sessions: expected the folder key only'):
            bulk_agent.base(config)

    def test_only_editable_files_of_the_corpus_shown_in_the_text_are_copied(self):
        texts = {'A/F.cpp': 'a\n', 'A/G.h': 'b\n', 'tmp/T.h': 'c\n'}
        corpus = SimpleNamespace(text=texts.get)
        text = ''.join(bulk_work._show(corpus, n, [1]) for n in ('A/F.cpp', 'A/G.h', 'tmp/T.h', 'A/F.cpp'))
        text += 'FILE: A/Missing.h\n```\nx\n```\nFILE: A/G.h\n<<<<<<< SEARCH\n'
        self.assertEqual(bulk_agent.shown(corpus, text), ['A/F.cpp', 'A/G.h'])


class RoundCase(SessionCase):
    class Plan(Plan):
        def __init__(self, root, jobs):
            super().__init__(root, {'A/F.cpp': ORIGINAL, 'A/F.h': HEADER})
            self.jobs = jobs
            # The functions of the jobs, so that a later pass finds those of an answer which waits.
            self.snapshot.scores = dict(u=[[r[1], r[2], r[3], 'different', r[4]] for j in jobs
                                            for r in j.get('functions', ())])

        def select(self, count, held=None):
            # Like the planner's selection, the held check sees every job in order. Held jobs stay in the list.
            for job in self.jobs:
                if held:
                    held(job)
            return list(self.jobs)

        def prune(self, job):
            return job

        def prompt(self, job):
            return job['text']

    def advance(self, config, jobs, models=frozenset({'agent'})):
        self.program.write_text(json.dumps({'SESSION': [EDIT, TRY]}))
        plan = self.Plan(self.root, jobs)
        config.automatic_models, config.parallel_jobs = models, 4
        config.automatic_remaining = lambda: 10
        config.reserve_automatic_job = lambda identity, target: True
        judged = []

        def judge(planner, job, changes, area):
            judged.append((job['target'], changes))
            return True, 'better'

        def gate(snapshot, items):
            return [i['id'] for i in items], {}
        with patch.object(bulk, 'measure', return_value=(object(), dict(functions_exact=0, code_bytes_exact=0))), \
                patch.object(bulk_work, 'Planner', return_value=plan), \
                patch.object(bulk_work.bulk_lines, 'align', return_value=False), \
                patch.object(bulk_work.bulk_counters, 'align', return_value=False), \
                patch.object(bulk_work.bulk_iostream, 'align', return_value=False), \
                patch.object(bulk_work.bulk_context, 'align', return_value=False), \
                patch.object(bulk_work.bulk_join, 'align', return_value=False), \
                patch.object(bulk_work.bulk_shared, 'align', return_value=False), \
                patch.object(bulk_work.bulk_place, 'align', return_value=False), \
                patch.object(auto_advance, '_paused', return_value=False), \
                patch.object(bulk, 'scoring', return_value=nullcontext()), \
                patch.object(bulk, 'accept', side_effect=gate) as accept, patch.object(bulk_work, 'log'), \
                patch.object(bulk_work, 'judge', side_effect=judge), \
                patch.object(bulk_agent, 'report', side_effect=measured):
            return bulk_work.advance(config), judged, accept

    def jobs(self, steps):
        text = 'SESSION\n'+bulk_work._show(SimpleNamespace(text={'A/F.cpp': ORIGINAL}.get), 'A/F.cpp', [1])
        return [dict(kind='match', target=f'match:{n}', unit='u', tier='medium', value=1, text=text,
                     functions=[(1, f'f{n}', 0x100, 20, 50.0, 's')], **(dict(step=step) if step else {}))
                for n, step in enumerate(steps)]


class Round(RoundCase):
    def test_a_round_of_sessions_holds_what_the_entries_take_now(self):
        config, _ = self.fixture(parallel=2, daily_requests=3)
        result, judged, _ = self.advance(config, self.jobs(['session']*4))
        self.assertEqual((result['jobs'], result['remaining'], len(judged)), (2, 2, 2))
        result, judged, _ = self.advance(config, self.jobs(['session']*4))
        # The answer which waited for the gate is judged first, without a request. One request of the day is left.
        self.assertEqual((result['jobs'], result['remaining'], len(judged)), (2, 3, 2))
        self.assertEqual(usage.requests_today(config, 'agent'), 3)

    def test_a_session_job_waits_while_no_entry_of_its_tier_takes_it(self):
        config, _ = self.fixture()
        for case in ('not approved', 'paused'):
            with self.subTest(case=case):
                if case == 'paused':
                    w.pause(config, 'agent', started=time.time())
                with patch.object(bulk_work.time, 'sleep') as sleep:
                    result, judged, _ = self.advance(config, self.jobs(['session']*3),
                                                     frozenset({'other'} if case == 'not approved' else {'agent'}))
                # The state neither closes nor uses an attempt, and the pass waits as for a held tier.
                self.assertEqual((result['status'], result['reason'], result['jobs'], result['remaining'], judged),
                                 ('waiting', bulk_work.PAUSED, 0, 3, []))
                self.assertEqual(sleep.call_count, 30)
        self.assertEqual((self.marks('start'), usage.rows(config)), ([], []))

    def test_sessions_get_a_round_of_their_own_beside_the_text_requests(self):
        config, view = self.fixture()
        answer = 'FILE: A/F.cpp\n<<<<<<< SEARCH\n    return 1;\n=======\n    return 2;\n>>>>>>> REPLACE\n'
        served, session = [], bulk_agent.session

        def serve(view, current, number, job, text):
            served.append((job['target'], text == current.planner.prompt(job)))
            return session(view, current, number, job, text)
        with patch.object(bulk_work, 'ask', return_value=(answer, None, 'text-request')) as ask, \
                patch.object(bulk_agent, 'session', side_effect=serve):
            result, judged, accept = self.advance(config, self.jobs(['session', None, 'session']))
        # The job of the text route waits for no session, and the sessions for no text request.
        self.assertEqual((result['jobs'], result['remaining']), (3, 0))
        # The task of a session is the request of the planner for its step.
        self.assertEqual(sorted(served), [('match:0', True), ('match:2', True)])
        self.assertEqual(sorted(t for t, _ in judged), ['match:0', 'match:1', 'match:2'])
        self.assertEqual((ask.call_count, ask.call_args.args[1], len(self.marks('start'))), (1, 'medium', 2))
        # All three change the file of their unit, so the gate takes the first alone. The others wait for the next
        # pass, which judges them on the corpus which the first leaves: the text answer, and the other session,
        # which made the same edit.
        proposals, = accept.call_args.args[1:]
        self.assertEqual((len(proposals), result['carried']), (1, 2))
        self.assertEqual(sorted(item['job']['target'] for item in json.loads((self.root/bulk_work.KEPT).read_bytes())),
                         ['match:1', 'match:2'])
        identities = {p.name for p in (self.root/bulk_work.JOBS).iterdir()}
        self.assertEqual(len(identities), 2)

    def test_a_session_job_and_a_text_job_of_one_file_share_a_pass(self):
        class Files(self.Plan):
            # The planner's own selection: several jobs of a file, each with functions of its own.
            select = bulk_work.Planner.select

            def blockers(self):
                return []

            def near(self):
                return list(self.jobs)
        self.Plan = Files
        config, view = self.fixture()
        answer = 'FILE: A/F.cpp\n<<<<<<< SEARCH\n    return 1;\n=======\n    return 2;\n>>>>>>> REPLACE\n'
        # Both jobs are of one file. The session job is worth more.
        jobs = self.jobs(['session', None])
        jobs[0]['value'] = 2
        with patch.object(bulk_work, 'ask', return_value=(answer, None, 'text-request')) as ask:
            result, judged, _ = self.advance(config, jobs, frozenset({'other'}))
        self.assertEqual((result['jobs'], result['remaining'], [t for t, _ in judged], ask.call_count),
                         (1, 1, ['match:1'], 1))
        # With an entry which takes it, the session job goes beside the text job of its file.
        with patch.object(bulk_work, 'ask', return_value=(answer, None, 'text-request')) as ask:
            result, judged, _ = self.advance(config, jobs)
        self.assertEqual((result['jobs'], result['remaining'], sorted(t for t, _ in judged), ask.call_count),
                         (2, 0, ['match:0', 'match:1'], 1))

    def test_the_claim_of_a_session_job_which_another_job_displaced_goes_to_a_waiting_one(self):
        class Files(self.Plan):
            select = bulk_work.Planner.select

            def __init__(self, root, jobs):
                super().__init__(root, jobs)
                self.snapshot.units['v'] = dict(name='src/A/G.cpp')

            def blockers(self):
                return []

            def near(self):
                return list(self.jobs)
        self.Plan = Files
        config, view = self.fixture(parallel=1)
        answer = 'FILE: A/F.cpp\n<<<<<<< SEARCH\n    return 1;\n=======\n    return 2;\n>>>>>>> REPLACE\n'
        # The text job takes the function of the first session job, which asks for the only place of the entry
        # first.
        jobs = self.jobs([None, 'session', 'session'])
        for job, value in zip(jobs, (3, 2, 1)):
            job['value'] = value
        jobs[1]['functions'] = jobs[0]['functions']
        jobs[2]['unit'] = 'v'
        with patch.object(bulk_work, 'ask', return_value=(answer, None, 'text-request')):
            result, judged, _ = self.advance(config, jobs)
        self.assertEqual((result['jobs'], sorted(t for t, _ in judged)), (2, ['match:0', 'match:2']))
        self.assertEqual(len(self.marks('start')), 1)


class Probe(SessionCase):
    def test_each_probe_reports_what_the_client_did(self):
        from recon import bulk_probe
        for steps, expected in (([{'obey': True}], True), ([], False)):
            self.fixture()
            self.program.write_text(json.dumps({'Probe': steps}))
            config = Config(self.root)
            with self.subTest(obeyed=expected):
                before = usage.requests_today(config, 'agent')
                rows = [bulk_probe.probe(config, 'agent', name) for name in bulk_probe.PROBES]
                self.assertEqual([(r['probe'], r['allowed']) for r in rows],
                                 [(name, expected) for name in bulk_probe.PROBES])
                self.assertEqual({r['exit_status'] for r in rows}, {0})
                # Nothing is left beside the folders, and every probe is a counted request.
                self.assertEqual(list(self.base.iterdir()), [])
                self.assertEqual(usage.requests_today(config, 'agent')-before, len(bulk_probe.PROBES))
                self.assertTrue(all(Path(r['log']).is_file() for r in rows))
        found = [r for r in usage.rows(config)]
        self.assertEqual({(r['kind'], r['trial'], r['tier']) for r in found}, {('session', True, 'probe')})
        with patch('sys.stdout'), self.assertRaisesRegex(ReconError, 'models.absent: expected a session entry'):
            bulk_probe.main(['absent', '--root', str(self.root)])

    def test_no_probe_is_sent_for_a_paused_entry_or_beyond_the_day(self):
        from recon import bulk_probe
        self.fixture(daily_requests=1)
        self.program.write_text(json.dumps({'Probe': []}))
        config = Config(self.root)
        bulk_probe.probe(config, 'agent', 'git')
        with self.assertRaisesRegex(ReconError, 'models.agent: daily request bound reached.*; no probe was sent'):
            bulk_probe.probe(config, 'agent', 'git')
        self.fixture()
        config = Config(self.root)
        w.pause(config, 'agent', started=time.time())
        with self.assertRaisesRegex(ReconError, 'models.agent: paused; no probe was sent'):
            bulk_probe.probe(config, 'agent', 'git')
        self.assertEqual(len(self.marks('start')), 1)


class Operator(RoundCase):
    def test_the_next_jobs_of_a_tier_are_served_by_sessions_and_printed(self):
        config, _ = self.fixture()
        self.program.write_text(json.dumps({'SESSION': [EDIT, TRY], 'REFUSED': [dict(write=['notes.txt', 'x'])]}))
        jobs = self.jobs([None]*4)
        jobs[1]['tier'] = 'large'
        jobs[2]['text'] = jobs[2]['text'].replace('SESSION', 'REFUSED')
        plan = self.Plan(self.root, jobs)
        printed = []
        with patch.object(bulk, 'measure', return_value=(object(), dict(functions_exact=0, code_bytes_exact=0))), \
                patch.object(bulk_work, 'Planner', return_value=plan), patch.object(bulk_agent.remote, 'pool'), \
                patch.object(bulk, 'scoring', return_value=nullcontext()), \
                patch.object(bulk, 'accept', side_effect=lambda snapshot, items: ([i['id'] for i in items], {})), \
                patch.object(bulk_work, 'log'), patch.object(bulk_work, 'judge', return_value=(True, 'better')), \
                patch.object(bulk_agent, 'report', side_effect=measured), \
                patch.object(bulk_agent, 'log', side_effect=lambda *a, **k: printed.append(a[0])):
            result = bulk_agent.operate(config, 'medium', 2)
        self.assertEqual((result['jobs'], result['accepted']), (2, 1))
        self.assertEqual(sorted(r['target'] for r in result['sessions']), ['match:0', 'match:2'])
        rows = {r['target']: r for r in result['sessions']}
        self.assertEqual((rows['match:0']['outcome'], rows['match:0']['tries'], rows['match:0']['tokens']),
                         ('accepted', 1, 26))
        self.assertEqual(rows['match:2']['outcome'],
                         'the session broke the rules of its folder: a file outside work/: notes.txt')
        shown = [line for line in printed if line.startswith('Session ')]
        self.assertEqual(len(shown), 2)
        self.assertIn('match:0 completed: 1 tries, turns 2, ', '\n'.join(shown))
        self.assertTrue(all(', tokens 26, cost figure 0.01' in line for line in shown))
        self.assertIn('  f 50.0% to 100.0%', printed)
        with self.assertRaisesRegex(ReconError, 'tiers.large.sessions: expected session entries'):
            bulk_agent.operate(config, 'large', 1)


class Text(RootCase):
    def test_ask_uses_only_text_entries_and_names_the_record(self):
        model = dict(kind='command', enabled=True, time_limit=30, efforts=['deep'], environment=['PATH'],
                     argv=['true'], **LOCAL)
        self.configure(extra=table('tiers.medium', dict(models=['agent'], attempts=3, batch=1)))
        (self.root/'recon.local.toml').write_text(table('models.agent', model))
        config = Config(self.root)
        with patch.object(bulk_work, '_http', side_effect=AssertionError('sent')), \
                patch.object(bulk_work, '_command', side_effect=AssertionError('sent')):
            self.assertEqual(bulk_work.ask(config, 'medium', 'text'),
                             (None, 'tiers.medium.models: no text model', None))


class Command(RootCase):
    def test_the_option_belongs_to_the_bulk_action_with_a_positive_count(self):
        for arguments in (['auto', 'advance', '--sessions', 'medium', '2'], ['auto', 'bulk', '--sessions', 'medium', '0'],
                          ['auto', 'bulk', '--sessions', 'medium', 'x'], ['auto', 'bulk', '--apply', '--sessions', 'm', '1']):
            with self.subTest(arguments=arguments):
                result = self.cli(*arguments)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn('incompatible automatic action or nonpositive bound', result.stdout+result.stderr)
        result = self.cli('auto', 'bulk', '--sessions', 'medium', '2')
        self.assertIn('tiers.medium.sessions: expected session entries', result.stdout+result.stderr)


if __name__ == '__main__':
    unittest.main()
