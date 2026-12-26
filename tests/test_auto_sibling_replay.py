"""One controlled accessor family, whole-owner replay and no paid work."""
from copy import deepcopy
from hashlib import sha256
from types import SimpleNamespace
from unittest.mock import patch

from recon import auto, auto_plan, auto_schedule, auto_sibling_replay as sibling, auto_slots, build, comparison
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest
from support import git, RootCase


class SiblingReplay(RootCase):
    def setUp(self):
        super().setUp()
        ref = self.root/'Code/BF2/Panel.cpp'
        ref.parent.mkdir(parents=True)
        reference = '''namespace app {
bool Panel::one() const { return m_enabled; }
bool Panel::two() const { return m_active; }
bool Panel::more() const { return m_visible; }
bool Other::none() const { return m_idle; }
}
'''
        ref.write_text(reference)
        git(self.root, 'add', 'Code')
        git(self.root, 'commit', '-qm', 'reference')
        revision = git(self.root, 'rev-parse', 'HEAD')
        self.image = SimpleNamespace(data=b'original', symtab=[None, None])
        items = []
        for n, (cls, method) in enumerate([('Panel', 'one'), ('Panel', 'two'), ('Panel', 'more'), ('Other', 'none')], 2):
            sym = SimpleNamespace(name='_ZNK3app5'+cls+str(len(method))+method+'Ev',
                                  index=n, table=3, kind=2, value=100*n, size=6)
            self.image.symtab.append(sym)
            items.append(dict(unit='3:1', symbol='3:'+str(n), address=sym.value, size=sym.size,
                              prototype=f'app::{cls}::{method}() const'))
        self.view = SimpleNamespace(root=self.root, data=dict(reference=dict(commit=revision)))
        folder = self.folder = auto_plan.folder(self.view)
        path = self.path = 'src/Panel.cpp'
        self.file = folder/'current'/path
        self.original, slots, errors = auto_slots.map_slots(reference.replace('m_enabled;', 'm_enabled != 0;'),
                                                           {i['symbol']: i['prototype'] for i in items})
        self.assertFalse(errors)
        atomic_bytes(self.file, self.original.encode())
        self.enterContext(patch('recon.build.judge_hash', return_value='judge'))
        self.view.original = lambda _: self.file
        profile = dict(program=auto_plan.PROGRAM, program_sha256=sha256(self.image.data).hexdigest(),
                       judge_sha256='judge')
        self.enterContext(patch('recon.auto_publish.file_hash', return_value=profile['program_sha256']))
        desc = dict(units={'3:1': dict(bodies=slots)})
        plan = dict(profile=profile, description=desc, units={'3:1': path}, revision=revision,
                    reference=sha256(reference.encode()).hexdigest(), pilot=[], remainder=items)
        files = comparison.source_inputs(folder/'current')
        deps = build.dependency_hashes(folder/'current', ['/checkout/'+path])
        rows = {}
        for item in items:
            sid = item['symbol']
            status = 'exact' if sid == '3:2' else 'different'
            rows[sid] = dict(state=status, judge_state=status, percentage=100 if status == 'exact' else 16,
                             facts=['binding '+sid, 'checks function '+sid], dependencies=deps,
                             object_sha256='a'*64, source_sha256=files[path])
        base = dict(plan=digest(plan), results=rows)
        parked = {sid: dict(status='parked', symbol=sid, runs=[]) for sid in rows if sid != '3:2'}
        state = dict(files=files, baseline=digest(base), snapshot=digest(base), checked=['baseline'], finished=parked)
        for name, value in (('plan', plan), ('baseline', base), ('checks/'+digest(base), base), ('run', state),
                            ('current/targets/'+auto_plan.PROGRAM+'/build', desc)):
            atomic_json(folder/(name+'.json'), value)
        policy = SimpleNamespace(profile=profile, owners=None, covered={}, scope=None, evidence={},
                                 graph={}, calls={}, providers={}, index=lambda _: None)
        self.q = auto_schedule.Queue(self.view, plan, state, policy)
        unit = SimpleNamespace(source=path, inputs=files, check_inputs=lambda: None)
        self.enterContext(patch.object(auto, 'Candidate', return_value=unit))
        self.enterContext(patch.object(auto, 'dispatch', side_effect=AssertionError('paid')))
        self.after = deepcopy(rows)
        for sid in ('3:3', '3:4'):
            self.after[sid].update(state='exact', judge_state='exact', percentage=100)
        self.measure = self.enterContext(patch.object(auto_plan, 'measure', return_value=self.after))

    def test_group_replay_changes_only_corresponding_siblings(self):
        result = sibling.replay(self.q, self.image)
        self.assertEqual(result['status'], 'accepted')
        self.assertEqual(result['symbols'], ['3:3', '3:4'])
        self.assertEqual(self.measure.call_count, 2)
        self.assertEqual(self.measure.call_args.args[4], self.q.plan['remainder'])
        self.assertEqual(self.file.read_text(), self.original.replace('m_active;', 'm_active != 0;').replace(
            'm_visible;', 'm_visible != 0;'))
        self.assertEqual(self.q.rows, self.after)

    def test_one_unresolved_rejects_all_and_is_not_repeated(self):
        self.after['3:4']['state'] = 'different'
        self.assertEqual(sibling.replay(self.q, self.image)['status'], 'rejected')
        self.assertIsNone(sibling.replay(self.q, self.image))
        self.assertEqual(self.measure.call_count, 1)
        self.assertEqual(self.file.read_text(), self.original)

    def test_lost_evidence_or_unstable_replay(self):
        self.measure.side_effect = [self.after, self.q.rows]
        with self.assertRaisesRegex(ReconError, 'did not reproduce'):
            sibling.replay(self.q, self.image)
        self.measure.side_effect = None
        self.after['3:2']['state'] = 'different'
        self.assertEqual(sibling.replay(self.q, self.image)['status'], 'rejected')
        self.assertEqual(self.file.read_text(), self.original)

    def test_skip_missing_evidence_changed_inputs_and_pauses(self):
        for change in (dict(facts=[]), dict(judge_state='unverified'), dict(object_sha256='different')):
            with patch.dict(self.q.rows['3:2'], change):
                self.assertIsNone(sibling.replay(self.q, self.image))
        with patch.dict(self.q.plan, reference='0'*64):
            self.assertIsNone(sibling.replay(self.q, self.image))
        with patch.dict(self.q.policy.covered, {'3:3': '3:1', '3:4': '3:1'}):
            self.assertIsNone(sibling.replay(self.q, self.image))
        (self.folder/'pause').touch()
        self.assertIsNone(sibling.replay(self.q, self.image))
        self.measure.assert_not_called()

    def test_conflicting_donor_or_changed_checkpoint(self):
        with patch.dict(self.q.rows['3:3'], state='exact', judge_state='exact'):
            self.assertIsNone(sibling.replay(self.q, self.image))
        self.q.state['foreign'] = True
        with self.assertRaisesRegex(ReconError, 'checkpoint'):
            sibling.replay(self.q, self.image)
        self.measure.assert_not_called()

    def test_argument_must_belong_to_setter(self):
        data = b'void A::set(bool arg) /* recon:x */ { m_x = arg; }'
        self.assertEqual(sibling._result(data, 'x', (('x', 'arg'), 'v')), 'void')
        self.assertIsNone(sibling._result(data, 'x', (('x', 'global'), 'v')))
        self.assertIsNone(sibling._result(b'int A::size() /* recon:x */', 'x', ('x', 'm_@!=0')))

    def test_only_simple_normalization_and_typed_accessors(self):
        for expr in ('m_x = false', 'getX() + 1', '!m_x', 'm_x + m_y', 'm_x++', 'm_x /* ... */', 'm_x[0]'):
            self.assertIsNone(sibling._shape(('{ return '+expr+'; }').encode(), dict(parameters='')))
        self.assertEqual(sibling._shape(b'{ return getEnabled(); }', dict(parameters='')), ('enabled', 'get@()'))
        self.assertEqual(sibling._shape(b'{ m_visible = b ? 1 : 0; }', dict(parameters='bool')),
                         (('visible', 'b'), 'v?1:0'))
        self.assertEqual(sibling._render(('enabled', 'arg'), 'v?1:0'), b'{ m_enabled = arg ? 1 : 0; }')
