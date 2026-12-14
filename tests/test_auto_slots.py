"""Offline checks for source-preserving worker body locations."""
from hashlib import sha256
from pathlib import Path
import re
import tempfile
from types import SimpleNamespace
import unittest

from recon.auto_slots import declarations, dependency_hints, map_slots, used_fields
from recon.comparison import Unit


class AutoSlots(unittest.TestCase):
    def locate(self, text, symbols):
        marked, slots, missing = map_slots(text, symbols)
        self.assertEqual(symbols.keys(), slots.keys() | missing.keys())
        self.assertFalse(slots.keys() & missing.keys())
        self.assertTrue(all(missing.values()))
        self.assertEqual(len(set(slots.values())), len(slots))
        self.assertEqual(marked.count('\n'), text.count('\n'))
        restored = re.sub(r'/\* recon:slot_\d+_\d+ \*/ | /\* end:slot_\d+_\d+ \*/', '', marked)
        self.assertEqual(restored, text)
        self.assertEqual((marked, slots, missing), map_slots(text, dict(reversed(symbols.items()))))
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)/'source.cpp'
            data = marked.encode()
            path.write_bytes(data)
            unit = SimpleNamespace(source_root=path.parent, source=path.name,
                                   inputs={path.name: sha256(data).hexdigest()},
                                   record={'bodies': slots})
            bodies = {}
            for sid in slots:
                unit.task = {'symbol': sid}
                body = Unit.body(unit)
                self.assertEqual(Unit.body(unit, body), data)
                bodies[sid] = body.decode()
        return bodies, missing

    def test_qualified_overloads_and_const(self):
        text = '''#include "entry.h"
namespace demo { namespace io {
int Sample::find(int value) { return 1; } int Sample::find(unsigned value) { return 2; }
int Sample::find(int value) const { return 3; }
int Sample::find(const Record& r, io::Stream* s) const
{
    if (s) { return 4; }
    return 0;
}
} }
'''
        bodies, missing = self.locate(text, {
            '33:1': 'demo::io::Sample::find(unsigned int)',
            '33:2': 'demo::io::Sample::find(int)',
            '33:3': 'demo::io::Sample::find(int) const',
            '33:4': 'demo::io::Sample::find(demo::io::Record const&, demo::io::Stream*) const',
            '33:5': 'other::Sample::find(int)',
            '33:6': 'demo::io::Sample::find(double)',
            '33:7': 'demo::io::Sample::find(demo::io::Record&, demo::io::Stream*) const',
        })
        self.assertEqual(bodies['33:1'], '{ return 2; }')
        self.assertEqual(bodies['33:2'], '{ return 1; }')
        self.assertEqual(bodies['33:3'], '{ return 3; }')
        self.assertIn('return 4;', bodies['33:4'])
        self.assertEqual(set(missing), {'33:5', '33:6', '33:7'})

    def test_aliases_ordinary_operators_and_free_functions(self):
        text = '''namespace shortname = ::outer::space;
namespace other = shortname;
int other::Table::value(shortname::Node* p) { return p->id; }
namespace outer {
namespace space {
Table Table::operator*(const Table& b) const { return b; }
bool advance(Origin, unsigned int& count) { return count != 0; }
}
}
std::vector<int>& all(const std::string& title) { return entries; }
'''
        bodies, missing = self.locate(text, {
            '1:1': 'outer::space::Table::value(outer::space::Node*)',
            '1:2': 'outer::space::Table::operator*(outer::space::Table const&) const',
            '1:3': 'outer::space::advance(outer::space::Origin, unsigned int&)',
            '1:4': 'all(std::basic_string<char, std::char_traits<char>, std::allocator<char> > const&)',
        })
        self.assertEqual(missing, {})
        self.assertEqual(len(bodies), 4)

    def test_no_ctors_destructors_thunks_or_multiple_claims(self):
        text = '''Thing::Thing() {}
Thing::~Thing() {}
void Thing::step() {}
void Thing::touch(unsigned int index) {}
void Thing::again() {}
void Thing::again() {}
'''
        bodies, missing = self.locate(text, {
            '1:1': 'Thing::Thing()', '1:2': 'Thing::~Thing()', '1:3': 'Thing::~Thing()',
            '1:4': 'non-virtual thunk to Thing::step()', '1:5': 'Thing::step() [clone .isra.3]',
            '1:6': 'Thing::touch(unsigned int)', '1:7': 'Thing::touch(unsigned)',
            '1:8': 'Thing::again()', '1:9': 'Thing::step()', 'bad': 'Thing::step()',
        })
        self.assertEqual(bodies, {'1:9': '{}'})
        self.assertIn('multiple', missing['1:6'])
        self.assertIn('ambiguous', missing['1:8'])

    def test_comments_literals_and_nested_scopes_cannot_introduce_definitions(self):
        text = '''// int function() {}
namespace { int anon() { return 7; } }
class Wrap { int nested() { return 3; } };
int function() {
    const char* s = "int other() { }";
    /* } { */
    if (s[0] == '}') { return 5; }
    return 6;
}
int invalid() { asm("nop"); return 0; }
'''.replace('\n', '\r\n')
        bodies, missing = self.locate(text, {
            '7:1': 'function()', '7:2': 'other()', '7:3': 'anon()', '7:4': 'nested()',
            '7:5': 'invalid()', '7:6': 'Wrap::nested()',
        })
        self.assertEqual(set(bodies), {'7:1'})
        self.assertTrue(bodies['7:1'].endswith('return 6;\r\n}'))
        self.assertIn('unsupported', missing['7:5'])

    def test_unsupported_shapes_or_repeated_marking_leave_input_alone(self):
        prototypes = {'5:19': 'run()'}
        plain = 'int run() { return 3; }\n'
        for text in (plain+'}', '{'+plain, '#if ENABLE\n'+plain+'#endif\n',
                     '#define begin {\n'+plain, '#define run\n'+plain, '// escaped\\\n'+plain,
                     '/* unterminated\n'+plain, map_slots(plain, prototypes)[0],
                     'int run(int n) {}', 'int run() const {}', 'int run();'):
            with self.subTest(text=text):
                marked, slots, missing = map_slots(text, prototypes)
                self.assertEqual(marked, text)
                self.assertEqual(slots, {})
                self.assertIn('5:19', missing)


class Declarations(unittest.TestCase):
    def setUp(self):
        self.source = '''namespace demo {
int Box::get(int index, const Item& /* unused */ value) const
{
    return hiddenCall(index);
}
int Box::get() { return unrelatedCall(); }
}
'''
        self.header = '''namespace demo {
class Another { int unrelated; };
class Box : public Parent {
    // PRIVATE_COMMENT
    int index; // +0x04
    char data[12];
    int other() { return secret(); }
};
}
'''
        self.text, slots, _ = map_slots(self.source, {
            '1:1': 'demo::Box::get(int, demo::Item const&) const',
            '1:2': 'demo::Box::get()',
        })
        self.marker = slots['1:1']

    def test_signature_and_header_hints_never_include_bodies(self):
        packet = declarations(self.text, self.marker, self.header)
        self.assertIn('int Box::get(int index, const Item& value) const;', packet)
        self.assertIn('demo::Box', packet)
        self.assertIn('Parent', packet)
        self.assertIn('int index; // +0x4', packet)
        self.assertIn('char data[12];', packet)
        for hidden in ('get()', 'hiddenCall', 'unrelated', 'unused', 'PRIVATE_COMMENT', 'secret', '{', '}'):
            self.assertNotIn(hidden, packet)

    def test_missing_or_ambiguous_owner_and_bounded_large_header(self):
        simple = declarations(self.text, self.marker, '')
        self.assertIn('int index, const Item& value', simple)
        for header in (self.header*2, self.header.replace('demo', 'other')):
            self.assertEqual(declarations(self.text, self.marker, header), simple)
        large = self.header.replace('int index;', ''.join(f'int member{i};\n' for i in range(1000)))
        hints = declarations(self.text, self.marker, large)
        self.assertIn('int member1;', hints)
        self.assertLessEqual(len(hints.encode()), 4096)
        self.assertTrue(hints.endswith(';\n'))

    def test_changed_or_spoofed_markers_rejected(self):
        for text in (self.source, self.text+self.text,
                     self.text.replace('/* recon:'+self.marker+' */', '"/* recon:'+self.marker+' */"'),
                     self.text.replace('/* end:'+self.marker+' */', '')):
            with self.assertRaises(ValueError):
                declarations(text, self.marker, self.header)


class Dependencies(unittest.TestCase):
    CAMERA = '''namespace demo {
class Camera {
    struct Frame {
        Vec3 position;
        float time;
        virtual void log() { int privateLocal; secret(); }
    };
    std::list<Frame> frames;
    struct Other { int unrelated; };
    Other ignored;
};
struct Frame { double wrong; };
struct Vec3 { float x, y, z; };
}
'''
    SIGNATURE = '// Target demo::Camera::writeFrame\nvoid Camera::writeFrame(const Vec3& p);\n'

    def test_scope_and_aggregate_fields_exclude_bodies_and_duplicate_names(self):
        headers = [('camera.h', self.CAMERA), ('other.h', 'struct Clock { double time; };')]
        body = '{ Frame f = {p, frames.front().time}; frames.push_back(f); }'
        result = dependency_hints(body, iter(headers), self.SIGNATURE)
        self.assertIn('demo::Camera::Frame (camera.h)', result)
        self.assertIn('Vec3 position;\nfloat time;', result)
        self.assertIn('float x;\nfloat y;\nfloat z;', result)
        self.assertIn('unverified', result)
        self.assertEqual(result, dependency_hints(body, reversed(headers), self.SIGNATURE))
        for hidden in ('double', 'secret', 'unrelated', 'privateLocal', 'virtual', 'log', '{', '}'):
            self.assertNotIn(hidden, result)

    def test_type_in_owner_container_reaches_sibling_header(self):
        headers = [
            ('mesh.h', 'namespace d { struct Geometry; class Mesh { std::vector<Geometry> items; }; }'),
            ('geom.h', '''namespace d {
struct Geometry {
    std::vector<Lod*> lods;
    int remap[5];
    void reset() { hidden(); }
};
}'''),
            ('other.h', 'struct Unrelated { int size; };'),
        ]
        body = '{ if (items.size()) items[0].lods.clear(); }'
        result = dependency_hints(body, headers, '// Target d::Mesh::shift\nvoid Mesh::shift();\n')
        self.assertIn('d::Geometry (geom.h)', result)
        self.assertIn('std::vector<Lod*> lods;\nint remap[5];', result)
        self.assertNotIn('size', result)
        self.assertNotIn('hidden', result)

    def test_ambiguous_or_conditional_types_and_fake_references(self):
        body = '{ Frame f; }'
        for headers in ([('a.h', self.CAMERA), ('b.h', self.CAMERA)],
                        [('a.h', '#if ENABLED\n'+self.CAMERA+'\n#endif\n')],
                        [('../path.h', self.CAMERA)], [('bad\nname.h', self.CAMERA)]):
            self.assertEqual(dependency_hints(body, headers, self.SIGNATURE), '')
        result = dependency_hints('{ /* Frame */ const char* s = "frames.front().time"; }',
                                  [('a.h', self.CAMERA)], '// Target demo::Camera::tick\nvoid Camera::tick();')
        self.assertEqual(result, '')

    def test_direct_member_fallback_never_scans_locals(self):
        h = '''struct Cache {
    int capacity;
    int size;
    void f() {
        int privateLocal;
    }
};
struct Other { int size; };'''
        body = '{ return p->capacity + p->size + q->privateLocal; }'
        expected = '// cache.h declares int capacity;\n'
        self.assertEqual(used_fields(body, [('cache.h', h)]), expected)
        self.assertEqual(dependency_hints(body, [('cache.h', h)], ''), expected)

    def test_related_type_hints_are_bounded_without_cutting_a_declaration(self):
        headers = [('records.h', ''.join(f'struct R{i} {{ int field{i}; }};' for i in range(150)))]
        body = '{'+''.join(f'R{i} r{i};' for i in range(150))+'}'
        result = dependency_hints(body, headers, '')
        self.assertIn('int field0;', result)
        self.assertNotIn('int field149;', result)
        self.assertLessEqual(len(result.encode()), 4096)
        self.assertTrue(result.endswith(';\n'))
