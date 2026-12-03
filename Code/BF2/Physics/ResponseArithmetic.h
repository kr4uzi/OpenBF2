// [INFERRED] Shared placement for collision-response ELF arithmetic.
#pragma once
#include "MomentArithmetic.h"
#include <cfloat>

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace response_arithmetic {
using namespace moment_arithmetic;
// ELF 0836665F..083666E8: the norm stays live; only its difference from one spills.
inline void wheelNormal(Vec3& n)
{
    const Real length=squared(load(n));
    if (less(wide(std::fabs(store(sub(length,wide(1))))),wide(FLT_EPSILON))) return;
    if (less(bf2x87::abs(length),wide(FLT_EPSILON))) { n={0,1,0}; return; }
    const Real inverse=div(wide(1),root(length));
    n.y=store(mul(wide(n.y),inverse));
    n.z=store(mul(wide(n.z),inverse));
    n.x=store(mul(wide(n.x),inverse));
}
// ELF 08366737..083667BA retains both dots, the clamp, and the zero tests live.
inline Vector wheelAdjust(const Vec3& position,const Vec3& rootPosition,const float* d)
{
    const Real p=add(add(mul(wide(position.y),wide(d[1])),mul(wide(position.x),wide(d[0]))),
        mul(wide(position.z),wide(d[2])));
    const Real r=add(add(mul(wide(rootPosition.x),wide(d[0])),mul(wide(rootPosition.y),wide(d[1]))),
        mul(wide(rootPosition.z),wide(d[2])));
    Real t=sub(p,r);
    if (!less(t,wide(1))) t=wide(1);
    if (!greater(t,wide(0))) t=wide(0);
    return {mul(wide(d[0]),t),mul(wide(d[1]),t),mul(wide(d[2]),t)};
}
// ELF 08365D40..08366099; the vector passed to the node is the final binary32 boundary.
inline Vec3 contactImpulse(const Vec3& negativeSpeed,const Vec3& normal,float normalSpeed,
                           float inverseTotal,float elasticity,float friction,
                           float frictionScale,float elasticityScale,float maximum)
{
    const Real w=greater(wide(normalSpeed),wide(0)) ? wide(normalSpeed) : wide(0);
    const Vector weighted{mul(wide(negativeSpeed.x),w),mul(wide(negativeSpeed.y),w),
        mul(wide(negativeSpeed.z),w)};
    // FST scratch copies raise the image's binary32 exceptions without narrowing ST(0).
    stored(weighted);
    const Vector v{mul(weighted.x,wide(inverseTotal)),mul(weighted.y,wide(inverseTotal)),
        mul(weighted.z,wide(inverseTotal))};
    const Vec3 saved=stored(v);
    const Real s=mul(mul(w,wide(normalSpeed)),wide(inverseTotal));
    store(mul(wide(normal.x),s));
    const Vector tangent{sub(v.x,mul(wide(normal.x),s)),sub(v.y,mul(wide(normal.y),s)),
        sub(v.z,mul(wide(normal.z),s))};
    Vec3 direction=stored(tangent);
    const Real tangentSquared=add(mul(tangent.z,tangent.z),
        add(mul(tangent.y,tangent.y),mul(tangent.x,tangent.x)));
    if (!greater(tangentSquared,wide(0.001f))) direction={0,0,0};
    else {
        const Real inverse=div(wide(1),root(tangentSquared));
        direction={store(mul(wide(direction.x),inverse)),store(mul(wide(direction.y),inverse)),
            store(mul(inverse,wide(direction.z)))};
        Vec3 vn=saved;
        const Vector savedV=load(vn);
        const Real vv=add(mul(savedV.z,savedV.z),
            add(mul(savedV.y,savedV.y),mul(savedV.x,savedV.x)));
        if (!less(wide(std::fabs(store(sub(vv,wide(1))))),wide(FLT_EPSILON))) {
            if (!less(bf2x87::abs(vv),wide(FLT_EPSILON))) {
                const Real iv=div(wide(1),root(vv));
                vn={store(mul(wide(vn.x),iv)),store(mul(wide(vn.y),iv)),store(mul(iv,wide(vn.z)))};
            } else vn={0,0,0};
        }
        const Real d=add(add(mul(wide(normal.y),wide(vn.y)),mul(wide(normal.x),wide(vn.x))),
            mul(wide(normal.z),wide(vn.z)));
        const Real scaledFriction=mul(sub(wide(1),mul(mul(d,d),d)),wide(friction));
        store(scaledFriction);
        friction=store(mul(scaledFriction,wide(frictionScale)));
    }
    const Real bounce=add(mul(wide(elasticity),wide(elasticityScale)),wide(1));
    const Real scale=mul(s,bounce);
    store(bounce);
    const Vector sliding{mul(wide(friction),wide(direction.x)),mul(wide(friction),wide(direction.y)),
        mul(wide(friction),wide(direction.z))};
    stored(sliding);
    const Vector combined{add(sliding.x,wide(normal.x)),add(sliding.y,wide(normal.y)),
        add(sliding.z,wide(normal.z))};
    stored(combined);
    const Vector impulse{mul(combined.x,scale),mul(combined.y,scale),mul(scale,combined.z)};
    Vec3 result=stored(impulse);
    const Real impulseSquared=squared(impulse);
    if (greater(impulseSquared,mul(wide(maximum),wide(maximum)))) {
        const Real k=root(div(wide(maximum),impulseSquared));
        result={store(mul(wide(result.x),k)),store(mul(wide(result.y),k)),store(mul(k,wide(result.z)))};
    }
    return result;
}
} } } }
#endif
