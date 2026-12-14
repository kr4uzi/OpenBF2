"""Test the linked order of the ia32 mesh definitions in their complete unit."""
from hashlib import sha256

import geometry_source_edits
import vector_source_edits

MESH = 'Physics/CollisionMeshTemplate.cpp'
SOURCE = '8da33091e18e4308e1a8446031c80018d4a156141dc93bfdf7532a826496d12e'

# Each range covers complete definitions, including their associated comments.
# The linked address order starts with the constructor and destructor family.
# Keep both anonymous namespaces before the first debug mesh call.
ORDER = (
    (1, 75), (96, 102), (196, 428), (1027, 1029), (103, 114),  # setVersionToLoad, load, verify
    (813, 886), (478, 491), (178, 179), (1099, 1133),          # buildEdgeInfo through save
    (76, 95), (133, 137), (142, 153), (138, 141), (115, 132),  # const getValidLod first
    (180, 195), (492, 520), (597, 613), (757, 783), (893, 931),
    (1030, 1098), (1014, 1026), (1231, 1384), (1134, 1230),    # distance and adjacency
    (154, 177), (429, 477), (784, 812), (614, 756), (521, 596),
    (887, 892), (932, 940), (954, 1013), (941, 953), (1385, 1387),
)


def ordered(text):
    if sha256(text.encode()).hexdigest() != SOURCE:
        raise ValueError('changed mesh input')
    lines = text.splitlines(keepends=True)
    indices = [i for start, end in ORDER for i in range(start-1, end)]
    if sorted(indices) != list(range(len(lines))):
        raise ValueError('mesh definition order must cover every line once')
    return ''.join(lines[i] for i in indices)


def apply(sources):
    vector_source_edits.apply(sources)
    text = ordered(sources[MESH])
    first = text.index('    l->vertices.push_back(v);', text.index('::addVertex('))
    last = text.index('\n}', first)
    text = text[:first]+'''    l->vertices.push_back(Vec3(v.x, v.y, v.z));
    l->boundingBox.expand(v);'''+text[last:]

    # The palette is static data. Constructing the entire array dynamically
    # would consume BSS and displace the guard for the local index count.
    palette = 'static const Vec3 collisionDebugColors[10] = {'
    sources[MESH] = text.replace(palette, '''struct DebugColor
{
    float x, y, z;
    operator Vec3() const { return Vec3(x, y, z); }
};
static const DebugColor collisionDebugColors[10] = {''')
    geometry_source_edits.construct_vectors(sources)
    vector = 'Math/Vec3.h'
    copy = '    Vec3(const Vec3& v) : x(v.x), y(v.y), z(v.z) {}'
    if sources[vector].count(copy) != 1:
        raise ValueError('unexpected vector copy constructor')
    sources[vector] = sources[vector].replace(copy, copy+'''
    Vec3& operator=(const Vec3& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }''')
