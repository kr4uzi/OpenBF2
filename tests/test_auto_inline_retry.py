"""A production inline getter is a trial input, never a queue verdict."""
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import (auto, auto_advance, auto_discover, auto_inline_retry as retry, auto_owners, auto_plan,
                   auto_promote, auto_schedule, auto_serialization, auto_slots, build, comparison)
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest, file_hash


class GetterReplay(unittest.TestCase):
    key = '3:1'
    header = 'src/Example.h'
    declaration = b'''#ifndef EXAMPLE_H
#define EXAMPLE_H
namespace demo {
class Example {
public:
    virtual int getId();
};
}
#endif
'''
    installed = declaration.replace(b'getId();', b'getId() { return 2; }')

    def binary(self, *, original=False, value=2, binding=2, sibling=2):
        writer = Writer(2 if original else 1)
        start = 0x1000 if original else 0
        getter = b'\x55\xb8'+u32(value)+bytes.fromhex('89e55dc3')
        data = bytes([1, sibling, 3 if original else 4])
        writer.section('.text', data+(getter if original or self.declaring else b''), address=start, flags=6)
        writer.symbol(self.cls+'.cpp', kind=4, binding=0, section=0xfff1)
        for i, method in enumerate(('get', 'other', 'pending')):
            name = f'_ZN4demo{len(self.cls)}{self.cls}{len(method)}{method}Ev'
            writer.symbol(name, start+i, 1, binding=0)
        if original or self.declaring:
            writer.symbol('_ZN4demo7Example5getIdEv', start+3, len(getter), binding=binding)
        return writer.build()

    def compiler(self, config, kit, command, work):
        deps = ' '.join('/checkout/'+p for p in comparison.source_inputs(config.root))
        (work/'unit.d').write_text('unit.o: '+deps+'\n')
        if '-c' in command:
            inline = (config.root/self.header).read_bytes() == self.installed
            atomic_bytes(work/'unit.o', self.binary(binding=2 if inline else 1, sibling=self.sibling))
        return SimpleNamespace(returncode=0, stdout='')

    def prepare(self, *, declaring=False, **binary):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        view = SimpleNamespace(root=root, pool_unit=self.key, original=lambda _: root/'image')
        folder = auto_plan.folder(view)
        tree = self.tree = folder/'current'
        self.declaring, self.sibling = declaring, 2
        cls = self.cls = 'Example' if declaring else 'Manager'
        path = self.path = 'src/'+cls+'.cpp'
        atomic_bytes(root/'image', self.binary(original=True, **binary))
        self.image = ELF.read(root/'image')
        spec = dict(kit='fixture', compiler='fixture', options=['-DDEDICATED=1'], includes=['src'])
        profile = dict(program=auto_plan.PROGRAM, program_sha256=file_hash(root/'image'), kit='fixture',
                       judge_sha256=build.judge_hash(), spec=spec, identity=dict(kit='fixture'),
                       fingerprint='fixture', language='c++')
        self.enterContext(patch.object(auto_serialization, 'PROGRAM_SHA', profile['program_sha256']))
        self.enterContext(patch.object(build, 'kit_identity', return_value=profile['identity']))
        self.enterContext(patch.object(build, 'compile_step', side_effect=self.compiler))
        atomic_bytes(root/self.header, self.installed)
        atomic_bytes(tree/self.header, self.declaration)
        text = '#include "Example.h"\nnamespace demo {\n'
        if declaring:
            text += 'int Example::getId() { return 2; }\n'
        prototypes = {}
        for i, name in enumerate(('get', 'other', 'pending'), 2):
            prototypes[f'3:{i}'] = f'demo::{cls}::{name}()'
            text += f'int {cls}::{name}() {{ return 1; }}\n'
        marked, slots, rejected = auto_slots.map_slots(text+'}\n', prototypes)
        self.assertFalse(rejected)
        atomic_bytes(tree/path, marked.encode())
        items = [dict(symbol=sid, unit=self.key, prototype=p, size=1) for sid, p in prototypes.items()]
        record = dict(bodies=slots, source=path, name=cls+'.cpp', kind='source', option_set='fixture')
        desc = dict(version=1, defaults={}, option_sets=dict(fixture=spec), units={self.key: record})
        atomic_json(tree/auto_owners.MAPPING, desc)
        files = comparison.source_inputs(tree)
        plan = dict(profile=profile, description=desc, units={self.key: path}, pilot=[],
                    remainder=items, files=files.copy())
        rows = auto_plan.measure(view, plan, self.image, tree, items, assisted=True)
        base = dict(plan=digest(plan), results=rows)
        state = dict(baseline=digest(base), snapshot=digest(base), files=files, checked=['baseline'], finished={})
        atomic_json(folder/'checks'/(digest(base)+'.json'), base)
        for name, value in [('plan', plan), ('baseline', base), ('run', state)]:
            atomic_json(folder/(name+'.json'), value)
        provider = self.key if declaring else '3:8'
        live = comparison.source_inputs(root)
        policy = SimpleNamespace(profile=profile, scope=plan['units'], mapped={}, owners=None, evidence={},
                                 partial={provider: dict(source='src/Example.cpp')},
                                 covered={'3:2' if declaring else '3:9': provider}, providers={}, live=live,
                                 sources={self.header: self.installed}, observed_headers={}, graph={}, calls={},
                                 index=lambda _: None)
        policy.owner = lambda *args: auto_schedule.Policy.owner(policy, *args)
        self.q = auto_schedule.Queue(view, plan, state, policy)
        self.measured = {self.key: self.q}
        self.measure = self.enterContext(patch.object(auto_plan, 'measure', wraps=auto_plan.measure))

    def attempt(self, limit=1):
        tasks = auto_discover._prerequisites(self.measured, self.q.policy)
        return auto_discover._repair(self.measured, tasks, self.image, limit)

    def test_consuming_file_reuses_only_verified_getter_and_reopens_a_sibling(self):
        self.prepare()
        self.assertIn('header conflicts', self.q.deferred['3:4'])
        self.assertEqual(self.attempt(0), [])
        self.measure.assert_not_called()
        trial, = self.attempt()
        self.assertEqual((trial['kind'], trial['status']), ('inline-getter', 'accepted'))
        self.assertEqual(self.measure.call_count, 2)
        for call in self.measure.call_args_list:
            self.assertEqual(call.args[4], self.q.plan['remainder'])
            self.assertEqual(call.kwargs['replacements'], {self.header: self.installed})
        self.assertEqual([i['symbol'] for i in self.q.ready], ['3:4'])
        self.assertEqual(self.q.rows['3:4']['state'], 'different')
        self.assertEqual(comparison.source_inputs(self.q.view.root), self.q.policy.live)
        self.assertFalse(retry.candidate(self.q))

    def test_declaring_file_moves_only_the_unmarked_definition(self):
        self.prepare(declaring=True)
        before = (self.tree/self.path).read_text()
        trial, = self.attempt()
        self.assertEqual(trial['status'], 'accepted')
        self.assertEqual((self.tree/self.path).read_text(), before.replace('int Example::getId() { return 2; }', ''))
        self.assertEqual((self.tree/self.header).read_bytes(), self.installed)
        self.assertEqual(self.measure.call_count, 2)

    def test_declaring_file_requires_the_measured_strong_copy(self):
        self.prepare(declaring=True)
        obj, = (self.q.view.root/'cache/comparison').rglob('unit.o')
        atomic_bytes(obj, self.binary(binding=2))
        self.assertEqual(self.attempt(), [])
        self.measure.assert_not_called()
        self.assertEqual(comparison.source_inputs(self.tree), self.q.plan['files'])

    def test_idle_parked_consumer_gets_a_new_owner_proposal_without_publication(self):
        self.prepare()
        q, policy = self.q, self.q.policy
        parked = {'3:4': dict(status='parked', runs=[])}
        q.state['finished'] = parked
        atomic_json(q.root/'run.json', q.state)
        q.refresh()
        self.assertFalse(q.eligible())
        desc = dict(version=1, defaults={}, option_sets={}, units={})

        def pool():
            items = {i['symbol']: i for i in q.plan['remainder']}
            owner = auto_owners.Owner(q.view, q.state, q.plan, self.key, items, q.rows)
            return auto_promote._pool(q.view, {self.key: owner}, policy.scope, policy.live, desc,
                                      auto_advance.COMPLETION_TRIALS, {})[0]

        (owner, blocked), = pool()
        with self.assertRaisesRegex(ReconError, 'header conflicts.*Example.h') as error:
            owner.proposal(policy.sources, desc, policy.profile, policy.scope)
        prior = dict(status='blocked', source=self.path, total=3, exact=2, reason=str(error.exception))
        atomic_json(blocked, prior)
        self.assertEqual(pool(), [])
        trial, = self.attempt()
        self.assertEqual(trial['status'], 'accepted')
        (owner, fresh), = pool()
        self.assertNotEqual(fresh, blocked)
        owner.verify()
        changes, _, reused = owner.proposal(policy.sources, desc, policy.profile, policy.scope)
        self.assertEqual(set(changes), {self.path})
        self.assertEqual(reused, [self.header])
        self.assertEqual(auto.read(blocked), prior)
        self.assertEqual(q.state['finished'], parked)
        self.assertFalse((q.view.root/self.path).exists())

    def test_regression_is_rejected_and_not_repeated(self):
        self.prepare()
        self.sibling = 9
        trial, = self.attempt()
        self.assertEqual(trial['status'], 'rejected')
        self.assertIn('lost verified evidence', trial['reason'])
        self.assertEqual(self.attempt(), [])
        self.assertEqual(self.measure.call_count, 1)
        self.assertEqual(comparison.source_inputs(self.tree), self.q.plan['files'])

    def test_stale_inputs_and_incompatible_declarations_do_not_reach_compiler(self):
        self.prepare()
        tasks = auto_discover._prerequisites(self.measured, self.q.policy)
        self.assertIn('inline-getter', tasks[0]['blockers'])
        for obj, change in [(self.q.policy, dict(covered={})), (self.q, dict(replay=['3:2'])),
                            (self.q, dict(interrupted=True)), (self.q.policy, dict(owners=set()))]:
            with patch.dict(vars(obj), change):
                self.assertFalse(retry.candidate(self.q))
        self.assertIsNone(retry._getter(self.declaration.decode(), self.installed.replace(b'int ', b'long ')))
        self.assertIsNone(retry._getter(self.declaration.decode(), self.installed+b' '))
        atomic_bytes(self.q.view.root/self.header, self.installed+b' ')
        self.assertEqual(auto_discover._repair(self.measured, tasks, self.image, 1), [])
        self.measure.assert_not_called()

    def test_missing_weak_binding_or_changed_constant_abstains(self):
        for change in (dict(binding=1), dict(value=3)):
            with self.subTest(change=change):
                self.prepare(**change)
                self.assertEqual(self.attempt(), [])
                self.measure.assert_not_called()
