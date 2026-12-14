"""Offline checks on a private two-header geometry proposal."""
from hashlib import sha256
import unittest
from unittest.mock import patch

from recon import auto_geometry as proposal, auto_slots
from recon.config import ReconError


MESH = '''namespace example {
struct CollisionGeom;
class CollisionMeshTemplate {
public:
    struct Lod;
    std::vector<CollisionGeom> m_lods;
};
typedef CollisionMeshTemplate::Lod CollisionLod;
}
'''
GEOMETRY = '''namespace example {
struct CollisionMeshTemplate::Lod {};
struct CollisionGeom
{
    std::vector<CollisionLod*> records;
    int order[3];
};
}
'''


class Geometry(unittest.TestCase):
    def setUp(self):
        self.files = {proposal.MESH: MESH, proposal.GEOMETRY: GEOMETRY}
        self.pins = {k: sha256(v.encode()).hexdigest() for k, v in self.files.items()}
        self.enterContext(patch.object(proposal, 'PINS', self.pins))

    def test_nested_type_replaces_only_its_declarations(self):
        self.files['mesh.cpp'] = 'void f(CollisionGeom& g) {}'
        original = self.files.copy()
        result = proposal.geometry(self.files)
        self.assertEqual(original, self.files)
        self.assertEqual(result.keys(), self.pins.keys())
        mesh = result[proposal.MESH]
        self.assertNotIn('struct CollisionGeom;', mesh)
        self.assertIn('struct Lod;\n    struct Geom;', mesh)
        self.assertIn('std::vector<Geom> m_lods;', mesh)
        self.assertIn('typedef CollisionMeshTemplate::Geom CollisionGeom;', mesh)
        self.assertEqual(result[proposal.GEOMETRY], GEOMETRY.replace(
            'struct CollisionGeom\n', 'struct CollisionMeshTemplate::Geom\n'))
        hints = auto_slots.dependency_hints('{ m_lods.clear(); }', result.items(),
            '// Target example::CollisionMeshTemplate::clear\nvoid CollisionMeshTemplate::clear();')
        self.assertIn('example::CollisionMeshTemplate::Geom', hints)
        self.assertIn('int order[3];', hints)

    def test_missing_changed_and_repeated_proposals_are_refused(self):
        with self.assertRaisesRegex(ReconError, 'pinned'):
            proposal.geometry(proposal.geometry(self.files))
        for path in self.pins:
            with self.subTest(path=path):
                files = self.files.copy()
                del files[path]
                with self.assertRaisesRegex(ReconError, 'pinned'):
                    proposal.geometry(files)
                files[path] = self.files[path]+' '
                with self.assertRaisesRegex(ReconError, 'pinned'):
                    proposal.geometry(files)

    def test_ambiguous_declaration_even_in_pinned_header(self):
        self.files[proposal.MESH] += '\nstruct CollisionGeom;\n'
        self.pins[proposal.MESH] = sha256(self.files[proposal.MESH].encode()).hexdigest()
        with self.assertRaisesRegex(ReconError, 'ambiguous'):
            proposal.geometry(self.files)
