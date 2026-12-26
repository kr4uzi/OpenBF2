"""A compiler failure can add a dependency, never evidence for a function."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest

from recon import (auto, auto_dependency_headers, auto_dependency_retry as retry, auto_discover, auto_fragments,
                   auto_plan, auto_slots, comparison, type_inventory)
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


class DependencyRetry(unittest.TestCase):
    def setUp(self):
        self.cfg = SimpleNamespace(root=Path(self.enterContext(tempfile.TemporaryDirectory())).resolve())
        self.unit, self.symbol = '5:2', '5:3'
        self.path, self.code = 'Toy.cpp', 'src/Toy.cpp'
        self.raw = (b'#include "Toy.h"\n#if CLIENT\n#include "Client.h"\n#endif\n'
                    b'#include "Data.h"\n#include "Alpha.h"\n#include "Beta.h"\n#include "Last.h"\n'
                    b'namespace N {\nint Toy::f() { return data->get()+alpha()+beta()+last(); }\n}\n')
        self.files = {self.path: self.raw, 'Toy.h': (b'namespace N {\nclass Data;\n'
                      b'struct Toy { Data* data; int f(); };\n}\n'),
                      'Client.h': b'namespace N { struct Data {}; }\n',
                      'Data.h': b'namespace N { struct Data { int get(); }; }\n',
                      'Alpha.h': b'namespace N { int alpha(); }\n',
                      'Beta.h': b'namespace N { int beta(); }\n',
                      'Last.h': b'namespace N { int last(); }\n'}
        self.targets = {self.symbol: 'N::Toy::f()'}
        marked, slots, _, spans = auto_fragments.extract(self.path, self.raw, self.targets, preserve_lines=True)
        self.values = {self.code: marked.encode(), 'src/Toy.h': self.files['Toy.h']}
        spec = dict(kit='gcc336-i386', compiler='g++-3.3', options=['-O2', '-DDEDICATED=1'], includes=['src'])
        entry = dict(kind='source', name=self.path, source=self.code, option_set='candidate', bodies=slots)
        desc = dict(version=1, defaults={}, option_sets=dict(candidate=spec), units={self.unit: entry})
        self.plan = dict(version=3, units={self.unit: self.code}, fragments=spans, description=desc,
                         files={k: sha256(v).hexdigest() for k, v in self.values.items()},
                         reference=sha256(self.raw).hexdigest(), pilot=[], parent='parent',
                         remainder=[dict(symbol=k, prototype=v) for k, v in self.targets.items()],
                         profile=dict(program=auto_plan.PROGRAM, spec=spec))
        self.base = auto_plan.folder(auto_discover.owner_view(self.cfg, self.unit))
        self.failure = ("/checkout/src/Toy.cpp:10: error: invalid use of undefined\n   type `struct N::Data'\n"
                        "/checkout/src/Toy.h:2: error: forward declaration of `\n   struct N::Data'\n")
        self.save(self.base, self.plan, self.values, self.failure)

    def save(self, folder, plan, values, failure=None):
        atomic_json(folder/'plan.json', plan)
        for path, data in values.items():
            atomic_bytes(folder/'baseline'/path, data)
        if failure is not None:
            prefix = f'queue build failed {self.unit} compiler exit 1\n'
            atomic_json(folder/'blocked.json', dict(status='blocked', plan=digest(plan), reason=prefix+failure))

    def derive(self):
        return retry.retry(self.base, self.unit, self.plan, self.values, self.path,
                           self.files, type_inventory.graph(self.files), {}, {})

    @staticmethod
    def missing(name):
        return f"/checkout/src/Toy.cpp:10: error: `{name}' undeclared (first use this function)\n"

    def test_chained_diagnostics_have_a_bound_and_keep_original_proofs_and_pauses(self):
        previous = self.base
        for i, name in enumerate(('alpha', 'beta', 'last'), 1):
            plan, values, history = self.derive()
            view = auto_discover.owner_view(self.cfg, self.unit, plan)
            folder = auto_plan.folder(view)
            self.assertEqual(folder.name, self.unit+retry.SUFFIXES[i-1])
            self.assertEqual(len(history), i)
            link = history[-1]
            self.assertEqual(link['stage'], i)
            self.assertEqual(link['parent'], previous.name)
            self.assertEqual(link['plan'], digest(auto.read(previous/'plan.json')))
            self.assertEqual(link['failure'], digest(auto.read(previous/'blocked.json')))
            self.assertEqual(plan['fragments'], self.plan['fragments'])
            self.assertEqual(plan['description'], self.plan['description'])
            self.assertEqual(values['src/Toy.h'], self.values['src/Toy.h'])
            self.assertEqual(values[self.code].splitlines()[9], self.values[self.code].splitlines()[9])
            self.assertNotIn('src/Client.h', values)
            self.save(folder, plan, values, self.missing(name))
            self.assertEqual(auto_plan.folder(auto_discover.owner_view(self.cfg, self.unit)), folder)
            (previous/'pause').touch()
            self.assertTrue(auto.paused(view))
            (previous/'pause').unlink()
            self.assertFalse(auto.paused(view))
            previous = folder
        self.assertEqual(self.derive(), (plan, values, history))
        self.assertNotIn('src/Last.h', values)
        self.assertEqual(auto.read(self.base/'plan.json'), self.plan)
        self.assertEqual(comparison.source_inputs(self.base/'baseline'), self.plan['files'])

    def test_same_failure_is_not_reoffered_and_parent_is_reverified(self):
        plan, values, history = self.derive()
        folder = self.base.with_name(self.unit+retry.SUFFIXES[0])
        self.save(folder, plan, values, self.failure)
        self.assertEqual(self.derive(), (plan, values, history))
        catalog = dict(order=[self.unit])
        self.assertEqual(auto_discover._queues(self.cfg, catalog, {self.unit: (plan, values)}, None), ([], {}))
        self.save(self.base, self.plan, self.values, self.failure+'another diagnostic\n')
        with self.assertRaisesRegex(ReconError, 'changed dependency retry'):
            self.derive()

    def test_unrelated_or_ambiguous_evidence_is_ineligible(self):
        for bad in (self.failure.replace('cpp:10:', 'cpp:3:'), self.failure.replace('Toy.h:2:', 'Toy.h:1:'),
                    self.failure.split('/checkout/src/Toy.h')[0], self.failure.replace('N::Data', 'Other::Data'),
                    self.failure.replace('Toy.cpp', 'Other.cpp'), self.missing('ghost')):
            with self.subTest(bad=bad):
                self.save(self.base, self.plan, self.values, bad)
                self.assertIsNone(self.derive())
        self.save(self.base, self.plan, self.values, self.failure)
        self.files['Data.h'] = b'namespace X { class Data {}; }\n'
        self.assertIsNone(self.derive())
        self.files['Data.h'] = self.files['Client.h']
        self.files['Alpha.h'] = self.files['Client.h']
        self.assertIsNone(self.derive())

    def test_pause_history_symlinks_and_changed_baselines(self):
        for path in ('current', 'baseline.json', 'run.json', 'checks'):
            (self.base/path).touch()
            with self.assertRaisesRegex(ReconError, 'changed failed dependency inputs'):
                self.derive()
            (self.base/path).unlink()
        linked = self.base.with_name(self.unit+retry.SUFFIXES[0])
        linked.symlink_to(self.base)
        with self.assertRaisesRegex(ReconError, 'linked compiler dependency'):
            self.derive()
        linked.unlink()
        (self.base/'baseline'/self.code).write_bytes(b'changed')
        with self.assertRaisesRegex(ReconError, 'changed failed dependency inputs'):
            self.derive()

    def test_existing_retry_baseline_and_stage_are_rechecked(self):
        plan, values, _ = self.derive()
        folder = self.base.with_name(self.unit+retry.SUFFIXES[0])
        self.save(folder, plan, values)
        (folder/'baseline'/self.code).write_bytes(b'changed')
        with self.assertRaisesRegex(ReconError, 'changed dependency retry'):
            self.derive()
        for stage in (0, 3, True, '1'):
            with self.subTest(stage=stage), self.assertRaisesRegex(ReconError, 'invalid dependency retry stage'):
                auto_discover.owner_view(self.cfg, self.unit, dict(dependency_retry=dict(stage=stage)))

    def test_descendant_never_hides_a_predecessor_job(self):
        plan, values, _ = self.derive()
        folder = self.base.with_name(self.unit+retry.SUFFIXES[0])
        self.save(folder, plan, values)
        atomic_json(self.base/'run.json', dict(pending=dict(symbol=self.symbol)))
        with self.assertRaisesRegex(ReconError, 'displace prior work'):
            auto_discover.owner_view(self.cfg, self.unit)
        with self.assertRaisesRegex(ReconError, 'displace prior work'):
            auto_discover._queues(self.cfg, dict(order=[self.unit]), {self.unit: (plan, values)}, None)

    def test_incomplete_or_displaced_chain_stops_discovery(self):
        orphan = self.base.with_name(self.unit+retry.SUFFIXES[1])
        orphan.mkdir()
        with self.assertRaisesRegex(ReconError, 'incomplete dependency retry'):
            auto_discover.owner_view(self.cfg, self.unit)
        orphan.rmdir()
        plan, values, _ = self.derive()
        self.save(self.base.with_name(self.unit+retry.SUFFIXES[0]), plan, values)
        (self.base/'blocked.json').unlink()
        with self.assertRaisesRegex(ReconError, 'orphaned dependency retry'):
            self.derive()

    def test_compact_fragment_can_only_move_without_location_expressions(self):
        for token in ('Debug', 'BF_ASSERT', 'assert', 'ASSERT_CUSTOM', '__LINE__', '__FILE__'):
            with self.subTest(token=token), self.assertRaisesRegex(ValueError, 'no room'):
                retry._place(self.plan, {self.code: ('#include "Toy.h"\nvoid f(){ '+token+'; }\n').encode()},
                             self.code, '"Extra.h"')
        plan, code = retry._place(self.plan, {self.code: b'#include "Toy.h"\nvoid f() {}\n'}, self.code, '"Data.h"')
        self.assertEqual(plan['fragments'][self.symbol], [11, 12])
        self.assertEqual(code, b'#include "Toy.h"\n#include "Data.h"\nvoid f() {}\n')

    def test_changed_profile_and_invalid_closure_do_not_offer_work(self):
        self.files['Data.h'] = b'#include "Missing.h"\n'+self.files['Data.h']
        self.assertIsNone(self.derive())
        self.files['Data.h'] = self.files['Client.h']
        self.plan['profile']['spec']['options'].append('-UDEDICATED')
        self.save(self.base, self.plan, self.values, self.failure)
        self.assertIsNone(self.derive())

    def test_external_storage_and_split_sources_keep_their_evidence_requirements(self):
        self.files['Alpha.h'] = b'namespace N { extern Manager *alpha; }\n'
        self.save(self.base, self.plan, self.values, self.missing('alpha'))
        self.assertIsNone(self.derive())
        self.plan['split_source'] = dict(path='Sibling.cpp', sha256=self.plan['reference'])
        self.files['Sibling.cpp'] = self.raw
        self.save(self.base, self.plan, self.values, self.failure)
        self.assertIsNone(self.derive())

    def test_undeclared_member_cannot_be_treated_as_an_unqualified_function(self):
        self.files['Data.h'] = b'namespace N { struct Data { virtual int get(); }; }\n'
        self.save(self.base, self.plan, self.values, self.missing('get'))
        self.assertIsNone(self.derive())

    def test_incomplete_pointer_argument_with_a_diagnosed_virtual_call(self):
        raw = self.raw.replace(b'Toy::f()', b'Toy::f(Data* data)')
        self.files[self.path] = raw
        self.plan['reference'] = sha256(raw).hexdigest()
        self.plan['remainder'][0]['prototype'] = 'N::Toy::f(N::Data*)'
        self.values[self.code] = self.values[self.code].replace(b'Toy::f()', b'Toy::f(Data* data)')
        self.plan['files'][self.code] = sha256(self.values[self.code]).hexdigest()
        self.files['Data.h'] = b'namespace N { struct Data { virtual int get() = 0; }; }\n'
        self.save(self.base, self.plan, self.values, self.missing('get'))
        plan, values, steps = self.derive()
        self.assertIn('src/Data.h', values)
        self.assertEqual(steps[0]['additions'][0]['receiver'], 'N::Data')
        self.assertEqual(steps[0]['additions'][0]['member'], 'get')
        self.files['Data.h'] = self.files['Data.h'].replace(b' = 0', b'')
        self.assertEqual(self.derive()[2][0]['additions'][0]['receiver'], 'N::Data')
        self.files['Data.h'] = self.files['Data.h'].replace(b'get()', b'other()')
        self.assertIsNone(self.derive())

    def test_provenance_covers_physical_provider_and_transitive_bytes(self):
        self.files['Data.h'] = b'#include "Leaf.h"\n'+self.files['Data.h']
        self.files['Leaf.h'] = b'namespace N { struct Leaf {}; }\n'
        plan, values, history = self.derive()
        self.assertIn('src/Leaf.h', values)
        self.assertEqual(history[0]['additions'][0]['reference'], sha256(self.files['Data.h']).hexdigest())
        folder = self.base.with_name(self.unit+retry.SUFFIXES[0])
        self.save(folder, plan, values)
        self.files['Leaf.h'] += b'\n'
        with self.assertRaisesRegex(ReconError, 'changed dependency retry'):
            self.derive()

    def test_owner_specific_conversions_do_not_escape_to_the_shared_header_cache(self):
        self.files['Data.h'] = (b'#ifndef DATA_H\n#define DATA_H\nnamespace N {\n'
                                b'#ifndef DATA_DEFINED\n#define DATA_DEFINED\nstruct Data { int get(); };\n'
                                b'#endif\n}\n#endif\n')
        cache = {}
        _, values, _ = retry.retry(self.base, self.unit, self.plan, self.values, self.path,
                                   self.files, type_inventory.graph(self.files), {}, cache)
        self.assertIn(b'struct Data { int get(); };', values['src/Data.h'])
        self.assertNotIn(b'DATA_DEFINED', values['src/Data.h'])
        self.assertEqual(cache, {})

    def test_compiler_errors_only_and_never_through_ambiguous_paths(self):
        self.assertEqual(retry._preamble(self.raw).splitlines()[1], b'#include "Data.h"')
        for data in (b'#if X\n#include "Data.h"\n', b'#if X\nint x;\n#endif\n#include "Data.h"\n',
                     b'#if X\n#else\n#else\n#endif\n#include "Data.h"\n'):
            with self.assertRaisesRegex(ValueError, 'incomplete include preamble'):
                retry._preamble(data)
        original = auto.read(self.base/'blocked.json')
        for change in ('compiler exit 2', 'dependency scan exit 1', 'compiler unavailable'):
            record = dict(original, reason=original['reason'].replace('compiler exit 1', change))
            atomic_json(self.base/'blocked.json', record)
            self.assertIsNone(self.derive())


class DependencyHeaders(unittest.TestCase):
    def setUp(self):
        self.shared = (b'#ifndef SHARED_TYPES_H\n#define SHARED_TYPES_H\nnamespace Test {\n'
                       b'enum Kind : int;\nstd::ostream& operator<<(std::ostream&, Kind);\n'
                       b'#define CONTRACT(T) \\\n virtual void f(); \\\n virtual unsigned int value() const\n'
                       b'class Ready { public: CONTRACT(Ready); int number; };\n'
                       b'class Pending { public: CONTRACT(Pending); Kind field; };\n'
                       b'}\n#endif\n')

    def test_literal_contract_preserves_order_and_whole_retained_classes(self):
        result = auto_dependency_headers.project(self.shared, []).decode()
        comparison.style(result, header=True)
        row, = auto_slots._classes(result)
        self.assertEqual(row['name'], 'Test::Ready')
        self.assertEqual([m['name'] for m in row['virtuals']], ['f', 'value'])
        self.assertEqual(row['fields'][0]['name'], 'number')
        self.assertNotIn('Kind', result)
        self.assertNotIn('Pending', result)

    def test_unsafe_lists_directives_and_layout_obligations_are_rejected(self):
        for before, after in ((b'void f()', b'void f(T*)'), (b'void f()', b'void f() {}'),
                              (b'void f()', b'void f##x()'), (b'void f()', b'int data'),
                              (b'Kind field;', b'Kind field; static_assert(sizeof(Kind) == 4, "width");'),
                              (b'Kind field;', b'Kind field;\n#pragma pack(1)\n'),
                              (b'Kind field;', b'Kind field;\n#if UNKNOWN\nint x;\n#endif\n')):
            with self.subTest(after=after), self.assertRaises((ValueError, ReconError)):
                auto_dependency_headers.project(self.shared.replace(before, after), [])

    def test_unique_nested_guard_must_not_appear_in_existing_closure(self):
        data = (b'#ifndef TEST_H\n#define TEST_H\nnamespace N {\n#ifndef LIST_DEFINED\n#define LIST_DEFINED\n'
                b'struct List { int a; };\n#endif\n}\n#endif\n')
        result = auto_dependency_headers.project(data, [])
        self.assertIn(b'struct List { int a; };', result)
        self.assertNotIn(b'LIST_DEFINED', result)
        with self.assertRaisesRegex(ValueError, 'shared nested guard'):
            auto_dependency_headers.project(data, [b'#ifndef LIST_DEFINED\n'])
        with self.assertRaisesRegex(ValueError, 'sensitive header'):
            auto_dependency_headers.project(data.replace(b'int a;', b'int a[__LINE__];'), [])
