"""Isolated C++98 proposal for the collision geometry's nested type identity."""
from hashlib import sha256

from . import comparison
from .config import ReconError


UNIT = '33:3739'
SYMBOL = '33:57361'
MESH = 'src/Physics/CollisionMeshTemplate.h'
GEOMETRY = 'src/Physics/CollisionGeometry.h'
PINS = {
    MESH: '6993d09ed65b103a4939ab364482f10380b71553557406c58444ac9eba55edbb',
    GEOMETRY: 'cf6aa748db25fda086a0d0f8a2c8e68544cd027f58f6711b03d9d70ce875dc61',
}


def geometry(files: dict[str, str]) -> dict[str, str]:
    """Return just the two proposed headers, leaving all existing callers intact.

    The linked vector operations name CollisionMeshTemplate::Geom. Follow the
    adjacent Lod pattern, keeping CollisionGeom as a typedef for existing bodies.
    """
    for path, pin in PINS.items():
        if not isinstance(files.get(path), str) or sha256(files[path].encode()).hexdigest() != pin:
            raise ReconError('expected pinned collision header '+path)
    result = {path: files[path] for path in PINS}
    for path, before, after in (
        (MESH, '\nstruct CollisionGeom;\n', '\n'),
        (MESH, '    struct Lod;\n', '    struct Lod;\n    struct Geom;\n'),
        (MESH, 'std::vector<CollisionGeom> m_lods;', 'std::vector<Geom> m_lods;'),
        (MESH, 'typedef CollisionMeshTemplate::Lod CollisionLod;\n',
               'typedef CollisionMeshTemplate::Lod CollisionLod;\ntypedef CollisionMeshTemplate::Geom CollisionGeom;\n'),
        (GEOMETRY, '\nstruct CollisionGeom\n{', '\nstruct CollisionMeshTemplate::Geom\n{'),
    ):
        if result[path].count(before) != 1:
            raise ReconError('ambiguous collision declaration in '+path)
        result[path] = result[path].replace(before, after)
    for text in result.values():
        comparison.style(text, header=True)
    return result
