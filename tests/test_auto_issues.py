"""A shared issue can coordinate work. Only the comparator can resolve a consumer."""
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import (auto, auto_blockers, auto_discover, auto_issue_notes, auto_issues,
                   auto_plan, auto_repair, auto_schedule, build, comparison)
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


class Issues(unittest.TestCase):
    header = 'src/Common/Shared.h'
    original = b'struct Shared {};\n'
    changed = b'struct Shared { int value; };\n'

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root)
        self.profile = dict(program='example', program_sha256='a'*64, spec=dict(options=[]))
        self.policy = auto_schedule.Policy(self.config, self.profile)
        self.policy.scope, self.policy.mapped = {}, {}
        self.policy.owner = lambda *_: (dict(unresolved=0, headers=1), None)
        self.policy.index = lambda _: None
        self.queues = [self.queue(n) for n in (1, 2, 3)]
        self.a, self.b, self.c = self.queues

    def queue(self, n):
        unit, sid = f'3:{n}', f'3:1{n}'
        source = f'src/File{n}.cpp'
        view = auto_discover.owner_view(self.config, unit)
        root = auto_plan.folder(view)
        tree = root/'current'
        atomic_bytes(tree/self.header, self.original)
        atomic_bytes(tree/source, b'int f();')
        files = comparison.source_inputs(tree)
        deps = build.dependency_hashes(tree, ['/checkout/'+name for name in files])
        row = dict(state='different', facts=[], percentage=40, dependencies=deps, source_sha256=files[source])
        item = dict(unit=unit, symbol=sid, address=100*n, size=n, prototype=f'ns::Derived{n}::read()')
        plan = dict(profile=self.profile, units={unit: source}, pilot=[], remainder=[item], files=files)
        self.policy.scope[unit] = source
        base = dict(plan=digest(plan), results={sid: row})
        inputs = auto_blockers.evidence(view, plan, item, row, {})
        report = dict(status='parked', symbol=sid, worker_inputs=inputs, runs=[],
                      header_request='Check Shared::read() for this override. Private request text.')
        state = dict(files=files.copy(), baseline=digest(base), finished={sid: report},
                     checked=['baseline'], snapshot=digest(base))
        for name, data in [('plan', plan), ('baseline', base), ('run', state), ('checks/'+digest(base), base)]:
            atomic_json(root/(name+'.json'), data)
        return auto_schedule.Queue(view, plan, state, self.policy)

    def board(self):
        return auto_issues.Board(self.policy, self.queues)

    def accept(self, q, header=None):
        item = q.plan['remainder'][0]
        sid = item['symbol']
        data = header or self.changed
        after = deepcopy(q.rows)
        after[sid].update(state='exact', percentage=100)
        after[sid]['dependencies']['/checkout/'+self.header]['sha256'] = sha256(data).hexdigest()
        proposal = dict(kind='base', type='Shared', changes={self.header: data.decode()})
        with (patch.object(auto, 'Candidate') as candidate, patch.object(auto_plan, 'measure', return_value=after)):
            candidate.return_value.inputs = q.state['files'].copy()
            result = auto_repair.check(q.view, q.plan, object(), q.state, q.rows, 'trial', item, proposal, None)
        self.assertEqual(result['status'], 'accepted')
        q.refresh()

    def test_group_assignment_survives_reordering_and_never_trusts_cache(self):
        board = self.board()
        self.assertEqual(board.summary(), dict(issues=1, shared=1, waiting=3, notified=0, status={'open': 1}))
        self.assertEqual(board.owners, dict.fromkeys(('3:11', '3:12', '3:13'), '3:11'))
        self.assertEqual(self.b.deferred['3:12'], 'shared blocker assigned to 3:11')
        self.assertEqual(board.priorities, {'3:11': 3})
        self.assertEqual(board.byte_priorities, {'3:11': 6})
        self.assertEqual(self.a.view.issue_bytes, board.byte_priorities)
        path = self.root/board.save()['path']
        saved = auto.read(path)
        self.assertEqual(saved.pop('checksum'), digest(saved))
        self.assertNotIn('Private request', path.read_text())
        self.queues.reverse()
        saved['issues'][0].update(owner='3:12', status='closed')
        atomic_json(path, dict(saved, checksum=digest(saved)))
        self.assertEqual(self.board().save()['shared'], board.issues)
        self.assertEqual(auto.read(path)['issues'][0]['owner'], '3:11')
        path.unlink()
        path.symlink_to(self.a.root/'run.json')
        with self.assertRaises(ReconError):
            board.save()

    def test_one_owner_can_dispatch_and_waiters_keep_their_retry(self):
        for q in self.queues:
            sid, = q.rows
            q.state['finished'][sid]['worker_inputs']['correspondence'] = 'low'
            q.refresh()
        with patch('recon.auto_evidence.strength', return_value=dict(correspondence='high', type_evidence=True)):
            for q in self.queues:
                q.refresh()
            board = self.board()
            self.assertEqual([i['symbol'] for q in self.queues for i in q.ready], ['3:11'])
            self.assertEqual(self.a.ready[0]['issue_impact'], 3)
            self.a.state['retried'] = {'3:11': dict(report=self.a.state['finished']['3:11'])}
            self.a.refresh()
            board.refresh()
            self.assertEqual([i['symbol'] for q in self.queues for i in q.ready], ['3:12'])
            self.assertNotIn('retried', self.c.state)

    def test_local_handoff_on_exhaustion_without_spending_an_extra_trial(self):
        board = self.board()
        measured = {q.view.pool_unit: q for q in self.queues}
        seen = []

        def check(view, *_args, **kwargs):
            sid = '3:1'+view.pool_unit.split(':')[1]
            self.assertEqual(view.issue_owners[sid], sid)
            seen.append(sid)
            if len(seen) == 1:
                view.issue_skipped.add(sid)
            else:
                return dict(status='rejected', symbol=sid)

        with patch.object(auto_repair, 'prerequisite', side_effect=check):
            tasks = auto_discover._prerequisites(measured, self.policy)
            trials = auto_discover._repair(measured, tasks, object(), 1, board=board)
        self.assertEqual(seen, ['3:11', '3:12'])
        self.assertEqual(len(trials), 1)
        self.assertEqual(trials[0]['unit'], '3:2')

    def test_independent_compiler_blocker_yields_assignment_to_runnable_retry(self):
        board = self.board()
        self.assertEqual(board.owners['3:12'], '3:11')
        self.policy.owner = lambda root, plan, key, row: (
            ({}, 'missing compiler dependencies') if key == '3:1' else (dict(unresolved=1, headers=1), None))
        with patch('recon.auto_evidence.strength', return_value=dict(correspondence='high', type_evidence=True)):
            for q in self.queues:
                q.refresh()
            self.assertIn('3:11', self.a.retries)
            self.assertNotIn('3:11', self.a.runnable_retries)
            self.assertFalse(self.b.ready)
            board.refresh()
            self.assertEqual(board.owners['3:11'], '3:12')
            self.assertEqual([i['symbol'] for q in self.queues for i in q.ready], ['3:12'])

    def test_verified_repair_requires_its_actual_preimage(self):
        self.accept(self.a)
        previous = deepcopy(self.a.base)
        old = previous['results']['3:11']['dependencies']['/checkout/'+self.header]
        old['sha256'] = 'c'*64
        stamp = digest(previous)
        atomic_json(self.a.root/'checks'/(stamp+'.json'), previous)
        for value in (stamp, None, 'b'*64):
            with patch.dict(self.a.state['type_trials']['trial'], before_snapshot=value):
                self.assertFalse(self.board().notes)
        self.assertTrue(self.board().notes)

    def test_shared_ranges_count_overlapping_bytes_only_once_and_move_with_assignment(self):
        for q in self.queues:
            q.plan['remainder'][0]['address'] = 100
        board = self.board()
        self.assertEqual(board.issues[0]['blocked_bytes'], 3)
        board.handoff({'3:11'}, ['3:2'])
        self.assertEqual(self.b.view.issue_bytes, {'3:12': 3})
        self.policy.covered['3:13'] = '3:3'
        self.assertEqual(self.board().issues[0]['blocked_bytes'], 2)

    def test_verified_provider_notifies_consumers_and_replays_one_within_bound(self):
        board = self.board()
        self.accept(self.a)
        board.refresh()
        self.assertEqual(board.issues[0]['status'], 'rechecking')
        self.assertEqual(set(board.notes), {'3:12', '3:13'})
        self.assertFalse(self.b.ready)
        item = self.b.plan['remainder'][0]
        self.assertIn('3:11', auto_issue_notes.hints(self.b.view, item, self.b.rows['3:12']))
        after = deepcopy(self.b.rows)
        after['3:12'].update(state='exact', percentage=100)
        after['3:12']['dependencies']['/checkout/'+self.header]['sha256'] = sha256(self.changed).hexdigest()
        measured = {q.view.pool_unit: q for q in self.queues}
        with (patch.object(auto, 'Candidate') as candidate, patch.object(auto_plan, 'measure', return_value=after) as measure):
            candidate.return_value.inputs = self.b.state['files'].copy()
            tasks = auto_discover._prerequisites(measured, self.policy)
            trials = auto_discover._repair(measured, tasks, object(), 1, board=board)
        self.assertEqual(measure.call_count, 2)
        self.assertEqual([(t['status'], t['kind']) for t in trials], [('accepted', 'issue-header')])
        board.refresh()
        self.assertEqual(set(board.notes), {'3:13'})
        self.assertEqual(board.issues[0]['impact'], 1)
        self.assertEqual(self.c.rows['3:13']['state'], 'different')
        self.accept(self.c)
        board.refresh()
        self.assertEqual(board.issues[0]['status'], 'closed')
        self.assertEqual(board.notes, {})

    def test_stale_or_conflicting_proof_never_releases_consumers(self):
        self.accept(self.a)
        self.assertTrue(self.board().notes)
        with patch.dict(self.a.state['type_trials']['trial'], measured='b'*64):
            self.assertFalse(self.board().notes)
        with patch.dict(self.a.state['type_trials']['trial'], status='rejected'):
            self.assertFalse(self.board().notes)
        self.accept(self.b, b'struct Shared { char value; };')
        board = self.board()
        self.assertEqual(board.issues[0]['status'], 'conflict')
        self.assertFalse(board.notes)
        for q in (self.a, self.b):
            (q.root/'current'/self.header).write_bytes(b'changed')
        self.assertFalse(self.board().notes)
        self.assertFalse(self.c.ready)

    def test_first_concurrent_reports_are_grouped_before_local_trials(self):
        q1, q2 = self.a, self.b
        for q in self.queues:
            q.state['finished'].clear()
            q.refresh()
        self.policy.board = self.board()
        group = []
        for q in (q1, q2):
            item = q.plan['remainder'][0]
            q.state['finished'][item['symbol']] = dict(status='parked', header_request='Shared::read()', runs=[])
            q.refresh()
            group.append((q, q.rows, ('batch-2', [item]), 1))
        assignments = []

        def repair(view, *args):
            assignments.append(view.issue_owners.copy())
            return None, []

        with patch.object(auto_repair, 'repair', side_effect=repair):
            self.policy.board.after_batch(group, object())
        self.assertEqual(assignments, [{'3:11': '3:11', '3:12': '3:11'}]*2)
        self.assertEqual([i['symbol'] for i in self.c.ready], ['3:13'])

    def test_notices_cannot_refill_retry_or_spend_on_a_different_header(self):
        self.accept(self.a)
        board = self.board()
        item = self.b.plan['remainder'][0]
        row = self.b.rows['3:12']
        saved = self.b.state['finished']['3:12']
        self.assertFalse(self.b.ready)
        self.assertEqual(auto_blockers.evidence(self.b.view, self.b.plan, item, row, {}), saved['worker_inputs'])
        # A fresh finding can trigger one retry only on aligned headers.
        note = board.notes['3:12'][0]
        current = deepcopy(row)
        current['dependencies']['/checkout/'+self.header]['sha256'] = note['sha256']
        inputs = auto_blockers.evidence(self.b.view, self.b.plan, item, current, {})
        saved['worker_inputs'] = {k: v for k, v in inputs.items() if k != 'findings'}
        args = self.b.view, self.b.plan, item, current, self.b.state, {}
        self.assertIn('verified shared header', auto_blockers.retry(*args))
        with patch.dict(self.b.state, retried={'3:12': {}}):
            self.assertIsNone(auto_blockers.retry(*args))
        saved['worker_inputs'] = inputs
        self.assertIsNone(auto_blockers.retry(*args))
        fresh = dict(symbol='3:23')
        self.assertIn('3:11', auto_issue_notes.hints(self.b.view, fresh, current))
        self.assertEqual(auto_issue_notes.hints(self.b.view, fresh, row), '')
