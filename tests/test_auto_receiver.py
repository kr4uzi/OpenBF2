"""Reconstructed receiver layouts can only reach the ordinary owner comparison."""
from copy import deepcopy
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import (auto, auto_receiver as receiver, auto_receiver_layout as layout, auto_owners,
                   auto_plan, auto_slots, build)
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest, file_hash


class Layout(unittest.TestCase):
    def factory(self, *, factory=0x1000, alloc=0x4000, ctor=0x2000, parent=0x3000, size=48):
        def call(place, addr):
            return b'\xe8'+(addr-place-5).to_bytes(4, 'little', signed=True)
        raw = bytes.fromhex('5589e583ec18895df88b450c8975fc85c0740d31c08b5df88b75fc89ec5dc390c70424')
        raw += size.to_bytes(4, 'little')+call(factory+39, alloc)+bytes.fromhex('89042489c3')+call(factory+49, ctor)
        raw += bytes.fromhex('8b45088b13891c2489442404ff520c85c089c6740489f0ebc68b03891c24ff5008ebf2')
        constructor = bytes.fromhex('5589e55383ec248b5d08891c24')+call(0x2000+13, parent)
        image = SimpleNamespace(plt={0x4000: '_Znwj'})
        with patch.object(layout, '_definition', side_effect=[
                (factory, raw), (0x2000, constructor), (0x3000, b'')]) as lookup:
            actual = layout._factory(image, 'LampTemplate', 'BaseTemplate')
        self.assertIn('12LampTemplateC1Ev', lookup.call_args_list[1].args[1])
        self.assertIn('12BaseTemplateC2Ev', lookup.call_args_list[2].args[1])
        return actual

    def test_factory_size_requires_matching_allocator_constructor_and_primary_base(self):
        self.assertEqual(self.factory(), 48)
        for kw in (dict(alloc=0), dict(ctor=0), dict(parent=0), dict(size=1), dict(size=0)):
            with self.subTest(kw=kw), self.assertRaises(ValueError):
                self.factory(**kw)

    def test_lookup_and_both_members_must_agree_with_the_registration(self):
        text = '''
        struct GameTemplateConsoleAccess {
            static LampTemplate* light() {
                return static_cast<LampTemplate*>(getActiveTemplate(CID_LampTemplate));
            }
            static float getRange() { return light()->m_range; }
            static void setRange(float v) { light()->m_range = v; }
        };
        BF2_CONSOLE_PROPERTY_FN(range, float, GameTemplateConsoleAccess::light() != 0,
            GameTemplateConsoleAccess::getRange(), GameTemplateConsoleAccess::setRange, Tag)
        '''
        def pair(source):
            return layout._bridge(source, 'LampTemplate', 'getActiveTemplate(CID_LampTemplate)',
                                  dict(name='range', result='float'), 'm_range')

        self.assertEqual(pair(text), ('light', 'getRange', 'setRange'))
        for bad in (text+text, text.replace('m_range =', 'm_other ='), text.replace('CID_Lamp', 'CID_X'),
                    text.replace('float v', 'int v'), text.replace('::setRange', '::setOther'),
                    text.replace('range, float', 'range, bool')):
            with self.subTest(source=bad), self.assertRaises(ValueError):
                pair(bad)

    def test_one_field_conflict_blocks_whole_receiver(self):
        rows = [dict(number=i, result='float') for i in (1, 2)]
        paths = {receiver.console._SOURCES[receiver.console._CONSTANT]: b'',
                 'Game/Objects/LampTemplate.h': b'class LampTemplate : public BaseTemplate {\n'
                 b'friend struct GameTemplateConsoleAccess;\n/* 4 */ float m_a;\n/* 8 */ float m_b;\n};\n'}
        methods = {i: 'm_returnValue = reinterpret_cast<LampTemplate*>(getActiveTemplate(CID_LampTemplate))->m_'+f+';'
                   for i, f in ((1, 'a'), (2, 'b'))}
        with (patch.object(layout.dispatch, 'generate', return_value=('', methods, {1, 2})),
              patch.object(layout, '_factory', return_value=12) as size,
              patch.object(layout, '_bridge', side_effect=lambda *v: ('lamp', 'get'+v[-1], 'set'+v[-1]))):
            owner = dict(anchor=receiver.console._CONSTANT)
            found, = layout.layouts(None, owner, paths, rows)
            self.assertEqual([x['offset'] for x in found['bindings']], [4, 8])
            size.return_value = 8
            self.assertFalse(list(layout.layouts(None, owner, paths, rows)))
            size.return_value = 12
            rows[1]['result'] = 'bool'
            self.assertFalse(list(layout.layouts(None, owner, paths, rows)))


class Admission(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        target = root/'program'
        target.write_bytes(b'fixture')
        view = SimpleNamespace(root=root, pool_unit='3:1', original=lambda name: target,
                               data=dict(reference=dict(commit='fixture')))
        item = dict(unit='3:1', symbol='3:2', prototype='a::Module::init()', size=6, address=100)
        table = {'3:2': item}
        marked, slots, rejected = auto_slots.map_slots('namespace a { bool Module::init() { return true; } }\n',
                                                       {'3:2': item['prototype']})
        self.assertFalse(rejected)
        spec = dict(kit='kit', compiler='c++', options=[], includes=['src'])
        profile = dict(program=auto_plan.PROGRAM, program_sha256=file_hash(target), spec=spec,
                       judge_sha256=build.judge_hash(), kit='kit', language='c++', identity={})
        self.path = 'src/Lamp.cpp'
        unit = dict(kind='source', name='Lamp.cpp', source=self.path, option_set='candidate', bodies=slots)
        desc = dict(version=1, defaults={}, option_sets=dict(candidate=spec), units={'3:1': unit})
        subset = dict(reference=receiver.console._SOURCES[receiver.console._CONSTANT])
        parent = dict(parent='base', description=desc, profile=profile, pilot=[], remainder=[item], console_family='3:1',
                      console_subset=subset, units={'3:1': self.path}, files={})
        self.before = auto_owners.Owner(view, dict(snapshot='old', files={}, finished={}), parent, '3:1',
                                        table, {'3:2': dict(state='different', facts=['unit'])})
        self.folder = receiver._folder(self.before)
        name = 'LampTemplate'
        candidate = receiver._view(self.before, self.folder, name)
        self.root = auto_plan.folder(candidate)
        receiver_info = dict(name=name, parent=self.before.checkpoint, required=['3:3', '3:4'])
        files = {self.path: marked.encode()}
        self.plan = dict(parent, receiver=receiver_info, files=auto_owners.hashes(files))
        atomic_json(self.root/'plan.json', self.plan)
        atomic_bytes(self.root/'baseline'/self.path, files[self.path])
        facts = ['unit', 'binding 3:3', 'checks function 3:3', 'binding 3:4', 'checks function 3:4']
        deps = build.dependency_hashes(self.root/'baseline', ['/checkout/'+self.path])
        rows = {'3:2': dict(state='exact', facts=facts, source_sha256=self.plan['files'][self.path],
                            dependencies=deps, object_sha256='1'*64)}
        base = dict(plan=digest(self.plan), results=rows)
        atomic_json(self.root/'baseline.json', base)
        results, state = auto.initialize(candidate, self.plan)
        with patch.object(auto_plan, 'measure', return_value=results):
            auto.checkpoint(candidate, self.plan, None, state, results)
        self.candidate = auto_owners.Owner(candidate, state, self.plan, '3:1', table, results)
        self.note = dict(parent=self.before.checkpoint, complete=True, trials={
            name: dict(status='eligible', hooks=2, checkpoint=self.candidate.checkpoint)})
        receiver._save(self.folder/'trials.json', self.note)

    def test_selection_rechecks_isolated_owner_and_proposes_ordinary_production_mapping(self):
        current = receiver.prefer(self.before)
        self.assertEqual(current.checkpoint, self.candidate.checkpoint)
        current.verify()
        changes, desc, _ = current.proposal({}, dict(version=1, defaults={}, option_sets={}, units={}),
                                            self.plan['profile'], self.plan['units'])
        self.assertEqual(changes.keys(), {self.path})
        self.assertEqual(desc['units']['3:1']['bodies'], {'3:2': 'slot_3_2'})
        self.assertFalse((current.view.root/self.path).exists())
        self.assertEqual(self.before.state['snapshot'], 'old')

    def test_pending_publication_uses_exact_recorded_variant(self):
        for expected in (self.before, self.candidate):
            proof = dict(owners={'3:1': expected.checkpoint})
            self.assertEqual(receiver.prefer(self.before, proof).checkpoint, expected.checkpoint)
        self.assertIs(receiver.prefer(self.before, dict(owners={})), self.before)

    def test_header_drift_and_lost_facts_rejected(self):
        candidate = deepcopy(self.candidate)
        candidate.rows['3:2']['facts'].remove('checks function 3:4')
        self.assertFalse(receiver._admissible(self.before, candidate))
        candidate.rows['3:2']['facts'].remove('unit')
        with self.assertRaisesRegex(ReconError, 'lost verified evidence'):
            receiver._admissible(self.before, candidate)
        atomic_bytes(self.root/'current'/self.path, b'changed')
        with self.assertRaisesRegex(ReconError, 'changed automatic worktree'):
            receiver.prefer(self.before)

    def test_complete_rejections_do_not_trigger_more_compilation(self):
        self.note['trials']['LampTemplate']['status'] = 'blocked'
        receiver._save(self.folder/'trials.json', self.note)
        with (patch.object(receiver, '_candidate', return_value=self.before),
              patch.object(receiver.auto_header_pool, '_pins') as pins):
            self.assertEqual(receiver.advance(self.before.view), dict(status='idle', measured=1))
            pins.assert_not_called()
        self.assertIs(receiver.prefer(self.before), self.before)
