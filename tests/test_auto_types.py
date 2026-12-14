"""Synthetic pinned include receipts and C++98 diagnostics for isolated trials."""
from hashlib import sha256
import unittest

from recon import auto_types, type_declarations


OWNER = 'src/Mesh.h'
RECORDS = 'src/Records.h'
VECTOR = 'src/Vector.h'
ITEM = {'prototype': 'demo::ShapeMesh::clear()'}
EVIDENCE = ['std::vector<demo::ShapeMesh::Part, std::allocator<demo::ShapeMesh::Part> >::erase(int)']
TARGET = 'demo::ShapeMesh::Part'
MESH = '''namespace demo {
struct ShapePart;
class ShapeMesh
{
public:
    struct Edge;
    void clear();
    std::vector<ShapePart> parts;
};
typedef ShapeMesh::Edge ShapeEdge;
}
'''
PARTS = '''#include "Mesh.h"
namespace demo {
struct ShapePart
{
    int keys[5];
    std::vector<ShapeEdge*> edges;
};
}
'''
POINT = '''namespace demo {
struct Position
{
    float x, y;
    Position(float a, float b) : x(a), y(b) {}
};
}
'''
BODY = '''{
    Position p;
    Position q;
    float s = 2.0f;
    p *= s;
    p += q;
    return p;
}'''
ERRORS = ["""error: no match for 'operator
   *=' in 'p *= s'
error: no match for 'operator +=' in 'p += q'"""]


def pinned(files):
    return dict(state='different', dependencies={
        '/checkout/'+k: dict(path='/checkout/'+k, sha256=sha256(v.encode()).hexdigest())
        for k, v in files.items()})


class Proposals(unittest.TestCase):
    def setUp(self):
        self.files = {OWNER: MESH, RECORDS: PARTS, VECTOR: POINT}

    def propose(self, *, request='struct Part;', evidence=EVIDENCE, report=None, **kwargs):
        return auto_types.proposals(self.files, ITEM, report or pinned(self.files),
                                    request=request, evidence=iter(evidence), **kwargs)

    def test_nested_type_uses_linked_specialization_without_copying_request(self):
        before = self.files.copy()
        result, = self.propose(request='struct Part;\n#error never_include_this\n')
        self.assertEqual(self.files, before)
        self.assertEqual((result['type'], result['kind']), (TARGET, 'nested'))
        changes = result['changes']
        self.assertEqual(changes.keys(), {OWNER, RECORDS})
        self.assertIn('struct Part;', changes[OWNER])
        self.assertIn('std::vector<Part> parts;', changes[OWNER])
        self.assertIn('typedef ShapeMesh::Part ShapePart;', changes[OWNER])
        self.assertNotIn('struct ShapePart;', changes[OWNER])
        self.assertEqual(changes[RECORDS], PARTS.replace('ShapePart', 'ShapeMesh::Part'))
        self.assertNotIn('never_include_this', str(changes))
        self.assertEqual(type_declarations.analyze(changes[RECORDS])['declarations'][0]['name'], TARGET)
        self.files.update(changes)
        self.assertEqual(self.propose(), [])

    def test_trigger_may_be_structured_request_or_missing_type_error(self):
        expected = self.propose()
        self.assertTrue(expected)
        for opts in [dict(request='HEADER REQUEST {"type":"demo::ShapeMesh::Part","reason":"missing"}'),
                     dict(request='', diagnostics=["error: 'Part' does not name a type"])]:
            self.assertEqual(self.propose(**opts), expected)
        for opts in [dict(request=''), dict(request='struct SomethingElse;'), dict(evidence=[]),
                     dict(evidence=EVIDENCE+['std::vector<demo::ShapeMesh::Edge>::erase()']),
                     dict(evidence=['std::vector<demo::ShapeMesh::Part*>::erase()']),
                     dict(evidence=['demo::ShapeMesh::Part::clear()'])]:
            self.assertEqual(self.propose(**opts), [])

    def test_unique_pinned_complete_definitions_required(self):
        old = pinned(self.files)
        self.assertEqual(self.propose(report=dict(old, state='exact')), [])
        self.files[RECORDS] += ' '
        self.assertEqual(self.propose(report=old), [])
        for text in (PARTS*2, PARTS.replace('int keys[5];', 'void fn() {}'),
                     PARTS.replace('struct ShapePart\n{', '/*\nstruct ShapePart\n{ */\nstruct ShapePart {'),
                     '#if ENABLED\n'+PARTS+'#endif\n', PARTS.replace('namespace demo', 'namespace other')):
            self.files[RECORDS] = text
            self.assertEqual(self.propose(), [])
        self.files[RECORDS] = PARTS
        del old['dependencies']['/checkout/'+RECORDS]
        self.assertEqual(self.propose(report=old), [])

    def test_compile_diagnostics_drive_typed_arithmetic_only(self):
        result, = self.propose(request='', diagnostics=ERRORS, failed_body=BODY)
        self.assertEqual((result['type'], result['kind']), ('demo::Position', 'arithmetic'))
        self.assertEqual(result['changes'].keys(), {VECTOR})
        header = result['changes'][VECTOR]
        self.assertIn('Position& operator*=(float scale)', header)
        self.assertIn('x *= scale;', header)
        self.assertIn('Position& operator+=(const Position& rhs)', header)
        self.assertIn('y += rhs.y;', header)
        self.assertNotIn('operator-(', header)
        self.assertNotIn('p *= s;', header)

    def test_binary_operator_requires_matching_constructor(self):
        opts = dict(request='', diagnostics=["error: no match for 'operator- ' in 'p - q'"],
                    failed_body='{ Position p; Position q; return p - q; }')
        result, = self.propose(**opts)
        self.assertIn('Position(x - rhs.x, y - rhs.y)', result['changes'][VECTOR])
        self.files[VECTOR] = POINT.replace('Position(float a, float b)', 'Position(int a, int b)')
        self.assertEqual(self.propose(**opts), [])

    def test_negated_scaled_temporary_checks_constructor_array_and_scale(self):
        self.files['src/Basis.h'] = 'namespace demo { struct Basis { float entries[4]; }; }'
        body = '''{
    Position direction;
    const float distance = length();
    const Basis& frame = basis();
    direction = -Position(frame.entries[2], frame.entries[3]) * distance;
}'''
        message = """error: no match for 'operator-
   ' in '-Position(frame->demo::Basis::entries[2],
   frame->demo::Basis::entries[3])'"""

        def trial(code=body, diagnostic=message):
            return self.propose(request='', diagnostics=[diagnostic], failed_body=code)

        proposal, = trial()
        text = proposal['changes'][VECTOR]
        self.assertIn('Position operator-() const', text)
        self.assertIn('return Position(-x, -y);', text)
        self.assertIn('Position operator*(float scale) const', text)
        self.assertNotIn('operator*=', text)
        self.assertNotIn('entries', text)
        for before, after in [('float distance', 'int distance'), ('Position direction', 'Basis direction'),
                              ('Basis& frame', 'Other& frame'), ('entries[2]', 'entries[1]'),
                              ('-Position', 'Position'), ('* distance', '* distance + 1')]:
            self.assertEqual(trial(body.replace(before, after)), [])
        self.assertEqual(trial(diagnostic=message.replace('demo::', 'other::')), [])
        self.assertEqual(trial(body.replace('[3]', '[4]'), message.replace('[3]', '[4]')), [])
        self.files['src/Basis.h'] = self.files['src/Basis.h'].replace('float', 'double')
        self.assertEqual(trial(), [])

    def test_scale_assignment_matches_typed_receiver_and_numeric_literal(self):
        body = '{ Position p; p *= -1.0f; }'
        message = "error: no match for 'operator *=' in 'p *= -1.0e+0'"

        def trial(code):
            return self.propose(request='', diagnostics=[message], failed_body=code)

        proposal, = trial(body)
        self.assertIn('Position& operator*=(float scale)', proposal['changes'][VECTOR])
        for before, after in [('Position', 'Other'), ('-1.0f', '-1.0'), ('-1.0f', '1.0f'),
                              ('-1.0f', 'scale'), ('p *=', 'q *='), ('p *=', 'obj.p *=')]:
            self.assertEqual(trial(body.replace(before, after)), [])

    def test_unsupported_or_unbound_arithmetic_is_skipped(self):
        no_ops = BODY.replace('p *= s;', '').replace('p += q;', '')
        for body in ('', BODY.replace('Position p;', 'Unknown p;'), no_ops,
                     BODY.replace('p *= s;', 'asm("x");'), BODY+'\n#error invalid'):
            self.assertEqual(self.propose(request='', diagnostics=ERRORS, failed_body=body), [])
        self.assertEqual(self.propose(request='operator+=', diagnostics=[], failed_body=BODY), [])
        for text in [POINT.replace('float x, y;', 'int x, y;'), POINT.replace('float x, y;', 'float x, y, h;'),
                     POINT.replace('float x, y;', 'float x, y; void operator+=(Position);')]:
            self.files[VECTOR] = text
            self.assertEqual(self.propose(request='', diagnostics=ERRORS, failed_body=BODY), [])
