"""Private discovery of literal branches in the dedicated IA32 profile."""
from hashlib import sha256
import unittest
from unittest.mock import patch

from recon import auto_dedicated, auto_discover, auto_slots, header_drafts, type_inventory
from recon.config import ReconError


class DedicatedDiscovery(unittest.TestCase):
    def setUp(self):
        self.path = 'lib/Widget.cpp'
        self.flag = '-DDEDICATED=1'
        self.profile = dict(program='bf2-linux-ia32', spec=dict(options=['-O2', self.flag]))
        self.text = (b'#include "Widget.h"\n#if !DEDICATED\n#include "Client.h"\n'
                     b'int read() { return 0; }\n#else\nint read() { return 1; }\n#endif\n')
        self.files = {self.path: self.text, 'lib/Widget.h': b'#include "Types.h"\n', 'lib/Types.h': b''}

    def project(self, text=None, pinned=()):
        files = self.files if text is None else self.files | {self.path: text}
        return auto_dedicated.project(self.profile, self.path, files, pinned)

    def test_existing_policy_still_rejects_guards_and_only_active_definition_maps(self):
        with self.assertRaises(ReconError):
            auto_discover.adapt(self.text.decode())
        result = self.project()
        self.assertEqual(result, {self.path: b'#include "Widget.h"\n\n\n\n\nint read() { return 1; }\n\n'})
        text = auto_discover.adapt(result[self.path].decode())
        marked, slots, rejected = auto_slots.map_slots(text, {'3:6': 'read()'})
        self.assertEqual(set(slots), {'3:6'})
        self.assertFalse(rejected)
        self.assertIn('return 1;', marked)
        self.assertEqual(self.files[self.path], self.text)

    def test_requires_unambiguous_dedicated_flag_and_exact_program(self):
        for options in ([], ['-DDEDICATED=0'], [self.flag]*2, [self.flag, '-UDEDICATED'],
                        [self.flag, '-DDEDICATED=0'], [self.flag, '-D', 'DEDICATED=1'],
                        [self.flag, '-include', 'Switch.h'], [self.flag, '-Wp,-UDEDICATED'],
                        [self.flag, '@extra']):
            with self.subTest(options=options):
                self.profile['spec']['options'] = options
                self.assertFalse(self.project())
        self.profile['spec']['options'] = [self.flag]
        self.profile['program'] = 'bf2-linux-amd64'
        self.assertFalse(self.project())

    def test_keep_comments_literals_and_line_numbers_for_multiple_branches(self):
        prefix = b'/*\n#if !DEDICATED\n*/\nconst char* s = "#else";\n'
        text = prefix + (b'#if DEDICATED\nint one;\n#else\nint two;\n#endif\n'
                         b'#if !DEDICATED\nint three;\n#endif\n#if DEDICATED\nint four;\n#endif\n')
        projected = self.project(text.replace(b'\n', b'\r\n'))[self.path]
        self.assertEqual(projected, prefix+b'\nint one;\n\n\n\n\n\n\n\nint four;\n\n')
        self.assertFalse(self.project(prefix))

    def test_unknown_nested_or_malformed_guards_are_rejected(self):
        for directive in (b'#if DEDICATED && OTHER', b'#ifdef DEDICATED', b'#if defined(_WIN32)',
                          b'#if !DEDICATED\n#if DEDICATED\n#endif', b'#if DEDICATED\n#undef DEDICATED',
                          b'#if DEDICATED\n#elif OTHER', b'#if DEDICATED\n#else',
                          b'#if !DEDICATED\n#define OTHER 1', b'#if !DEDICATED\n#pragma once'):
            with self.subTest(directive=directive):
                self.assertFalse(self.project(self.text.replace(b'#if !DEDICATED', directive)))
        self.assertFalse(self.project(self.text.removesuffix(b'#endif\n')))
        self.assertFalse(self.project(self.text+b'#endif\n'))
        self.assertFalse(self.project(pinned={self.path}))

    def test_no_hidden_source_policy_violations_in_inactive_branch(self):
        for bad in (b'asm("x");', b'// ??/', b'// splice\\', b'/* recon: other */'):
            with self.subTest(bad=bad), self.assertRaises(ReconError):
                self.project(self.text.replace(b'int read() { return 0; }', bad))

    def test_overlay_resolves_includes_against_all_paths_without_mutating_shared_graph(self):
        initial = type_inventory.graph(self.files)
        with self.assertRaisesRegex(ValueError, 'unresolved'):
            auto_discover.dependencies(self.path, initial)
        overlay = self.project()
        graph = auto_dedicated.dependencies(initial, overlay)
        self.assertEqual(graph, type_inventory.graph(self.files | overlay))
        self.assertEqual(auto_discover.dependencies(self.path, graph), sorted(self.files))
        self.assertEqual(initial, type_inventory.graph(self.files))
        for name in ('Widget.h', 'Types.h'):
            ambiguous = type_inventory.graph(self.files | {name: b''})
            with self.assertRaisesRegex(ValueError, 'unresolved'):
                auto_discover.dependencies(self.path, auto_dedicated.dependencies(ambiguous, overlay))

    def test_companion_joins_only_wrapped_declarations_and_keeps_existing_guard_gate(self):
        name = 'lib/Widget.h'
        self.files[name] = (b'class Widget {\n#if !DEDICATED\n    Widget(int count,\n'
                            b'           unsigned int width);\n#endif\n    void update();\n};\n')
        self.assertNotIn(name, self.project(pinned={name}))
        overlay = self.project()
        self.assertIn(b'#if !DEDICATED\n    Widget(int count, unsigned int width);', overlay[name])
        graph = auto_dedicated.dependencies(type_inventory.graph(self.files), overlay)
        data, _, errors = header_drafts.discovery(name, overlay[name], graph, linux_ia32=True, dedicated=True)
        self.assertFalse(errors)
        self.assertNotIn(b'Widget(', data)
        self.assertIn(b'void update();', data)
        self.assertTrue(header_drafts.discovery(name, overlay[name], graph, dedicated=False)[2])
        for body in (b'int field;', b'void update() {}', b'void update();\n#else\nint field;'):
            self.files[name] = b'class Widget {\n#if !DEDICATED\n'+body+b'\n#endif\n};\n'
            self.assertNotIn(name, self.project())

    def test_vector_constructor_requires_both_pins_and_all_seven_active_declarations(self):
        self.path = auto_dedicated._CAMERA
        names = ('result', 'target', 'angles', 'eye', 'up', 'parked', 'sum')
        body = ''.join('    const Vec3 '+name+' = { a.x,\n b.y, call(c, d) };\n' for name in names).encode()
        data = b'#if DEDICATED\n'+body+b'#else\nVec3 result = { x, y, z };\n#endif\n'
        header = b'struct Vec3 { Vec3(float, float, float); };\n'
        pinned = {'Math/Vec3.h': header}
        with (patch.object(auto_dedicated, '_CAMERA_SHA', sha256(data).hexdigest()),
              patch.object(auto_dedicated, '_VECTOR_SHA', sha256(header).hexdigest())):
            result = self.project(data, pinned)[self.path]
            self.assertEqual(result.count(b'( a.x,\n b.y, call(c, d) );'), 7)
            self.assertNotIn(b' = {', result)
            self.assertNotIn(b'x, y, z', result)
            self.assertIn(b' = {', self.project(data+b'\n', pinned)[self.path])
            self.assertIn(b' = {', self.project(data, {'Math/Vec3.h': header+b' '})[self.path])
            short = data.replace(b'Vec3 up', b'Vec3 other')
            with (patch.object(auto_dedicated, '_CAMERA_SHA', sha256(short).hexdigest()),
                  self.assertRaisesRegex(ValueError, 'initializers')):
                self.project(short, pinned)
