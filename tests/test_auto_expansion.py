"""Fresh method groups retain the file boundary and normal admission checks."""
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.ownership import Ownership
from recon import auto_boundary, auto_dedicated, auto_discover as discovery, auto_fragments
from recon import auto_include_retry as includes, auto_schedule, type_inventory
from recon.config import ReconError


class Projection(unittest.TestCase):
    def setUp(self):
        self.spec = dict(kit='gcc336-i386', compiler='g++-3.3', options=['-O2', '-DDEDICATED=1'], includes=['src'])
        self.profile = dict(program='bf2-linux-ia32', spec=self.spec)
        self.text = b'''#include "Demo.h"
#include <math.h>
#include "Target.h"
#include "Unknown.h"
namespace test {
int Demo::first() { return 2; }
int Demo::last() {
#if defined(_WIN32)
    return 17;
#else
    return Target::id();
#endif
}
}
'''
        self.files = {'Demo.cpp': self.text, 'Demo.h': b'class Demo {};\n', 'Target.h': b'class Target {};\n'}
        self.ownership = object.__new__(Ownership)
        self.ownership.certain = {}
        self.ownership.gaps = [dict(id=dict(kind=2), before=[3, 5], after=[3, 6], units=[[3, 5], [3, 6]],
                                    entries=[dict(table=3, index=8), dict(table=3, index=9)])]

    def project(self, *, provisional=False):
        parent = dict(profile=self.profile, pilot=[], remainder=[])
        items = {'3:'+str(s): dict(unit='3:6', symbol='3:'+str(s), address=8*s, size=6,
                                  prototype='test::Demo::'+name+'()') for s, name in [(8, 'first'), (9, 'last')]}
        population = {'3:6': items}
        rows = {(i['address'], i['prototype']): {'Code/BF2/Demo.cpp'} for i in items.values()}
        with patch.object(auto_fragments, 'Ownership', return_value=self.ownership):
            result, _ = discovery._project(parent, None, {'3:6': 'Demo.cpp'}, {} if provisional else population,
                                           rows, {'3:6': 'Demo.cpp'}, {}, population if provisional else {},
                                           'rev', self.files, {})
        return result[1]

    def test_hidden_edge_method_restores_anchored_run_without_moving_lines(self):
        for provisional in (False, True):
            with self.subTest(provisional=provisional):
                plan, values = self.project(provisional=provisional)['3:6']
                self.assertEqual(auto_schedule.compiler_only(plan), provisional)
                self.assertEqual(set(plan['fragments']), {'3:8', '3:9'})
                lines = values['src/Demo.cpp'].splitlines()
                self.assertIn(b'#include "Target.h"', lines[:4])
                self.assertIn('src/Target.h', values)
                self.assertEqual(lines[10], self.text.splitlines()[10])
                self.assertNotIn(b'return 17', values['src/Demo.cpp'])

    def test_preserve_old_projection_if_it_already_owns_a_run(self):
        self.ownership.certain[3, 8] = (3, 6)
        plan, values = self.project()['3:6']
        self.assertEqual(set(plan['fragments']), {'3:8'})
        self.assertNotIn('src/Target.h', values)

    def test_unknown_switch_unreviewed_compiler_or_gap_remain_blocked(self):
        self.files['Demo.cpp'] = self.text.replace(b'_WIN32', b'UNKNOWN')
        self.assertEqual(self.project(), {})
        self.files['Demo.cpp'] = self.text
        self.spec['options'].append('-D_WIN32=1')
        self.assertEqual(self.project(), {})
        self.spec['options'].pop()
        self.ownership.gaps[0]['entries'].append(dict(table=3, index=10))
        self.assertEqual(self.project(), {})

    def test_accept_only_literal_switches_and_review_both_branches(self):
        text = b'#ifdef _MSC_VER\nint first;\n#elif !defined(_WIN32)\nint second;\n#endif\n'
        chosen = auto_dedicated.fragment_source(self.profile, text, None)
        self.assertEqual(chosen, b'\n\n\nint second;\n\n')
        with self.assertRaises(ReconError):
            auto_dedicated.fragment_source(self.profile, text.replace(b'int first;', b'asm("x");'), None)

    def test_new_includes_require_the_namespace_definition(self):
        path = 'Platform/X87Compat.h'
        files = {'Demo.cpp': b'#include "Platform/X87Compat.h"', path: b'// namespace bf2x87 {'}
        def names():
            direct, = includes._direct('Demo.cpp', files, type_inventory.graph(files), expanded=True)
            return direct[2]
        self.assertFalse(names())
        files[path] = b'namespace bf2x87 {}'
        self.assertEqual(names(), {'bf2x87'})

    def test_existing_include_recovery_is_unchanged(self):
        graph = type_inventory.graph(self.files)
        self.assertEqual(len(list(includes._direct('Demo.cpp', self.files, graph))), 1)
        self.assertEqual(len(list(includes._direct('Demo.cpp', self.files, graph, expanded=True))), 3)
        local = self.files | {'math.h': b'struct Local {};'}
        self.assertEqual(len(list(includes._direct('Demo.cpp', local, type_inventory.graph(local), expanded=True))), 1)
        self.files['Demo.cpp'] = self.text.replace(b'<math.h>', b'<unknown.h>')
        self.assertEqual(len(list(includes._direct('Demo.cpp', self.files, graph, expanded=True))), 1)


class Admission(unittest.TestCase):
    def test_only_closed_unmeasured_siblings_get_a_preference(self):
        def draft(name, symbol, **other):
            return dict(remainder=[dict(symbol=symbol, prototype='test::'+name+'::size() const')], **other), {}
        drafts = {'a': draft('First', 'A'), 'b': draft('Next', 'B'), 'c': draft('Last', 'C', provisional_owner='c')}
        graph = dict(truncated=False, unresolved=0, indirect=0, callees=1)
        policy = SimpleNamespace(covered={'A': 'a'}, graph={'B': graph, 'C': graph}, direct={'B': {'A'}, 'C': {'A'}})
        def supported():
            return discovery._supported_leaves(policy, drafts, ['b', 'c'])
        self.assertEqual(supported(), {'b'})
        graph['unresolved'] = 1
        self.assertFalse(supported())
        graph['unresolved'] = 0
        policy.covered = {'A': 'other'}
        self.assertFalse(supported())

    def test_fill_spare_slots_regardless_of_worker_capacity_and_outside_recovery(self):
        config = SimpleNamespace(root=Path(self.enterContext(TemporaryDirectory())).resolve())
        drafts = {'3:4': ({}, {})}
        q = SimpleNamespace(ready=['one'], interrupted=False, replay=[], view=config)
        with patch.object(auto_boundary, 'enroll', return_value=['3:5']) as enroll:
            self.assertTrue(discovery._top_up(config, None, drafts, ['3:4'], [q], 3))
            enroll.assert_called_once_with(config, None, drafts, 2)
            enroll.reset_mock()
            self.assertFalse(discovery._top_up(config, None, drafts, ['3:4'], [q], 1))
            self.assertTrue(discovery._top_up(config, None, drafts, [], [q, q, q], 3))
            enroll.assert_called_once_with(config, None, drafts, 3)
            enroll.reset_mock()
            q.replay = ['one']
            self.assertFalse(discovery._top_up(config, None, drafts, [], [q], 3))
            q.replay = q.ready = []
            self.assertTrue(discovery._top_up(config, None, drafts, [], [q], 3))
            enroll.assert_called_once_with(config, None, drafts, 3)
            enroll.reset_mock()
            q.interrupted = True
            self.assertFalse(discovery._top_up(config, None, drafts, ['3:4'], [q], 3))
            q.interrupted = False
            pause = config.root/'state/auto-pool/units/3:4/pause'
            pause.parent.mkdir(parents=True)
            pause.touch()
            self.assertFalse(discovery._top_up(config, None, drafts, ['3:4'], [q], 3))
            enroll.assert_not_called()
