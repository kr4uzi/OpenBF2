"""Command stand-ins exercise requests, retries and process failure without services."""
import copy
import csv
import json
from pathlib import Path
import signal
import subprocess
import sys
import time
from unittest.mock import patch

from recon import workers as w, chat, usage
from recon.config import Config, ReconError
from recon.lifetime import CommandInterrupted
from support import RootCase
import test_worker_config


class ChatTests(RootCase):
    fixture_config = test_worker_config.WorkerConfigTests.fixture

    def fixture(self, code=None, answer='file', stdin=True):
        c = self.fixture_config()
        script = self.root/'standin.py'
        audit = self.root/'audit'; audit.mkdir(exist_ok=True)
        script.write_text('''from pathlib import Path
import os, sys, re, json, time, subprocess, signal
work, answer, request, audit = map(Path, sys.argv[1:5])
assert Path.cwd() == work and work.stat().st_mode & 0o777 == 0o700
assert not (work/'job.json').exists() and not (work/'try.sh').exists()
text = sys.stdin.read() if sys.argv[5] == 'stdin' else request.read_text()
assert text == request.read_text()
number = len(list(audit.glob('request-*')))+1
(audit/('request-'+str(number))).write_text(text)
ids = re.findall(r'^## ([A-Za-z0-9_.-]+)$', text.split('Shared context:\\n', 1)[1], re.M)
''' + (code if code is not None else '''out = ''.join('## '+f+'\\n```cpp\\nvoid body() {}\\n```\\n' for f in ids)
if sys.argv[6] == 'stdout': print(out, end='')
else: answer.write_text(out)
print('TOKENS 1,234', file=sys.stderr)
'''))
        model = dict(kind='chat', transport='command', enabled=True, time_limit=5,
                     argv=[sys.executable, str(script), '{work}', '{answer}', '{request}', str(audit),
                           'stdin' if stdin else 'file', answer, '{model}', '{effort}'],
                     efforts=['deep'], stdin=stdin, answer=answer,
                     limit_pattern='LIMIT', tokens_pattern=r'TOKENS ([0-9,]+)',
                     model='fixture-model', effort='deep')
        c.data['models'] = {'first': model}
        for tier in c.data['tiers'].values():
            tier['models'] = ['first']
        c.local['models'] = {'first': dict(model='fixture-model', effort='deep')}
        c.validate()
        return c

    def test_batch_retry_prefix_last_candidate_diff_and_exact_removed(self):
        c = self.fixture()
        folder = w.create_job(c, 'small', ['f', 'g'], trial=True, shared_context='class Context {};')
        calls = []
        def compare(function, candidate):
            self.assertEqual(candidate.read_text(), 'void body() {}\n')
            self.assertIn('state/compare', str(candidate))
            calls.append(function)
            return '100% exact\n' if function == 'f' or calls.count(function) == 2 else '50% near\ndiffering line 1\n'
        result = w.run(c, 'small', 'first', folder, compare)
        self.assertEqual(result['status'], 'completed')
        self.assertEqual(calls, ['f', 'g', 'g'])
        first, second = [(self.root/f'audit/request-{i}').read_text() for i in (1, 2)]
        self.assertEqual(first.split('## F1\n')[0], second.split('## F2\n')[0])
        self.assertNotIn('## F1\n', second)
        self.assertIn('Last candidate:', second)
        self.assertIn('differing line 1', second)
        self.assertNotIn('Function packet', second)
        self.assertEqual(list((self.root/'state/requests').iterdir()), [])
        self.assertFalse((self.root/'results').exists())
        stats = usage.summary(c)['first']
        self.assertEqual((stats['runs'], stats['functions'], stats['exact_functions'], stats['tokens']), (2, 3, 2, 2468))
        self.assertEqual(stats['tokens_per_exact_function'], 1234)
        self.assertEqual([r['unknown_ids'] for r in w.read_job(folder)['runs']], [0, 0])
        before = (self.root/'state/usage.jsonl').read_bytes()
        usage.record_usage(c, folder, w.read_job(folder))
        self.assertEqual((self.root/'state/usage.jsonl').read_bytes(), before)

    def test_stdout_answer_keeps_stderr_separate_and_file_input(self):
        c = self.fixture(answer='stdout', stdin=False)
        result = w.trial(c, 'small', 'first', 2)
        self.assertEqual((result['status'], result['runs'], result['compare_calls'], result['tokens']), ('completed', 2, 4, 2468))
        self.assertFalse((self.root/'results').exists())

    def test_missing_functions_unknown_ids_and_malformed_answers_use_attempts(self):
        for code, malformed, unknown in [
            ("answer.write_text('nonsense')", False, 0),
            ("answer.write_text('## alien\\n```cpp\\nx\\n```\\n')", False, 1),
            ("answer.write_text('')", False, 0)]:
            with self.subTest(code=code):
                c = self.fixture(code)
                folder = w.create_job(c, 'small', ['f'], trial=True)
                result = w.run(c, 'small', 'first', folder, lambda *args: self.fail('no candidate'))
                data = w.read_job(folder)
                self.assertEqual(result['status'], 'failed')
                self.assertEqual(len(data['runs']), 3)
                self.assertEqual(len(data['results']), 3)
                self.assertTrue(all(v['verdict'] == 'no candidate in answer\n' for v in data['results'].values()))
                self.assertEqual(data['runs'][0].get('malformed', False), malformed)
                self.assertEqual(data['runs'][0].get('unknown_ids', 0), unknown)
                self.assertIsNone(data['runs'][0]['tokens'])
                self.assertEqual(usage.summary(c)['first']['unknown_token_runs'], len(usage.rows(c)))

    def test_section_parser_and_byte_bounds(self):
        answer = '## f\n```cpp\nbody\n```\n'
        self.assertEqual(chat.parse(answer, ['f'], 100)[0], {'f': 'body\n'})
        for prose in ['prose\n'+answer, answer+'tail']:
            self.assertEqual(chat.parse(prose, ['f'], 1000)[0], {'f': 'body\n'})
        for bad in [answer+answer, answer[:-5], '## f\n```python\nx\n```', '## f\n```cpp\n```cpp\nx\n```']:
            with self.subTest(bad=bad):
                self.assertEqual(chat.parse(bad, ['f'], 1000)[0], {})
        with self.assertRaisesRegex(ReconError, 'byte limit'):
            chat.parse(answer, ['f'], 2)
        with patch.object(w, 'MAX_CANDIDATE_BYTES', 2):
            self.assertEqual(chat.parse(answer, ['f'], 100)[0], {})

    def test_request_context_packet_feedback_and_total_bounds(self):
        c = self.fixture()
        with self.assertRaisesRegex(ReconError, 'shared context'):
            w.create_job(c, 'small', ['f'], shared_context='x'*(c.data['chat']['context_bytes']+1))
        folder = w.create_job(c, 'small', ['f'], trial=True)
        data = w.read_job(folder)
        for key in ('packet_bytes', 'request_bytes'):
            old = c.data['chat'][key]; c.data['chat'][key] = 1
            with self.subTest(key=key), self.assertRaises(ReconError):
                chat.compose(c, folder, data, ['f'])
            c.data['chat'][key] = old
        c.data['chat']['feedback_bytes'] = 4
        def compare(*args): return '50% near\n'+'x'*100
        w.run(c, 'small', 'first', folder, compare)
        second = (self.root/'audit/request-2').read_text()
        self.assertIn('Compare differences:\n50% ', second)
        self.assertNotIn('x'*10, second)

    def test_timeout_limit_nonzero_and_resume(self):
        for code, status in [("time.sleep(10)", 'timeout'), ("print('LIMIT'); sys.exit(1)", 'limited'), ("sys.exit(2)", 'failed')]:
            with self.subTest(status=status):
                c = self.fixture(code)
                c.data['models']['first']['time_limit'] = 1
                folder = w.create_job(c, 'small', ['f'], trial=True)
                start = time.monotonic()
                result = w.run(c, 'small', 'first', folder)
                self.assertEqual(result['status'], status)
                self.assertLess(time.monotonic()-start, 4)
                self.assertEqual(list((self.root/'state/requests').iterdir()), [])
                if status == 'limited':
                    self.assertIn('first', w.scheduling(c)['pauses'])
                    with self.assertRaisesRegex(ReconError, 'paused'):
                        w.run(c, 'small', 'first', folder)
                    (self.root/'state/workers.json').unlink()

    def test_interrupted_compare_resumes_pending_without_resending_exact(self):
        c = self.fixture()
        folder = w.create_job(c, 'small', ['f', 'g'], trial=True)
        calls = []
        def compare(function, candidate):
            calls.append(function)
            return '100% exact\n'
        real = w.publish_result
        def interrupt(folder, path, verdict):
            if 'f/1' in str(path): raise CommandInterrupted()
            return real(folder, path, verdict)
        with patch.object(w, 'publish_result', side_effect=interrupt), self.assertRaises(CommandInterrupted):
            w.run(c, 'small', 'first', folder, compare)
        self.assertEqual(w.read_job(folder)['status'], 'interrupted')
        self.assertEqual(w.run(c, 'small', 'first', folder, compare)['status'], 'completed')
        self.assertEqual(calls, ['f', 'g'])
        self.assertEqual(len(list((self.root/'audit').glob('request-*'))), 1)
        self.assertEqual(len(usage.rows(c)), 1)

    def test_interrupted_command_resumes_at_next_request(self):
        c = self.fixture()
        folder = w.create_job(c, 'small', ['f'], trial=True)
        real = chat.command
        def interrupt(*args, **kwargs):
            result, _ = real(*args, **kwargs)
            result.pop('answer', None)
            result['status'] = 'interrupted'
            return result, CommandInterrupted()
        with patch.object(chat, 'command', side_effect=interrupt), self.assertRaises(CommandInterrupted):
            w.run(c, 'small', 'first', folder)
        result = w.run(c, 'small', 'first', folder, lambda *args: '100% exact\n')
        self.assertEqual(result['status'], 'completed')
        self.assertEqual(len(w.read_job(folder)['runs']), 2)
        self.assertEqual(len(w.read_job(folder)['results']), 1)

    def test_answer_file_link_and_oversize_are_refused(self):
        for code in ["answer.symlink_to(request)", "answer.write_text('x'*2048)"]:
            c = self.fixture(code)
            c.data['chat']['answer_bytes'] = 1024
            result, _ = chat.command(c, 'first', 'Shared context:\n## f\npacket\n')
            self.assertEqual(result['status'], 'failed')
            self.assertEqual(list((self.root/'state/requests').iterdir()), [])

    def test_config_validation_transport_fields_tokens_and_http(self):
        c = self.fixture()
        original = copy.deepcopy(c.data['models']['first'])
        for key, value in [('transport', 'other'), ('stdin', 1), ('answer', 'other'), ('tokens_pattern', '(a)(b)'),
                           ('tokens_pattern', '['), ('tokens_pattern', ''), ('tokens_pattern', 'x'*1025), ('argv', ['x', '{job}'])]:
            c.data['models']['first'] = dict(original, **{key:value})
            with self.subTest(key=key), self.assertRaises(ReconError): c.validate()
        c.data['models']['first'] = original
        c.data['chat']['unknown'] = 1
        with self.assertRaisesRegex(ReconError, 'chat: unknown'): c.validate()
        del c.data['chat']['unknown']
        for value in (0, True, 33554433):
            c.data['chat']['answer_bytes'] = value
            with self.assertRaisesRegex(ReconError, 'chat.answer_bytes'): c.validate()
        c.data['chat']['answer_bytes'] = 1024
        c.data['models']['first'] = dict(kind='chat', transport='http', protocol='fixture', endpoint='local', key='fixture', time_limit=1, enabled=True)
        c.local['keys'] = {'fixture':'invented'}
        c.validate()
        with patch('subprocess.Popen', side_effect=AssertionError('must not send')), self.assertRaisesRegex(ReconError, 'not built yet'):
            w.resolved(c, 'first', self.root)

    def test_tokens_tail_unknown_separators_and_usage_cap(self):
        model = {'tokens_pattern': r'TOKENS (.*)'}
        for text, value in [('TOKENS 1,234',1234), ('TOKENS 1 234',1234), ('TOKENS 1_234',1234),
                            ('TOKENS 1234',1234), ('TOKENS 12,34',None), ('absent',None), ('TOKENS abc',None)]:
            self.assertEqual(usage.tokens(model, text.encode()), value)
        c = self.fixture()
        w.trial(c, 'small', 'first', 1)
        with patch.object(usage, 'MAX_USAGE_BYTES', 1), self.assertRaisesRegex(ReconError, 'cap'):
            usage.summary(c)
        data = w.read_job(next((self.root/'state/jobs').iterdir()))
        before = (self.root/'state/usage.jsonl').stat().st_size
        with patch.object(usage, 'MAX_USAGE_BYTES', before), self.assertRaisesRegex(ReconError, 'cap reached'):
            usage.record_usage(c, self.root/'state/jobs/new', data)
        self.assertEqual((self.root/'state/usage.jsonl').stat().st_size, before)

    def persist(self, config):
        lines = []
        for table in ('models', 'tiers'):
            for name, values in config.data[table].items():
                lines.append(f'[{table}.{name}]')
                for key, value in values.items():
                    lines.append(key+' = '+json.dumps(value))
        (self.root/'recon.local.toml').write_text('\n'.join(lines)+'\n')

    def test_cli_trial_and_status_json(self):
        c = self.fixture()
        self.persist(c)
        result = self.cli('worker', 'trial', '--tier', 'small', '--model', 'first', '--functions', '2', check=True)
        self.assertIn('compare calls', result.stdout)
        self.assertIn('chat  2  4', result.stdout)
        status = json.loads(self.cli('status', '--json', check=True).stdout)
        self.assertEqual(status['usage']['first']['tokens'], 2468)
        self.assertEqual(status['usage']['first']['exact_functions'], 2)
        self.assertFalse((self.root/'results').exists())
        self.assertEqual(self.cli('worker', 'trial', '--tier', 'small', '--functions', '9').returncode, 2)

    def test_cli_agent_protocol_trial(self):
        c = self.fixture_config()
        script = self.root/'agent.py'
        script.write_text('''from pathlib import Path
import json, subprocess
metadata = json.loads(Path('job.json').read_text())
for function in metadata['functions']:
    for number in (1, 2):
        Path('work/body.cpp').write_text('void body() {}')
        subprocess.run(['./try.sh', function, 'work/body.cpp'], check=True)
print('TOKENS 5,000')
''')
        for model in c.data['models'].values():
            model['argv'] = [sys.executable, str(script)]
            model['tokens_pattern'] = r'TOKENS ([0-9,]+)'
        self.persist(c)
        result = self.cli('worker', 'trial', '--tier', 'small', '--model', 'first', '--functions', '2', check=True)
        self.assertIn('command  1  4', result.stdout)
        self.assertIn('5000', result.stdout)
        self.assertFalse((self.root/'results').exists())

    def test_stdout_bound_and_current_tail_tokens(self):
        c = self.fixture("print('x'*4096); print('TOKENS 20', file=sys.stderr)", answer='stdout')
        c.data['chat']['answer_bytes'] = 1024
        result, _ = chat.command(c, 'first', 'Shared context:\n## f\npacket\n')
        self.assertEqual(result['status'], 'failed')
        self.assertIn('byte limit', result['reason'])
        c = self.fixture("print('old TOKENS 99'); print('x'*4096); print('TOKENS 20')")
        with patch.object(w, 'MAX_LIMIT_BYTES', 64):
            result, _ = chat.command(c, 'first', 'Shared context:\n## f\npacket\n')
        self.assertEqual(result['tokens'], 20)

    def test_limit_fallback_and_hard_interruption_recovery(self):
        c = self.fixture("print('LIMIT'); sys.exit(1)")
        c.data['models']['second'] = copy.deepcopy(c.data['models']['first'])
        good = self.root/'good.py'
        good.write_text("from pathlib import Path\nimport sys\nPath(sys.argv[1]).write_text('## F1\\n```cpp\\nvoid f() {}\\n```\\n')\n")
        c.data['models']['second']['argv'] = [sys.executable, str(good), '{answer}']
        c.local['models']['second'] = copy.deepcopy(c.local['models']['first'])
        c.data['tiers']['small']['models'].append('second')
        c.validate()
        folder, result = w.dispatch(c, 'small', ['f'], lambda *args: '100% exact\n', trial=True)
        self.assertEqual(result['status'], 'completed')
        self.assertEqual([r['status'] for r in w.read_job(folder)['runs']], ['limited', 'completed'])
        self.assertFalse((self.root/'results').exists())

    def test_missing_executable_and_hook_failure_leave_resumable_manifest(self):
        c = self.fixture()
        folder = w.create_job(c, 'small', ['f'], trial=True)
        with patch.object(chat.subprocess, 'Popen', side_effect=OSError('spawn failed')):
            self.assertEqual(w.run(c, 'small', 'first', folder)['status'], 'failed')
        self.assertEqual(w.read_job(folder)['status'], 'failed')
        self.assertEqual(w.run(c, 'small', 'first', folder, lambda *args: '100% exact\n')['status'], 'completed')
        folder = w.create_job(c, 'small', ['g'], trial=True)
        def fail(*args): raise ReconError('compare failed')
        with self.assertRaisesRegex(ReconError, 'compare failed'):
            w.run(c, 'small', 'first', folder, fail)
        self.assertEqual(w.read_job(folder)['status'], 'failed')
        self.assertEqual(w.run(c, 'small', 'first', folder, lambda *args: '100% exact\n')['status'], 'completed')

    def test_signal_exit_never_matches_limit_and_records_signal(self):
        c = self.fixture("print('LIMIT', flush=True); os.kill(os.getpid(), signal.SIGTERM)")
        result, _ = chat.command(c, 'first', 'Shared context:\n## f\npacket\n')
        self.assertEqual((result['status'], result['signal']), ('failed', 'SIGTERM'))
        self.assertNotIn('first', w.scheduling(c)['pauses'])

    def test_request_snapshot_change_and_forged_candidate_are_refused(self):
        c = self.fixture()
        folder = w.create_job(c, 'small', ['f'], trial=True)
        def change(function, candidate):
            candidate.write_text('changed')
            return '100% exact\n'
        with self.assertRaisesRegex(ReconError, 'changed compare snapshot'):
            w.run(c, 'small', 'first', folder, change)
        self.assertEqual(w.read_job(folder)['results'], {})

    def test_unknown_long_body_is_ignored_and_counted(self):
        answer = '## unknown\n```cpp\nxxxxxxxx\n```\n## f\n```cpp\nx\n```\n'
        with patch.object(w, 'MAX_CANDIDATE_BYTES', 4):
            self.assertEqual(chat.parse(answer, ['f'], 100), ({'f':'x\n'}, 1))
