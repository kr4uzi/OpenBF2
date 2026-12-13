"""Source hypotheses for four probes in the full C++98 collision unit."""


def apply(sources):
    path = 'Physics/CollisionMeshTemplate.cpp'
    text = sources[path]

    def body(signature, replacement):
        nonlocal text
        marker = 'CollisionMeshTemplate::'+signature+'\n'
        if text.count(marker) != 1:
            raise ValueError('expected one mesh probe '+signature)
        start = text.index(marker)+len(marker)
        end = text.index('\n}', start)+2
        text = text[:start]+replacement+text[end:]

    # Stores at +0x10 through +0x1c precede the two string constructions.
    body('CollisionMeshTemplate()', '''    : m_field10(0), m_materialIndex(0), m_materialCount(0), m_field1C(0),
      m_ownerTemplate(0), m_loaded(0), m_loadRequested(0), m_dataSize(0),
      m_versionToLoad(0), m_versionToLoad2(0)
{
}''')

    # The non-const overload uses a signed branch on the size comparison.
    body('getValidLodRaw(int geom, int lod)', '''{
    const CollisionGeom& g = m_lods[geom];
    if (lod < 0 || lod >= static_cast<int>(g.lods.size()))
        return 0;
    return g.lods[lod];
}''')

    # Both failed validity tests lead directly to their loop increments.
    body('getMaxBoundingRadius() const', '''{
    for (int geom = 0; geom < m_lods.size(); ++geom)
    {
        if (!isGeomValid(geom))
            continue;
        for (int lod = 0; lod < m_lods[geom].lods.size(); ++lod)
        {
            if (!isLodValid(geom, lod))
                continue;
            return getValidLod(geom, lod)->maxBoundingRadius;
        }
    }
    return 0.0f;
}''')

    # The adjacency loop exits with an unsigned comparison against two.
    loop = 'for (int i = 0; i < 3; ++i)\n        o[i] = l->faceAdjacency'
    if text.count(loop) != 1:
        raise ValueError('expected one adjacency loop')
    sources[path] = text.replace(loop, loop.replace('(int ', '(unsigned int '))
