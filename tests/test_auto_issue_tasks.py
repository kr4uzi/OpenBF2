"""Shared local attempts remain independent of global credit and paid retries."""
from copy import deepcopy
from hashlib import sha256
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
import test_auto_data
import test_auto_issues
from recon import (auto, auto_globals, auto_issue_tasks as tasks, auto_plan, auto_repair, auto_returns,
                   auto_type_shared, build, comparison, stream_tree)
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


class Escalation(unittest.TestCase):
    setUp = test_auto_issues.Issues.setUp
    queue = test_auto_issues.Issues.queue
    board = test_auto_issues.Issues.board
    header = auto_returns.BASE
    original = b'class GameEvent { virtual void executeClient(); };\n'

    def prepare(self):
        for q in self.queues:
            item, = q.plan['remainder']
            sid = item['symbol']
            item['prototype'] = 'dice::hfe::TestEvent::executeClient()'
            q.state['finished'][sid]['header_request'] = 'Check GameEvent::executeClient() and the override.'
            q.base['plan'] = digest(q.plan)
            q.state.update(baseline=digest(q.base), snapshot=digest(q.base))
            for name, data in [('plan', q.plan), ('run', q.state), ('baseline', q.base), ('checks/'+digest(q.base), q.base)]:
                atomic_json(q.root/(name+'.json'), data)
            q.refresh()
        return self.board()

    def test_unsupported_job_carries_a_reason_in_the_checkpoint(self):
        board = self.prepare()
        with patch.object(auto_type_shared, 'propose', return_value=None):
            self.assertFalse(board.escalate(object(), 1))
        self.assertTrue(board.skipped)
        self.assertEqual(board.save()['summary']['repair_tasks'], {'waiting': len(board.skipped)})
        self.assertTrue(any(t['status'] == 'pending' for t, *_ in tasks.tasks(board)))
        for task, *_ in tasks.tasks(board, report_skips=True):
            self.assertEqual((task['status'], task['reason']),
                             ('waiting', 'no supported proposal for measured inputs'))

    def test_extra_class_review_needs_a_compiler_observed_private_header(self):
        self.prepare()
        self.a.blockers['3:11'] = dict(kind='type')
        self.assertEqual(tasks.declaration_inputs(self.a, '3:11'),
                         {self.header[4:]: sha256(self.original).hexdigest()})
        with patch.dict(self.policy.partial, {'3:1': {}}):
            self.assertFalse(tasks.declaration_inputs(self.a, '3:11'))
        with patch.dict(self.a.rows['3:11']['dependencies'], {}, clear=True):
            self.assertFalse(tasks.declaration_inputs(self.a, '3:11'))

    def test_parsed_class_proposal_requires_exact_header_and_is_measured_once(self):
        board = self.prepare()
        old = self.original.decode()
        new = old.replace('virtual void', 'virtual int')
        proposals = {'3:11': (self.header[4:], old, new)}
        self.a.blockers['3:11'] = dict(kind='type')
        with patch.object(auto_repair, 'check', return_value=dict(kind='class-declaration',
                           status='rejected', symbol='3:11', reason='no match')) as check:
            self.assertEqual(tasks.declarations(board, object(), {'3:11': (self.header[4:], old+' ', new)}, 1), [])
            trial, = tasks.declarations(board, object(), proposals, 1)
            self.assertEqual((trial['unit'], trial['status']), ('3:1', 'rejected'))
            self.assertEqual(tasks.declarations(board, object(), proposals, 1), [])
            self.assertEqual(check.call_count, 1)
            self.assertEqual((self.a.root/'current'/self.header).read_bytes(), self.original)

    def test_limits_and_rejection_keys_do_not_use_unrelated_state(self):
        board = self.prepare()
        before = deepcopy(self.a.state)
        trial = dict(kind='virtual-return', status='rejected', symbol='3:11', reason='unresolved')
        with (patch.object(auto_type_shared, 'propose', return_value=dict(changes={self.header: 'struct T {};'})),
              patch.object(auto_repair, 'check', return_value=trial) as check):
            self.assertEqual(board.escalate(object(), 0), [])
            actual, = board.escalate(object(), 1)
            self.assertEqual(actual['unit'], '3:1')
            self.assertEqual(check.call_args.kwargs['shared'], 'event-client-return')
            self.assertEqual(check.call_count, 1)
            self.a.state['unrelated'] = 'changed'
            atomic_json(self.a.root/'run.json', self.a.state)
            self.policy.owners = {'3:1'}
            self.assertFalse(board.escalate(object(), 2))
            self.assertEqual(check.call_count, 1)
        self.assertEqual(auto.read(self.a.root/'run.json'), self.a.state)
        self.assertEqual(self.a.state['snapshot'], before['snapshot'])
        self.assertEqual(self.a.state['finished'], before['finished'])
        self.assertNotIn('retried', self.a.state)
        self.assertEqual(board.save()['summary']['repair_tasks'], {'rejected': 1})
        row = self.a.rows['3:11']
        item = self.a.plan['remainder'][0]
        key = tasks._key('event-client-return', self.a.plan, item, row)
        self.assertIn(key, self.a.state['type_trials'])
        other = dict(row, dependencies={})
        self.assertNotEqual(key, tasks._key('event-client-return', self.a.plan, item, other))

    def test_unknown_shared_method_keeps_its_ordinary_assignment(self):
        board = self.prepare()
        board.issues[0]['label'] = 'dice::hfe::GameEvent::otherMethod()'
        self.assertFalse(list(tasks.tasks(board)))
        with patch.object(auto_repair, 'check') as check:
            self.assertFalse(board.escalate(object(), 3))
            check.assert_not_called()
        self.assertEqual(board.priorities, {'3:11': 3})
        self.assertEqual(self.b.deferred['3:12'], 'shared blocker assigned to 3:11')

    def test_no_stale_unscoped_or_conflicting_trials(self):
        board = self.prepare()
        with patch.object(auto_type_shared, 'propose') as propose:
            self.policy.scope.pop('3:2')
            self.policy.mapped['3:3'] = {}
            (self.a.root/'current'/self.header).write_text('changed')
            self.assertFalse(board.escalate(object(), 2))
            self.assertEqual(len(list(tasks.tasks(board))), 1)
            board.issues[0]['status'] = 'conflict'
            self.assertFalse(list(tasks.tasks(board)))
            self.assertFalse(board.escalate(object(), 2))
            propose.assert_not_called()

    def test_rederive_before_measure_and_diagnostic_cannot_be_installed(self):
        board = self.prepare()
        task, q, item, _ = next(tasks.tasks(board))
        after = deepcopy(q.rows)
        after[item['symbol']].update(state='exact', percentage=100)
        proposal = dict(kind='event-registry-width', type='width', changes={self.header: 'struct T {};'})
        trigger = proposal['kind']
        key = tasks._key(trigger, q.plan, item, q.rows[item['symbol']])
        before = deepcopy(q.state)

        def check():
            return auto_repair.check(q.view, q.plan, object(), q.state, q.rows,
                                     key, item, proposal, None, shared=trigger)

        with (patch.object(auto, 'Candidate') as candidate, patch.object(auto_type_shared, 'propose') as derive,
              patch.object(auto_plan, 'measure', return_value=after) as measure):
            candidate.return_value.inputs = q.state['files']
            derive.return_value = None
            with self.assertRaisesRegex(ReconError, 'changed shared repair'):
                check()
            measure.assert_not_called()
            derive.return_value = proposal
            self.assertEqual(check()['status'], 'rejected')
            measure.assert_called_once()
        self.assertEqual(before, q.state)
        self.assertEqual(comparison.source_inputs(q.root/'current'), before['files'])


class ExternalId(unittest.TestCase):
    setUp = test_auto_issues.Issues.setUp
    queue = test_auto_issues.Issues.queue
    board = test_auto_issues.Issues.board
    header = 'src/Core/Ids.h'
    original = b'const unsigned int IID_IGameServer  = 120001;\n'
    body = ('bool TestEvent::executeServer(int /*id*/)\n/* recon:id */ {\n'
            '    return game->queryInterface(IID_IGameServer) != 0;\n} /* end:id */')

    def test_isolated_request_requires_current_header_and_scope(self):
        for q in self.queues:
            item, = q.plan['remainder']
            item['prototype'] = 'dice::hfe::TestEvent::executeServer(int)'
            report = q.state['finished'][item['symbol']]
            report['header_request'] = 'Declare IID_IGameServer as externally stored.'
        board = self.board()
        self.assertEqual(len(board.issues), 3)
        self.assertEqual(len(list(tasks.tasks(board))), 3)
        self.policy.scope.pop('3:2')
        self.c.state['finished']['3:13']['worker_inputs']['headers'] = '0'*64
        board.refresh()
        (task, q, _, _), = tasks.tasks(board)
        self.assertEqual((task['kind'], q), ('external-interface-id', self.a))
        del self.a.rows['3:11']['dependencies']['/checkout/'+self.header]
        self.assertFalse(list(tasks.tasks(board)))

    def test_header_change_binds_marked_call_linked_operands_and_value(self):
        def attempt(*, operand=0x2000, value=120001, flags=2, body=self.body, ids=self.original):
            p = Writer(2)
            code = (bytes.fromhex('5589e583ec088b15')+u32(0x3000)+b'\xa1'+u32(operand)
                    +bytes.fromhex('8b0a89442404891424ff510c85c00f95c089ec5d0fb6c0c3'))
            text = p.section('.text', code, address=0x1000, flags=6)
            ro = p.section('.rodata', u32(value), address=0x2000, flags=flags)
            bss = p.section('.bss', kind=8, flags=3, address=0x3000, size=4)
            p.symbol('execute', 0x1000, len(code), section=text)
            p.symbol('_ZN4dice3hfe4gameE', 0x3000, 4, section=bss, kind=1)
            p.symbol('_ZN4dice3hfe15IID_IGameServerE', 0x2000, 4, section=ro, kind=1)
            image = ELF(p.build())
            return auto_type_shared._interface_id(body, 'id', 'TestEvent', ids.decode(),
                                                  image, image.function('execute'))

        with patch.dict(stream_tree.PINS, {stream_tree.IDS: sha256(self.original).hexdigest()}):
            proposal = attempt()
            self.assertNotIn('body', proposal)
            self.assertEqual(proposal['changes'], {self.header: 'extern const unsigned int IID_IGameServer;\n'})
            for options in (dict(operand=0x3000), dict(value=120000), dict(flags=3), dict(ids=b''),
                            dict(body=self.body.replace('Server)', 'Client)')), dict(body=self.body*2)):
                with self.subTest(**options):
                    self.assertIsNone(attempt(**options))

    def test_header_only_lead_cannot_change_source_or_replay_under_another_kind(self):
        q = self.a
        item, = q.plan['remainder']
        sid, kind = item['symbol'], 'external-interface-id'
        row = q.rows[sid]
        pin = '/checkout/'+self.header
        edits = {pin: dict(path=pin, sha256='f'*64)}
        measured = dict(state='unverified', percentage=100, source_sha256=row['source_sha256'],
                        diagnostics='uninitialised data: requires unit verification')
        result = dict(measured, dependencies=row['dependencies'] | edits)
        info = dict(changes=edits, row=measured, comparison=digest([item, result]))
        trial = dict(status='rejected', symbol=sid, kind=kind, headers=[self.header], owners=[item['unit']],
                     storage=info)
        key = tasks._key(kind, q.plan, item, row)
        q.state['type_trials'] = {key: trial}

        def pending():
            return tasks.pending(q.plan, q.state, {sid: item}, q.rows)

        self.assertEqual(pending(), {sid: result})
        with patch.dict(trial, kind='event-registry-width'):
            self.assertFalse(pending())
        source = '/checkout/'+q.plan['units'][item['unit']]
        with patch.dict(edits, {source: row['dependencies'][source]}):
            self.assertFalse(pending())
        measured.update(source_sha256='c'*64)
        info['comparison'] = digest([item, dict(result, **measured)])
        self.assertFalse(pending())


class Storage(unittest.TestCase):
    setUp = test_auto_data.without_name_rule
    queue = test_auto_data.Storage.queue

    def test_a_local_blocker_needs_real_operand_and_current_receipts(self):
        config, cache = self.queue()
        root = config.root/'state/auto'
        plan = auto.read(root/'plan.json')
        base = auto.read(root/'baseline.json')
        state = auto.read(root/'run.json')
        item, = plan['pilot']
        sid = item['symbol']
        result = deepcopy(base['results'])
        source = plan['units'][item['unit']]
        header = auto_returns.BASE
        before = {source: b'int prior;', header: b'class Event;'}
        edits = {source: b'extern int external;', header: b'class Event {};'}
        for name, data in before.items():
            atomic_bytes(root/'current'/name, data)
        state['files'] = comparison.source_inputs(root/'current')
        deps = build.dependency_hashes(root/'current', ['/checkout/'+n for n in before])
        base['results'][sid].update(state='different', percentage=10, dependencies=deps,
                                    source_sha256=state['files'][source])
        state.update(finished={sid: dict(status='parked')}, baseline=digest(base))
        image = ELF.read(config.root/'original')
        row = result[sid]
        row['dependencies'] = {'/checkout/'+n: dict(path='/checkout/'+n, sha256=sha256(data).hexdigest())
                               for n, data in edits.items()}
        atomic_json(cache/'receipt.json', dict(source=row['source_sha256'], sha256=row['object_sha256'],
                                               dependencies=row['dependencies']))
        trial = dict(status='rejected', symbol=sid, headers=[header], owners=[item['unit']])
        self.assertTrue(tasks.observe(config, image, item, base['results'], result, state, trial, edits))
        self.assertEqual(trial['storage']['globals'], {'4:7': 'external'})
        key = tasks._key('event-registry-width', plan, item, base['results'][sid])
        state['type_trials'] = {key: trial}
        atomic_json(root/'baseline.json', base)
        atomic_json(root/'run.json', state)
        report = auto_globals.diagnose(config, stores=False)
        self.assertFalse(report['blockers'])
        self.assertEqual(report['callers'][sid]['evidence'], 'local')
        self.assertEqual(auto_globals.providers(config), {'4:3': [source], '4:5': [source]})
        self.assertEqual(auto.read(root/'run.json'), state)
        self.assertEqual(auto.read(root/'baseline.json')['results'][sid]['state'], 'different')
        with patch.dict(trial['storage']['row'], object_sha256='a'*64):
            self.assertFalse(tasks.pending(plan, state, {sid: item}, base['results']))
        with patch.dict(base['results'][sid], facts=['lost fact']):
            self.assertFalse(tasks.observe(config, image, item, base['results'], result, state, {}, edits))
        atomic_bytes(cache/'unit.o', b'changed')
        self.assertFalse(auto_globals.providers(config))


class TargetedSource(unittest.TestCase):
    def test_both_declarations_and_definition_change_together(self):
        body = '{\n    if (!demo())\n        receive();\n}'
        header = 'src/Game/Common/VoteEvent.h'
        code = 'void VoteEvent::executeClient()\n/* recon:id */ '+body+' /* end:id */'
        files = {header: 'class VoteEvent : public GameEvent { virtual void executeClient(); };',
                 auto_returns.BASE: 'class GameEvent { virtual void executeClient(); };\n'
                                    'class PostRemoteEvent : public GameEvent { virtual void executeClient(); };'}
        with (patch.dict(auto_type_shared._BODIES, VoteEvent=sha256(body.encode()).hexdigest()),
              patch.object(auto_returns, '_constant', return_value=True)):
            def attempt(text):
                return auto_type_shared._client('VoteEvent', text, 'id', header, files, object())
            changed = attempt(code)
            self.assertIn('bool VoteEvent::executeClient()', changed['definition'])
            self.assertIn('receive();\n    return true;', changed['definition'])
            self.assertEqual(changed['changes'].keys(), files.keys())
            self.assertTrue(all('virtual bool executeClient' in h for h in changed['changes'].values()))
            self.assertIsNone(attempt(code.replace('receive();', 'other();')))
            self.assertIsNone(attempt(code+code))

    def test_short_writer_requires_the_named_registry_operand_and_exact_loop(self):
        code = bytearray(19)+bytes.fromhex('ff5218 31c9 8945f4 a1 00010000 8b5020 83fa00 7612 '
                                           'bb01000000 8d7600 41 89d8 d3e0 48 39c2 77f6 894c2408')
        self.assertTrue(auto_type_shared._width(code, 256))
        self.assertFalse(auto_type_shared._width(code, 512))
        code[37] ^= 1
        self.assertFalse(auto_type_shared._width(code, 256))
