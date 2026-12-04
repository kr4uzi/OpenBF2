// [INFERRED] Placement of the dedicated ELF's container update expressions.
#pragma once
#include "TraversalArithmetic.h"
#include "ZiplineEntryArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace zipline_update_arithmetic {
using namespace bf2x87;
// ELF 081D3800..081D38DE: acceleration and integrated components stay live
// through the speed calculation, despite their intervening vector stores.
inline float integrate(Vec3& accumulated,const Vec3& direction,float dt)
{
    const Real x=wide(direction.x),y=wide(direction.y),z=wide(direction.z);
    const Real slope=bf2x87::abs(add(mul(wide(0),z),add(mul(wide(0.98000002f),y),mul(x,wide(0)))));
    const Real nx=add(mul(mul(x,slope),wide(dt)),wide(accumulated.x));
    const Real ny=add(wide(accumulated.y),mul(mul(y,slope),wide(dt)));
    const Real nz=add(mul(mul(z,slope),wide(dt)),wide(accumulated.z));
    accumulated={store(nx),store(ny),store(nz)};
    return store(traversal_arithmetic::root(add(add(mul(nx,nx),mul(ny,ny)),mul(nz,nz))));
}
// ELF 081D36A0..081D3718: fromStart has spilled, while along and products have not.
inline Vec3 projected(const Vec3& start,const Vec3& direction,const Vec3& fromStart,float length)
{
    Real along=add(add(mul(wide(direction.y),wide(fromStart.y)),mul(wide(direction.x),wide(fromStart.x))),
                   mul(wide(direction.z),wide(fromStart.z)));
    if (greater(along,wide(length))) along=wide(length);
    return {store(add(mul(wide(direction.x),along),wide(start.x))),
            store(add(mul(wide(direction.y),along),wide(start.y))),
            store(add(mul(wide(direction.z),along),wide(start.z)))};
}
} } } }
#endif
