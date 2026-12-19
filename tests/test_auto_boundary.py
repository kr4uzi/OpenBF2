"""Private retries of unbound or compiler-blocked, unedited owner queues."""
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

    def blocked(self, diagnostic, **headers):
        self.config.root = self.config.root/'failed'
        self.base = auto_discover.pool(self.config)/'units'/self.unit
        self.retry = self.base.with_name(self.unit+boundary.SUFFIX)
        files = self.drafts[self.unit][1]
        files.update({'src/'+name:data for name, data in headers.items()})
        for path, content in files.items():
            atomic_bytes(self.base/'baseline'/path, content)
        self.plan['files'] = comparison.source_inputs(self.base/'baseline')
        atomic_json(self.base/'plan.json', self.plan)
        record = dict(plan=digest(self.plan), status='blocked',
                      reason='queue build failed '+self.unit+' compiler exit 1\n'+diagnostic)
        atomic_json(self.base/'blocked.json', record)
        return record

    def test_isolate_other_methods_after_whole_file_compiler_error(self):
        self.owner.certain[3,12] = (3,2)
        files = self.drafts[self.unit][1]
        files[self.path] = files[self.path].replace(b'return 2;', b'\n    return missing;\n')
        failure = self.blocked('/checkout/src/Demo.cpp:7:12: error: missing was not declared')
        before = {p:p.read_bytes() for p in self.base.rglob('*') if p.is_file()}
        self.assertEqual(self.enroll(), [self.unit])
        self.assertEqual(self.enroll(), [])
        view = auto_discover.owner_view(self.config, self.unit)
        self.assertEqual(auto_plan.folder(view), self.retry)
        plan, changes = view.boundary_retry
        boundary.validate(None, plan)
        self.assertEqual(plan['boundary_retry']['failure'], digest(failure))
        self.assertEqual(set(plan['fragments']), {'3:10', '3:12'})
        self.assertNotIn(b'C::b', changes[self.path])
        self.assertNotIn(b'missing', changes[self.path])
        self.assertIn(b'#include "Extra.h"', changes[self.path])
        self.assertEqual(before, {p:p.read_bytes() for p in self.base.rglob('*') if p.is_file()})
        atomic_json(self.base/'blocked.json', failure | dict(reason=failure['reason']+' changed'))
        with self.assertRaisesRegex(ReconError, 'selection'):
            self.project()

    def test_drop_diagnosed_header_only_outside_sibling_dependencies(self):
        self.owner.certain[3,12] = (3,2)
        diagnostic = '/checkout/src/Shared.h:1: error: unknown type'
        headers = {'Extra.h':b'#include "Shared.h"\n', 'Shared.h':b'Unknown x;\n'}
        self.blocked(diagnostic, **headers)
        self.assertEqual(self.enroll(), [self.unit])
        plan, changes = self.project()
        boundary.validate(None, plan)
        self.assertEqual(len(plan['remainder']), 3)
        self.assertNotIn(b'Extra.h', changes[self.path])
        self.assertEqual(plan['fragments']['3:10'][0], 2)
        atomic_bytes(self.base/'baseline/src/Shared.h', b'changed')
        with self.assertRaises(ReconError):
            self.project()
        self.blocked(diagnostic, **headers, **{'Demo.h':b'#include "Shared.h"\n'})
        self.assertEqual(self.enroll(), [])

    def test_limit_prefers_smaller_retained_closure_and_never_requeues_failed_projection(self):
        del self.owner.certain[3,11]
        self.blocked('/checkout/src/Shared.h:1: error: unknown type',
                     **{'Extra.h':b'#include "Shared.h"\n', 'Shared.h':b'Unknown x;\n'})
        # This second owner has fewer inputs initially, but needs both headers.
        key, path = '3:1', 'src/Other.cpp'
        text, bodies, _ = auto_slots.map_slots(
            '#include "Other.h"\n#include "More.h"\nUnknown x;\nint D::a() { return 1; }\n',
            {'3:20':'D::a()'})
        values = {path:text.encode(), 'src/Other.h':b'', 'src/More.h':b''}
        entry = dict(kind='source', source=path, name='Other.cpp', bodies=bodies)
        plan = dict(self.plan, units={key:path}, files={k:sha256(v).hexdigest() for k,v in values.items()},
                    description=dict(self.plan['description'], units={key:entry}),
                    remainder=[dict(symbol='3:20', unit=key, prototype='D::a()')])
        self.owner.certain[3,20] = (3,1)
        self.drafts[key] = plan, values
        error = comparison.CompileError('queue build failed 3:1 compiler exit 1\n'
                                        '/checkout/src/Other.cpp:3: error: unknown type')
        with patch.object(auto_plan, 'measure', side_effect=error):
            auto_discover.prepare(auto_discover.owner_view(self.config, key), plan, values, None)
        self.assertEqual(self.enroll(1), [self.unit])
        view = auto_discover.owner_view(self.config, self.unit)
        draft, changes = view.boundary_retry
        inputs = self.drafts[self.unit][1] | changes
        with patch.object(auto_fragments, 'Ownership', return_value=self.owner), \
                patch.object(auto_plan, 'measure', side_effect=comparison.CompileError('still blocked')):
            result = auto_discover.prepare(view, draft, inputs, None)
        self.assertEqual(result['status'], 'blocked')
        self.assertEqual(self.project(), (draft, changes))
        self.assertEqual(self.enroll(1), [key])
        self.assertEqual(self.enroll(1), [])

    def test_skip_unrelated_stale_or_already_measured_failures(self):
        failure = self.blocked('/checkout/src/Demo.cpp:5: error: unknown type')
        reason = failure['reason']
        for change in (dict(plan='stale'), dict(status='other'),
                       dict(reason=reason.replace('3:2', '3:9')),
                       dict(reason=reason.replace('error:', 'warning:')),
                       dict(reason=reason.replace('Demo.cpp:5', 'Other.cpp:5')),
                       dict(reason=reason.replace('Demo.cpp:5', 'Demo.cpp:3')),
                       dict(reason=reason.replace('Demo.cpp:5', 'Demo.cpp:500')),
                       dict(reason=reason.replace('Demo.cpp:5', 'Demo.h:1'))):
            with self.subTest(change=change):
                atomic_json(self.base/'blocked.json', failure | change)
                self.assertEqual(self.enroll(), [])
        atomic_json(self.base/'blocked.json', failure)
        self.freeze()
        self.assertEqual(self.enroll(), [])
        self.assertFalse(self.retry.exists())

    def test_skip_when_every_owned_method_is_diagnosed(self):
        self.blocked('/checkout/src/Demo.cpp:5: error: bad declaration\n'
                     '/checkout/src/Demo.cpp:6: error: bad declaration')
        self.assertEqual(self.enroll(), [])
        self.assertFalse(self.retry.exists())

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
