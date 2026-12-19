"""A failed object replay can justify a private helper edit, never a match."""
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer
from recon import (auto, auto_advance, auto_discover, auto_linkage, auto_owners, auto_plan,
                   auto_promote, auto_schedule, auto_slots, build, comparison)
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest, file_hash


def _binary(helper=None, target=1, sibling=2):
    writer = Writer(1 if helper else 2)
    start = 0 if helper else 0x1000
    data = bytes([target, sibling, 4, 5] if helper else [1, 2, 3])
    writer.section('.text', data, address=start, flags=6)
    writer.symbol('Example.cpp', binding=0, kind=4, section=0xfff1)
    for i, method in enumerate(('get', 'other', 'pending')):
        writer.symbol(f'_ZN4demo7Example{len(method)}{method}Ev', start+i, 1, binding=0)
    if helper:
        writer.symbol(helper, 3, 1, binding=0)
    return writer.build()


class HelperReplay(unittest.TestCase):
    key, path = '3:1', 'src/Example.cpp'
    name = '_ZN4demo12_GLOBAL__N_a5limitEi'
    text = '''namespace demo {
namespace {
const int bound = 2;
inline int limit(int value) { if (value > bound) { return bound; } return value; }
}
int Example::get() { return limit(3); }
int Example::other() { return 0; }
int Example::pending() { return 1; }
}
'''

    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        view = SimpleNamespace(root=root, pool_unit=self.key, original=lambda _: root/'image')
        folder = auto_plan.folder(view)
        tree = folder/'current'
        atomic_bytes(root/'image', _binary())
        self.image = ELF.read(root/'image')
        spec = dict(kit='fixture', compiler='fixture', options=[], includes=['src'])
        profile = dict(program=auto_plan.PROGRAM, program_sha256=file_hash(root/'image'),
                       judge_sha256=build.judge_hash(), spec=spec, identity=dict(kit='fixture'),
                       fingerprint='fixture', language='c++')
        prototypes = {'3:2': 'demo::Example::get()', '3:3': 'demo::Example::other()',
                      '3:4': 'demo::Example::pending()'}
        self.source, slots, rejected = auto_slots.map_slots(self.text, prototypes)
        self.assertFalse(rejected)
        items = [dict(symbol=sid, unit=self.key, prototype=prototype) for sid, prototype in prototypes.items()]
        record = dict(bodies=slots, source=self.path, name='Example.cpp', kind='source', option_set='fixture')
        desc = dict(version=1, defaults={}, option_sets=dict(fixture=spec), units={self.key: record})
        plan = dict(profile=profile, description=desc, units={self.key: self.path}, pilot=[], remainder=items)
        atomic_json(tree/auto_owners.MAPPING, desc)
        atomic_bytes(tree/self.path, self.source.encode())
        files = comparison.source_inputs(tree)
        self.target, self.sibling = 1, 2
        self.new_name = '_ZN4demoL5limitEi'
        self.enterContext(patch.object(build, 'kit_identity', return_value=profile['identity']))
        self.enterContext(patch.object(build, 'compile_step', side_effect=self.compiler))
        rows = auto_plan.measure(view, plan, self.image, tree, items, assisted=True)
        cache = root/'cache/comparison'/auto_plan.PROGRAM/'objects/3-1'
        self.obj, = cache.glob('*/unit.o')
        first = dict(object=self.obj, sha256=file_hash(self.obj))
        atomic_bytes(root/'repeat.o', _binary(self.name.replace('_a5', '_b5')))
        second = dict(object=root/'repeat.o', sha256=file_hash(root/'repeat.o'))
        base = dict(plan=digest(plan), results=rows)
        state = dict(baseline=digest(base), snapshot=digest(base), files=files, checked=['baseline'],
                     finished={'3:4': dict(status='parked')})
        atomic_json(folder/'checks'/(digest(base)+'.json'), base)
        for name, value in [('plan', plan), ('baseline', base), ('run', state)]:
            atomic_json(folder/(name+'.json'), value)
        policy = SimpleNamespace(profile=profile, scope=plan['units'], mapped={}, partial={}, owners=None,
                                 covered={}, evidence={}, providers={}, live={}, index=lambda _: None)
        self.q = auto_schedule.Queue(view, plan, state, policy)
        [(_, self.blocked)] = self.eligible()
        self.detail = dict(status='blocked', source=self.path, exact=2, total=3,
                           reason='owner: different partial objects from identical inputs',
                           unstable_objects=[first['sha256'], second['sha256']],
                           unstable_difference=auto_promote._unstable_difference(first, second))
        atomic_json(self.blocked, self.detail)
        self.compare = auto_plan.measure
        self.measure = self.enterContext(patch.object(auto_plan, 'measure', wraps=self.compare))

    def eligible(self):
        q = self.q
        items = {i['symbol']: i for i in q.plan['remainder']}
        owner = auto_owners.Owner(q.view, q.state, q.plan, self.key, items, q.rows)
        return auto_promote._pool(q.view, {self.key: owner}, q.policy.scope, q.policy.live, dict(units={}),
                                  auto_advance.COMPLETION_TRIALS, {})[0]

    def compiler(self, config, kit, command, work):
        """Only the toolchain is simulated. The queue checks use the independent matcher."""
        (work/'unit.d').write_text('unit.o: /checkout/'+self.path+'\n')
        if '-c' in command:
            data = (config.root/self.path).read_text()
            name = self.new_name if 'static inline int limit(' in data else self.name
            atomic_bytes(work/'unit.o', _binary(name, self.target, self.sibling))
        return SimpleNamespace(returncode=0, stdout='')

    def attempt(self, limit=1):
        measured = {self.key: self.q}
        tasks = auto_discover._prerequisites(measured, self.q.policy)
        return auto_discover._repair(measured, tasks, self.image, limit)

    def test_idle_file_is_rechecked_as_a_whole_without_publication(self):
        self.assertFalse(self.q.ready)
        self.assertEqual(self.eligible(), [])
        self.assertEqual(self.attempt(0), [])
        self.measure.assert_not_called()
        trial, = self.attempt()
        self.assertEqual((trial['kind'], trial['status']), ('local-linkage', 'accepted'))
        self.assertEqual(self.measure.call_count, 2)
        for call in self.measure.call_args_list:
            self.assertEqual(call.args[4], self.q.plan['remainder'])
            self.assertEqual(set(call.kwargs['replacements']), {self.path})
        text = (self.q.root/'current'/self.path).read_text()
        self.assertIn('static inline int limit(int value)', text)
        self.assertIn('static const int bound = 2;', text)
        self.assertEqual(text[text.index('int Example::'):], self.source[self.source.index('int Example::'):])
        self.assertEqual(self.q.rows['3:4']['state'], 'different')
        self.assertEqual(auto.read(self.blocked), self.detail)
        self.assertFalse((self.q.view.root/self.path).exists())
        [(owner, fresh)] = self.eligible()
        self.assertNotEqual(fresh, self.blocked)
        self.assertEqual(owner.exact, 2)
        owner.verify()
        self.assertEqual(self.attempt(), [])

    def test_rejected_when_a_verified_sibling_loses_a_fact_and_not_tried_again(self):
        self.sibling = 9
        trial, = self.attempt()
        self.assertEqual(trial['status'], 'rejected')
        self.assertIn('lost verified evidence', trial['reason'])
        self.assertEqual(self.attempt(), [])
        self.assertEqual(self.measure.call_count, 1)
        self.assertEqual((self.q.root/'current'/self.path).read_text(), self.source)
        self.assertEqual(self.eligible(), [])

    def test_loss_of_the_target_blocks_the_rewrite(self):
        self.target = 9
        trial, = self.attempt()
        self.assertEqual(trial['status'], 'rejected')
        self.assertEqual(trial['reason'], 'target remains unresolved')
        self.assertEqual(self.eligible(), [])

    def test_revalidates_inputs_after_scheduling(self):
        measured = {self.key: self.q}
        tasks = auto_discover._prerequisites(measured, self.q.policy)
        self.assertIn('linkage', tasks[0]['blockers'])
        atomic_json(self.blocked, dict(self.detail, status='deferred'))
        self.assertEqual(auto_discover._repair(measured, tasks, self.image, 1), [])
        self.measure.assert_not_called()

    def test_changed_object_must_actually_lose_the_anonymous_helpers(self):
        self.new_name = self.name.replace('_a5', '_z5')
        trial, = self.attempt()
        self.assertEqual(trial['status'], 'rejected')
        self.assertIn('anonymous helpers', trial['reason'])
        self.assertNotIn('pending_type', self.q.state)
        self.assertEqual(self.q.state['snapshot'], self.q.state['baseline'])

    def test_no_proposal_for_stale_or_contradictory_evidence(self):
        for update in (dict(exact=1), dict(reason='no complete, regression-free owner'),
                       dict(unstable_objects=[self.detail['unstable_objects'][0]]*2),
                       dict(unstable_difference=dict(self.detail['unstable_difference'], text_changed=True))):
            with self.subTest(update=update):
                atomic_json(self.blocked, dict(self.detail, **update))
                self.assertEqual(self.attempt(), [])
        atomic_json(self.blocked, self.detail)
        self.q.policy.partial[self.key] = {}
        self.assertEqual(self.attempt(), [])
        self.q.policy.partial.clear()
        self.q.policy.live[self.path] = 'installed'
        self.assertEqual(self.attempt(), [])
        self.q.policy.live.clear()
        self.q.state['active'] = {}
        self.assertEqual(self.attempt(), [])
        self.q.state.pop('active')
        self.assertIsNotNone(auto_linkage.candidate(self.q))
        original = self.image
        self.image = SimpleNamespace(data=b'changed original')
        self.assertEqual(self.attempt(), [])
        self.image = original
        atomic_bytes(self.obj, b'changed')
        self.assertEqual(self.attempt(), [])
        self.measure.assert_not_called()

    def test_hash_only_rejection_needs_a_matching_object_and_current_key(self):
        del self.detail['unstable_difference']
        atomic_json(self.blocked, self.detail)
        self.assertIsNotNone(auto_linkage.candidate(self.q))
        self.blocked.rename(self.blocked.with_name('0'*64+'.json'))
        self.assertEqual(self.attempt(), [])
        atomic_json(self.blocked, self.detail)
        atomic_json(self.obj.with_name('receipt.json'), {})
        self.assertEqual(self.attempt(), [])
        self.measure.assert_not_called()

    def test_second_comparison_must_reproduce(self):
        def replay(*args, **kwargs):
            rows = self.compare(*args, **kwargs)
            if self.measure.call_count > 1:
                rows['3:4']['percentage'] = 80
            return rows
        self.measure.side_effect = replay
        with self.assertRaisesRegex(ReconError, 'did not reproduce'):
            self.attempt()
        self.assertEqual((self.q.root/'current'/self.path).read_text(), self.source)

    def test_declines_unsupported_scopes_and_unrelated_symbols(self):
        for decl in ('class Local {};', 'extern int other;', 'typedef int Size;', 'namespace { int count; }',
                     'void Other::limit() {}', '/* recon:slot */ int thing;'):
            self.assertIsNone(auto_linkage._rewrite(self.text.replace('const int bound = 2;', decl), [self.name]))
        self.assertIsNone(auto_linkage._rewrite(self.text, [self.name.replace('limit', 'other')]))

    def test_data_and_functions_keep_nested_braces_comments_and_strings(self):
        text = '''// namespace { int untouched; }
namespace /* helpers */ {
const int table[] = {1, 2};
static const char* message = "namespace { }";
int limit(int i) { return table[i]; }
}
'''
        data = auto_linkage._rewrite(text, [self.name])
        self.assertIn(b'// namespace { int untouched; }', data)
        self.assertIn(b'/* helpers */', data)
        self.assertIn(b'static const int table[] = {1, 2};', data)
        self.assertIn(b'static const char* message = "namespace { }";', data)
        self.assertNotIn(b'static static', data)
        self.assertIn(b'static int limit(int i) { return table[i]; }', data)


class HelperDeclarations(unittest.TestCase):
    def test_constant_pointer_with_a_call_initializer(self):
        helper = '_ZN4demo12_GLOBAL__N_x6offsetE'
        source = 'namespace { float* const offset = vars::read("a,b", 0.5f); }'
        data = auto_linkage._rewrite(source, [helper])
        self.assertIn(b'static float* const offset = vars::read("a,b", 0.5f);', data)
        multi = source.replace('0.5f);', '0.5f), *alias;')
        self.assertIsNone(auto_linkage._rewrite(multi, [helper]))

    def test_stream_overloads_are_distinct_and_remain_file_local(self):
        source = '''namespace {
std::ostream& operator<<(std::ostream& out, Settings::Mode v) { return out; }
std::ostream& operator<<(std::ostream& out, Settings::Level v) { return out; }
}'''
        symbols = ['_ZN4demo12_GLOBAL__N_xlsERSoNS_8Settings4ModeE',
                   '_ZN4demo12_GLOBAL__N_xlsERSoNS_8Settings5LevelE']
        data = auto_linkage._rewrite(source, symbols)
        self.assertEqual(data.count(b'static std::ostream& operator<<'), 2)
        self.assertIsNone(auto_linkage._rewrite(source.replace('Level', 'Mode'), symbols))
        # A helper with a name ending in "ls" is not a stream insertion operator.
        self.assertIsNone(auto_linkage._rewrite(source, ['_ZN4demo12_GLOBAL__N_x5toolsEv']))

    def test_function_template_storage_class_goes_only_on_the_primary(self):
        source = '''namespace {
using math::Point;
template <class T> T blend(T a, T b);
template <> float blend<float>(float a, float b) { return a+b; }
template <> Point blend<math::Point>(Point a, Point b) { return combine(a,b); }
}'''
        symbols = ['_ZN12_GLOBAL__N_x5blendIfEET_S1_S1_', '_ZN12_GLOBAL__N_x5blendIN4math5PointEEET_S3_S3_']
        data = auto_linkage._rewrite(source, symbols)
        self.assertIn(b'namespace { using math::Point; }', data)
        self.assertIn(b'template <class T> static T blend(T a, T b);', data)
        self.assertEqual(data.count(b'static '), 1)
        self.assertIn(b'template <> Point blend<math::Point>(Point a, Point b) { return combine(a,b); }', data)
        for invalid in (source.replace(' T blend(', ' T select('),
                        source.replace('blend<math::Point>', 'other<math::Point>'),
                        source.replace('using math::Point;', 'using namespace math;')):
            self.assertIsNone(auto_linkage._rewrite(invalid, symbols))

    def test_matching_name_in_a_parameter_cannot_identify_a_helper(self):
        source = 'namespace { void paint() {} }'
        self.assertIsNone(auto_linkage._rewrite(source, ['_ZN4demo12_GLOBAL__N_x3runEN1x5paintE']))
