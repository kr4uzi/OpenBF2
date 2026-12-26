"""Non-sibling declarations require a unique pinned class and an eligible ELF run."""
from copy import deepcopy
from hashlib import sha256
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.ownership import Ownership
from recon import auto_declaring_header, auto_dedicated, auto_discover, auto_fragments, auto_schedule, type_inventory


class DeclaringHeader(unittest.TestCase):
    def setUp(self):
        self.profile = dict(program='bf2-linux-ia32', spec=dict(
            kit='gcc336-i386', compiler='g++-3.3', options=['-O2', '-DDEDICATED=1'], includes=['src']))
        self.unit, self.symbol = '3:2', '3:8'
        self.path, self.header = 'Logic/Part.cpp', 'Shared/Types.h'
        self.files = {
            self.path: b'''#include "../Shared/Types.h"
#include "Extra.h"
#include "Unavailable.h"
namespace sample {
int Item::get() const {
#if !DEDICATED
    return 17;
#else
    return Extra::value();
#endif
}
}
''',
            self.header: b'namespace sample { struct Item { int get() const; }; }\n',
            'Logic/Extra.h': b'namespace sample { struct Extra { static int value(); }; }\n',
        }
        self.item = dict(unit=self.unit, symbol=self.symbol, prototype='sample::Item::get() const',
                         address=64, size=6)
        self.population = {self.unit: {self.symbol: self.item}}
        self.rows = {(64, self.item['prototype']): {'Code/BF2/'+self.path}}
        self.ownership = object.__new__(Ownership)
        self.ownership.certain = {(3, 8): (3, 2)}
        self.ownership.gaps = []
        self.inventory = dict(units={}, parent='parent', revision='rev', methods={}, skipped={self.unit: {}})
        self.drafts, self.spans, self.pinned = {}, [], {}

    def recover(self, *, provisional=False):
        projected = self.inventory, self.drafts, type_inventory.graph(self.files), {}, self.spans
        auto_declaring_header.recover(
            self.profile, None, self.ownership, {self.unit: 'Part.cpp'}, {} if provisional else self.population,
            self.rows, {self.unit: self.path}, self.population if provisional else {}, self.files, self.pinned, projected)
        return self.drafts

    def test_isolation_uses_the_qualified_class_and_preserves_line_numbers(self):
        original = deepcopy(self.files)
        plan, values = self.recover()[self.unit]
        self.assertEqual(self.files, original)
        self.assertEqual(self.inventory['skipped'], {})
        self.assertEqual(plan['remainder'], [self.item])
        self.assertEqual(plan['declaring_header'], self.header)
        self.assertNotIn('split_source', plan)
        self.assertEqual(plan['reference'], sha256(original[self.path]).hexdigest())
        self.assertEqual(plan['files'], {p: sha256(v).hexdigest() for p, v in values.items()})
        self.assertEqual(plan['fragments'][self.symbol][0], 5)
        code = values['src/'+self.path]
        self.assertIn(b'#include "Shared/Types.h"', code)
        self.assertIn(b'#include "Logic/Extra.h"', code)
        self.assertIn('src/Logic/Extra.h', values)
        self.assertNotIn(b'Unavailable', code)
        self.assertNotIn(b'return 17', code)
        self.assertEqual(code.splitlines()[8], original[self.path].splitlines()[8])
        self.assertEqual(self.spans, [(64, 6)])

    def test_no_forward_indirect_ambiguous_misqualified_or_broken_header(self):
        header = self.files[self.header]
        for declaration in (b'namespace sample { struct Item; }', b'// struct Item {};',
                            header.replace(b'sample', b'another'), b'#include "Indirect.h"\n',
                            b'#include "Absent.h"\n'+header, header+header):
            with self.subTest(declaration=declaration):
                self.files[self.header] = declaration
                self.files['Shared/Indirect.h'] = header
                self.assertFalse(self.recover())
        self.files[self.header] = header
        self.files['Logic/Extra.h'] += header
        self.assertFalse(self.recover())

    def test_rejects_bad_guard_profile_and_unsafe_inactive_arms(self):
        original = self.files[self.path]
        for change in (original.replace(b'!DEDICATED', b'OTHER'), original.replace(b'return 17', b'asm("x")'),
                       original.replace(b'#endif', b'')):
            self.files[self.path] = change
            self.assertFalse(self.recover())
        self.files[self.path] = original
        self.profile['spec']['options'].append('-DOTHER')
        self.assertFalse(self.recover())

    def test_does_not_displace_existing_drafts_or_reuse_claimed_bytes(self):
        self.spans.append((69, 3))
        self.assertFalse(self.recover())
        self.spans.clear()
        self.inventory['units'][self.unit] = {'prior': True}
        self.assertFalse(self.recover())
        self.inventory['units'].clear()
        self.drafts[self.unit] = 'prior'
        self.assertEqual(self.recover()[self.unit], 'prior')
        self.drafts.clear()
        self.inventory['skipped'].clear()
        self.assertFalse(self.recover())

    def test_constant_headers_require_pinned_direct_uses(self):
        names = ('Used', 'Unused', 'Unpinned', 'Indirect')
        for name in names:
            record = ('#ifndef CONSTANTS_H\n#define CONSTANTS_H\nnamespace sample { const int '
                      + name+' = 9; }\n#endif\n').encode()
            path = 'Logic/'+name+'.h'
            self.files[path] = record
            if name != 'Unpinned':
                self.pinned[path] = record
            if name != 'Indirect':
                self.files[self.path] = ('#include "'+name+'.h"\n').encode()+self.files[self.path]
        self.files[self.path] = self.files[self.path].replace(
            b'return Extra::value();', b'return Used + Unpinned + Indirect; // Unused')
        _, values = self.recover()[self.unit]
        self.assertEqual(set(values), {'src/'+self.path, 'src/'+self.header, 'src/Logic/Used.h'})

    def test_matching_sibling_or_inconsistent_listing_never_triggers_fallback(self):
        self.files['Logic/Part.h'] = self.files[self.header]
        self.assertFalse(self.recover())
        del self.files['Logic/Part.h']
        self.item['unit'] = '3:3'
        self.assertFalse(self.recover())
        self.item['unit'] = self.unit
        self.item['symbol'] = '3:9'
        self.assertFalse(self.recover())
        self.assertFalse(self.recover(provisional=True))

    def guarded(self, helpers):
        prefix = (b'#if defined(_WIN64) || defined(__LP64__)\nnamespace elsewhere {\n#else\n'
                  b'namespace sample {\n#endif // width\nnamespace {\n'+helpers+b'\n}\n')
        self.files[self.path] = self.files[self.path].replace(b'namespace sample {\n', prefix).replace(
            b'Extra::value()', b'helper(3)')
        return self.files[self.path].splitlines()

    def test_guarded_projection_retains_only_called_helpers_without_new_slots(self):
        original = self.guarded(b'int spare() { return 12; }\n'
                                b'int helper(int n) {\n    return n + 4;\n}')
        plan, values = self.recover()[self.unit]
        code = values['src/'+self.path]
        self.assertNotIn(b'spare', code)
        self.assertNotIn(b'elsewhere', code)
        self.assertEqual(code.count(b'namespace { int helper'), 1)
        for line in (b'    return n + 4;', b'    return helper(3);'):
            self.assertEqual(original.index(line), code.splitlines().index(line))
        self.assertEqual(plan['remainder'], [self.item])
        self.assertEqual(set(plan['fragments']), {self.symbol})
        self.assertEqual(set(plan['description']['units'][self.unit]['bodies']), {self.symbol})
        self.assertEqual(plan['files']['src/'+self.path], sha256(code).hexdigest())

    def test_ambiguous_helpers_are_not_copied(self):
        self.guarded(b'int helper(int n) { return n; }\nint helper(float n) { return 1; }')
        _, values = self.recover()[self.unit]
        self.assertNotIn(b'int helper', values['src/'+self.path])

    def test_local_helpers_must_pass_body_quality(self):
        self.guarded(b'int helper(int n) { int spare[45]; return n; }')
        self.assertFalse(self.recover())

    def test_only_graph_verified_external_includes_allow_searching_the_rest_of_the_preamble(self):
        self.guarded(b'int helper(int n) { return n; }')
        self.files[self.path] = b'#include <sys/stat.h>\n'+self.files[self.path]
        self.files['sys/stat.h'] = b'// project header\n'
        self.assertFalse(self.recover())
        del self.files['sys/stat.h']
        self.assertIn(self.unit, self.recover())

    def test_sibling_requires_an_existing_conditional_scope_blocker(self):
        self.guarded(b'int helper(int n) { return n; }')
        self.files['Logic/Part.h'] = self.files.pop(self.header)
        self.files[self.path] = self.files[self.path].replace(b'../Shared/Types.h', b'Part.h')
        self.assertFalse(self.recover())
        self.inventory['skipped'][self.unit]['methods'] = 'conditional scope'
        self.assertIn(self.unit, self.recover())

    def test_new_guard_cannot_preempt_an_older_claim_even_when_it_sorts_first(self):
        other = 'Logic/Ready.cpp'
        self.files[other] = self.files[self.path]
        self.guarded(b'int helper(int n) { return n; }')
        self.inventory['skipped']['3:5'] = {}
        self.ownership.certain[3, 10] = (3, 5)
        self.population['3:5'] = {'3:10': dict(self.item, unit='3:5', symbol='3:10', address=65)}
        self.rows[65, self.item['prototype']] = {'Code/BF2/'+other}
        projected = self.inventory, self.drafts, type_inventory.graph(self.files), {}, self.spans
        auto_declaring_header.recover(
            self.profile, None, self.ownership, {self.unit: 'Part.cpp', '3:5': 'Ready.cpp'}, self.population,
            self.rows, {self.unit: self.path, '3:5': other}, {}, self.files, self.pinned, projected)
        self.assertEqual(set(self.drafts), {'3:5'})
        self.assertEqual(self.spans, [(65, 6)])

    def test_extra_guard_vocabulary_is_opt_in_and_profile_bound(self):
        data = (b'#if defined(__unix__) || defined(__linux__) || defined(BF2_PLATFORM_POSIX)\n'
                b'#if defined(BF2_LINUX_CLIENT) && !DEDICATED\nint client;\n#else\nint server;\n'
                b'#endif\n#endif // POSIX\n')
        project = auto_dedicated.fragment_source
        with self.assertRaises(ValueError):
            project(self.profile, data, None, split=True)
        self.assertEqual(project(self.profile, data, None, ordinary=True).splitlines(),
                         [b'', b'', b'', b'', b'int server;', b'', b''])
        for bad in (data.replace(b'&& !DEDICATED', b'|| !DEDICATED'),
                    data.replace(b'// POSIX', b'// splice\\'), data.replace(b'#endif // POSIX', b'#else')):
            with self.assertRaises(ValueError):
                project(self.profile, bad, None, ordinary=True)
        self.profile['spec']['options'].append('-m64')
        with self.assertRaises(ValueError):
            project(self.profile, data, None, ordinary=True)

    def test_requires_index_and_ownership_independently(self):
        values, = self.rows.values()
        values.add('Code/BF2/Other.cpp')
        self.assertFalse(self.recover())
        values.remove('Code/BF2/Other.cpp')
        self.ownership.certain[(3, 8)] = (3, 4)
        self.assertFalse(self.recover())

    def test_provisional_claim_must_touch_the_correct_edge_and_remain_compiler_only(self):
        self.ownership.certain = {}
        gap = dict(id=dict(kind=2), before=[3, 1], after=[3, 2], units=[[3, 1], [3, 2]],
                   entries=[dict(table=3, index=8), dict(table=3, index=9)])
        self.ownership.gaps = [gap]
        self.assertFalse(self.recover(provisional=True))
        gap['entries'].reverse()
        plan, _ = self.recover(provisional=True)[self.unit]
        self.assertTrue(auto_schedule.compiler_only(plan))
        self.assertTrue(self.inventory['units'][self.unit]['provisional_owner'])
        self.assertEqual(self.inventory['methods'][self.unit]['contiguous'], [self.symbol])

    def test_normal_discovery_replays_the_same_pinned_inputs(self):
        cfg = SimpleNamespace()
        args = (dict(profile=self.profile, pilot=[], remainder=[]), SimpleNamespace(symtab=[]),
                {self.unit: 'Part.cpp'}, self.population, self.rows, {self.unit: self.path}, {}, {},
                'rev', self.files, {})
        with patch.object(auto_fragments, 'Ownership', return_value=self.ownership):
            ordinary, _ = auto_discover._project(*args)
            self.assertIn(self.unit, ordinary[0]['skipped'])
            recovered, _ = auto_discover._drafts(cfg, *args)
            original = deepcopy(recovered)
            recovered[1][self.unit][1].clear()
            replay, _ = auto_discover._drafts(cfg, *args)
            self.assertEqual(replay, original)
            self.files[self.header] = b'struct Item {};'
            changed, _ = auto_discover._drafts(cfg, *args)
            self.assertIn(self.unit, changed[0]['skipped'])
