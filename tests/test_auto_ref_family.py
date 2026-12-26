"""Family recognition, binding checks, and coordinated provider selection."""
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer
from recon import auto_plan, auto_ref_family as family, auto_weak, auto_promote, auto_weak_inline, build
from recon.util import digest
import test_auto_inline_retry
import test_auto_reconcile
import test_auto_startup as events


_HEADER = '''namespace dice {
namespace hfe {
class Example {
public:
    virtual int getRef();
    virtual int release();
    virtual void addRef();
    virtual void* queryInterface(unsigned int) const;
    virtual void* queryImplementation(unsigned int);
    int m_count;
};
}
}
'''
_TEXT = '''#include "Example.h"
namespace dice {
namespace hfe {
int Example::getRef() { return m_count; }
int Example::release() { const int saved = --m_count; if (!saved) delete this; return saved; }
void Example::addRef() { ++m_count; }
void* Example::queryInterface(unsigned int iid) const { return iid == IID_Base ? const_cast<Example*>(this) : 0; }
void* Example::queryImplementation(unsigned int cid) { return cid == CID_Example ? this : 0; }
}
}
'''


def binary(*, linked, duplicate=False):
    writer = Writer(2 if linked else 1)
    addr = 0x1000 if linked else 0
    writer.section('.text', bytes(64), address=addr, flags=6)
    for i, method in enumerate(['6getRefEv', '7releaseEv', '6addRefEv', '14queryInterfaceEj',
                                '19queryImplementationEj']):
        name = '_ZN'+('K' if i == 3 else '')+'4dice3hfe7Example'+method
        writer.symbol(name, addr+4*i, 4, binding=2 if linked else 1)
        if duplicate and not i:
            writer.symbol(name, addr+24, 4, binding=2)
    return ELF(writer.build())


class Families(unittest.TestCase):
    def setUp(self):
        self.image = binary(linked=True)
        self.obj = binary(linked=False)
        self.owner = SimpleNamespace(path='src/Example.cpp',
                                     rows={'3:22': dict(facts=['checks function 3:1', 'checks function 3:2'])})
        self.header = 'src/Example.h'
        self.files = {self.header: _HEADER.encode(), self.owner.path: _TEXT.encode()}

    def options(self, reference=_TEXT):
        return list(family._alternatives(self.image, self.obj, self.owner, self.files, self.header,
                                         reference, set()))

    def test_group_matching_contents_before_speculation(self):
        choices = self.options()
        self.assertEqual([(k, ids) for k, ids, _ in choices],
                         [('content', ['3:1', '3:2']), ('queryInterface', ['3:4']),
                          ('queryImplementation', ['3:5']), ('addRef', ['3:3'])])
        cpp = choices[0][2][self.owner.path].decode()
        self.assertEqual(cpp.count('\n'), _TEXT.count('\n'))
        self.assertNotIn('Example::release', cpp)
        self.assertIn('Example::addRef()', cpp)
        self.assertIn(b'virtual int getRef() { return m_count; }', choices[0][2][self.header])
        self.assertIn(b'queryInterface(unsigned int iid) const {', choices[1][2][self.header])

    def test_exclude_aliases_bound_or_mapped_members_and_changed_hints(self):
        image = binary(linked=True, duplicate=True)
        members = family._members(image, self.obj, ['binding 3:4'], {'3:5'})
        self.assertEqual({m[1] for m in members}, {'release', 'queryImplementation'})
        self.owner.rows['3:4'] = {}
        self.owner.rows['3:22']['facts'].append('binding 3:3')
        choices = self.options(_TEXT.replace('CID_Example', 'CID_SomethingElse'))
        self.assertEqual([x[0] for x in choices], ['content'])
        self.files[self.header] += b'// assertion\nint location = __LINE__;\n'
        self.assertFalse(self.options())

    def test_transfer_release_only_from_a_measured_class_with_the_same_delete_pattern(self):
        shape = bytes.fromhex('5589e583ec08895dfc8b55088b5a7c4b85db895a7c751985d274158b02891424ff50748d'
                              'b6000000008dbc270000000089d88b5dfc89ec5dc3')
        known = '{ const int saved = --m_count; if (!saved) delete this; return saved; }'
        split = ('{ const int remaining = m_count - 1; const bool last = m_count == 1; m_count = remaining; '
                 'if (last && this) delete this; return remaining; }')
        library = set()
        name = 'dice::hfe::Example'
        self.assertIsNone(family._specialize(library, name, shape, split, _HEADER, False))
        self.assertIsNone(family._specialize(library, name, shape, known, _HEADER, True))
        self.assertEqual(library, {name})
        self.assertIsNone(family._specialize(library, name, shape, split, _HEADER, False))
        other = _HEADER.replace('Example', 'Other')
        name = 'dice::hfe::Other'
        body = family._specialize(library, name, shape, split, other, False)
        self.assertIn('remaining = --m_count;', body)
        self.assertIsNone(family._specialize(library, name, shape[1:], split, other, False))
        self.assertIsNone(family._specialize(library, name, shape, split, _HEADER, False))
        self.assertIsNone(family._specialize(library, name, shape, split.replace('delete', 'reuse'), other, False))


class RequestedMembers(unittest.TestCase):
    def setUp(self):
        methods = ('one', 'two', 'three', 'four', 'trace', 'check')
        self.wanted = {f'3:{i}': f'_ZN4dice3hfe7Example{len(m)}{m}Ev' for i, m in enumerate(methods, 1)}

        def symbols(linked):
            writer = Writer(2 if linked else 1)
            addr = 0x1000 if linked else 0
            writer.section('.text', bytes(32), address=addr, flags=6)
            for i, name in enumerate(self.wanted.values()):
                writer.symbol(name, addr+4*i, 4, binding=2 if linked else 1)
            return ELF(writer.build())

        self.image, self.obj = symbols(True), symbols(False)
        self.owner = SimpleNamespace(path='src/Example.cpp', rows={'3:22': dict(facts=[])})
        self.header = 'src/Example.h'
        h = _HEADER.replace('    int m_count;', ''.join(f'    virtual int {name}();\n' for name in methods))
        cpp = _TEXT.replace('int Example::getRef() { return m_count; }',
                            ''.join(f'int Example::{name}() {{ return 1; }}\n' for name in methods[:4]) +
                            'int Example::trace() { Debug(1); return 0; }\n'
                            'int Example::check() { BF_ASSERT(x); /* line 9 */ return 0; }')
        self.files = {self.header: h.encode(), self.owner.path: cpp.encode()}
        self.text = cpp

    def options(self):
        return family._alternatives(self.image, self.obj, self.owner, self.files, self.header,
                                    self.text, set(), self.wanted)

    def test_batch_preserves_diagnostics_and_only_moves_requested_members(self):
        del self.wanted['3:3']
        label, members, edits = next(self.options())
        self.assertEqual((label, members), ('providers', ['3:1', '3:2', '3:4']))
        cpp = edits[self.owner.path].decode()
        self.assertIn('Example::three()', cpp)
        for name in ('one', 'two', 'four'):
            self.assertNotIn('Example::'+name, cpp)
            self.assertIn('virtual int '+name+'() { return 1; }', edits[self.header].decode())

        def diagnostics(text):
            return [(i, s) for i, s in enumerate(text.splitlines()) if 'BF_ASSERT' in s or 'Debug(' in s]

        self.assertEqual(diagnostics(cpp), diagnostics(self.text))
        self.files[self.header] += b'int lineno = __LINE__;\n'
        self.assertFalse(list(self.options()))

    def test_bounded_disjoint_classes_and_separate_measured_members(self):
        self.owner.rows['3:22']['facts'] = ['checks function 3:1', 'header_copies function 3:4']
        batches = [members for label, members, _ in self.options() if label == 'providers']
        self.assertEqual(batches, [['3:1', '3:4'], ['3:2', '3:3']])
        providers = {(False, cls): [(f'{cls}{i}', cls) for i in range(19)] for cls in ('A', 'B')}
        options = list(family._provider_groups(providers))
        self.assertLess(len(options), 2*38)
        self.assertEqual(len([v for _, v in options if len(v) == 1]), 38)
        for _, group in options:
            self.assertLessEqual(len(group), family._PROVIDER_LIMIT)
            self.assertEqual(len({name for _, name in group}), 1)

    def queue(self, header):
        fixture = test_auto_inline_retry.GetterReplay()
        self.addCleanup(fixture.doCleanups)
        fixture.header = header
        fixture.prepare(declaring=True)
        q = fixture.q
        q.policy.partial.clear()
        q.policy.live.clear()
        q.policy.weak_members = {fixture.key: self.wanted}
        q.policy.weak_snapshots = {fixture.key: q.state['snapshot']}
        self.files[header] = self.files.pop(self.header)
        self.owner.dependencies = {}
        self.owner.items = {i['symbol']: i for i in q.plan['remainder']}
        self.owner.clean = lambda _: None
        self.enterContext(patch.object(family.auto_issue_replay, 'checked_owner', return_value=(self.owner, self.files)))
        self.enterContext(patch.object(family.auto_type_plan, '_identity'))
        self.enterContext(patch.object(family.auto_data, '_cached', return_value=self.obj))
        self.enterContext(patch.object(family.auto_class_examples, '_pinned', return_value=self.text.encode()))
        return q

    def test_private_declaration_in_another_directory_supports_a_group(self):
        header = 'src/Interfaces/Example.h'
        q = self.queue(header)
        stamp, _, proposal, edits = family._prepare(q, self.image)
        self.assertEqual(proposal['members'], ['3:1', '3:2', '3:3', '3:4'])
        self.assertEqual(set(edits), {self.owner.path, header})
        self.assertIn(b'virtual int one() { return 1; }', edits[header])
        q.state['type_trials'] = {stamp: dict(status='rejected')}
        self.assertNotEqual(family._prepare(q, self.image)[0], stamp)

    def test_case_variant_requires_one_private_compiler_input(self):
        header = 'src/ExAmple.h'
        q = self.queue(header)
        self.assertIn(header, family._prepare(q, self.image)[-1])
        for live in (header, self.header):
            q.policy.live[live] = 'installed'
            self.assertIsNone(family._prepare(q, self.image))
            q.policy.live.clear()
        q.state['files']['src/Other/Example.h'] = 'another'
        self.assertIsNone(family._prepare(q, self.image))
        del q.state['files']['src/Other/Example.h']
        del self.files[header]
        self.assertIsNone(family._prepare(q, self.image))

    def test_ledger_keeps_rejected_group_receipt_and_distinguishes_unattempted_members(self):
        q = self.queue(self.header)
        task = dict(emitter=q.view.pool_unit, emitter_snapshot=q.state['snapshot'],
                    action='check local binding', status='pending')
        q.policy.weak_tasks = [dict(task, symbol='3:1'), dict(task, symbol='3:2'),
                               dict(task, symbol='3:3', emitter_snapshot='stale')]
        self.enterContext(patch.object(family.auto_repair, '_check_edits', return_value=dict(status='rejected')))
        stamp, *_ = family._prepare(q, self.image)
        family.replay(q, self.image)
        one, two, old = q.policy.weak_tasks
        self.assertEqual((one['status'], two['status'], old['status']), ('rejected', 'rejected', 'pending'))
        self.assertEqual(one['attempt'], stamp)
        family._prepare(q, self.image)
        self.assertEqual(one['status'], 'tried')
        self.assertEqual(one['attempt'], stamp)
        self.assertNotIn('attempt', old)

    def test_failed_checks_split_then_isolate_without_repeating_a_trial(self):
        q = self.queue(self.header)
        q.policy.weak_snapshots[q.view.pool_unit] = 'stale'
        check = self.enterContext(patch.object(family.auto_repair, '_check_edits',
                                               side_effect=lambda *args: dict(status='rejected')))
        self.assertIsNone(family.replay(q, self.image))
        check.assert_not_called()
        q.policy.weak_snapshots[q.view.pool_unit] = q.state['snapshot']
        expected = [['3:1', '3:2', '3:3', '3:4'], ['3:1', '3:2'], ['3:3', '3:4'],
                    ['3:1'], ['3:2'], ['3:3'], ['3:4']]
        for i, members in enumerate(expected, 1):
            self.assertEqual(family.replay(q, self.image)['members'], members)
            self.assertEqual(check.call_count, i)
        self.assertIsNone(family.replay(q, self.image))
        self.assertEqual(len(q.state['type_trials']), len(expected))


class EventGetters(unittest.TestCase):
    def setUp(self):
        fixture = test_auto_reconcile.EventReplay()
        self.addCleanup(fixture.doCleanups)
        fixture.prepare()
        owner = fixture.owner
        self.files = fixture.files
        self.image = ELF.read(owner.view.root/'original')
        self.sid = build.record_key(self.image.function(events.GETTER))
        for row in owner.rows.values():
            row['facts'] = []
        policy = SimpleNamespace(partial={}, live={}, weak_members={owner.key: {self.sid: events.GETTER}},
                                 weak_snapshots={owner.key: owner.state['snapshot']})
        self.q = SimpleNamespace(plan=owner.plan, view=owner.view, state=owner.state, rows=owner.rows,
                                 root=auto_plan.folder(owner.view), policy=policy)
        self.enterContext(patch.object(family.auto_issue_replay, 'checked_owner', return_value=(owner, self.files)))
        self.enterContext(patch.object(family.auto_class_examples, '_pinned', return_value=self.files[events.SRC]))

    def test_requested_getter_moves_with_its_linked_id_once(self):
        key, _, proposal, edits = family._prepare(self.q, self.image)
        self.assertEqual(proposal['members'], [self.sid])
        self.assertIn(b'extern const int GETest;', edits[events.HEADER])
        self.assertIn(b'virtual int getType() const { return GETest; }', edits[events.HEADER])
        self.assertNotIn(b'namespace {', edits[events.SRC])
        self.assertIn(b'const int GETest = 15;', edits[events.SRC])
        self.assertNotIn(b'TestEvent::getType', edits[events.SRC])
        self.assertIn(b'TestEvent::TestEvent', edits[events.SRC])
        self.assertIn(b'/* recon:slot_5_41 */ { return true; }', edits[events.SRC])
        self.assertIn(b'namespace {', self.files[events.SRC])
        self.q.state['type_trials'] = {key: dict(status='rejected')}
        self.assertIsNone(family._prepare(self.q, self.image))

    def test_annotations_cannot_hide_a_verified_event_id_or_shift_the_remaining_definitions(self):
        cpp = self.files[events.SRC].replace(b'namespace {\n', b'namespace {\n// GETest is a named ID\n')
        cpp = cpp.replace(b' = 15;\n}', b' = 15;\n\nint helper() { return 7; }\n}')
        h = self.files[events.HEADER].replace(b'class TestEvent', b'\nclass TestEvent')
        h = h.replace(b'public GameEvent', b'public GameEvent // size').replace(b'const;', b'const; // GETest')
        self.files.update({events.SRC: cpp, events.HEADER: h})
        _, _, proposal, edits = family._prepare(self.q, self.image)
        self.assertEqual(proposal['members'], [self.sid])
        self.assertIn(b'namespace {\nint helper()', edits[events.SRC])
        self.assertIn(b'extern const int GETest;', edits[events.HEADER])
        self.assertIn(b'// GETest is a named ID', edits[events.SRC])
        self.assertIn(b'// GETest', edits[events.HEADER])
        for path in edits:
            self.assertEqual(edits[path].count(b'\n'), self.files[path].count(b'\n'))
        self.files[events.SRC] = cpp.replace(b' = 15;', b' = 12;')
        self.assertIsNone(family._prepare(self.q, self.image))

    def test_no_dangling_header_on_unproved_or_stale_linkage(self):
        text = self.files[events.SRC]
        for changed in (text.replace(b' = 15;', b' = 16;'), text + b'int line = __LINE__;\n'):
            with patch.dict(self.files, {events.SRC: changed}):
                self.assertIsNone(family._prepare(self.q, self.image))
        with patch.dict(self.q.policy.live, {events.HEADER: 'installed'}):
            self.assertIsNone(family._prepare(self.q, self.image))
        self.q.policy.weak_snapshots.clear()
        self.assertIsNone(family._prepare(self.q, self.image))

    def test_ordinary_literal_getter_keeps_the_existing_move(self):
        source = self.files[events.SRC].replace(b'return GETest;', b'return 15;')
        with patch.dict(self.files, {events.SRC: source}), \
                patch.object(family.auto_class_examples, '_pinned', return_value=source):
            _, _, proposal, edits = family._prepare(self.q, self.image)
        self.assertEqual(proposal['type'], 'provider '+self.sid)
        self.assertIn(b'virtual int getType() const { return 15; }', edits[events.HEADER])
        self.assertNotIn(b'extern const int', edits[events.HEADER])


class Replay(unittest.TestCase):
    def setUp(self):
        fixture = self.fixture = test_auto_inline_retry.GetterReplay()
        self.addCleanup(fixture.doCleanups)
        fixture.prepare(declaring=True)
        q = fixture.q
        text = (q.root/'current'/fixture.path).read_text()
        moved, h = auto_weak_inline.move(text, fixture.declaration.decode(), '_ZN4demo7Example5getIdEv')
        self.assertEqual(h.encode(), fixture.installed)
        self.edits = {fixture.path: moved.encode(), fixture.header: h.encode()}

    def attempt(self, *members):
        fix = self.fixture
        proposal = dict(kind=family.KIND, type='content', changes={fix.header: fix.installed.decode()},
                        members=list(members) or ['3:5'])
        item = fix.q.plan['remainder'][0]
        with patch.object(family, '_prepare', return_value=(digest(proposal), item, proposal, self.edits)):
            return family.replay(fix.q, fix.image)

    def test_a_sibling_regression_blocks_promotion(self):
        self.fixture.sibling = 9
        result = self.attempt()
        self.assertEqual(result['status'], 'rejected')
        self.assertIn('lost verified evidence', result['reason'])
        self.assertEqual(self.fixture.measure.call_count, 1)

    def test_incomplete_binding_does_not_change_checkpoint(self):
        prior = self.fixture.q.state['snapshot']
        result = self.attempt('3:5', '3:9')
        self.assertEqual(result['reason'], 'reference family lacks matching content and binding')
        self.assertEqual(self.fixture.measure.call_count, 1)
        self.assertEqual(prior, self.fixture.q.state['snapshot'])

    def test_whole_unit_and_second_replay_still_required(self):
        result = self.attempt()
        self.assertEqual(result['status'], 'accepted')
        self.assertEqual(self.fixture.measure.call_count, 2)
        self.assertEqual(result['members'], ['3:5'])


class Providers(unittest.TestCase):
    def setUp(self):
        self.measured = {}
        self.ready = []
        for key in ('unrelated', 'first', 'second', 'third'):
            self.measured[key] = 'object-'+key
            candidate = SimpleNamespace(key=key, exact=1, rows={'x': dict(object_sha256=self.measured[key])},
                                        plan={}, state={}, dependencies={})
            self.ready.append((candidate, key+'.json'))
        self.required = {'w1': {'first'}, 'w2': {'second', 'third'}}
        self.cfg = SimpleNamespace(weak_groups=[(800, 'src/Consumer.cpp', self.required, self.measured)])

    def test_groups_complete_measured_set_in_production_selection(self):
        with patch.object(auto_promote.auto_coverage, 'providers', return_value={}), \
                patch.object(auto_promote, '_pool', return_value=(self.ready, {}, {})):
            selected, _ = auto_promote._select(self.cfg, {}, {}, {}, dict(units={}), 2, None, 1, None)
        self.assertEqual([o.key for o, _ in selected], ['first', 'second'])
        self.assertEqual(auto_weak.together(self.cfg, self.ready, 1), self.ready)
        self.measured['first'] = 'other object'
        self.assertEqual(auto_weak.together(self.cfg, self.ready, 2), self.ready)

    def test_one_supplier_over_multiple_files_and_scheduling_limits(self):
        self.required['w2'].add('first')
        result = auto_weak.together(self.cfg, self.ready, 2)
        self.assertEqual([o.key for o, _ in result[:2]], ['first', 'unrelated'])
        self.required['w2'] = {'second'}
        self.required['w3'] = {'third'}
        self.assertEqual(auto_weak.together(self.cfg, self.ready, 2), self.ready)

    def test_skip_conflicting_header_and_try_another_provider(self):
        for i in [1, 2]:
            self.ready[i][0].dependencies['h'] = dict(path='/checkout/src/Shared.h', sha256=str(i))
        ranked = auto_weak.together(self.cfg, self.ready, 2)
        self.assertEqual([o.key for o, _ in ranked[:2]], ['first', 'third'])
        self.required['w2'] = {'second'}
        self.assertEqual(auto_weak.together(self.cfg, self.ready, 2), self.ready)
