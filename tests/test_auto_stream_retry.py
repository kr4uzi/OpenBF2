"""Stream consumer proposals must survive the normal whole-file queue checks."""
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from recon import (auto, auto_advance, auto_discover, auto_filemanager, auto_owners, auto_plan,
                   auto_promote, auto_reconcile, auto_schedule, auto_slots, auto_stream_retry as retry,
                   build, comparison, stream_stage, stream_tree)
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest, file_hash
from test_auto_linkage import _binary
from test_stream_tree import fingerprint, fixture, guarded


class ConsumerReplay(unittest.TestCase):
    key, path = '3:1', 'src/Example.cpp'

    def prepare(self, *, vector=False):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        view = SimpleNamespace(root=root, pool_unit=self.key, original=lambda _: root/'image')
        folder = auto_plan.folder(view)
        self.tree = folder/'current'
        raw = fixture()
        raw[stream_tree.MEMORY] = guarded('MEM_H', '''#include "IStream.h"
class MemStream {
public:
    virtual void read()     = 0;
};''')
        pins = {k: fingerprint(raw[k]) for k in stream_tree.PINS}
        self.enterContext(patch.object(stream_tree, 'PINS', pins))
        projected = stream_tree.candidate(raw)
        for name in pins:
            atomic_bytes(root/stream_stage.ROOT/name, raw[name].encode())
        pair = pins[stream_tree.STREAM], fingerprint(projected[stream_tree.STREAM])
        self.enterContext(patch.dict(auto_reconcile._NARROW, {retry._STREAM: pair}))
        for name in (stream_tree.STREAM, stream_tree.BASE, stream_tree.MEMORY):
            atomic_bytes(root/'src'/name, projected[name].encode())
            if not vector or name != stream_tree.MEMORY:
                draft = projected[name] if name == stream_tree.BASE else raw[name]
                atomic_bytes(self.tree/'src'/name, draft.encode())
        if vector:
            header = guarded('FILES_H', '#include "../Stream/IStream.h"\nstruct Files { std::vector<int>* items; };')
            self.enterContext(patch.dict(auto_filemanager._LAYOUT, {retry._FILES: fingerprint(header)}))
            atomic_bytes(self.tree/retry._FILES, header.encode())
        include = retry._FILES if vector else retry._MEMORY
        text = '#include "'+include[4:]+'"\n'+'''namespace demo {
int Example::get() { return 1; }
int Example::other() { return 0; }
int Example::pending() { return 1; }
}
'''
        atomic_bytes(root/'image', _binary())
        self.image = ELF.read(root/'image')
        spec = dict(kit='fixture', compiler='fixture', options=['-DDEDICATED=1'], includes=['src'])
        profile = dict(program=auto_plan.PROGRAM, program_sha256=file_hash(root/'image'), kit='fixture',
                       judge_sha256=build.judge_hash(), spec=spec, identity=dict(kit='fixture'),
                       fingerprint='fixture', language='c++')
        prototypes = {'3:2': 'demo::Example::get()', '3:3': 'demo::Example::other()',
                      '3:4': 'demo::Example::pending()'}
        marked, slots, rejected = auto_slots.map_slots(text, prototypes)
        self.assertFalse(rejected)
        items = [dict(symbol=sid, unit=self.key, prototype=p, size=1) for sid, p in prototypes.items()]
        record = dict(bodies=slots, source=self.path, name='Example.cpp', kind='source', option_set='fixture')
        desc = dict(version=1, defaults={}, option_sets=dict(fixture=spec), units={self.key: record})
        atomic_json(self.tree/auto_owners.MAPPING, desc)
        atomic_bytes(self.tree/self.path, marked.encode())
        files = comparison.source_inputs(self.tree)
        plan = dict(profile=profile, description=desc, units={self.key: self.path}, pilot=[],
                    remainder=items, files=files.copy())
        self.sibling = 2
        self.enterContext(patch.object(build, 'kit_identity', return_value=profile['identity']))
        self.enterContext(patch.object(build, 'compile_step', side_effect=self.compiler))
        rows = auto_plan.measure(view, plan, self.image, self.tree, items, assisted=True)
        base = dict(plan=digest(plan), results=rows)
        state = dict(baseline=digest(base), snapshot=digest(base), files=files, checked=['baseline'],
                     finished={'3:4': dict(status='parked')} if vector else {})
        atomic_json(folder/'checks'/(digest(base)+'.json'), base)
        for name, value in [('plan', plan), ('baseline', base), ('run', state)]:
            atomic_json(folder/(name+'.json'), value)
        live = comparison.source_inputs(root)
        policy = SimpleNamespace(profile=profile, scope=plan['units'], mapped={}, partial={}, owners=None,
                                 covered={}, evidence={}, providers={}, live=live, index=lambda _: None,
                                 sources={p: (root/p).read_bytes() for p in live}, observed_headers={},
                                 graph={}, calls={})
        policy.owner = lambda *args: auto_schedule.Policy.owner(policy, *args)
        self.q = auto_schedule.Queue(view, plan, state, policy)
        self.measured = {self.key: self.q}
        [(owner, self.blocked)] = self.eligible()
        self.detail = dict(status='blocked', source=self.path, total=3, exact=2)
        if vector:
            changes, _, reused = self.proposal(owner)
            self.assertNotIn(b'#include <vector>', changes[retry._FILES])
            reason = ("3:1 compiler exit 1 In file included from /checkout/src/Example.cpp:1:\n"
                      "/checkout/src/IO/File/IFileSystem.h:4: error: `vector' undeclared in \n   namespace `std'")
            self.detail.update(trials=[], reused=reused, headers=sorted(changes.keys()-{self.path}), reason=reason)
        else:
            with self.assertRaisesRegex(ReconError, 'header conflicts.*MemStream.h') as error:
                self.proposal(owner)
            self.detail.update(reason=str(error.exception))
        atomic_json(self.blocked, self.detail)
        self.measure = self.enterContext(patch.object(auto_plan, 'measure', wraps=auto_plan.measure))

    def compiler(self, config, kit, command, work):
        deps = ' '.join('/checkout/'+p for p in comparison.source_inputs(config.root))
        (work/'unit.d').write_text('unit.o: '+deps+'\n')
        if '-c' in command:
            atomic_bytes(work/'unit.o', _binary('helper', sibling=self.sibling))
        return SimpleNamespace(returncode=0, stdout='')

    def eligible(self):
        q = self.q
        items = {i['symbol']: i for i in q.plan['remainder']}
        owner = auto_owners.Owner(q.view, q.state, q.plan, self.key, items, q.rows)
        return auto_promote._pool(q.view, {self.key: owner}, q.policy.scope, q.policy.live, dict(units={}),
                                  auto_advance.COMPLETION_TRIALS, {})[0]

    def attempt(self, limit=1):
        tasks = auto_discover._prerequisites(self.measured, self.q.policy)
        return auto_discover._repair(self.measured, tasks, self.image, limit)

    def proposal(self, owner):
        policy = self.q.policy
        desc = dict(version=1, defaults={}, option_sets={}, units={})
        return owner.proposal(policy.sources, desc, policy.profile, policy.scope)

    def test_pinned_bootstrap_reopens_blocked_siblings_in_private_queue(self):
        self.prepare()
        self.assertFalse(self.q.ready)
        self.assertIn('header conflicts', self.q.deferred['3:4'])
        self.assertEqual(self.eligible(), [])
        self.assertEqual(self.attempt(0), [])
        self.measure.assert_not_called()
        trial, = self.attempt()
        self.assertEqual((trial['kind'], trial['status']), ('stream-consumer', 'accepted'))
        self.assertEqual(self.measure.call_count, 2)
        for call in self.measure.call_args_list:
            self.assertEqual(call.args[4], self.q.plan['remainder'])
            self.assertEqual(call.kwargs['replacements'], {retry._MEMORY: self.q.policy.sources[retry._MEMORY]})
        self.assertEqual([i['symbol'] for i in self.q.ready], ['3:4'])
        [(owner, fresh)] = self.eligible()
        owner.verify()
        self.assertNotEqual(fresh, self.blocked)
        changes, _, reused = self.proposal(owner)
        self.assertIn(retry._MEMORY, reused)
        self.assertEqual(set(changes), {self.path})
        self.assertEqual(auto.read(self.blocked), self.detail)
        self.assertEqual(comparison.source_inputs(self.q.view.root), self.q.policy.live)
        self.assertIsNone(retry.candidate(self.q))

    def test_missing_transitive_include_requires_a_current_diagnostic(self):
        self.prepare(vector=True)
        self.assertFalse(self.q.ready)
        tasks = auto_discover._prerequisites(self.measured, self.q.policy)
        self.assertIn('stream', tasks[0]['blockers'])
        for update in (dict(reason=self.detail['reason'].replace('.h:4:', '.h:3:')),
                       dict(reused=[]), dict(headers=[]), dict(exact=1), dict(trials=[{}])):
            with self.subTest(update=update):
                atomic_json(self.blocked, dict(self.detail, **update))
                self.assertEqual(auto_discover._repair(self.measured, tasks, self.image, 1), [])
        self.measure.assert_not_called()
        atomic_json(self.blocked, self.detail)
        trial, = self.attempt()
        self.assertEqual(trial['status'], 'accepted')
        self.assertEqual(self.measure.call_count, 2)
        self.assertEqual((self.tree/retry._STREAM).read_bytes(), self.q.policy.sources[retry._STREAM])
        self.assertIn('#define FILES_H\n#include <vector>\n', (self.tree/retry._FILES).read_text())
        [(owner, fresh)] = self.eligible()
        owner.verify()
        self.assertNotEqual(fresh, self.blocked)
        changes, _, reused = self.proposal(owner)
        self.assertIn(retry._STREAM, reused)
        self.assertEqual(changes[retry._FILES], (self.tree/retry._FILES).read_bytes())
        self.assertEqual(comparison.source_inputs(self.q.view.root), self.q.policy.live)
        self.assertIsNone(retry.candidate(self.q))

    def test_changed_bootstrap_input_abstains(self):
        self.prepare()
        self.assertIsNotNone(retry.candidate(self.q))
        atomic_bytes(self.q.view.root/stream_stage.ROOT/stream_tree.MEMORY, b'changed')
        self.assertIsNone(retry.candidate(self.q))
        self.measure.assert_not_called()

    def test_scheduled_trial_rechecks_ownership_and_installed_bytes(self):
        self.prepare()
        tasks = auto_discover._prerequisites(self.measured, self.q.policy)
        self.assertIn('stream', tasks[0]['blockers'])
        with patch.dict(self.q.policy.partial, {self.key: {}}):
            self.assertEqual(auto_discover._repair(self.measured, tasks, self.image, 1), [])
        atomic_bytes(self.q.view.root/retry._MEMORY, b'changed')
        self.assertEqual(auto_discover._repair(self.measured, tasks, self.image, 1), [])
        self.measure.assert_not_called()
        self.assertEqual(comparison.source_inputs(self.tree), self.q.plan['files'])

    def test_lost_match_rejects_the_whole_trial_and_memoizes_failure(self):
        self.prepare()
        self.sibling = 9
        trial, = self.attempt()
        self.assertEqual(trial['status'], 'rejected')
        self.assertIn('lost verified evidence', trial['reason'])
        self.assertEqual(self.measure.call_count, 1)
        self.assertEqual(comparison.source_inputs(self.tree), self.q.plan['files'])
        self.assertEqual(self.eligible(), [])
        self.assertIsNone(retry.candidate(self.q))
