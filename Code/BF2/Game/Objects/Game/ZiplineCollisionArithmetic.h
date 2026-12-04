// [INFERRED] Shared placement for dedicated zipline ray and movement expressions.
#pragma once
#include "TraversalArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace zipline_collision_arithmetic {
using namespace bf2x87;
inline Real squared(const Vec3& p,bool yFirst=false)
{
    const Real x=mul(wide(p.x),wide(p.x)),y=mul(wide(p.y),wide(p.y));
    return add(yFirst ? add(y,x) : add(x,y),mul(wide(p.z),wide(p.z)));
}
// ELF 081D4382..081D4406 / 081D46A1..081D4729: unit difference spills.
inline Vec3 normal(const Vec3& v,bool yFirst=false)
{
    const Real sq=squared(v,yFirst),epsilon=wide(0.00000011920929f);
    if (greater(epsilon,bf2x87::abs(wide(store(sub(sq,wide(1))))))) return v;
    if (greater(epsilon,bf2x87::abs(sq))) return {0,0,0};
    const Real inverse=div(wide(1),traversal_arithmetic::root(sq));
    return {store(mul(wide(v.x),inverse)),store(mul(wide(v.y),inverse)),store(mul(inverse,wide(v.z)))};
}
// ELF 081D4340..081D437C: preserve multiplication by the zero down lanes.
inline Vec3 down(float height)
{ return {store(mul(wide(height),wide(0))),store(mul(wide(height),wide(-1))),store(mul(wide(height),wide(0)))}; }
// ELF 081D4453..081D44A6: add then subtract without an intervening store.
inline Vec3 terrainEnd(const Vec3& p,const Vec3& down,const Vec3& axis)
{ return {store(sub(add(wide(down.x),wide(p.x)),wide(axis.x))),
    store(sub(add(wide(down.y),wide(p.y)),wide(axis.y))),store(sub(add(wide(down.z),wide(p.z)),wide(axis.z)))}; }
// ELF 081D47A3..081D4857: dot, acceleration and timestep products remain live.
inline void advance(Vec3& motion,const Vec3& d,float dt)
{
    const Real slope=bf2x87::abs(add(add(mul(wide(0),wide(d.x)),mul(wide(0.98000002f),wide(d.y))),mul(wide(0),wide(d.z))));
    motion={store(add(mul(mul(wide(d.x),slope),wide(dt)),wide(motion.x))),
        store(add(mul(mul(wide(d.y),slope),wide(dt)),wide(motion.y))),
        store(add(mul(mul(slope,wide(d.z)),wide(dt)),wide(motion.z)))};
}
// ELF 081D4110..081D41C2: the saved ray origin does not narrow its direction.
inline void fallback(const Vec3& p,const Vec3& axis,const Vec3& down,Vec3& from,Vec3& direction)
{
    float* out=&from.x; float* delta=&direction.x;
    const float* pos=&p.x; const float* n=&axis.x; const float* d=&down.x;
    for (int i=0;i<3;++i) {
        const Real product=mul(wide(n[i]),wide(0.1f)); store(product);
        const Real start=sub(wide(pos[i]),product); out[i]=store(start);
        const Real difference=sub(start,wide(pos[i])); store(difference);
        delta[i]=store(add(difference,wide(d[i])));
    }
}
} } } }
#endif
