"""Private retries of wholly unbound, unedited owner queues."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto, auto_boundary as boundary, auto_discover, auto_fragments, auto_slots, comparison
from recon import auto_owners, auto_plan
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


class Boundary(unittest.TestCase):
    def setUp(self):
        self.config = SimpleNamespace(root=Path(self.enterContext(tempfile.TemporaryDirectory())).resolve())
        self.unit = '3:2'
        self.path = 'src/Demo.cpp'
        self.base = auto_discover.pool(self.config)/'units'/self.unit
        self.retry = self.base.with_name(self.unit+boundary.SUFFIX)
        original = '''#include "Demo.h"
#include "Extra.h"
namespace demo {
int unrelated = 4;
int C::a() const { return 1; }
int C::b() { return 2; }
int C::c() { return 3; }
}
'''
        symbols = {'3:10':'demo::C::a() const', '3:11':'demo::C::b()', '3:12':'demo::C::c()'}
        text, bodies, rejected = auto_slots.map_slots(original, symbols)
        self.assertFalse(rejected)
        data = {self.path:text.encode(), 'src/Demo.h':b'', 'src/Extra.h':b''}
        for folder in ('baseline', 'current'):
            for path, content in data.items():
                atomic_bytes(self.base/folder/path, content)
        desc = dict(version=1, defaults={}, option_sets={}, units={
            self.unit:dict(kind='source', source=self.path, name='Demo.cpp', bodies=bodies)})
        profile = dict(program='bf2-linux-ia32', spec=dict(options=['-DDEDICATED=1']))
        self.plan = dict(version=3, units={self.unit:self.path}, description=desc, profile=profile,
                         remainder=[dict(symbol=sid, unit=self.unit, prototype=p) for sid,p in symbols.items()],
                         pilot=[], excluded={}, files=comparison.source_inputs(self.base/'baseline'))
        self.drafts = {self.unit:(self.plan, data)}
        self.rows = {s:dict(state='unverified', diagnostics=boundary._FAILURE) for s in symbols}
        self.freeze()
        self.owner = SimpleNamespace(certain={(3,10):(3,2), (3,11):(3,2)}, gaps=[])
        self.enterContext(patch.object(boundary, '_ownership', return_value=self.owner))

    def freeze(self, **edits):
        baseline = dict(plan=digest(self.plan), results=self.rows)
        state = dict(baseline=digest(baseline), checked=['baseline'], files=self.plan['files'],
                     finished={}, snapshot=digest(baseline))
        atomic_json(self.base/'plan.json', self.plan)
        atomic_json(self.base/'baseline.json', baseline)
        atomic_json(self.base/'run.json', state | edits)
        atomic_json(self.base/'checks'/(digest(baseline)+'.json'), baseline)

    def enroll(self, limit=1):
        return boundary.enroll(self.config, None, self.drafts, limit)

    def project(self):
        return boundary.retry(self.base, self.unit)

    def test_bounded_projection_keeps_preamble_and_original_queue(self):
        before = {p:p.read_bytes() for p in self.base.rglob('*') if p.is_file()}
        self.assertEqual(self.enroll(0), [])
        self.assertIsNone(self.project())
        self.assertEqual(self.enroll(), [self.unit])
        self.assertEqual(self.enroll(), [])
        plan, changes = self.project()
        boundary.validate(None, plan)
        data = changes[self.path]
        self.assertEqual(plan['files'][self.path], sha256(data).hexdigest())
        self.assertTrue(data.startswith(b'#include "Demo.h"\n#include "Extra.h"\n'))
        self.assertNotIn(b'unrelated', data)
        self.assertNotIn(b'C::c', data)
        self.assertEqual(set(plan['fragments']), {'3:10','3:11'})
        for sid, (start, end) in plan['fragments'].items():
            block = b'\n'.join(data.splitlines()[start-1:end-1])
            self.assertIn(plan['description']['units'][self.unit]['bodies'][sid].encode(), block)
            self.assertEqual(block.count(b'/* recon:'), 1)
        self.assertEqual(before, {p:p.read_bytes() for p in self.base.rglob('*') if p.is_file()})

    def test_owner_view_replays_separate_projection_and_observes_parent_pause(self):
        self.enroll()
        view = auto_discover.owner_view(self.config, self.unit)
        self.assertEqual(auto_plan.folder(view), self.retry)
        plan, changes = view.boundary_retry
        items = {i['symbol']:i for i in plan['remainder']}
        owner = auto_owners.Owner(view, {}, plan, self.unit, items, {})
        cleaned = owner.clean(changes[self.path])
        self.assertIn(b'C::a', cleaned)
        self.assertNotIn(b'C::c', cleaned)
        self.assertFalse(auto.paused(view))
        (self.base/'pause').touch()
        self.assertTrue(auto.paused(view))
        self.assertEqual(auto_discover.owner_view(self.config, self.unit).boundary_retry, (plan, changes))

    def test_replay_survives_compiler_omissions_and_detects_changed_plan(self):
        self.enroll()
        full, values = self.project()
        reduced, inputs = auto_fragments.reduce_methods(full, values, {'3:11'})
        atomic_json(self.retry/auto_fragments.RECEIPT,
                    dict(draft=digest(full), omit=['3:11'], selected=digest(reduced)))
        atomic_json(self.retry/'plan.json', reduced)
        self.assertEqual(self.project(), (reduced, inputs))
        boundary.validate(None, reduced)
        atomic_json(self.retry/'plan.json', full)
        with self.assertRaisesRegex(ReconError, 'projection plan'):
            self.project()

    def test_replay_fails_closed_when_ownership_or_receipt_changes(self):
        self.enroll()
        plan, _ = self.project()
        self.owner.certain.clear()
        with self.assertRaisesRegex(ReconError, 'file boundary'):
            boundary.validate(None, plan)
        receipt = self.retry/boundary.RECEIPT
        atomic_json(receipt, auto.read(receipt) | dict(keep=['3:99']))
        with self.assertRaisesRegex(ReconError, 'selection'):
            self.project()
        receipt.unlink()
        with self.assertRaisesRegex(ReconError, 'orphaned'):
            self.project()

    def test_no_retry_of_live_paused_mapped_or_partly_measured_queue(self):
        for state in ('exact', 'different'):
            self.rows['3:12']['state'] = state
            self.freeze()
            self.assertEqual(self.enroll(), [])
        self.rows['3:12']['state'] = 'unverified'
        for change in (dict(finished={'3:12':{}}), dict(pending='work'), dict(checked=['baseline','a'])):
            self.freeze(**change)
            self.assertEqual(self.enroll(), [])
        self.freeze()
        (self.base/'pause').touch()
        self.assertEqual(self.enroll(), [])
        (self.base/'pause').unlink()
        atomic_bytes(self.config.root/self.path, b'existing')
        self.assertEqual(self.enroll(), [])

    def test_skip_empty_or_unchanged_ownership_forecast(self):
        self.owner.certain[3,12] = (3,2)
        self.assertEqual(self.enroll(), [])
        self.owner.certain.clear()
        self.assertEqual(self.enroll(), [])

    def test_replay_never_imports_edits_to_original_inputs(self):
        self.enroll()
        atomic_bytes(self.base/'current'/self.path, b'edited')
        with self.assertRaisesRegex(ReconError, 'original enrollment'):
            self.project()
