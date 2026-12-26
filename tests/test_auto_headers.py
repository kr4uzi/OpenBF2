"""Header overlays are proposals only. No production or compiler input is needed."""
import unittest

from recon.auto_headers import propose
from recon.comparison import style


PATH = 'src/tools/Thing.h'
SHARED = 'src/Common.h'


def header(code, name='THING_H'):
    return (f'#ifndef {name}\n#define {name}\n'+code+'\n#endif\n').encode()


class HeaderProposals(unittest.TestCase):
    def test_only_compared_dependencies_are_added_and_replay_is_idempotent(self):
        text = header('#include "../Common.h"\n#include <list>\n// old log\n'
                      'const char* name = "/* literal */";\nstruct Thing { int/**/field; };')
        common = header('struct Entry {};', 'COMMON_H')
        live = {'src/existing.cpp': b'untouched'}
        queue = {PATH: text, SHARED: common, 'src/unread.h': b'#error unrelated'}
        original = live.copy(), queue.copy()
        result = propose(live, queue, [SHARED, PATH, PATH])
        self.assertEqual((live, queue), original)
        self.assertFalse(result['conflicts'])
        self.assertEqual(result['changes'].keys(), {PATH, SHARED})
        self.assertEqual(result['changes'][SHARED], common)
        self.assertNotIn(b'old log', result['changes'][PATH])
        self.assertIn(b'"/* literal */"', result['changes'][PATH])
        self.assertIn(b'int field;', result['changes'][PATH])
        self.assertEqual(propose(live | result['changes'], queue, {PATH, SHARED}),
                         dict(reused=sorted([PATH, SHARED]), changes={}, conflicts={}))

    def test_client_reduction_is_explicit_and_declaration_only(self):
        for condition in ('!DEDICATED', '(defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED'):
            text = header('#if '+condition+'\n// details\nbool client(const char*);\n#endif\nint server();')
            for dedicated in (False, 'true', 1):
                self.assertIn(PATH, propose({}, {PATH: text}, [PATH], dedicated=dedicated)['conflicts'])
            result = propose({}, {PATH: text}, [PATH], dedicated=True)
            self.assertEqual(result['changes'], {PATH: header('int server();')})
        for contents in ('int client() {}', 'class C {};', '#else\nint server();', '#define FLAG 1'):
            text = header('#if !DEDICATED\n'+contents+'\n#endif')
            self.assertIn(PATH, propose({}, {PATH: text}, [PATH], dedicated=True)['conflicts'])

    def test_narrow_same_interface_reuses_live_bytes_without_extra_guard(self):
        declaration = 'class Root { public: virtual int value() = 0; };'
        live = header('namespace scope {\n'+declaration+'\n}')
        queued = header('namespace scope {\n#ifndef SECONDARY\n#define SECONDARY\n'+
                        declaration.replace(' = ', '=')+'\n#endif\n}')
        result = propose({PATH: live}, {PATH: queued}, [PATH])
        self.assertEqual(result, dict(changes={}, reused=[PATH], conflicts={}))
        self.assertIn(PATH, propose({}, {PATH: queued}, [PATH])['conflicts'])
        result = propose({PATH: live}, {PATH: queued.replace(b'int value', b'bool value')}, [PATH])
        self.assertIn(PATH, result['conflicts'])
        self.assertEqual(result['changes'], {})

    def test_merge_only_missing_namespace_constants_and_preserve_prior_text(self):
        live = header('namespace a {\nextern const unsigned int Root; // existing\n}')
        queued = header('namespace a {\nextern const unsigned int Root;\nnamespace detail {\n'
                        'const unsigned int Flag = 0x10u;\nconst bool Enabled = true;\n}\n}')
        result = propose({PATH: live}, {PATH: queued}, [PATH])
        self.assertEqual(result['conflicts'], {})
        changed = result['changes'][PATH]
        self.assertTrue(changed.startswith(live.split(b'\n#endif')[0]))
        self.assertEqual(changed.count(b'Root;'), 1)
        self.assertIn(b'namespace a {\nnamespace detail {', changed)
        self.assertIn(b'const unsigned int Flag = 0x10u;', changed)
        self.assertIn(b'const bool Enabled = true;', changed)
        self.assertLess(changed.index(b'Flag ='), changed.index(b'Enabled ='))
        style(changed.decode(), header=True)
        self.assertEqual(propose({PATH: changed}, {PATH: queued}, [PATH])['reused'], [PATH])

    def test_reopened_namespace_preserves_the_measured_constant_order(self):
        live = header('namespace a { const int Old = 1; }')
        queued = header('namespace a { const int Tail = 3; }\nnamespace b { const int Middle = 8; }\n'
                        'namespace a { const int Old = 1; const int First = 4; }')
        result = propose({PATH: live}, {PATH: queued}, [PATH])
        merged = result['changes'][PATH]
        self.assertTrue(merged.startswith(live.split(b'\n#endif')[0]))
        self.assertLess(merged.index(b'Tail'), merged.index(b'Middle'))
        self.assertLess(merged.index(b'Middle'), merged.index(b'First'))
        self.assertEqual(propose({PATH: merged}, {PATH: queued}, [PATH])['reused'], [PATH])

    def test_constant_conflicts_overflow_and_extra_code_cannot_modify_existing(self):
        live = header('namespace a { const int A = 1; }')
        for code in ('const int A = 2;', 'const unsigned int A = 1;', 'extern const int A;',
                     'const int B = 2147483648;', 'const int B = call();',
                     'const int B = 1; const int B = 1;', 'int B;', 'void f() {}'):
            with self.subTest(code=code):
                result = propose({PATH: live}, {PATH: header('namespace a { '+code+' }')}, [PATH])
                self.assertIn(PATH, result['conflicts'])
                self.assertEqual(result['changes'], {})

    def test_broad_catalog_attempts_existing_narrow_header_without_copying_registry(self):
        live = header('namespace a { const int A = 1; }')
        many = ''.join(f'const int B{i} = {i};\n' for i in range(100))
        queued = header('namespace a { const int A = 1; '+many+'}')
        self.assertEqual(propose({PATH: live}, {PATH: queued}, [PATH]),
                         dict(changes={}, reused=[PATH], conflicts={}))

    def test_unsafe_paths_aliases_and_unverified_includes(self):
        for path in ('src/../bad.h', 'src/./bad.h', 'src//bad.h', '/src/core.h', 'include/core.h',
                     'src/.git/config.h', 'src/bad.cpp', 'src/evil\\dir.h', 'src/bad\nname.h'):
            with self.subTest(path=path):
                self.assertIn(path, propose({}, {path: header('struct A {};')}, [path])['conflicts'])
        for existing in ('src/tools/thing.h', 'src/tools', 'src/TOOLS', PATH+'/child'):
            result = propose({existing: b'old'}, {PATH: header('struct A {};')}, [PATH])
            self.assertIn(PATH, result['conflicts'])
        for directive in ('"../Common.h"', '"../../private.h"', '"/etc/data.h"', '<../private.h>',
                          '"a\\b.h"', '"one.h" "another.h"', 'HEADER', ''):
            result = propose({SHARED: b'live'}, {PATH: header('#include '+directive)}, [PATH])
            self.assertIn(PATH, result['conflicts'])

    def test_unsafe_or_missing_contents(self):
        self.assertIn(PATH, propose({}, {}, [PATH])['conflicts'])
        for contents in (b'', b'\xff', b'// comment only', b'int n;\x00',
                         header('#pragma pack(1)'), header('#define MACRO(X) X'),
                         header('inline void f() { asm("nop"); }'), header('int x __attribute__((used));'),
                         header('constexpr int a = 1;'), header('#if __GNUC__\nint x;\n#endif'),
                         header('struct A { int x;'), header('int items[2);'),
                         header('/* recon:x */'), header('int x; // note\\\nint y;')):
            result = propose({}, {PATH: contents}, [PATH])
            self.assertIn(PATH, result['conflicts'])
            self.assertFalse(result['changes'])

    def test_action_inputs_retain_compared_fields_without_unrelated_implementations(self):
        from recon.auto_headers import owner_inputs
        from recon.config import ReconError

        path = 'src/Game/GameLogic/ActionBuffer.cpp'
        layout = 'src/IO/Input/Input.h'
        player = 'src/Game/Common/PlayerAction.h'
        queue = {name: b'// unrelated' for name in ('src/Platform/X87Compat.h', 'src/Core/IBase.h',
                                                    'src/Game/Common/PlayerActionArithmetic.h')}
        queue.update({path: b'void f() {}', path[:-4]+'.h': header('struct A {};'),
                      player: header('#include "PlayerActionArithmetic.h"\n'
                                     'ActionAxisResult convertAxisToInternalResolution(float value);\n'
                                     'struct PlayerAction {};'),
                      layout: header('namespace dice {\nnamespace hfe {\nnamespace io {\n'
                                     'class Device {};\nenum PlayerInputMap { PIYaw = 0 };\n'
                                     'template <class T, unsigned int N>\nclass Input\n{\npublic:\n'
                                     'float inputs[N];\nunsigned long long mappingFlags;\n'
                                     'unsigned int dword0;\nunsigned int dword1;\nunsigned char flag;\n'
                                     'unsigned char byte1;\nunsigned char byte2;\nunsigned char byte3;\n'
                                     'void setInputIsMapped(T, bool);\n};\n}\n}\n}')})
        result = owner_inputs(path, queue)
        self.assertEqual(result.keys(), {layout, player, path, path[:-4]+'.h'})
        self.assertNotIn(b'Device', result[layout])
        self.assertNotIn(b'ActionAxisResult', result[player])
        self.assertIn(b'unsigned int dword0;', result[layout])
        self.assertEqual(owner_inputs('src/Another.cpp', queue), queue)
        queue[layout] = queue[layout].replace(b'float', b'double')
        with self.assertRaisesRegex(ReconError, 'layout'):
            owner_inputs(path, queue)
