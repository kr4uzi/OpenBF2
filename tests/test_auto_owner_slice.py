"""Reconcile unbound virtual members only in a freshly checked owner trial."""
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_owner_slice as group, auto_owners as owners, auto_partial, auto_slots
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json


class WeakMembers(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.path, self.header = 'src/Sample.cpp', 'src/Sample.h'
        self.source = ('#include "Sample.h"\nnamespace ns {\n'
                       'int Sample::get() const { return flag; }\n'
                       'void Sample::set(bool enable) { flag = enable; }\n'
                       'int Sample::ready() { return 1; }\n'
                       'int Sample::pending() { return 0; }\n}\n')
        items = {'3:1': 'ns::Sample::ready()', '3:2': 'ns::Sample::pending()'}
        text, slots, rejected = auto_slots.map_slots(self.source, items)
        self.assertFalse(rejected)
        self.files = {self.path: text.encode(), self.header: (
            'namespace ns {\nclass Sample {\npublic:\n'
            '    virtual int get() const; virtual void set(bool);\n'
            '    int ready();\n    int pending();\nprivate:\n    int flag;\n};\n}\n').encode()}
        self.desc = dict(units={'3:5': dict(bodies=slots)})
        self.facts = ['checks function 3:1', 'binding 3:1', 'binding 3:2', 'checks function 3:7']
        self.owner = owners.Owner(SimpleNamespace(root=self.root), {}, dict(
            units={'3:5': self.path}, description=self.desc), '3:5',
            {s: dict(prototype=v) for s, v in items.items()},
            {s: dict(facts=self.facts, state='exact' if s == '3:1' else 'different') for s in items})
        names = ('_ZNK2ns6Sample3getEv', '_ZN2ns6Sample3setEb')
        self.report = dict(checks=[dict(check='functions', state='different', name=n,
                                        reason='symbol binding differs') for n in names],
                           weak_symbols=[dict(state='different', symbol=dict(table=3, index=i, name=n))
                                         for i, n in enumerate(names, 7)])
        self.missing = ['3:7', '3:8']

    def propose(self, **kw):
        return group.propose(self.owner, kw.get('changes', self.files), self.files, self.report, self.missing)

    def test_group_keeps_matching_content_and_all_slots(self):
        option = self.propose()
        changed = option['changes']
        self.assertIn(b'virtual int get() const { return flag; } virtual void set(bool);', changed[self.header])
        self.assertIn('Deferred definitions 3:8.', option['reason'])
        self.assertNotIn(b'Sample::set', changed[self.path])
        self.assertNotIn(b'Sample::get', changed[self.path])
        self.assertEqual(self.files[self.path].count(b'\n'), changed[self.path].count(b'\n'))
        self.assertIn(b'/* recon:slot_3_1 */ { return 1; }', self.owner.clean(changed[self.path]))
        self.assertIn(b'/* recon:slot_3_2 */ { return 0; }', self.owner.clean(changed[self.path]))
        self.assertIn(b'Sample::set', self.files[self.path])

    def test_borrowed_header_never_changes_and_bound_or_mapped_symbols_never_move(self):
        changes = {self.path: self.files[self.path]}
        self.assertIsNone(self.propose(changes=changes))
        self.facts.remove('checks function 3:7')
        self.assertEqual(self.propose(changes=changes)['changes'].keys(), {self.path})
        self.facts.append('binding 3:7')
        self.assertIsNone(self.propose())
        self.facts.pop()
        self.owner.rows['3:7'] = self.owner.rows['3:1']
        self.assertIsNone(self.propose())

    def test_requires_fresh_unique_binding_diagnostics(self):
        self.report['checks'][0]['reason'] = 'different bytes'
        self.assertIsNone(self.propose())
        self.report['checks'][0]['reason'] = 'symbol binding differs'
        self.report['weak_symbols'].append(self.report['weak_symbols'][0])
        self.assertIsNone(self.propose())
        self.report['weak_symbols'].pop()
        self.report['weak_symbols'][0]['state'] = 'exact'
        self.assertIsNone(self.propose())

    def test_only_applicable_rejections_reopen_with_unchanged_files(self):
        root = self.root/'state/auto/current'
        for name, data in self.files.items():
            atomic_bytes(root/name, data)
        self.owner.state['files'] = owners.hashes(self.files)
        stamp = '7'*64
        path = self.root/'state/owners/blocked'/(stamp+'.json')
        tasks = [dict(kind='binding', name=t['name'], reason=t['reason'], state=t['state'],
                      evidence={'check': t['check']}) for t in self.report['checks']]
        trial = dict(tasks=tasks, weak_differences=self.missing, kind='source', partial={}, regressions=[])
        record = dict(reason='no complete, regression-free owner', status='blocked', source=self.path,
                      missing_weak=self.missing, trials=[trial])
        self.assertFalse(group.applicable(self.owner, stamp))
        atomic_json(path, record)
        self.assertTrue(group.applicable(self.owner, stamp))
        atomic_json(path, dict(record, trials=[dict(trial, tasks=tasks[:1])]))
        self.assertFalse(group.applicable(self.owner, stamp))
        atomic_json(path, record)
        atomic_bytes(root/self.header, self.files[self.header]+b'\n')
        self.assertFalse(group.applicable(self.owner, stamp))

    def test_rejects_spelling_changes_and_overloads(self):
        for path, before, after in [
                (self.header, b'set(bool)', b'set(int)'),
                (self.header, b'get() const;', b'get() const = 0;'),
                (self.header, b'get() const;', b'get() const; virtual int get(int) const;'),
                (self.path, b'get() const', b'get() const /* recon:slot_3_1 */'),
                (self.path, b'return flag;', b'return __LINE__;'),
                (self.path, b'Sample::set', b'Other::set')]:
            with self.subTest(after=after), patch.dict(self.files, {path: self.files[path].replace(before, after)}):
                self.assertIsNone(self.propose())

    def exercise(self, *, reject=False):
        result = {}
        def trial(config, image, owner, files, *args):
            first = b'Sample::set' in files[self.path]
            row = dict(counts=dict(exact=1), state='incomplete', new_matches={}, exact=1,
                       regressions=[], partial={'3:2': 'different'}, uses_runtime=False,
                       weak_differences=self.missing if first else [])
            if not first and reject:
                row.pop('partial')
                row['regressions'] = ['checks function 3:7']
            return row, self.report, False
        with (patch.object(self.owner, 'proposal', return_value=(self.files, self.desc, [])),
              patch.object(owners.auto, 'paused', return_value=False),
              patch.object(owners, 'trial', side_effect=trial) as build,
              patch.object(owners.auto_partial, 'providers', return_value=set()),
              patch.object(owners, '_proposals', return_value=[]),
              patch.object(owners.auto_startup, 'propose', return_value=None)):
            edits, desc = owners.attempt(self.owner.view, None, self.owner, {}, {'units': {}},
                                         {}, {}, 1, result, allow_partial=True)
            self.assertEqual(build.call_count, 2)
        self.assertEqual([r['kind'] for r in result['trials']], ['source', 'weak-members'])
        record = desc['units']['3:5']
        self.assertEqual(record['partial'], {'3:2': 'different'})
        self.assertTrue(auto_partial.validate_marks(edits[self.path].decode(), '3:5', record['bodies'], record['partial']))

    def test_ordinary_trial_budget_and_partial_markers(self):
        self.exercise()

    def test_regression_disqualifies_group(self):
        with self.assertRaisesRegex(ReconError, 'no complete'):
            self.exercise(reject=True)
