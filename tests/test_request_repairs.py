"""Request regressions use only disposable jobs and local command stand-ins."""
import copy
from unittest.mock import patch

from recon import chat, usage, workers as w
from recon.config import ReconError
from recon.lifetime import CommandInterrupted
from support import RootCase
import test_chat
import test_workers


class RequestRepairs(RootCase):
    fixture_config = test_chat.ChatTests.fixture_config
    fixture = test_chat.ChatTests.fixture
    persist = test_chat.ChatTests.persist

    def test_retry_sections_share_remaining_bytes_and_drop_candidate_last(self):
        c = self.fixture()
        folder = w.create_job(c, 'small', ['f', 'g'], trial=True)
        data = w.read_job(folder)
        for f, body in [('f', 'é'*400), ('g', 'small\n')]:
            p = folder/'try'/f/'1'; p.mkdir(parents=True)
            (p/'candidate.cpp').write_bytes(body.encode())
            data['results'][f+'/1'] = dict(verdict='é'*400)
        prefix = chat.compose(c, folder, dict(data, results={}), ['f']).rsplit('## ', 1)[0]
        c.data['chat']['request_bytes'] = len(prefix.encode())+300
        request = chat.compose(c, folder, data, ['f', 'g'])
        sections = request[len(prefix):].split('## ')
        self.assertLessEqual(len(request.encode()), c.data['chat']['request_bytes'])
        self.assertTrue(all(len(('## '+s).encode()) <= 150 for s in sections[1:]))
        self.assertIn('Last candidate omitted:', request)
        self.assertIn('small\n', request)
        self.assertNotIn('é'*400, request)

    def test_compose_failure_saves_failed_job_and_reason(self):
        c = self.fixture()
        folder = w.create_job(c, 'small', ['f'], trial=True)
        c.data['chat']['request_bytes'] = 1
        with patch.object(chat, 'command', side_effect=AssertionError('must not launch')):
            try:
                w.run(c, 'small', 'first', folder)
            except ReconError:
                pass
        data = w.read_job(folder)
        self.assertEqual(data['status'], 'failed')
        self.assertIn('request', data['reason'])
        self.assertEqual(data['results'], {})

    def test_trial_reports_zero_runs_when_composition_fails(self):
        c = self.fixture()
        c.data['chat']['request_bytes'] = 1
        result = w.trial(c, 'small', 'first', 1)
        self.assertEqual((result['status'], result['kind'], result['runs']), ('failed', 'chat', 0))

    def test_retry_composition_failure_ends_running_job(self):
        c = self.fixture()
        folder = w.create_job(c, 'small', ['f'], trial=True)
        def compare(*args):
            c.data['chat']['request_bytes'] = 1
            return '50% near\n'
        result = w.run(c, 'small', 'first', folder, compare)
        self.assertEqual(result['status'], 'failed')
        data = w.read_job(folder)
        self.assertEqual(data['status'], 'failed')
        self.assertIn('request', data['reason'])
        self.assertEqual(list(data['results']), ['f/1'])

    def test_unanswered_requests_never_allocate_attempts_and_resume_pause(self):
        c = self.fixture()
        for status in ('limited', 'timeout', 'failed', 'interrupted'):
            with self.subTest(status=status):
                w.schedule_path(c).unlink(missing_ok=True)
                folder = w.create_job(c, 'small', ['f'], trial=True)
                def command(*args, **kwargs):
                    if status == 'limited': w.pause(c, 'first')
                    return dict(status=status, seconds=1, tokens=23), (CommandInterrupted() if status == 'interrupted' else None)
                with patch.object(chat, 'command', side_effect=command):
                    try:
                        w.run(c, 'small', 'first', folder)
                    except CommandInterrupted:
                        pass
                data = w.read_job(folder)
                self.assertEqual(data['results'], {})
                self.assertNotIn('chat_pending', data)
                self.assertEqual(usage.rows(c)[-1]['tokens'], 23)
                if status == 'limited':
                    with patch.object(chat, 'command', side_effect=AssertionError('paused')):
                        with self.assertRaisesRegex(ReconError, 'paused'):
                            w.run(c, 'small', 'first', folder)
                    w.schedule_path(c).unlink()
                self.assertEqual(w.run(c, 'small', 'first', folder, lambda *args: '100% exact\n')['status'], 'completed')
                self.assertEqual(list(w.read_job(folder)['results']), ['f/1'])

    def test_launch_failure_is_recorded_without_result(self):
        c = self.fixture()
        folder = w.create_job(c, 'small', ['f'], trial=True)
        with patch.object(chat.subprocess, 'Popen', side_effect=OSError('spawn failed')):
            try:
                w.run(c, 'small', 'first', folder)
            except OSError:
                pass
        data = w.read_job(folder)
        self.assertEqual(data['status'], 'failed')
        self.assertNotIn('chat_pending', data)
        self.assertEqual(data['results'], {})
        self.assertEqual(len(usage.rows(c)), 1)

    def test_recover_running_request_does_not_cost_an_attempt(self):
        c = self.fixture()
        folder = w.create_job(c, 'small', ['f'], trial=True)
        with patch.object(chat, 'command', side_effect=SystemExit), self.assertRaises(SystemExit):
            w.run(c, 'small', 'first', folder)
        self.assertEqual(w.run(c, 'small', 'first', folder, lambda *args: '100% exact\n')['status'], 'completed')
        data = w.read_job(folder)
        self.assertEqual(list(data['results']), ['f/1'])
        self.assertEqual(data['runs'][0]['status'], 'interrupted')

    def test_parser_isolates_bad_sections_and_preserves_body_bytes(self):
        good = '## F2\n```cpp\na\rb\v\f\u0085\u2028\u2029\n```\n'
        body = 'a\rb\v\f\u0085\u2028\u2029\n'
        for bad in ('## F1\nx\n', '## F1\n```cpp\nx\n',
                    '## F1\n```cpp\nx\n```\n```\n',
                    '## F1\n```cpp\nx\n```\n## F1\n```cpp\nx\n```\n'):
            with self.subTest(bad=bad):
                candidates, _ = chat.parse('prose\n'+bad+good+'tail\n', ['F1', 'F2'], 1024)
                self.assertEqual(candidates, {'F2': body})

    def test_lost_section_keeps_bounded_head_replaced_next_request(self):
        c = self.fixture()
        folder = w.create_job(c, 'small', ['f', 'g'], trial=True)
        answers = ['é'*5000+'\n## F1\n```cpp\nfirst\n```\n## F2\nmissing\n',
                   'next\n## F2\nmissing\n', '## F2\n```cpp\nsecond\n```\n']
        heads = []
        def command(*args, **kwargs):
            heads.append(w.read_job(folder).get('answer_head'))
            return dict(status='completed', seconds=0, tokens=None, answer=answers.pop(0)), None
        with patch.object(chat, 'command', side_effect=command):
            result = w.run(c, 'small', 'first', folder, lambda *args: '100% exact\n')
        self.assertEqual(result['status'], 'completed')
        self.assertLessEqual(len(heads[1].encode()), 8192)
        self.assertTrue(heads[1].startswith('é'))
        self.assertEqual(heads[2], 'next\n## F2\nmissing\n')
        self.assertNotIn('answer_head', w.read_job(folder))
        self.assertEqual(w.read_job(folder)['runs'][0]['outside_lines'], 1)

    def test_labels_support_long_function_ids_and_remain_stable(self):
        c = self.fixture()
        names = ['f'*128, 'g'*128]
        folder = w.create_job(c, 'small', names, trial=True)
        calls = []
        def compare(f, path):
            calls.append(f)
            return '100% exact\n' if f == names[0] or calls.count(f) == 2 else '50% near\n'
        self.assertEqual(w.run(c, 'small', 'first', folder, compare)['status'], 'completed')
        first, second = [(self.root/f'audit/request-{i}').read_text() for i in (1, 2)]
        self.assertIn('## F1\n', first)
        self.assertIn('## F2\n', second)
        self.assertNotIn('## F1\n', second)
        self.assertEqual(calls, [names[0], names[1], names[1]])

    def test_trial_sentence_is_absent_in_real_prefix(self):
        c = self.fixture()
        folder = w.create_job(c, 'small', ['f'])
        data = w.read_job(folder)
        self.assertNotIn('packets are placeholders', chat.compose(c, folder, data, ['f']))
        data['trial'] = True
        self.assertIn('packets are placeholders', chat.compose(c, folder, data, ['f']))

    def test_tokens_last_match_and_stdout_answer_is_never_searched(self):
        self.assertEqual(usage.tokens({'tokens_pattern': r'TOKENS (\d+)'}, b'TOKENS 12\nTOKENS 34'), 34)
        c = self.fixture("print('TOKENS 7', file=sys.stderr, flush=True); time.sleep(.05); print('TOKENS 99')", answer='stdout')
        result, _ = chat.command(c, 'first', 'Shared context:\n')
        self.assertEqual(result['tokens'], 7)

    def test_request_cleanup_restores_owned_directory_permissions(self):
        c = self.fixture("answer.write_text(''); (work/'locked').mkdir(); (work/'locked'/'leaf').touch(); (work/'locked').chmod(0)")
        result, _ = chat.command(c, 'first', 'Shared context:\n')
        self.assertEqual(result['status'], 'completed')
        self.assertEqual(list((self.root/'state/requests').iterdir()), [])

    def test_request_root_without_permissions_is_still_removed(self):
        c = self.fixture("answer.write_text(''); work.chmod(0)")
        result, _ = chat.command(c, 'first', 'Shared context:\n')
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(list((self.root/'state/requests').iterdir()), [])

    def test_check_reports_leftovers_even_for_a_disabled_entry(self):
        c = self.fixture()
        base = self.root/'state/requests'; base.mkdir(parents=True)
        (base/'request-leftover').mkdir()
        c.data['models']['first']['enabled'] = False
        report = w.check(c, 'first')['first']
        self.assertFalse(report['exists'])
        self.assertIn('disabled', report['error'])
        self.assertIn('request-leftover', report['error'])

    def test_request_cleanup_is_bounded_reports_leftover_and_uses_fresh_folder(self):
        c = self.fixture("answer.write_text(''); (work/'d/e/f').mkdir(parents=True)")
        with patch.object(w, 'MAX_TMP_CLEANUP_DEPTH', 1):
            result, _ = chat.command(c, 'first', 'Shared context:\n')
        self.assertEqual(result['status'], 'failed')
        self.assertIn('cleanup', result['reason'])
        leftover = next((self.root/'state/requests').iterdir())
        self.assertIn('leftover', w.check(c, 'first')['first']['error'])
        # A stubborn old folder cannot prevent another command from launching.
        real = w.os.rmdir
        def refuse(path, *args, **kwargs):
            if str(path) == leftover.name: raise PermissionError('leftover')
            return real(path, *args, **kwargs)
        c = self.fixture()
        with patch.object(w.os, 'rmdir', side_effect=refuse):
            result, _ = chat.command(c, 'first', 'Shared context:\n')
        self.assertEqual(result['status'], 'completed')
        self.assertEqual(list((self.root/'state/requests').iterdir()), [leftover])

    def test_request_sweep_uses_configured_operation_budget_and_never_follows_links(self):
        c = self.fixture("answer.write_text(''); [(work/str(i)).touch() for i in range(100)]")
        c.data['run'].update(tmp_entries=1, tmp_depth=1)
        result, _ = chat.command(c, 'first', 'Shared context:\n')
        self.assertEqual(result['status'], 'failed')
        self.assertIn('operation limit', result['reason'])
        c = self.fixture("answer.write_text(''); (work/'link').symlink_to(audit, target_is_directory=True)")
        result, _ = chat.command(c, 'first', 'Shared context:\n')
        self.assertEqual(result['status'], 'completed')
        self.assertTrue((self.root/'audit').is_dir())

    def test_request_entry_and_depth_limits_fail_even_when_cleanup_can_finish(self):
        for settings, code, reason in [
                (dict(tmp_entries=5), "[(work/str(i)).touch() for i in range(6)]", 'entry limit'),
                (dict(tmp_depth=1), "(work/'a/b').mkdir(parents=True)", 'depth limit')]:
            with self.subTest(reason=reason):
                c = self.fixture("answer.write_text(''); "+code)
                c.data['run'].update(settings)
                result, _ = chat.command(c, 'first', 'Shared context:\n')
                self.assertEqual(result['status'], 'failed')
                self.assertIn(reason, result['reason'])
                self.assertEqual(list((self.root/'state/requests').iterdir()), [])

    def test_explicit_trial_accepts_disabled_or_untiered_entry_only_for_trial(self):
        c = self.fixture()
        c.data['models']['spare'] = copy.deepcopy(c.data['models']['first'])
        c.local['models']['spare'] = copy.deepcopy(c.local['models']['first'])
        for enabled in (True, False):
            with self.subTest(enabled=enabled):
                c.data['models']['spare']['enabled'] = enabled
                c.validate()
                self.persist(c)
                result = self.cli('worker', 'trial', '--tier', 'small', '--model', 'spare', '--functions', '1')
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertFalse((self.root/'results').exists())
        folder = w.create_job(c, 'small', ['f'])
        with self.assertRaisesRegex(ReconError, 'enabled in tier'):
            w.run(c, 'small', 'spare', folder, trial=True)


class AgentAccountingRepairs(RootCase):
    fixture_config = test_workers.WorkerTests.fixture_config
    fixture = test_workers.WorkerTests.fixture

    def test_agent_run_lists_only_open_functions_and_counts_final_exact_once(self):
        c = self.fixture("p=Path('try/f/1'); p.mkdir(parents=True); (p/'candidate.cpp').write_text('body')\nsys.exit(2)\n")
        folder = w.create_job(c, 'small', ['f', 'g'], trial=True)
        w.run(c, 'small', 'first', folder, lambda *args: '100% exact\n')
        script = self.root/'fake_command.py'
        script.write_text("from pathlib import Path\nfor f,n in [('f',2),('g',1),('g',2)]:\n p=Path('try')/f/str(n); p.mkdir(parents=True); (p/'candidate.cpp').write_text('body')\n")
        w.run(c, 'small', 'first', folder, lambda *args: '100% exact\n')
        rows = usage.rows(c)
        self.assertEqual(rows[1]['functions'], ['g'])
        self.assertEqual(rows[1]['exact_functions'], 1)


class RequestTerminalRepairs(RootCase):
    fixture_config = test_chat.ChatTests.fixture_config
    fixture = test_chat.ChatTests.fixture

    def test_usage_preflight_refuses_each_resume_before_request(self):
        c=self.fixture()
        folder=w.create_job(c,'small',['f'],trial=True)
        with patch.object(usage,'MAX_USAGE_BYTES',10), patch.object(chat,'command',side_effect=AssertionError('no paid request')):
            for _ in range(2):
                with self.assertRaisesRegex(ReconError,'state cap'):
                    w.run(c,'small','first',folder)
                self.assertEqual(w.read_job(folder)['status'],'failed')
        self.assertEqual(w.read_job(folder)['runs'],[])

    def test_postrequest_usage_failure_is_replayed_before_another_request(self):
        c=self.fixture(); folder=w.create_job(c,'small',['f','g'],trial=True)
        original=chat.record_usage
        def record(config,folder,data):
            if data['runs']: raise ReconError('usage persistence failed')
            return original(config,folder,data)
        with patch.object(chat,'record_usage',side_effect=record):
            with self.assertRaisesRegex(ReconError,'usage persistence'):
                w.run(c,'small','first',folder,lambda *args:'50% near\n')
            self.assertEqual(w.read_job(folder)['status'],'failed')
            with patch.object(chat,'command',side_effect=AssertionError('no second request')):
                with self.assertRaisesRegex(ReconError,'usage persistence'):
                    w.run(c,'small','first',folder)
        self.assertEqual(len(w.read_job(folder)['runs']),1)

    def test_postrequest_inspection_failure_persists_and_resume_checks_first(self):
        c=self.fixture(); folder=w.create_job(c,'small',['f'],trial=True)
        real=w.inspect_job
        def inspect(*args,**kw):
            if w.read_job(folder)['runs']: raise ReconError('inspection refused')
            return real(*args,**kw)
        with patch.object(w,'inspect_job',side_effect=inspect):
            with self.assertRaisesRegex(ReconError,'inspection refused'):
                w.run(c,'small','first',folder,lambda *args:'50% near\n')
            self.assertEqual(w.read_job(folder)['status'],'failed')
            with patch.object(chat,'command',side_effect=AssertionError('no second request')):
                with self.assertRaisesRegex(ReconError,'inspection refused'):
                    w.run(c,'small','first',folder)
        self.assertEqual(len(w.read_job(folder)['runs']),1)

    def test_unavailable_nofollow_chmod_is_leftover_not_crash(self):
        c=self.fixture("answer.write_text('')")
        real=w.os.chmod
        for error in (NotImplementedError,ValueError):
            def chmod(*args,**kw):
                if kw.get('follow_symlinks') is False: raise error('not supported')
                return real(*args,**kw)
            with self.subTest(error=error),patch.object(w.os,'chmod',side_effect=chmod):
                result,_=chat.command(c,'first','Shared context:\n')
                self.assertEqual(result['status'],'failed')
                self.assertIn('cannot restore',result['reason'])
            self.assertTrue(chat.request_leftovers(c))
        base=c.root/'state/requests'
        for path in list(base.iterdir()): chat.sweep_request(c,path)

    def test_leftover_inspection_is_inside_request_handler(self):
        c=self.fixture()
        with patch.object(chat,'request_leftovers',side_effect=ReconError('inspection refused')):
            result,_=chat.command(c,'first','Shared context:\n')
        self.assertEqual(result['status'],'failed')
        self.assertIn('inspection refused',result['reason'])

    def test_limit_message_bound_and_format_rules_in_stable_prefix(self):
        c=self.fixture("print('L'*16000,file=sys.stderr); sys.exit(1)")
        c.data['models']['first']['limit_pattern']='L+'
        result,_=chat.command(c,'first','Shared context:\n')
        self.assertEqual(result['status'],'limited')
        self.assertEqual(len(result['limit_message'].encode()),8192)
        self.assertIn('follows the label line directly',chat.RULES)
        self.assertIn('End lines with LF',chat.RULES)
