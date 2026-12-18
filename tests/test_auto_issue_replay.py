"""Provider header replay uses the ordinary all-consumer type checkpoint."""
from copy import deepcopy
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import (auto, auto_discover, auto_issue_replay, auto_plan, auto_reconcile,
                   auto_schedule, auto_type_events as events, build, comparison)
from recon.util import atomic_bytes, atomic_json, digest
import test_auto_reconcile as reconciliation


class EventBaseReplay(unittest.TestCase):
    source = 'src/Game/GameEvents/CountEvent.cpp'
    base, stream = events._BASE, events.serial.STREAM
    unit, reader = '3:1', '3:11'

    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        view = SimpleNamespace(root=root, pool_unit=self.unit)
        folder = auto_plan.folder(view)
        tree = folder/'current'
        self.image = SimpleNamespace(data=b'linked', kind=2, symtab=[])
        original = b'class GameEvent\n{ public: virtual ~GameEvent() {} virtual void executeClient(); };\n'
        self.installed = original.replace(b'() {}', b'();')
        inherited = original.replace(b'class GameEvent', b'class GameEvent : public IBase')
        raw = reconciliation.StreamConsumers.queued.replace(b'    void unrelated();', b'    bool hasError() const;')
        pin = reconciliation.pin
        self.enterContext(patch.object(events.serial, 'PROGRAM_SHA', pin(self.image.data)))
        self.enterContext(patch.object(events.serial, '_STREAM_SHA', pin(raw)))
        self.enterContext(patch.dict(auto_reconcile._OUT_OF_LINE, {self.base: (pin(original), pin(self.installed))}))
        projection = events.serial._stream_header(raw)
        helpers = projection[projection.index(events._START):projection.index(b'    void readSigned(')]
        typed = raw.replace(events._END, helpers+events._END)
        self.enterContext(patch.object(events, '_TYPED', pin(typed)))
        profile = dict(program=auto_plan.PROGRAM, program_sha256=pin(self.image.data), spec=dict(options=[]))
        items = [dict(unit=self.unit, symbol=self.reader, size=87,
                      prototype='dice::hfe::CountEvent::deSerialize(dice::hfe::io::BitStream*)'),
                 dict(unit=self.unit, symbol='3:12', prototype='dice::hfe::CountEvent::logInfo()', size=7),
                 dict(unit=self.unit, symbol='3:13', prototype='dice::hfe::CountEvent::executeServer(int)', size=44)]
        source = (b'bool CountEvent::deSerialize(io::BitStream* stream)\n'
                  b'/* recon:slot_3_11 */ { m_count = stream->readUnsigned(8); return true; } /* end:slot_3_11 */\n')
        inputs = {self.source: source, self.base: original, self.stream: raw}
        for path, data in inputs.items():
            atomic_bytes(tree/path, data)
        files = comparison.source_inputs(tree)
        plan = dict(profile=profile, pilot=[], remainder=items, units={self.unit: self.source}, files=files)

        def snapshot():
            deps = build.dependency_hashes(tree, ['/checkout/'+p for p in files])
            rows = {i['symbol']: dict(state='exact', facts=['prior'], percentage=100, dependencies=deps,
                                      object_sha256=digest(deps), source_sha256=files[self.source]) for i in items}
            rows['3:13'].update(state='different', percentage=20)
            doc = dict(plan=digest(plan), results=rows)
            atomic_json(folder/'checks'/(digest(doc)+'.json'), doc)
            return doc

        before = snapshot()
        atomic_bytes(tree/self.base, inherited)
        atomic_bytes(tree/self.stream, typed)
        after = snapshot()
        trial = dict(status='accepted', state='exact', kind='event-inline-read', symbol=self.reader,
                     owners=[self.unit], headers=sorted([self.base, self.stream]), before_snapshot=digest(before),
                     snapshot=digest(after), measured=digest(after['results']))
        state = dict(files=comparison.source_inputs(tree), baseline=digest(before), snapshot=digest(after),
                     checked=['baseline'], type_trials=dict(reader=trial), finished={'3:13': dict(status='parked')})
        for name, value in [('plan', plan), ('baseline', before), ('run', state)]:
            atomic_json(folder/(name+'.json'), value)
        sources = {self.base: self.installed, self.stream: projection}
        for path, data in sources.items():
            atomic_bytes(root/path, data)
        policy = SimpleNamespace(profile=profile, scope=plan['units'], mapped={}, owners=None, covered={}, evidence={},
                                 providers={}, sources=sources, live=comparison.source_inputs(root), index=lambda _: None)
        self.q = auto_schedule.Queue(view, plan, state, policy)
        candidate = self.enterContext(patch.object(auto, 'Candidate')).return_value
        candidate.inputs = state['files'].copy()
        self.rows = deepcopy(self.q.rows)
        for row in self.rows.values():
            row['dependencies']['/checkout/'+self.base]['sha256'] = pin(self.installed)
            row['object_sha256'] = digest(row['dependencies'])
        self.measure = self.enterContext(patch.object(auto_plan, 'measure', return_value=self.rows))

    def attempt(self, limit=1):
        measured = {self.unit: self.q}
        tasks = auto_discover._prerequisites(measured, self.q.policy)
        return auto_discover._repair(measured, tasks, self.image, limit)

    def test_isolated_reader_can_keep_its_helper_and_recheck_the_installed_base(self):
        def overlay():
            inputs = {p: (self.q.root/'current'/p).read_bytes() for p in self.q.state['files']}
            return auto_reconcile.prepare(self.source, inputs, self.q.policy.sources, dedicated=False)[2]

        self.assertEqual(overlay()['conflicts'], {self.base: 'incompatible existing header'})
        self.assertEqual(self.attempt(0), [])
        trial, = self.attempt()
        self.assertEqual((trial['status'], trial['symbol']), ('accepted', self.reader))
        self.assertEqual(self.measure.call_count, 2)
        for call in self.measure.call_args_list:
            self.assertEqual(call.args[4], self.q.plan['remainder'])
            self.assertEqual(call.kwargs['replacements'], {self.base: self.installed})
        self.assertEqual(self.q.rows, self.rows)
        self.assertEqual(overlay(), dict(changes={}, conflicts={}, reused=sorted([self.stream, self.base])))
        self.assertEqual(self.q.state['files'][self.stream], events._TYPED)
        self.assertEqual(comparison.source_inputs(self.q.view.root), self.q.policy.live)
        self.assertEqual(self.attempt(), [])

    def test_lost_sibling_fact_blocks_and_memoizes_the_trial(self):
        before = self.q.state['files'].copy()
        self.rows['3:12']['facts'] = []
        trial, = self.attempt()
        self.assertEqual(trial['status'], 'rejected')
        self.assertEqual(comparison.source_inputs(self.q.root/'current'), before)
        self.assertEqual(self.attempt(), [])
        self.measure.assert_called_once()

    def test_inconsistent_second_measurement_cannot_replace_the_header(self):
        before = self.q.state['files'].copy()
        self.measure.side_effect = [self.rows, self.q.rows]
        with self.assertRaisesRegex(auto_issue_replay.ReconError, 'did not reproduce'):
            self.attempt()
        self.assertEqual(comparison.source_inputs(self.q.root/'current'), before)

    def test_missing_receipt_or_changed_inputs_cannot_trigger_replay(self):
        with patch.object(self.q, 'replay', [self.reader]):
            self.assertEqual(self.attempt(), [])
        with patch.dict(self.q.policy.covered, {self.reader: self.unit}):
            self.assertEqual(self.attempt(), [])
        with patch.object(events, '_TYPED', '0'*64):
            self.assertEqual(self.attempt(), [])
        with patch.dict(self.q.policy.sources, {self.base: self.installed.replace(b'void', b'bool')}):
            self.assertEqual(self.attempt(), [])
        with patch.object(self.image, 'data', b'other'):
            self.assertEqual(self.attempt(), [])
        stamp = self.q.state['type_trials']['reader']['before_snapshot']
        atomic_json(self.q.root/'checks'/(stamp+'.json'), {})
        self.assertEqual(self.attempt(), [])
        self.measure.assert_not_called()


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
