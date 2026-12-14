"""Source hypotheses from primary virtual slots and the mesh call sites."""
import re


CAMERA_SLOTS = (
    'getTransformation', 'setInterpolatedMode', 'setViewMode', 'getViewMode',
    'isActive', 'setIsActive', 'getPcoId', 'getCameraId', 'setCameraId',
    'prevViewMode', 'setTraceObjectId', 'getTraceObjectId', 'setExternCameraTrans',
    'getExternCameraTrans', 'getToggleMouseLook', 'handleExplosion', 'getActiveFOV',
    'getAllowDynamicLights', 'getAllowDynamicSun', 'getStaticSunDirection',
    'getStaticSunColor', 'getStaticSunDamageColor', 'getInsideDamageFrequency',
    'getInsideDamageThreshold', 'getStaticSunAmbientColor', 'resetCameraView', 'updateCameraView',
)


def camera(text):
    # The primary table starts these additional virtuals at +0x1a0. Leave
    # the separate ICameraObject interface and inherited overrides in place.
    first = text.index('    // ICameraObject, the part')
    middle = text.index('    virtual void init();', first)
    last = text.index('    // Camera virtual surface.', middle)
    end = text.index('    // the per-mode transformation family', last)
    declarations = {}
    for line in (text[first:middle]+text[last:end]).splitlines():
        match = re.search(r'^    virtual .*?\b(\w+)\(', line)
        if match:
            if match[1] in declarations:
                raise ValueError('duplicate camera method '+match[1])
            declarations[match[1]] = line.split('//')[0].rstrip()
    if set(declarations) != set(CAMERA_SLOTS) | {'disableCachedObject'}:
        raise ValueError('changed camera virtual surface')
    ordered = '\n'.join(declarations[name] for name in CAMERA_SLOTS)
    return (text[:first]+ordered+'\n\n'+text[middle:last]
            +declarations['disableCachedObject']+'\n\n'+text[end:])


def mesh(text, exploratory):
    def body(marker, replacement):
        nonlocal text
        if text.count(marker) != 1:
            raise ValueError('expected unique mesh declaration '+marker)
        start = text.index('\n{', text.index(marker))
        end = text.index('\n}', start)
        text = text[:start]+'\n{\n'+replacement+text[end:]

    # size() is unsigned. Negative indices fail the range tests too.
    body('bool CollisionMeshTemplate::isGeomValid(', '''    if (geom < m_lods.size() && !m_lods[geom].lods.empty())
        return true;
    return false;''')
    body('bool CollisionMeshTemplate::isLodValid(', '''    const CollisionGeom& g = m_lods[geom];
    const int slot = g.colRemap[lod];
    if (slot < g.lods.size() && g.lods[slot])
        return true;
    return false;''')
    body('bool CollisionMeshTemplate::verify()', '''    for (int geom = 0; geom < m_lods.size(); ++geom)
    {
        if (!isGeomValid(geom))
            continue;
        if (!isLodValid(geom, 0))
            return false;
    }
    return true;''')
    # In the executable verify precedes the definitions of the predicates.
    start = text.index('bool CollisionMeshTemplate::verify()')
    end = text.index('\n}', start)+2
    before = text.index('// a geom index in range')
    text = text[:before]+text[start:end]+'\n\n'+text[before:start]+text[end:]

    if not exploratory:
        return text
    body('void CollisionMeshTemplate::addVertex(', '''    CollisionLod* l = getValidLod(geom, lod);
    l->vertices.push_back(Vec3(v.x, v.y, v.z));
    l->boundingBox.expand(v);''')
    return text


def apply(sources, exploratory):
    header = 'Game/Objects/Base/Camera.h'
    sources[header] = camera(sources[header])
    base = 'Game/Objects/IObject.h'
    getter = 'virtual unsigned int getObjectCacheID() const;'
    if sources[base].count(getter) != 1:
        raise ValueError('unexpected IObject cache accessor')
    sources[base] = sources[base].replace(getter, getter.replace(' const', ''))
    path = 'Physics/CollisionMeshTemplate.cpp'
    sources[path] = mesh(sources[path], exploratory)
    if exploratory:
        construct_vectors(sources)


def construct_vectors(sources):
    # With an explicit copy constructor the vector insertion helper copies
    # three floats. Converting the old aggregate sites keeps these units C++98.
    name = 'Math/Vec3.h'
    sources[name] = sources[name].replace('    float x, y, z;', '''    Vec3() : x(0), y(0), z(0) {}
    Vec3(float a, float b, float c) : x(a), y(b), z(c) {}
    Vec3(const Vec3& v) : x(v.x), y(v.y), z(v.z) {}
    float x, y, z;''', 1)
    for name in ('Math/Vec3.h', 'Physics/ResponseArithmetic.h', 'Physics/TerrainContactArithmetic.h',
                 'Physics/CollisionMeshTemplate.cpp', 'Game/Objects/Base/Camera.cpp'):
        text = sources[name]
        text = re.sub(r'\bVec3 (\w+)\s*=\s*\{([^{};]+)\};', r'Vec3 \1(\2);', text)
        sources[name] = text
    name = 'Physics/CollisionMeshTemplate.cpp'
    sources[name] = re.sub(r'(static const Vec3 collisionDebugColors\[10\] = \{[^;]+;)',
                           lambda m: re.sub(r'\{([^{}]+)\}', r'Vec3(\1)', m[1]), sources[name])
    sources[name] = re.sub(r'\{ ((?:box|axis)Color\.x[^{}]+) \}', r'Vec3(\1)', sources[name])
