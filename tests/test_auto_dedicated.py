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

    def test_fragment_projection_keeps_assertions_and_nested_literal_scope(self):
        from recon import auto_fragments
        self.profile['spec'].update(kit='gcc336-i386', compiler='g++-3.3')
        data = (b'#include "Widget.h"\n#if !DEDICATED\nnamespace client {\n'
                b'#elif DEDICATED && !defined(_MSC_VER)\nnamespace server {\n'
                b'#else\nnamespace other {\n#endif\n'
                b'void Widget::run() {\n#if defined(_WIN32)\n unused();\n#else\n'
                b' BF_ASSERT(ready); /* original line 13 */\n#endif\n}\n}\n')
        selected = {'4:11': 'server::Widget::run()'}
        with self.assertRaisesRegex(ValueError, 'conditional scope'):
            auto_fragments.extract(self.path, data, selected)
        raw = auto_dedicated.fragment_source(self.profile, data, None)
        self.assertEqual(raw.count(b'\n'), data.count(b'\n'))
        self.assertNotIn(b'client', raw)
        self.assertNotIn(b'other', raw)
        marked, slots, _, spans = auto_fragments.extract(self.path, raw, selected, preserve_lines=True)
        self.assertEqual(set(slots), {'4:11'})
        self.assertEqual(spans['4:11'], [9, 16])
        self.assertEqual(marked.splitlines()[12], data.decode().splitlines()[12])
        self.assertNotIn('unused', marked)
        nested = b'#if !DEDICATED\n'+data+b'#else\nint server;\n#endif\n'
        chosen = auto_dedicated.fragment_source(self.profile, nested, None)
        self.assertEqual(chosen.strip(), b'int server;')

    def test_fragment_projection_rejects_unknown_switches_and_unsafe_inactive_arms(self):
        self.profile['spec'].update(kit='gcc336-i386', compiler='g++-3.3')
        for guard in (b'#if UNKNOWN', b'#if defined(BF2X87_NATIVE_EXTENDED)', b'#define DEDICATED 1',
                      b'#if !DEDICATED\n#else\n#else', b'#if !DEDICATED\n#elif UNKNOWN'):
            with self.subTest(guard=guard), self.assertRaises(ValueError):
                auto_dedicated.fragment_source(self.profile, guard+b'\n#endif\n', b'changed')
        with self.assertRaises(ReconError):
            auto_dedicated.fragment_source(self.profile, b'#if !DEDICATED\nasm("x");\n#endif\n', None)
        for option in ('-D_WIN32', '-m64', '-UDEDICATED'):
            with patch.dict(self.profile['spec'], options=[self.flag, option]), self.assertRaises(ValueError):
                auto_dedicated.fragment_source(self.profile, self.text, None)

    def test_fragment_header_keeps_active_size_check_and_never_strips_members(self):
        check = b'static_assert(sizeof(Value) == 12, "Value size");\n'
        guard = b'#if defined(__i386__) && !defined(_MSC_VER)\n'
        self.assertEqual(auto_dedicated.fragment_header(guard+check+b'#endif\n'), check)
        member = guard+b'int data;\n#endif\n'
        self.assertEqual(auto_dedicated.fragment_header(member), member)

    def test_projected_includes_replace_only_empty_lines(self):
        from recon import auto_fragments
        original = {self.path: b'#include "Widget.h"\n\nBF_ASSERT(ok);\n'}
        candidate = {self.path: b'#include "Widget.h"\n#include "Types.h"\n\nBF_ASSERT(ok);\n'}
        self.assertEqual(auto_fragments.place_includes(self.path, original, candidate, 1)[self.path],
                         b'#include "Widget.h"\n#include "Types.h"\nBF_ASSERT(ok);\n')
        candidate[self.path] = candidate[self.path].replace(b'\n\n', b'\n')
        self.assertIs(auto_fragments.place_includes(self.path, original, candidate, 1), original)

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

    def test_compound_server_guards_only_for_known_linux_profile(self):
        first = b'#if DEDICATED && !defined(_MSC_VER)'
        text = self.text.replace(b'#if !DEDICATED', first)
        self.assertFalse(self.project(text))
        spec = self.profile['spec']
        spec.update(kit='gcc336-i386', compiler='g++-3.3')
        for guard, active in ((first, b'0'), (b'#if !DEDICATED || defined(_MSC_VER)', b'1'),
                              (b'#if !(DEDICATED && !defined(_MSC_VER))', b'1')):
            trial = text.replace(first, guard)
            with self.subTest(guard=guard), self.assertRaises(ReconError):
                auto_discover.adapt(trial.decode())
            data = self.project(trial)[self.path]
            self.assertEqual(data.count(b'\n'), trial.count(b'\n'))
            self.assertIn(b'return '+active+b';', data)
            self.assertEqual(data.count(b'int read()'), 1)
            self.assertNotIn(b'_MSC_VER', data)
            auto_discover.adapt(data.decode())
        for key, value in (('kit', 'other'), ('compiler', 'other')):
            with patch.dict(spec, {key: value}):
                self.assertFalse(self.project(text))
        for extra in ('-D_MSC_VER=1', '-U_MSC_VER', '-specs=file', '-m64', '-Wp,-D_MSC_VER'):
            with patch.dict(spec, options=spec['options']+[extra]):
                self.assertFalse(self.project(text))

    def test_literal_windows_guard_without_dedicated_token_requires_known_linux_profile(self):
        guard = b'#if defined(_WIN32)'
        text = self.text.replace(b'#if !DEDICATED', guard)
        self.assertFalse(self.project(text))
        spec = self.profile['spec']
        spec.update(kit='gcc336-i386', compiler='g++-3.3')
        with self.assertRaises(ReconError):
            auto_discover.adapt(text.decode())
        self.assertEqual(self.project(text), {self.path: b'#include "Widget.h"\n\n\n\n\nint read() { return 1; }\n\n'})
        self.assertFalse(self.project(text, pinned={self.path}))
        for extra in ('-D_WIN32', '-U_WIN32', '-m64', '-Wp,-D_WIN32'):
            with self.subTest(extra=extra), patch.dict(spec, options=spec['options']+[extra]):
                self.assertFalse(self.project(text))
        for other in (b'#ifdef _WIN32', b'#if !defined(_WIN32)', guard+b' || OTHER', guard+b'\n#elif OTHER'):
            with self.subTest(other=other):
                self.assertFalse(self.project(text.replace(guard, other)))
        with self.assertRaises(ReconError):
            self.project(text.replace(b'return 0;', b'asm("x");'))

    def test_compound_server_guards_reject_other_conditions_and_unsafe_code(self):
        self.profile['spec'].update(kit='gcc336-i386', compiler='g++-3.3')
        guard = b'#if DEDICATED && !defined(_MSC_VER)'
        text = self.text.replace(b'#if !DEDICATED', guard)
        for bad in (b'#if defined(_MSC_VER)', b'#if !defined(_MSC_VER)', b'#if defined(_WIN64)',
                    guard+b' && OTHER', guard+b'\n#if DEDICATED\n#endif', guard+b'\n#elif DEDICATED'):
            self.assertFalse(self.project(text.replace(guard, bad)))
        for arm in (b'return 0;', b'return 1;'):
            with self.assertRaises(ReconError):
                self.project(text.replace(arm, b'asm("x");'))
        self.assertFalse(self.project(text.replace(b'return 0;', b'auto x = []() { return 0; };')))
        self.assertFalse(self.project(text, pinned={self.path}))

    def test_declaration_header_requires_known_profile_and_rechecks_both_arms(self):
        raw = (b'#ifndef WIDGET_H\n#define WIDGET_H\nclass Widget {\n'
               b'#if !DEDICATED\n    float read() const;\n#endif\n'
               b'#if DEDICATED && !defined(_MSC_VER)\n    static real::Value get(Input* arg);\n'
               b'#else\n    int get() const;\n#endif\n};\n#endif\n')
        project = auto_dedicated.header
        self.assertIsNone(project(self.profile, raw))
        spec = self.profile['spec']
        spec.update(kit='gcc336-i386', compiler='g++-3.3')
        data = project(self.profile, raw)
        self.assertEqual(data, b'#ifndef WIDGET_H\n#define WIDGET_H\nclass Widget {\n'
                         b'    static real::Value get(Input* arg);\n};\n#endif\n')
        self.assertIsNone(project(self.profile, data))
        for arm in (b'float read() const;', b'static real::Value get(Input* arg);', b'int get() const;'):
            for bad in (b'int field;', b'int get() { return 0; }', b'virtual int get();', b'return get();',
                        b'#include "Hidden.h"', b'#define X', b'#if DEDICATED\nint get();\n#endif',
                        b'asm("x");', b'auto value();', b'int get();\\', b'/* recon: x */'):
                with self.subTest(arm=arm, bad=bad):
                    self.assertIsNone(project(self.profile, raw.replace(arm, bad)))
        for extra in ('-UDEDICATED', '-D_WIN32', '-m64', '-include'):
            with patch.dict(spec, options=spec['options']+[extra]):
                self.assertIsNone(project(self.profile, raw))
        self.assertIsNone(project(self.profile, raw.replace(b'#if !DEDICATED', b'#if UNKNOWN')))
        self.assertIsNone(project(self.profile, raw.replace(b'#else', b'#else\n#else')))
        self.assertIsNone(project(self.profile, raw.removesuffix(b'#endif\n')))
        self.profile['program'] = 'bf2-linux-amd64'
        self.assertIsNone(project(self.profile, raw))

    def test_header_alias_and_width_checks_retain_selected_declarations(self):
        self.profile['spec'].update(kit='gcc336-i386', compiler='g++-3.3')
        data = (b'#if DEDICATED\nusing Value=real::Type;\n#else\nusing Value = float;\n#endif\n'
                b'#if defined(_M_IX86)\nstatic_assert(sizeof(Value) == 4, "other");\n'
                b'#elif defined(__i386__)\nstatic_assert(sizeof(Value) == 12, "linux");\n#endif\n')
        result = auto_dedicated.header(self.profile, data)
        self.assertEqual(result, b'typedef real::Type Value;\nstatic_assert(sizeof(Value) == 12, "linux");\n')
        name = 'lib/Widget.h'
        graph = type_inventory.graph({name: data})
        draft, _, errors = header_drafts.discovery(name, result, graph, linux_ia32=True, dedicated=True)
        self.assertFalse(errors)
        self.assertIn(b'sizeof(Value) == 12', draft)
        check = b'static_assert(sizeof(Value) == 12, "x86");\n'
        both = b'#if defined(_M_IX86) || defined(__i386__)\n'+check+b'#endif\n'
        self.assertEqual(auto_dedicated.header(self.profile, both), check)
        self.assertIsNone(auto_dedicated.header(self.profile, both.replace(check, b'int field;\n')))
        for bad in (data.replace(b'Value =', b'Other ='), data.replace(b'float;', b'float; int field;'),
                    data.replace(b'float;', b'auto;'),
                    data.replace(b'sizeof(Value) == 4', b'run()'), data.replace(b'__i386__', b'__LP64__')):
            self.assertIsNone(auto_dedicated.header(self.profile, bad))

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

    def test_server_initializers_and_width_use_verified_companion_headers(self):
        self.profile['spec'].update(kit='gcc336-i386', compiler='g++-3.3')
        guard = b'#if DEDICATED && !defined(_MSC_VER)\n'
        self.path = auto_dedicated._SUPPLY
        body = b''.join(b'Vec3 '+name+b' = { x, y, z };\n'
                        for name in (b'position', b'rayEnd', b'hitPoint', b'rotation'))
        data = guard+body+b'#endif\n'
        vector = b'struct Vec3 { Vec3(float, float, float); };\n'
        with (patch.object(auto_dedicated, '_SUPPLY_SHA', sha256(data).hexdigest()),
              patch.object(auto_dedicated, '_VECTOR_SHA', sha256(vector).hexdigest())):
            pinned = {'Math/Vec3.h': vector}
            result = self.project(data, pinned)[self.path]
            self.assertEqual(result.count(b'( x, y, z );'), 4)
            self.assertIn(body, self.project(data, {})[self.path])
            self.assertIn(body, self.project(data+b'\n', pinned)[self.path])
        self.path = auto_dedicated._HEIGHTMAP
        code = b'const std::uint32_t n = std::uint32_t(1);\n'
        data = guard+code+b'#endif\n'
        header = b'#include <stdint.h>\n'
        with (patch.object(auto_dedicated, '_HEIGHTMAP_SHA', sha256(data).hexdigest()),
              patch.object(auto_dedicated, '_X87_SHA', sha256(header).hexdigest())):
            pinned = {'Platform/X87Compat.h': header}
            self.assertIn(b'const ::uint32_t n = ::uint32_t(1);', self.project(data, pinned)[self.path])
            self.assertIn(code, self.project(data, {})[self.path])
            self.assertIn(code, self.project(data+b'\n', pinned)[self.path])

    def test_linux_assignment_setter_requires_the_same_argument_and_type(self):
        self.profile['spec'].update(kit='gcc336-i386', compiler='g++-3.3')
        active = b'    void setPosition(const Math::Vec3& value)\n    {\n        m_position = value;\n    }\n'
        data = b'#if !DEDICATED\n    void setPosition(Math::Vec3 value);\n#else\n'+active+b'#endif\n'
        self.assertEqual(auto_dedicated.header(self.profile, data), active)
        for old, bad in ((b'setPosition', b'setHeading'), (b'Math::Vec3', b'Math::Vec4'),
                         (b'm_position = value;', b'm_position = value; run();'),
                         (b'm_position = value;', b'm_position = other;')):
            self.assertIsNone(auto_dedicated.header(self.profile, data.replace(active, active.replace(old, bad))))

    def test_platform_headers_with_bodies_or_virtual_order_require_exact_content(self):
        self.profile['spec'].update(kit='gcc336-i386', compiler='g++-3.3')
        inputs = (
            ('_TICK_SHA', b'#if DEDICATED && !defined(_MSC_VER)\nreturn ticks(s);\n'
                          b'#elif DEDICATED\nreturn other(s);\n#else\nreturn 0;\n#endif\n', b'return ticks(s);\n'),
            ('_SOLDIER_SHA', b'#if defined(_MSC_VER)\nvirtual int get(int) = 0;\n#endif\n'
                             b'virtual int get(bool) = 0;\n#if defined(_MSC_VER)\n#else\n'
                             b'virtual int get(int) = 0;\n#endif\n',
                             b'virtual int get(bool) = 0;\nvirtual int get(int) = 0;\n'),
            ('_SAMPLE_SHA', b'#if DEDICATED\nusing RandomSample = bf2x87::Real;\nvoid sample() {}\n'
                            b'#else\nusing RandomSample = float;\n#endif\n',
                            b'typedef bf2x87::Real RandomSample;\nvoid sample() {}\n'))
        for pin, raw, expected in inputs:
            with self.subTest(pin=pin), patch.object(auto_dedicated, pin, sha256(raw).hexdigest()):
                self.assertEqual(auto_dedicated.header(self.profile, raw), expected)
                self.assertIsNone(auto_dedicated.header(self.profile, raw+b'\n'))

    def test_nested_precision_selection_needs_both_pins(self):
        self.profile['spec'].update(kit='gcc336-i386', compiler='g++-3.3')
        self.path = 'Game/Utility/Vars.cpp'
        raw = (b'#if DEDICATED && !defined(_MSC_VER)\n#if defined(BF2X87_NATIVE_EXTENDED)\n'
               b'return x;\n#else\nreturn y;\n#endif\n#else\nreturn z;\n#endif\n')
        with (patch.object(auto_dedicated, '_VARS_SHA', sha256(raw).hexdigest()),
              patch.object(auto_dedicated, '_X87_SHA', sha256(b'known').hexdigest())):
            self.assertFalse(self.project(raw, {}))
            pinned = {'Platform/X87Compat.h': b'known'}
            self.assertFalse(self.project(raw+b'\n', pinned))
            data = self.project(raw, pinned)[self.path]
            self.assertEqual(data.count(b'\n'), raw.count(b'\n'))
            self.assertEqual(data.strip(), b'return y;')

    def test_ia32_assertion_projection_keeps_only_valid_checked_groups(self):
        self.profile['spec'].update(kit='gcc336-i386', compiler='g++-3.3')
        condition = b'#if defined(_MSC_VER) && defined(_M_IX86)\n'
        windows = b'static_assert(sizeof(A) == 4, "other");\n'
        linux = b'static_assert(sizeof(A) == 8, "here");\n'
        raw = condition+windows+b'#elif defined(__i386__)\n'+linux+b'#endif\n'
        self.assertEqual(auto_dedicated.header(self.profile, raw), linux)
        self.assertEqual(auto_dedicated.header(self.profile, b'class A;\n'+condition+windows+b'#endif\n'), b'class A;\n')
        converted = self.project(raw)[self.path]
        self.assertIn(b'typedef char check_', converted)
        self.assertIn(b'[(sizeof(A) == 8) ? 1 : -1]', converted)
        self.assertEqual(converted.count(b'\n'), raw.count(b'\n'))
        for bad in (raw.replace(linux, b'int field;\n'), raw.replace(windows, b'void call();\n'),
                    raw.replace(linux, linux.replace(b'(A)', b'(B)')), raw.replace(b'__i386__', b'__arm__')):
            self.assertFalse(self.project(bad))
        self.profile['spec']['options'].append('-m64')
        self.assertFalse(self.project(raw))

    def test_only_unmodified_direct_extended_calls_get_explicit_types(self):
        self.profile['spec'].update(kit='gcc336-i386', compiler='g++-3.3')
        raw = (b'#if DEDICATED && !defined(_MSC_VER)\n'
               b'const auto result = bf2x87::mul(bf2x87::wide(a), b);\n#endif\n')
        pinned = {'Platform/X87Compat.h': b'verified'}
        with patch.object(auto_dedicated, '_X87_SHA', sha256(b'verified').hexdigest()):
            self.assertIn(b'const bf2x87::Real result =', self.project(raw, pinned)[self.path])
            self.assertFalse(self.project(raw))
            for bad in (raw.replace(b');', b') != 0;'), raw.replace(b');', b'), other = 0;'),
                        raw.replace(b'::mul', b'::less'), raw.replace(b'::mul', b'::store')):
                self.assertFalse(self.project(bad, pinned))

    def test_cell_range_conversion_requires_pinned_map_types_and_both_inputs(self):
        self.profile['spec'].update(kit='gcc336-i386', compiler='g++-3.3')
        self.path = 'Physics/MaterialManager.cpp'
        raw = b'#if defined(_MSC_VER)\n__debugbreak();\n#else\nabort();\n#endif\n'
        for field in (b'effect', b'decal', b'sound'):
            raw += (b'for (const auto& '+field+b' : cell->m_'+field+b'Templates)\n'
                    b'    if ('+field+b'.second) output('+field+b'.first);\n')
        self.files['Physics/MMCell.h'] = b'cell'
        with (patch.object(auto_dedicated, '_MATERIAL_SHA', sha256(raw).hexdigest()),
              patch.object(auto_dedicated, '_CELL_SHA', sha256(b'cell').hexdigest())):
            converted = self.project(raw)[self.path]
            self.assertIn(b'abort();', converted)
            self.assertEqual(converted.count(b'::const_iterator'), 3)
            self.assertIn(b'MMCell::CellSound>::const_iterator sound', converted)
            self.assertIn(b'if (effect->second) output(effect->first);', converted)
            self.assertNotIn(b'auto', converted)
            self.assertFalse(self.project(raw+b'\n'))
            self.files['Physics/MMCell.h'] += b'\n'
            self.assertFalse(self.project(raw))
