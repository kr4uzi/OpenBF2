"""Test source-level release checks with the shared assertion macro."""
from . import comparison
from .config import ReconError


UNIT = '33:3739'
MUTABLE = '33:18103'
CONSTANT = '33:13861'

# A related editor diagnostic checks the mapped slot against the active
# geometry's size. Neither its original spelling nor the precise release
# predicate can be inferred from an optimized stack frame.
BOUNDS = '    BF_ASSERT(slot >= 0 && slot < static_cast<int>(g.lods.size()));'
DIRECT = '''{
    return m_lods[geom].lods[m_lods[geom].colRemap[lod]];
}'''
NAMED = '''{
    CollisionGeom& g = m_lods[geom];
    const int slot = g.colRemap[lod];
    return g.lods[slot];
}'''
CLAMP = '''{
    const CollisionGeom& g = m_lods[geom];
    int slot = g.colRemap[lod];
    const int count = static_cast<int>(g.lods.size());
    if (slot >= count)
        slot = count - 1;
    if (slot < 0)
        slot = 0;
    return g.lods[slot];
}'''


def propose(plan, current, text):
    """Keep different overload behavior and all surrounding marked source intact."""
    if '#include "../Core/Debug.h"' not in text:
        return text, []
    targets = []
    for sid, old, named in ((MUTABLE, DIRECT, NAMED), (CONSTANT, CLAMP, CLAMP)):
        if current[sid]['state'] != 'different':
            continue
        slot = plan['description']['units'][UNIT]['bodies'][sid]
        left, right = '/* recon:'+slot+' */ ', ' /* end:'+slot+' */'
        if text.count(left) != 1 or text.count(right) != 1:
            raise ReconError('missing assertion body markers')
        if left+old+right not in text:
            continue
        body = named.replace('g.colRemap[lod];', 'g.colRemap[lod];\n'+BOUNDS)
        comparison.body_bytes(body.encode())
        text = text.replace(left+old+right, left+body+right)
        targets.append(sid)
    return text, targets
