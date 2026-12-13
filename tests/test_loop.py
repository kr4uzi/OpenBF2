"""Adapter integration with local responses and invented ELF compiler output."""
import json
from pathlib import Path
import sys
from types import SimpleNamespace
from unittest.mock import patch

from recon import build, calibration, comparison, disasm, http_chat, journal, loop, usage, workers
from recon.config import ReconError
from recon.util import atomic_json, file_hash
from support import RootCase, git
from test_assessment import call_pair, key
from test_http_chat import Opener, Response, completion
import test_http_chat


def answer(body):
    return Response(completion('## F1\n```cpp\n'+body+'\n```\n'))


class LoopFixture(RootCase):
    def setUp(self):
        super().setUp()
        c = self.config = test_http_chat.HttpTests.fixture(self)
        c.data['originals'] = dict(ia32='.')
        c.data['programs'] = dict(test=dict(root='ia32', file='linked'))
        c.data['spending']['daily_limits'] = {'fixture-key': 1}
        self.agent = self.root/'agent.py'
        c.data['models']['agent'] = dict(kind='command', enabled=True, time_limit=8, efforts=['small'],
                                         model='fixture-agent', effort='small', argv=[sys.executable, str(self.agent)])
        c.local['models']['agent'] = dict(model='fixture-agent', effort='small')
        c.data['tiers'] = dict(small=dict(models=['direct'], attempts=2, batch=1, max_code_bytes=128),
                               large=dict(models=['agent'], attempts=2, batch=1))
        c.validate()
        self.agent.write_text("""from pathlib import Path
import json, subprocess
name, = json.loads(Path('job.json').read_bytes())['functions']
Path('answer.md').write_text('100% exact')
Path('work/body.cpp').write_text('{ return first(7); }')
subprocess.run(['./try.sh', name, 'work/body.cpp'], check=True)
""")
        (self.root/'src').mkdir()
        self.source = self.root/'src/unit.cpp'
        self.source.write_text('#include "types.h"\nstatic int f() /* recon:body */ { return first(0); } /* end:body */\n')
        self.header = self.root/'src/types.h'
        self.header.write_text('int first(int); int second(int);\n')
        program, _ = call_pair()
        self.original = self.root/'linked'
        self.original.write_bytes(program.data)
        unit, symbol = key(program.file_record(1)), key(program.function('f'))
        desc = build.refresh(program)
        desc['units'][unit].update(source='src/unit.cpp', bodies={symbol:'body'})
        atomic_json(self.root/'targets/test/build.json', desc)
        self.task = dict(unit=unit, symbol=symbol, profile='profile.json', experiment='1',
                         declarations='int first(int);', pseudocode='call with integer')
        self.profile = dict(program='test', program_sha256=file_hash(self.original),
                            identity=dict(kit='kit', image='offline', rootfs='offline'), unit_name='unit.cpp',
                            language='c++', fingerprint='fixture', status='validated',
                            spec=dict(kit='kit', compiler='fixture', options=['-O2'], includes=[]))
        self.compiles = []
        self.sender = Opener()
        self.enterContext(patch.object(http_chat, 'make_opener', return_value=self.sender))
        self.enterContext(patch.object(calibration, 'select', return_value=self.profile))
        self.enterContext(patch.object(build, 'kit_identity', return_value=self.profile['identity']))
        self.enterContext(patch.object(build, 'compile_step', side_effect=self.compiler))
        def listing(config, kit, work, command, original):
            if command[-1] == '/original/program':
                (work/'objdump.txt').write_text('Disassembly of section .text:\n'
                    '1000: b8 07 00 00 00 mov $7,%eax\n1005: e8 02 00 00 00 call 100c <first>\n'
                    '100a: c3 ret\n100b: c3 ret\n100c: c3 ret\n100d: c3 ret\n')
            else:
                (work/'demangled').write_bytes((work/'names').read_bytes())
        with patch.object(disasm, 'container_call', listing):
            disasm.export(c, 'test', identity_fn=lambda *_: self.profile['identity'])
        git(self.root, 'add', 'src', 'targets')
        git(self.root, 'commit', '-qm', 'fixture')

    def compiler(self, config, kit, command, work):
        self.assertIn('-O2', command)
        self.assertEqual(command[-3], '/checkout/src/unit.cpp')
        self.assertNotEqual(config.root, self.root)
        self.assertFalse((config.root/'keys.local.toml').exists())
        text = (config.root/'src/unit.cpp').read_text()
        self.assertIn('static int f()', text)
        self.assertEqual((config.root/'src/types.h').read_bytes(), self.header.read_bytes())
        (work/'unit.d').write_text('unit.o: /checkout/src/unit.cpp /checkout/src/types.h')
        if '-c' in command:
            self.compiles.append(text)
            if 'bad' in text:
                return SimpleNamespace(returncode=1, stdout='bad operand')
            p, obj = call_pair(immediate=7 if '(7)' in text and 'changed' not in self.header.read_text() else 9,
                               callee='second' if 'second' in text else 'first',
                               relocation=4 if 'unsupported' in text else 2)
            (work/'unit.o').write_bytes(obj.data)
        return SimpleNamespace(returncode=0, stdout='')

    def solve(self, **kwargs):
        with journal.run_lock(self.root):
            return loop.solve(self.config, self.task, **kwargs)


class LoopTests(LoopFixture):
    def test_both_pilot_independent_results_and_replay(self):
        self.profile['status'] = 'candidate'
        self.sender.responses = [answer('{ return second(7); }'), answer('{ return first(7); }')]
        report = self.solve(pilot=True, both=True)
        self.assertEqual([r['exact'] for r in report['runs']], [1,1])
        self.assertEqual([r['attempts'] for r in report['runs']], [2,1])
        followup = json.loads(self.sender.calls[1][0].data)['messages'][1]['content']
        for text in ('call', 'expected first, got second', 'return second(7)', 'int first(int);', 'call with integer'):
            self.assertIn(text, followup)
        self.assertTrue(all(r['trial'] and r['pilot'] for r in usage.rows(self.config)))
        self.assertIsNone(report['runs'][1]['tokens'])
        self.assertEqual(report['runs'][0]['tokens'], 240)
        self.assertIn('first(0)', self.source.read_text())
        self.assertFalse((self.root/'results').exists())
        self.assertEqual(self.solve(pilot=True, both=True), report)
        self.assertEqual(len(self.sender.calls), 2)
        self.assertEqual(len(usage.rows(self.config)), 3)

    def test_production_escalates_best_and_recovers_after_publication(self):
        self.sender.responses = [answer('{ return first(8); }'), answer('{ bad; }')]
        with patch.object(loop, 'finish', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.solve()
        self.assertIn('return first(7)', self.source.read_text())
        task = next(p.read_text() for p in (self.root/'state/jobs').glob('*/TASK.md')
                    if 'Tier: large' in p.read_text())
        self.assertIn('first(8)', task)
        self.assertIn('plain bytes differ', task)
        self.assertNotIn('bad operand', task)
        self.assertFalse((self.root/'results/functions').exists())
        self.assertEqual(self.solve()['status'], 'exact')
        receipt, = (self.root/'results/functions').glob('*.json')
        after = json.loads(receipt.read_bytes())['after']
        self.assertEqual(after['state'], 'exact')
        self.assertIn('/checkout/src/types.h', after['dependencies'])
        self.assertEqual(len(self.sender.calls), 2)
        self.assertEqual(len(usage.rows(self.config)), 3)

    def test_false_claim_unsupported_and_retry_limit(self):
        self.agent.write_text("from pathlib import Path\nPath('answer.md').write_text('100% exact')\n")
        self.sender.responses = [answer('{ return unsupported(7); }'), answer('{ return second(7); }')]
        report = self.solve()
        self.assertEqual(report['status'], 'parked')
        self.assertEqual(report['runs'][0]['evidence'][0]['state'], 'unverified')
        self.assertEqual(report['runs'][1]['exact'], 0)
        self.assertIn('expected first', report['best']['diagnostics'])
        self.assertEqual(self.solve(), report)
        self.assertEqual(len(self.sender.calls), 2)
        self.assertFalse((self.root/'results/functions').exists())
        self.assertIn('return first(0)', self.source.read_text())

    def test_saved_answer_is_recovered_without_keys_or_resend(self):
        self.sender.responses = [answer('{ return first(7); }')]
        with patch.object(loop.Comparison, 'evaluate', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.solve()
        (self.root/'keys.local.toml').unlink()
        self.assertEqual(self.solve()['status'], 'exact')
        self.assertEqual(len(self.sender.calls), 1)
        self.assertEqual(len(usage.rows(self.config)), 1)

    def test_stale_header_rechecks_instead_of_integrating_old_exact(self):
        self.sender.responses = [answer('{ return first(7); }')]
        with patch.object(loop, 'publish', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.solve()
        self.header.write_text('/* changed */\n'+self.header.read_text())
        git(self.root, 'add', 'src')
        git(self.root, 'commit', '-qm', 'new header')
        self.assertEqual(self.solve()['status'], 'parked')
        self.assertIn('first(0)', self.source.read_text())
        self.assertEqual(len(self.sender.calls), 1)

    def test_saved_agent_submission_finishes_without_relaunch(self):
        self.config.data['tiers']['small']['models'] = ['agent']
        self.agent.write_text("""from pathlib import Path
import json
name, = json.loads(Path('job.json').read_bytes())['functions']
for number, value in enumerate((8, 7), 1):
    path = Path('try')/name/str(number)
    path.mkdir(parents=True)
    (path/'candidate.cpp').write_text('{ return first(%s); }' % value)
""")
        with patch.object(loop.Comparison, 'evaluate', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.solve()
        self.agent.write_text("raise SystemExit('unexpected relaunch')\n")
        report = self.solve()
        self.assertEqual(report['status'], 'exact')
        self.assertEqual(report['runs'][0]['runs'], 1)
        self.assertEqual(report['runs'][0]['comparisons'], 2)
        self.assertEqual(usage.rows(self.config)[0]['exact_functions'], 1)
        self.assertEqual(len(list((self.root/'results/attempts').glob('*.json'))), 1)

    def test_interrupted_packet_creation_preserves_unstarted_folder(self):
        self.sender.responses = [answer('{ return first(7); }')]
        with patch.object(workers, 'save_job', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.solve()
        self.assertFalse(self.sender.calls)
        self.assertEqual(self.solve()['status'], 'exact')
        self.assertEqual(len(self.sender.calls), 1)
        self.assertEqual(len(list((self.root/'state/unstarted').glob('*/TASK.md'))), 1)

    def test_stale_production_receipt_blocks_new_work(self):
        self.sender.responses = [answer('{ return first(7); }')]
        self.assertEqual(self.solve()['status'], 'exact')
        self.header.write_text('/* changed */\n'+self.header.read_text())
        git(self.root, 'add', 'src', 'results')
        git(self.root, 'commit', '-qm', 'drift')
        with self.assertRaisesRegex(ReconError, 'lost verified facts'):
            self.solve()
        self.assertEqual(len(self.sender.calls), 1)

    def test_budget_pause_retains_best_and_resumes(self):
        self.config.data['spending']['daily_limits']['fixture-key'] = 1e-9
        self.sender.responses = [answer('{ return first(9); }'), answer('{ return first(7); }')]
        report = self.solve()
        self.assertEqual(report['status'], 'budget')
        self.assertEqual(report['best']['state'], 'different')
        self.assertEqual(len(self.sender.calls), 1)
        self.config.data['spending']['daily_limits']['fixture-key'] = 1
        self.assertEqual(self.solve()['status'], 'exact')
        self.assertEqual(len(self.sender.calls), 2)

    def test_no_unvalidated_profile_or_missing_settings_before_send(self):
        self.profile['status'] = 'measured'
        with self.assertRaisesRegex(ReconError, 'validated profile'):
            self.solve()
        self.config.data['spending']['daily_limits'] = {}
        with self.assertRaisesRegex(ReconError, 'spending'):
            self.solve(pilot=True)
        self.assertEqual(len(self.sender.calls), 0)

    def test_only_one_plain_body_is_accepted(self):
        for body in ('{} void f() {}', '{ asm ("x"); }', '{ __attribute__((used)) int f; }',
                     '{\n#ifdef __GNUC__\n#endif\n}', '{ /*', '{ // \\\n }', '{ %:pragma pack }', '{\x00}'):
            with self.subTest(body=body), self.assertRaises(ReconError):
                comparison.body_bytes(body.encode())
        self.assertEqual(comparison.body_bytes(b'{ if (1) { /* } */ } }'), b'{ if (1) { /* } */ } }')
