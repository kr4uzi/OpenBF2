"""Only locate a candidate with a current compiler receipt and verified source identity."""
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match.unit import run_unit
from match_fixtures import Writer
from recon import assessment, auto_data, auto_partial, auto_ref_family as family, auto_weak_tasks as tasks
from recon.config import ReconError
import test_auto_ref_family as families
import test_auto_weak_tasks as fixtures


class LocalRoute(unittest.TestCase):
    def setUp(self):
        self.key = '3:8'
        path = self.path = 'src/Template.cpp'
        self.policy = SimpleNamespace(scope={self.key: path}, owners=None, mapped={}, partial={})
        self.owner = SimpleNamespace(key=self.key, plan=dict(units=self.policy.scope),
                                     state=dict(snapshot='one'), rows={'3:6': dict(facts=[])},
                                     view=SimpleNamespace(root=None))
        self.known = self.enterContext(patch.object(auto_data, '_cached', return_value=fixtures.binary(False)))

    def route(self, image=None, offered=None):
        p = self.policy
        p.weak_members, p.weak_snapshots, p.weak_tasks, p.weak_yields = {}, {}, [], {}
        tasks.route(p, image or fixtures.binary(), {self.path: self.owner}, [self.owner],
                    {'3:4': {self.path}}, {self.path: 11}, offered or {}, {})
        return p.weak_tasks[0]

    def test_strong_copy_attached_to_existing_consumer_is_a_lead_only(self):
        task = self.route()
        self.assertEqual(task['action'], 'check local binding')
        self.assertEqual(task['original_emitter'], '3:1')
        self.assertEqual(task['origin'], 'measured consumer')
        self.assertEqual(task['emitter_snapshot'], 'one')
        self.assertEqual(task['status'], 'pending')
        self.assertEqual(task['measured'], [])
        self.assertEqual(self.policy.weak_members, {self.key: {'3:4': fixtures.NAME}})
        q = SimpleNamespace(view=SimpleNamespace(pool_unit=self.key), policy=self.policy, state=self.owner.state)
        self.assertEqual(tasks.current(q), [task])
        self.owner.state['snapshot'] = 'another'
        self.assertFalse(tasks.current(q))

    def test_prefer_measured_provider_and_never_redirect_ambiguous_evidence(self):
        self.assertEqual(self.route(offered={'3:4': {'3:9'}})['action'], 'check measured provider')
        for image in (fixtures.binary(duplicate=True), fixtures.binary(alias=True)):
            self.assertEqual(self.route(image)['action'], 'locate provider')
        self.policy.partial[self.key] = {}
        self.assertEqual(self.route()['action'], 'locate provider')
        self.known.assert_not_called()

    def test_stale_object_slotted_or_weak_copy_is_ineligible(self):
        self.known.side_effect = ReconError('expired')
        self.assertEqual(self.route()['action'], 'locate provider')
        self.known.side_effect = None
        self.known.return_value = fixtures.binary()
        self.assertEqual(self.route()['action'], 'locate provider')
        self.known.return_value = fixtures.binary(False)
        self.owner.rows['3:4'] = dict(facts=[])
        self.assertEqual(self.route()['action'], 'locate provider')
        self.assertFalse(self.policy.weak_members)

    def test_registered_emitter_fallback_needs_content_and_a_current_object(self):
        self.policy.scope = {**self.policy.scope, '3:1': 'src/Example.cpp'}
        facts = self.owner.rows['3:6']['facts']
        self.assertEqual(self.route()['action'], 'emitter unavailable')
        facts.append('checks function 3:4')
        self.policy.weak_drafts = {'3:1': 'src/Example.cpp'}
        self.assertEqual(self.route()['action'], 'admit emitter')
        self.policy.weak_drafts.clear()
        self.assertEqual(self.route(offered={'3:4': {'3:9'}})['action'], 'check measured provider')
        self.known.assert_not_called()
        self.assertEqual(self.route()['action'], 'check local binding')
        self.known.side_effect = ReconError('expired')
        self.assertEqual(self.route()['action'], 'emitter unavailable')
        self.assertFalse(self.policy.weak_members)

    def test_registered_emitter_does_not_redirect_bound_or_ambiguous_copies(self):
        self.policy.scope = {**self.policy.scope, '3:1': 'src/Example.cpp'}
        row = self.owner.rows['3:6']
        for extra in ('binding 3:4', 'checks function 3:4', 'header_copies function 3:4'):
            with self.subTest(extra=extra):
                row['facts'] = ['checks function 3:4', extra]
                self.assertEqual(self.route()['action'], 'emitter unavailable')
        row['facts'] = ['checks function 3:4']
        self.policy.owners = {self.key}
        self.assertEqual(self.route()['action'], 'emitter unavailable')
        self.policy.owners = None
        self.policy.partial[self.key] = {}
        self.assertEqual(self.route()['action'], 'emitter unavailable')
        self.known.assert_not_called()


class ProviderDefinitions(unittest.TestCase):
    def setUp(self):
        self.image, self.obj = families.binary(linked=True), families.binary(linked=False)
        self.path = 'src/Consumer.cpp'
        self.header = 'src/Consumer.h'
        self.facts = ['checks function 3:1', 'header_copies function 3:2']
        self.owner = SimpleNamespace(path=self.path, rows={'3:22': dict(facts=self.facts)})
        self.files = {self.header: b'// consumer\n', self.path: families._TEXT.encode()}
        self.wanted = {f'3:{i}': name for name, defs in self.obj.functions.items()
                       if (i := defs[0].index) in (1, 2)}

    def options(self, reference=None):
        proposals = family._alternatives(self.image, self.obj, self.owner, self.files, self.header,
                                         reference or self.files[self.path].decode(), set(), self.wanted)
        return [(ids, edits) for label, ids, edits in proposals if label == 'provider functions']

    def test_related_class_group_without_a_private_consumer_header(self):
        from pathlib import Path
        from tempfile import TemporaryDirectory
        from recon import auto_owners, auto_slots

        policy = self.route_providers()
        key, sid = self.owner.key, '3:5'
        root = Path(self.enterContext(TemporaryDirectory())).resolve()
        other = 'src/Example.h'
        del self.files[self.header]
        prototype = 'dice::hfe::Consumer::step()'
        text = families._TEXT + 'namespace dice { namespace hfe { int Consumer::step() { return 1; } } }\n'
        marked, slots, rejected = auto_slots.map_slots(text, {sid: prototype})
        self.assertFalse(rejected)
        self.files[self.path] = marked.encode()
        source = root/'current'/self.path
        source.parent.mkdir(parents=True)
        source.write_bytes(self.files[self.path])
        rows = self.owner.rows
        rows[sid]['dependencies'] = {}
        item = dict(unit=key, symbol=sid, prototype=prototype)
        plan = dict(profile={}, units={key: self.path}, description=dict(units={key: dict(bodies=slots)}))
        state = dict(self.owner.state, files=auto_owners.hashes(self.files))
        view = SimpleNamespace(pool_unit=key, root=root)
        owner = auto_owners.Owner(view, state, plan, key, {sid: item}, rows)
        policy.live = {}
        q = SimpleNamespace(root=root, view=view, plan=plan, state=state, rows=rows, policy=policy)
        self.enterContext(patch.object(family.auto_issue_replay, 'checked_owner', return_value=(owner, self.files)))
        self.enterContext(patch.object(family.auto_type_plan, '_identity'))
        self.enterContext(patch.object(auto_data, '_cached', return_value=self.obj))
        pinned = self.enterContext(patch.object(family.auto_class_examples, '_pinned', return_value=source.read_bytes()))

        stamp, _, proposal, edits = family._prepare(q, self.image)
        self.assertEqual((proposal['type'], proposal['members']), ('provider functions', ['3:6', '3:7']))
        self.assertEqual(set(edits), {self.path, other})
        self.assertIn(b'virtual int getRef() { return m_count; }', edits[other])
        self.assertIn(b'Example::addRef()', edits[self.path])
        self.assertEqual(edits[self.path].count(b'\n'), marked.count('\n'))
        with patch.dict(self.files, {self.header: b'// shared\n'}), \
                patch.dict(state, files=auto_owners.hashes(self.files)), \
                patch.dict(policy.live, {self.header: state['files'][self.header]}):
            self.assertEqual(family._prepare(q, self.image)[-1], edits)
        with patch.dict(state['files'], {self.header: 'a', 'src/Other/Consumer.h': 'b'}):
            self.assertIsNone(family._prepare(q, self.image))
        state['type_trials'] = {stamp: dict(status='rejected')}
        self.assertNotEqual(family._prepare(q, self.image)[0], stamp)
        with patch.dict(policy.live, {other.upper(): 'installed'}):
            self.assertIsNone(family._prepare(q, self.image))
        with patch.dict(policy.weak_snapshots, {key: 'old'}):
            self.assertIsNone(family._prepare(q, self.image))
        pinned.return_value = b''
        self.assertIsNone(family._prepare(q, self.image))
        pinned.return_value = source.read_bytes()
        with patch.dict(rows[sid], facts=['checks function 3:5', 'binding 3:5']):
            self.assertIsNone(family._prepare(q, self.image))

    def route_providers(self):
        program, obj = Writer(2), Writer(1)
        ordinary = '_ZN4dice3hfe8Consumer4stepEv'
        program.section('.text', bytes(20), flags=6, address=0x1000)
        program.symbol('Example.cpp', binding=0, kind=4, section=0xfff1)
        program.symbol('start', 0x1000, 4, binding=0)
        program.symbol('end', 0x100c, 4, binding=0)
        program.symbol('Consumer.cpp', binding=0, kind=4, section=0xfff1)
        program.symbol(ordinary, 0x1010, 4, binding=0)
        obj.section('.text', bytes(12), flags=6)
        obj.symbol('Consumer.cpp', binding=0, kind=4, section=0xfff1)
        obj.symbol(ordinary, 0, 4, binding=0)
        for offset, name in zip((4, 8), self.wanted.values()):
            program.symbol(name, 0x1000+offset, 4, binding=2)
            obj.symbol(name, offset, 4, binding=1)
        self.image, self.obj = ELF(program.build()), ELF(obj.build())
        judge, report, _ = run_unit(self.image, self.obj, 4)
        row = assessment.from_report(self.image, self.obj, self.image.function(ordinary), judge, report)
        self.assertEqual(row['state'], 'exact')
        missing = auto_partial.weak_differences(report)
        self.assertEqual(missing, ['3:6', '3:7'])
        self.owner = SimpleNamespace(key='3:4', path=self.path, plan=dict(units={'3:4': self.path}),
                                     state=dict(snapshot='one'), rows={'3:5': row},
                                     view=SimpleNamespace(root=None))
        policy = SimpleNamespace(scope={'3:1': 'src/Example.cpp', '3:4': self.path}, owners=None,
                                 mapped={}, partial={'3:1': {}}, weak_members={}, weak_snapshots={},
                                 weak_tasks=[], weak_yields={})
        leads = {}
        with patch.object(auto_data, '_cached', return_value=self.obj) as cached:
            tasks.route(policy, self.image, {self.path: self.owner}, [self.owner],
                        {sid: {self.path} for sid in missing}, {self.path: 2}, {}, leads)
        self.assertEqual([t['action'] for t in policy.weak_tasks], ['check local binding']*2)
        cached.assert_called_once()
        self.assertTrue(all(t['original_emitter'] == '3:1' and t['status'] == 'pending'
                            and not t['measured'] for t in policy.weak_tasks))
        self.assertFalse(leads)
        self.wanted = policy.weak_members[self.owner.key]
        self.files['src/Example.h'] = families._HEADER.encode()
        return policy

    def test_unavailable_emitter_routes_two_binding_conflicts_as_one_private_group(self):
        self.route_providers()
        self.assertEqual(self.options()[0][0], ['3:6', '3:7'])

    def test_group_elsewhere_in_private_include_splits_and_preserves_lines(self):
        other = 'src/Elsewhere/Example.h'
        self.files[other] = families._HEADER.encode()
        options = self.options()
        self.assertEqual([ids for ids, _ in options], [['3:1', '3:2'], ['3:1'], ['3:2']])
        _, edits = options[0]
        self.assertEqual(set(edits), {self.path, other})
        self.assertIn(b'virtual int getRef() { return m_count; }', edits[other])
        self.assertEqual(edits[self.path].count(b'\n'), self.files[self.path].count(b'\n'))
        self.assertIn(b'Example::addRef()', edits[self.path])
        self.files[other] += b'BF_ASSERT(x);\n'
        self.assertFalse(self.options())

    def test_file_local_class_leaves_all_lines_and_all_other_definitions_intact(self):
        self.files[self.path] = (families._HEADER + families._TEXT).encode()
        _, edits = self.options()[0]
        self.assertEqual(set(edits), {self.path})
        expected = self.files[self.path].replace(b'int Example::getRef', b'inline int Example::getRef')
        expected = expected.replace(b'int Example::release', b'inline int Example::release')
        self.assertEqual(edits[self.path], expected)
        self.files['src/Example.h'] = families._HEADER.encode()
        self.assertFalse(self.options())

    def test_do_not_guess_overloads_or_move_unverified_bodies(self):
        self.files['src/Example.h'] = families._HEADER.encode()
        self.assertFalse(self.options(families._TEXT.replace('m_count', 'another')))
        self.facts[1] = 'binding 3:2'
        self.assertEqual([ids for ids, _ in self.options()], [['3:1']])
        self.files[self.path] += b'namespace dice { namespace hfe { int Example::getRef(int) { return 1; } } }\n'
        self.assertFalse(self.options())


class ProviderEvidence(unittest.TestCase):
    def setUp(self):
        self.image = families.binary(linked=True)
        self.names = {'3:1': '_ZN4dice3hfe7Example6getRefEv'}
        self.old = ['checks function 3:1', 'unrelated']
        self.new = ['header_copies function 3:1', 'binding 3:1', 'unrelated']
        self.before = {'3:22': dict(state='exact', facts=self.old, dependencies={})}
        self.after = {'3:22': dict(state='exact', facts=self.new, percentage=100)}

    def test_migration_requires_both_remeasured_rows_and_a_recorded_provider_transition(self):
        from recon import auto, auto_migrate
        plan = dict(units={'3:55': 'src/Example.cpp'})
        trial = dict(header_copies=['3:1'], members=['3:1'], owners=['3:55'], status='accepted',
                     kind='reference-family', type='provider functions', symbol='3:22')

        def compare(record, rows):
            state = dict(type_trials={'stamp': record})
            prior = auto_migrate._provider_baseline(self.image, plan, state, self.before, rows)
            auto.preserved(prior, rows, {})

        compare(trial, self.after)
        for change in (dict(owners=['3:99']), dict(status='rejected'), dict(members=['3:2']),
                       dict(type='specialist provider'), dict(header_copies=[])):
            with self.assertRaises(ReconError):
                compare(trial | change, self.after)
        for lost in self.new:
            with self.assertRaises(ReconError):
                compare(trial, {'3:22': dict(self.after['3:22'], facts=[f for f in self.new if f != lost])})

    def test_only_new_proven_binding_changes_category_in_memory(self):
        from copy import deepcopy
        from recon import auto, auto_providers
        saved = deepcopy((self.before, self.after))
        with self.assertRaises(ReconError):
            auto.preserved(self.before, self.after, {})
        comparison = auto_providers.comparison_before(self.image, self.before, self.after, self.names)
        auto.preserved(comparison, self.after, {})
        self.assertEqual((self.before, self.after), saved)
        for change in (dict(state='different'), dict(facts=self.new[:-1])):
            altered = {'3:22': self.after['3:22'] | change}
            with self.assertRaises(ReconError):
                auto.preserved(comparison, altered, {})

    def test_prior_binding_ambiguous_evidence_or_marked_target_is_never_reclassified(self):
        from recon import auto_providers
        def unchanged(image, old, new, key='3:22'):
            before = {key: dict(facts=old)}
            after = {key: dict(facts=new)}
            self.assertIs(auto_providers.comparison_before(image, before, after, self.names), before)
        for image in (families.binary(linked=True, duplicate=True), families.binary(linked=False)):
            unchanged(image, self.old, self.new)
        unchanged(self.image, self.old, self.new, '3:1')
        for old in (self.old[1:], self.old*2, self.old+self.new[:1], self.old+self.new[1:2]):
            unchanged(self.image, old, self.new)
        for new in (self.new[1:], self.new[:1], self.new*2, self.new+self.old):
            unchanged(self.image, self.old, new)

    def test_never_available_to_a_worker_or_other_repair(self):
        from pathlib import Path
        from recon import auto_plan, auto_repair
        item = dict(unit='3:8', symbol='3:22')
        plan = dict(pilot=[], remainder=[item])
        self.enterContext(patch.object(auto_plan, 'folder', return_value=Path('.')))
        self.enterContext(patch.object(auto_plan, 'measure', return_value=self.after))
        state = dict(files={}, finished={})
        for label, kwargs in [('provider functions', {}), ('provider functions', dict(worker={}, providers=self.names)),
                              ('content', dict(providers=self.names))]:
            proposal = dict(kind='reference-family', type=label, members=list(self.names), changes={})
            result = auto_repair._check_edits(None, plan, self.image, state, self.before, 'key', item,
                                              proposal, SimpleNamespace(inputs={}), {}, **kwargs)
            self.assertEqual(result['status'], 'rejected')
            self.assertIn('lost verified evidence', result['reason'])
