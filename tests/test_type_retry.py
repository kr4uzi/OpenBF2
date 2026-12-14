"""Exercise the coordinator retry with synthetic objects and offline workers."""
import json
from hashlib import sha256
from types import SimpleNamespace
from unittest.mock import patch

from recon import build, type_retry, usage
from recon.config import ReconError
from recon.util import atomic_json, file_hash
from test_assessment import call_pair
from test_http_chat import Response, completion
from test_loop import LoopFixture, answer


REQUEST = '{"type":"Example","reason":"need Example::first"}'


class RetryTests(LoopFixture):
    def setUp(self):
        super().setUp()
        self.config.data['tiers'].pop('large')
        self.plan = self.root/'plan.json'
        doc = dict(table='_ZTV7Example', header='types.h', unit=self.task['unit'])
        atomic_json(self.plan, doc)
        self.task['type_plan'] = dict(path='plan.json', sha256=file_hash(self.plan))
        self.new_header = 'struct Example { static int first(int); };\n'
        self.failure = 'unit.cpp:3: error: incomplete type Example used'
        self.used = True
        self.item = SimpleNamespace(
            folder=self.root/'state/types/example', plan=doc, prefix='pinned/', interface=dict(owner='Example'),
            doc=dict(program='test', program_sha256=file_hash(self.original), kit='kit', options=['-O2'],
                     macros=[], language='c++', units={self.task['unit']: 'pinned/unit.cpp'}),
            sources={'types.h': self.header.read_text()},
            proposed={'types.h': self.new_header,
                      'unit.cpp': '#include "types.h"\nstatic int f() { return first(4); }\n'})
        self.proposal = self.enterContext(patch.object(type_retry.types, 'proposal', return_value=self.item))
        self.ledger = self.item.folder/'ledger.json'
        self.profile['compiler_sha256'] = 'offline'
        atomic_json(self.ledger, dict(scope='isolated', proposal=self.item.folder.name, plan=doc,
                                     compiler='offline', judge=build.judge_hash(), original=file_hash(self.original),
                                     header=dict(sha256=sha256(self.new_header.encode()).hexdigest(), failures=[])))
        result = dict(status='measured', failures=[], consumed=[self.task['unit']],
                      ledger=str(self.ledger.relative_to(self.root)), ledger_sha256=file_hash(self.ledger))
        self.check = self.enterContext(patch.object(type_retry.type_check, 'run', return_value=result))

    def compiler(self, config, kit, command, work):
        source = (config.root/'src/unit.cpp').read_text()
        header = (config.root/'src/types.h').read_text()
        self.assertNotEqual(config.root, self.root)
        (work/'unit.d').write_text('unit.o: /checkout/src/unit.cpp'+(' /checkout/src/types.h' if self.used else ''))
        if '-c' in command:
            self.compiles.append((source, header))
            if 'Example::first' in source and header != self.new_header:
                return SimpleNamespace(returncode=1, stdout=self.failure)
            _, obj = call_pair(immediate=7 if '(7)' in source else 9)
            (work/'unit.o').write_bytes(obj.data)
        return SimpleNamespace(returncode=0, stdout='')

    def test_compiler_trigger_resumes_saved_body_without_new_request(self):
        self.config.data['tiers']['small']['attempts'] = 1
        self.sender.responses = [answer('{ return Example::first(7); }')]
        self.check.side_effect = [SystemExit, self.check.return_value]
        with self.assertRaises(SystemExit):
            self.solve(pilot=True)
        saved, = (self.root/'state/loops').glob('*.json')
        self.assertEqual(json.loads(saved.read_bytes())['type_retry']['status'], 'pending')
        self.check.side_effect = None
        report = self.solve(pilot=True)
        self.assertEqual(report['status'], 'exact')
        self.assertEqual(report['type_retry']['trigger'], 'compiler')
        self.assertEqual(report['type_retry']['status'], 'compared')
        self.assertEqual(report['runs'][0]['attempts'], 1)
        before, = (self.root/'state/comparisons').glob('*/*/before_type.json')
        self.assertEqual(json.loads(before.read_bytes())['state'], 'compile_failed')
        self.assertEqual(self.solve(pilot=True), report)
        self.assertEqual(len(self.sender.calls), 1)
        self.assertEqual(len(usage.rows(self.config)), 1)
        self.assertEqual(self.header.read_text(), self.item.sources['types.h'])
        self.assertIn('first(0)', self.source.read_text())
        self.assertFalse((self.root/'results').exists())
        self.ledger.write_text('{}')
        with self.assertRaisesRegex(ReconError, 'ledger'):
            self.solve(pilot=True)

    def test_explicit_chat_request_uses_prior_submission(self):
        self.failure = 'bad operand'
        self.sender.responses = [answer('{ return Example::first(7); }'),
                                 Response(completion('## F1\n```header\n'+REQUEST+'\n```\n'))]
        report = self.solve(pilot=True)
        self.assertEqual(report['type_retry']['trigger'], 'header_request')
        self.assertEqual(report['status'], 'exact')
        self.assertEqual(self.solve(pilot=True), report)
        self.assertEqual(len(self.sender.calls), 2)

    def test_explicit_agent_request_needs_no_new_session(self):
        self.failure = 'bad operand'
        self.config.data['tiers']['small']['models'] = ['agent']
        self.agent.write_text(self.agent.read_text().replace('first(7)', 'Example::first(7)').replace(
            '100% exact', 'HEADER REQUEST '+REQUEST))
        report = self.solve(pilot=True)
        self.assertEqual(report['status'], 'exact')
        self.assertEqual(report['type_retry']['trigger'], 'header_request')
        self.assertEqual(report['runs'][0]['runs'], 1)

    def test_pilot_only_and_pinned_before_dispatch(self):
        with self.assertRaisesRegex(ReconError, 'pilot'):
            self.solve()
        self.plan.write_text('{}')
        with self.assertRaisesRegex(ReconError, 'changed type plan'):
            self.solve(pilot=True)
        self.assertFalse(self.sender.calls)

    def test_worker_cannot_choose_a_plan_or_name_an_unrelated_type(self):
        for request in (REQUEST[:-1]+',"path":"evil.json"}', REQUEST.replace('Example', 'Other'),
                        'types.h', '{}', 'null'):
            self.assertFalse(type_retry.requested(request, 'Example'))
        self.failure = 'incomplete type OtherExample'
        self.sender.responses = [answer('{ return Example::first(7); }'), answer('{ return wrong(9); }')]
        self.assertEqual(self.solve(pilot=True)['status'], 'parked')
        self.proposal.assert_not_called()

    def test_validation_failure_spends_one_retry_without_acceptance(self):
        self.check.return_value.update(status='blocked', failures=['lost facts'])
        self.sender.responses = [answer('{ return Example::first(7); }'), answer('{ return Example::first(9); }')]
        report = self.solve(pilot=True)
        self.assertEqual(report['status'], 'parked')
        self.assertEqual(report['type_retry']['status'], 'blocked')
        self.check.assert_called_once()
        self.assertNotIn(self.new_header, [header for _, header in self.compiles])

    def test_overlay_must_correspond_and_be_used(self):
        self.used = False
        self.config.data['tiers']['small']['attempts'] = 1
        self.sender.responses = [answer('{ return Example::first(7); }')]
        report = self.solve(pilot=True)
        self.assertEqual(report['status'], 'parked')
        self.assertIn('consume', report['type_retry']['reason'])

    def test_declines_different_implementation(self):
        self.item.proposed['unit.cpp'] = 'int f() { return first(4); }'
        self.config.data['tiers']['small']['attempts'] = 1
        self.sender.responses = [answer('{ return Example::first(7); }')]
        report = self.solve(pilot=True)
        self.assertIn('outside the body', report['type_retry']['reason'])
        self.check.assert_not_called()

    def test_pin_allows_a_reviewed_incomplete_header_but_no_later_drift(self):
        self.header.write_text('struct Example;\n')
        self.task['type_plan']['before_sha256'] = file_hash(self.header)
        self.sender.responses = [answer('{ return Example::first(7); }')]
        self.assertEqual(self.solve(pilot=True)['status'], 'exact')
        self.header.write_text('struct Different;\n')
        with self.assertRaisesRegex(ReconError, 'inputs changed since retry'):
            self.solve(pilot=True)
        self.task.pop('type_plan')
        with self.assertRaisesRegex(ReconError, 'type plan differs'):
            self.solve(pilot=True)
        self.assertEqual(len(self.sender.calls), 1)

    def test_refuses_mismatched_ledger_even_with_a_valid_digest(self):
        saved = json.loads(self.ledger.read_bytes())
        atomic_json(self.ledger, dict(saved, compiler='other'))
        self.check.return_value['ledger_sha256'] = file_hash(self.ledger)
        self.config.data['tiers']['small']['attempts'] = 1
        self.sender.responses = [answer('{ return Example::first(7); }')]
        report = self.solve(pilot=True)
        self.assertEqual(report['status'], 'parked')
        self.assertIn('ledger differs', report['type_retry']['reason'])
        self.assertNotIn(self.new_header, [header for _, header in self.compiles])
