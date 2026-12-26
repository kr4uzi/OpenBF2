"""Unit observations guide the order of local builds without releasing parked jobs."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace as Record
import unittest
from unittest.mock import patch

from recon import (auto, auto_issues, auto_owner_issues as issues, auto_owners, auto_plan,
                   auto_promote, auto_storage)
from recon.util import atomic_json, digest


class OwnerIssues(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.original = self.root/'image'
        self.original.write_bytes(b'program')
        self.config = Record(root=self.root, original=lambda _: self.original)
        self.profile = dict(program=auto_plan.PROGRAM, program_sha256=sha256(b'program').hexdigest())
        self.name = '_ZSt8__ioinit'
        self.symbols = {}
        self.section = Record(name='.bss', flags=3, kind=8)
        image = Record(relocated=lambda *_: False, at=lambda address, _: (2, address),
                       file_record=lambda index: Record(name=f'F{index}.cpp'),
                       section=lambda _: self.section, bytes=lambda _, pos, size: bytes([pos])*size)
        self.enterContext(patch.object(issues, '_index', return_value=(image, self.symbols)))
        self.owners = {}
        for i in range(1, 4):
            unit = f'3:{i}'
            path = f'src/F{i}.cpp'
            plan = dict(profile=self.profile, units={unit: path}, pilot=[], remainder=[dict(symbol=f'3:1{i}', unit=unit)])
            rows = {f'3:1{i}': dict(state='exact', facts=[], dependencies={})}
            self.owners[unit] = auto_owners.Owner(None, dict(snapshot='1'*64), plan, unit, rows.keys(), rows)
            self.symbols[(3, i), self.name] = Record(value=i, section=2, table=3, index=20+i, size=1)
        self.rules = self.enterContext(patch.object(auto_promote, '_rules', return_value=(['source'], 'pin', None)))
        self.cache = {o.key: path for o, path in self.pool()[0]}
        self.a, self.b, self.c = self.owners.values()

    def pool(self, live=None, limit=4):
        return auto_promote._pool(self.config, self.owners, self.owners, live or {}, dict(units={}), limit, {})

    def task(self, owner):
        return dict(name=self.name, state='missing', kind='startup',
                    evidence=dict(symbol='3:2'+owner.key[-1], check='bss'))

    def record(self, owner, tasks=None, *, retained=None):
        trial = dict(state='incomplete', object_sha256='d'*64, regressions=[],
                     tasks=[self.task(owner)] if tasks is None else tasks)
        result = dict(status='blocked', source=owner.path, reason='no complete, regression-free owner',
                      exact=owner.exact, total=len(owner.rows), trials=[dict(kind='source', **trial)])
        if retained is not None:
            best = dict(trial, tasks=retained, object_sha256='e'*64)
            result['trials'].append(dict(kind='combined', reason='example', **best))
            result['retained'] = auto_owners._retain(self.config, owner, {owner.path: b'source'}, best)
        atomic_json(self.cache[owner.key], result)
        return result

    def test_current_ledger_and_rejection_keys_match(self):
        self.record(self.b)
        self.record(self.c)
        ready, waiting, groups = self.pool()
        self.assertEqual([o.key for o, _ in ready], [self.a.key])
        self.assertEqual(set(waiting), {self.b.key, self.c.key})
        self.assertEqual([(g['kind'], g['impact'], g['owner']) for g in groups], [('startup', 2, self.a.key)])
        policy = Record(scope={k: o.path for k, o in self.owners.items()}, config=self.config,
                        profile=self.profile, live={}, mapped={}, providers={})
        queues = [Record(view=o.view, plan=o.plan, rows=o.rows, state=o.state, replay=[], interrupted=False)
                  for o in self.owners.values()]
        self.assertEqual(issues.collect(policy, queues), groups)
        board = auto_issues.Board(policy, [])
        board.queues = queues
        for q in queues:
            q.root = self.root/next(iter(q.plan['units']))
        response = board.save()
        self.assertEqual(response['summary']['waiting'], 0)
        self.assertEqual(response['summary']['affected_units'], 2)
        self.assertEqual(response['owner_issues'], groups)
        saved = auto.read(self.root/response['path'])
        self.assertEqual(saved.pop('checksum'), digest(saved))
        self.assertEqual(saved['owner_issues'], groups)
        self.assertEqual(self.pool(limit=1)[2], [])
        self.assertEqual(self.pool({auto_storage.INPUT: 'new'})[2], [])
        self.c.state['pending'] = {}
        self.c.rows['3:13']['facts'].append('changed')
        self.assertEqual(self.pool()[2][0]['impact'], 1)
        self.original.write_bytes(b'changed')
        self.assertEqual(self.pool()[2], [])

    def test_only_verified_best_trial_contributes_even_if_baseline_disagrees(self):
        self.record(self.b, retained=[])
        detail = self.record(self.c, [], retained=[self.task(self.c)])
        self.assertEqual(self.pool()[2][0]['members'][0]['unit'], self.c.key)
        trial = self.root/detail['retained']
        (trial/self.c.path).write_bytes(b'corrupt')
        self.assertFalse(self.pool()[2])
        (trial/self.c.path).write_bytes(b'source')
        self.c.state['snapshot'] = '2'*64
        self.assertFalse(self.pool()[2])

    def test_conflicting_names_wrong_symbol_and_unnamed_sections_do_not_group(self):
        self.record(self.a, [self.task(self.a), self.task(self.a)])
        self.record(self.b, [self.task(self.c)])
        self.record(self.c, [dict(self.task(self.c), name='.ctors')])
        self.assertEqual(self.pool()[2], [])

    def test_distinct_local_contents_isolate_equal_data_names(self):
        self.section.name, self.section.kind = '.data', 1
        for i, owner in enumerate(self.owners.values(), 1):
            self.symbols[(3, i), auto_storage.AXES] = self.symbols[(3, i), self.name]
            self.record(owner, [dict(name=auto_storage.AXES, state='missing', kind='data',
                                     evidence=dict(symbol=f'3:2{i}', check='data'))])
        groups = self.pool()[2]
        self.assertEqual([g['impact'] for g in groups], [1, 1, 1])
        self.assertEqual(len({g['data_sha256'] for g in groups}), 3)

    def test_priority_uses_union_of_uncovered_exact_consumer_ranges(self):
        observations = []
        for o in (self.a, self.b):
            o.plan['remainder'][0].update(address=400 if o is self.a else 405, size=20)
            observations.append((o, 'hash', dict(object_sha256='a'*64, tasks=[self.task(o)])))
        ready = [(self.a, None)]
        groups, priorities = issues.groups(self.config, observations, ready)
        self.assertEqual(groups[0]['blocked_bytes'], 25)
        self.assertEqual(priorities, {self.a.key: (25, 2)})
        installed = {self.b.key: dict(bodies={'3:12': {}}, partial={})}
        groups, priorities = issues.groups(self.config, observations, ready, installed=installed)
        self.assertEqual(groups[0]['blocked_bytes'], 20)
        self.assertEqual(priorities, {self.a.key: (20, 2)})

    def test_only_affected_units_reenter_after_rule_change_and_high_impact_comes_first(self):
        self.record(self.b)
        self.record(self.c)
        self.rules.return_value = (['new'], 'revision', (['source'], 'pin'))
        ready, _, groups = self.pool()
        self.assertEqual([o.key for o, _ in ready], [self.b.key, self.a.key, self.c.key])
        self.assertEqual(groups[0]['owner'], self.b.key)
        self.assertNotEqual(ready[0][1], self.cache[self.b.key])
        self.record(self.c, [dict(kind='body', name='unrelated')])
        atomic_json(self.cache[self.a.key], dict(source=self.a.path, status='blocked',
                                              reason=self.a.key+' compiler exit 1 x: error: failure'))
        self.assertEqual([o.key for o, _ in self.pool()[0]], [self.b.key])
        self.rules.return_value = (['unrelated change'], 'revision', None)
        self.assertEqual(len(self.pool()[0]), 3)
        self.assertFalse(self.pool()[2])


if __name__ == '__main__':
    unittest.main()
