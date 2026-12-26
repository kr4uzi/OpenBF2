"""Expanding measured owners must keep old source, evidence, reservations and retries."""
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import (auto, auto_discover, auto_efficiency, auto_plan, auto_recompile, auto_reindex,
                   auto_retained, auto_retries, auto_saved, auto_slots, build, comparison)
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest, file_hash


class Reindex(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        binary = root/'program'
        atomic_bytes(binary, b'program')
        self.cfg = SimpleNamespace(root=root, original=lambda _: binary)
        key, sid, extra, path = '5:2', '5:3', '5:4', 'src/Toy.cpp'
        self.key, self.sid, self.extra, self.path = key, sid, extra, path
        self.view = auto_discover.owner_view(self.cfg, key)
        self.folder = auto_plan.folder(self.view)
        self.child = self.folder.with_name(key+auto_reindex.SUFFIX)
        self.item = dict(unit=key, symbol=sid, prototype='Toy::f()', size=17)
        more = dict(unit=key, symbol=extra, prototype='Toy::g(int)', size=21)
        spec = dict(kit='gcc336-i386', compiler='g++-3.3', options=['-O2', '-DDEDICATED=1'], includes=['src'])
        profile = dict(program=auto_plan.PROGRAM, program_sha256=file_hash(binary), judge_sha256=build.judge_hash(),
                       spec=spec, fingerprint='1'*64, identity={}, kit=spec['kit'], language='c++')
        text = 'int Toy::f() { return 1; }\nint Toy::g(int n) { return n; }\n'
        original, slots, _ = auto_slots.map_slots(text, {sid: self.item['prototype']})
        entry = dict(kind='source', name='Toy.cpp', source=path, option_set='candidate', bodies=slots)
        desc = dict(version=1, defaults={}, option_sets=dict(candidate=spec), units={key: entry})
        self.baseline = {path: original.encode()}
        self.plan = dict(version=3, description=desc, profile=profile, units={key: path}, parent='parent',
                         pilot=[], remainder=[self.item], excluded={extra: 'spelling'}, reference='ref',
                         files={path: sha256(original.encode()).hexdigest()})
        revised = deepcopy(self.plan)
        revised.update(remainder=[self.item, more], reference_spelling=[extra])
        added, markers, _ = auto_slots.map_slots(text, {sid: self.item['prototype'], extra: more['prototype']})
        revised['description']['units'][key]['bodies'] = markers
        self.offer = revised, {path: added.encode()}
        self.current = original.replace('return 1', 'return 2').encode()
        for name, data in [('baseline', original.encode()), ('current', self.current)]:
            atomic_bytes(self.folder/name/path, data)
        atomic_json(self.folder/'plan.json', self.plan)
        atomic_json(self.folder/'current/targets'/auto_plan.PROGRAM/'build.json', desc)
        base = dict(plan=digest(self.plan), results={sid: self.row(original.encode())})
        row = self.row(self.current)
        active = dict(plan=digest(self.plan), results={sid: row})
        atomic_json(self.folder/'baseline.json', base)
        atomic_json(self.folder/'checks'/(digest(active)+'.json'), active)
        inputs = {path: row['source_sha256']}
        identity = dict(program=profile['program'], program_sha256=profile['program_sha256'], source=path,
                        unit=key, symbol=sid, description=digest(desc), profile=profile['fingerprint'],
                        judge=profile['judge_sha256'])
        context = digest([identity, inputs, row])
        sample = root/'state/comparisons'/context
        atomic_json(sample/'baseline.json', dict(identity=identity, profile=dict(profile, unit_name='Toy.cpp'),
                                                 inputs=inputs, baseline=row))
        body = b'{ return 3; }'
        saved = sha256(body).hexdigest()
        report = dict(self.row(self.current.replace(b'return 2', b'return 3')), percentage=86,
                      diagnostics='Original 17 bytes, candidate 17 bytes.')
        atomic_json(sample/saved/'comparison.json', report)
        atomic_bytes(sample/saved/'body', body)
        best = dict(context=context, candidate=saved, report=digest(report), state='different', percentage=86)
        self.job = dict(symbol=sid, status='parked', strongest=best, retained='worker', baseline_percentage=20,
                        runs=[dict(evidence=[best])], worker_inputs='first')
        state = self.state = dict(files=inputs, baseline=digest(base), snapshot=digest(active), checked=['baseline'],
                                  finished={sid: self.job}, type_trials={'trial': dict(kind='saved')})
        self.retry = auto_retries.prepare(self.plan, state, sid, 'retry')
        state.update(retried={sid: self.retry}, finished={sid: dict(self.job, worker_inputs='second')})
        atomic_json(self.folder/'run.json', state)
        self.q = SimpleNamespace(view=self.view, root=self.folder, plan=self.plan, state=state,
                                 interrupted=False, replay=[])

    def row(self, data):
        sha = sha256(data).hexdigest()
        name = '/checkout/'+self.path
        return dict(state='different', percentage=20, facts=[], object_sha256='7'*64, source_sha256=sha,
                    dependencies={name: dict(path=name, sha256=sha)})

    def measure(self, view, plan, image, folder, items, *, replacements, **kwargs):
        row = self.row(replacements[self.path])
        return {self.sid: row, self.extra: dict(row, state='exact', percentage=100)}

    def trial(self):
        with patch.object(auto_plan, 'measure', side_effect=self.measure) as measure:
            result = auto_reindex._trial(self.q, self.key, self.baseline, self.offer, object(), self.child)
            self.assertEqual(measure.call_count, 2)
        self.assertEqual((result['retained'], result['methods'], result['exact_bytes']), (1, 1, 21))
        plan, inputs = auto_reindex.restore(self.folder, self.key, self.plan, self.baseline, self.offer)
        self.assertEqual(inputs[self.path], (self.child/'baseline'/self.path).read_bytes())
        self.assertEqual(auto.read(self.folder/'run.json'), self.state)
        self.assertEqual((self.folder/'current'/self.path).read_bytes(), self.current)
        state = auto.read(self.child/'run.json')
        for key in ('finished', 'retried', 'checked', 'type_trials'):
            self.assertEqual(state[key], self.state[key])
        view = auto_discover.owner_view(self.cfg, self.key, plan)
        self.assertEqual(auto_plan.folder(view), self.child)
        rows = auto.latest(self.child, auto.read(self.child/'baseline.json'), state)
        return SimpleNamespace(view=view, plan=plan, state=state, rows=rows)

    def test_expansion_keeps_one_debit_per_paid_attempt_and_replays_bodies(self):
        claims = {digest([k, self.sid]): self.sid for k in (digest(self.plan), self.retry['queue'])}
        before = list(auto_efficiency._records(self.cfg, claims))
        q = self.trial()
        after = list(auto_efficiency._records(self.cfg, claims))
        self.assertEqual([r[1:] for r in after], [r[1:] for r in before])
        self.assertEqual(len(after), 2)
        candidates = auto_saved.candidates(q.view, q.plan, q.state, self.item)
        self.assertEqual([r.body for r in candidates], [b'{ return 3; }'])
        self.assertTrue(auto_retained.eligible(q, self.item))
        unit = SimpleNamespace(config=q.view, plan=q.plan, item=self.item, before=q.rows[self.sid], task=self.item,
                               source=self.path, inputs=q.state['files'], source_root=self.child/'current',
                               record=q.plan['description']['units'][self.key])
        unit.body = lambda body: comparison.Unit.body(unit, body)
        auto_retained.seed(unit, q.state, self.job)
        self.assertEqual(unit.prior_body[1], candidates[0].body)
        q.rows[self.sid]['percentage'] += 1
        self.assertFalse(auto_retained.eligible(q, self.item))
        (self.folder/'pause').touch()
        self.assertTrue(auto.paused(q.view))
        atomic_json(self.folder/'run.json', dict(self.state, changed=True))
        self.assertFalse(auto_saved.candidates(q.view, q.plan, q.state, self.item))
        with self.assertRaisesRegex(ReconError, 'changed prior'):
            list(auto_efficiency._records(self.cfg, claims))

    def test_markers_do_not_invalidate_a_saved_comparison(self):
        q = self.trial()
        q.policy = SimpleNamespace(covered={}, owners=None)
        q.interrupted, q.replay, q.retries = False, [], {}
        saved, = auto_saved.candidates(q.view, q.plan, q.state, self.item)
        self.assertTrue(auto_recompile._inputs(q.plan, q.state, self.item, q.rows[self.sid], saved))
        self.assertEqual(list(auto_recompile._pending(q)), [])
        self.assertTrue(auto_retained.eligible(q, self.item))
        self.assertEqual(auto_saved.candidates(q.view, q.plan, q.state, self.item), [saved])
        before = auto_recompile._before_marking(q)
        self.assertTrue(auto_recompile._already_compared(q, before, self.item, saved))
        saved.report['source_sha256'] = '8'*64
        self.assertFalse(auto_recompile._already_compared(q, before, self.item, saved))
        q.rows[self.sid]['percentage'] += 1
        self.assertEqual(len(list(auto_recompile._pending(q))), 1)
        q.rows[self.sid]['percentage'] -= 1
        q.state['files']['src/More.h'] = '7'*64
        self.assertEqual(len(list(auto_recompile._pending(q))), 1)
        del q.state['files']['src/More.h']
        path = self.child/'current'/self.path
        data = path.read_bytes().replace(b'return n', b'return n+1')
        atomic_bytes(path, data)
        q.state['files'][self.path] = sha256(data).hexdigest()
        q.rows[self.sid] = self.row(data)
        self.assertEqual(len(list(auto_recompile._pending(q))), 1)

    def test_only_a_matching_rejection_can_suppress_changed_inputs(self):
        saved, = auto_saved.candidates(self.view, self.plan, self.state, self.item)
        saved.inputs[self.path] = '8'*64
        key, changed = auto_recompile._inputs(self.plan, self.state, self.item, self.row(self.current), saved)
        self.state['type_trials'][key] = dict(saved.evidence, kind='saved-body', symbol=self.sid,
                                             owners=[self.key], measured='9'*64, changed=changed,
                                             observed={}, status='rejected', state='different', percentage=85)
        atomic_json(self.folder/'run.json', self.state)
        q = self.trial()
        before = auto_recompile._before_marking(q)
        self.assertTrue(auto_recompile._already_compared(q, before, self.item, saved))
        for change in (dict(percentage=95), dict(owners=[]), dict(measured=''), dict(candidate='7'*64),
                       dict(observed={'src/Other.h': '5'*64}), dict(status='accepted')):
            with self.subTest(change=change), patch.dict(before.state['type_trials'][key], change), \
                    patch.dict(q.state['type_trials'][key], change):
                self.assertFalse(auto_recompile._already_compared(q, before, self.item, saved))
        del q.state['type_trials'][key]
        self.assertFalse(auto_recompile._already_compared(q, before, self.item, saved))

    def test_activate_only_a_complete_replay_and_identical_marker_rebuild(self):
        measure = self.measure
        for changes in (dict(object_sha256='9'*64), dict(percentage=17)):
            def regression(*args, **kwargs):
                result = measure(*args, **kwargs)
                result[self.sid].update(changes)
                return result
            with patch.object(self, 'measure', regression), self.assertRaises(ValueError):
                self.trial()
            self.assertFalse(self.child.exists())
        with self.assertRaisesRegex(ValueError, 'lost earlier score'):
            auto_reindex._preserved({self.sid: self.row(self.current)},
                                    {self.sid: dict(self.row(self.current), percentage=15)}, {}, unchanged=False)
        self.state['retried'][self.sid]['queue'] = '8'*64
        atomic_json(self.folder/'run.json', self.state)
        with self.assertRaisesRegex(ReconError, 'inconsistent supervisor retry'):
            self.trial()
        self.assertFalse(self.child.exists())

    def test_no_expansion_for_reserved_partial_paused_or_interrupted_owners(self):
        self.cfg._spelling_offers = {self.key: self.offer}
        policy = SimpleNamespace(profile=self.plan['profile'], scope={self.key: self.path}, mapped={}, partial={})
        def advance():
            return auto_reindex.advance(self.cfg, object(), {self.key: (self.plan, self.baseline)},
                                        {self.key: self.q}, policy, 1)
        for obj, change in [(policy, dict(partial={self.key})), (policy, dict(mapped={self.key})),
                            (policy, dict(owners={self.key})), (policy, dict(scope={})),
                            (self.q, dict(interrupted=True)), (self.q, dict(replay=[self.sid]))]:
            with patch.dict(vars(obj), change):
                self.assertEqual(advance(), {})
        (self.folder/'pause').touch()
        self.assertEqual(advance(), {})
        (self.folder/'pause').unlink()
        with patch.object(auto_plan, 'measure', side_effect=comparison.CompileError('compiler exit 1')) as measure:
            self.assertEqual(advance()[self.key]['status'], 'rejected')
            self.assertEqual(advance(), {})
            self.assertEqual(measure.call_count, 1)
        self.assertFalse(self.child.exists())
