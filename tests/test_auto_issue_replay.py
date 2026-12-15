"""Provider header replay uses the ordinary all-consumer type checkpoint."""
from copy import deepcopy
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto, auto_issue_replay, auto_plan, auto_schedule, build, comparison
from recon.util import atomic_bytes, atomic_json, digest


class HeaderReplay(unittest.TestCase):
    header = 'src/Shared.h'
    source = 'src/Example.cpp'

    def queue(self, unit, symbol, header, *, exact):
        view = SimpleNamespace(root=self.root, pool_unit=unit)
        root = auto_plan.folder(view)
        tree = root/'current'
        atomic_bytes(tree/self.header, header)
        atomic_bytes(tree/self.source, b'int f() { return 1; }\n')
        files = comparison.source_inputs(tree)
        deps = build.dependency_hashes(tree, ['/checkout/'+name for name in files])
        row = dict(state='exact' if exact else 'different', percentage=100 if exact else 60,
                   facts=['checked'], dependencies=deps, source_sha256=files[self.source])
        items = [dict(symbol=symbol, unit=unit)]
        rows = {symbol: row}
        if not exact:
            items.append(dict(symbol='3:12', unit=unit))
            rows['3:12'] = dict(row, state='exact', percentage=100)
        plan = dict(profile=dict(fingerprint='fixture'), pilot=[], remainder=items,
                    units={unit: self.source}, files=files)
        base = dict(plan=digest(plan), results=rows)
        state = dict(files=files.copy(), baseline=digest(base), finished={})
        for name, value in [('plan', plan), ('baseline', base), ('run', state)]:
            atomic_json(root/(name+'.json'), value)
        policy = SimpleNamespace(profile=plan['profile'], scope=None, owners=None, covered={},
                                 index=lambda _: None, owner=lambda *_: ({}, 'test'))
        return auto_schedule.Queue(view, plan, state, policy)

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.new = b'struct X { int value; };\n'
        self.consumer = self.queue('3:1', '3:11', b'struct X;\n', exact=False)
        self.provider = self.queue('3:2', '3:21', self.new, exact=True)
        self.item = self.consumer.plan['remainder'][0]
        self.note = dict(issue='a'*64, header=self.header, provider='3:21', unit='3:2',
                         sha256=self.provider.state['files'][self.header],
                         previous_sha256=self.consumer.state['files'][self.header])
        self.candidate = self.enterContext(patch.object(auto, 'Candidate')).return_value
        self.candidate.inputs = self.consumer.state['files'].copy()
        self.after = deepcopy(self.consumer.rows)
        self.after['3:11'].update(state='exact', percentage=100)
        for row in self.after.values():
            row['dependencies']['/checkout/'+self.header]['sha256'] = self.note['sha256']
        self.measure = self.enterContext(patch.object(auto_plan, 'measure', return_value=self.after))

    def attempt(self):
        return auto_issue_replay.replay(self.consumer, self.item, self.note, self.provider, object())

    def test_only_header_changes_and_all_consumers_replay(self):
        original = deepcopy(self.provider.state)
        trial = self.attempt()
        self.assertEqual(trial['status'], 'accepted')
        self.assertEqual(self.measure.call_count, 2)
        for call in self.measure.call_args_list:
            self.assertEqual(call.args[4], self.consumer.plan['remainder'])
            self.assertEqual(call.kwargs['replacements'], {self.header: self.new})
        self.candidate.body.assert_not_called()
        self.assertEqual(self.consumer.rows, self.after)
        self.assertEqual((self.consumer.root/'current'/self.header).read_bytes(), self.new)
        self.assertEqual(auto.read(self.consumer.root/'run.json'), self.consumer.state)
        self.assertEqual(auto.read(self.provider.root/'run.json'), original)
        self.assertIsNone(self.attempt())

    def test_rejected_regression_persists_and_is_not_retried(self):
        self.after['3:12']['facts'] = []
        trial = self.attempt()
        self.assertEqual(trial['status'], 'rejected')
        saved = auto.read(self.consumer.root/'run.json')
        self.assertEqual(list(saved['type_trials'].values()), [trial])
        self.assertEqual(saved['files'], comparison.source_inputs(self.consumer.root/'current'))
        self.assertIsNone(self.attempt())
        self.measure.assert_called_once()

    def test_invalid_donor_or_consumer_is_skipped(self):
        for change in (dict(previous_sha256='b'*64), dict(sha256='c'*64), dict(unit='3:4'),
                       dict(header='src/../Shared.h'), dict(previous_sha256=self.note['sha256'])):
            with patch.dict(self.note, change):
                self.assertIsNone(self.attempt())
        with patch.dict(self.provider.plan['profile'], fingerprint='other'):
            self.assertIsNone(self.attempt())
        with patch.dict(self.provider.rows['3:21'], state='different'):
            self.assertIsNone(self.attempt())
        for queue, sid in [(self.consumer, '3:11'), (self.provider, '3:21')]:
            with patch.dict(queue.rows[sid]['dependencies']['/checkout/'+self.header], sha256='a'*64):
                self.assertIsNone(self.attempt())
            with patch.object(queue, 'replay', [sid]):
                self.assertIsNone(self.attempt())
            with patch.object(queue, 'interrupted', True):
                self.assertIsNone(self.attempt())
            pause = queue.root/'pause'
            pause.touch()
            self.assertIsNone(self.attempt())
            pause.unlink()
        self.note.pop('previous_sha256')
        self.assertIsNone(self.attempt())
        self.measure.assert_not_called()

    def test_stale_and_linked_provider_headers_are_unavailable(self):
        path = self.provider.root/'current'/self.header
        path.write_bytes(b'changed')
        self.assertIsNone(self.attempt())
        path.unlink()
        self.assertIsNone(self.attempt())
        (self.root/'elsewhere').write_bytes(self.new)
        path.symlink_to(self.root/'elsewhere')
        self.assertIsNone(self.attempt())
        self.measure.assert_not_called()
