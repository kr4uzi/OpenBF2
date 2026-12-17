#ifndef PROBE_PHYSICS_TERRAINCONTACTARITHMETIC_H
#define PROBE_PHYSICS_TERRAINCONTACTARITHMETIC_H
#include "../Platform/X87Compat.h"
#include "../Math/Vec3.h"

namespace dice { namespace hfe { namespace world {

typedef bf2x87::Real TerrainContactHeight;
namespace terrain_contact_arithmetic {
using namespace bf2x87;

inline Real triangle(float fx,float fz,float h10,float h01,float base,float slope,Vec3& normal)
{
    const Real x=wide(fx),z=wide(fz),b=wide(base);
    Real height,dx,dz;
    bool negate=true;
    if (!greater(x,wide(0))) {
        dz=sub(wide(h01),b);
        height=greater(z,wide(0)) ? add(mul(z,dz),b) : b;
        dx=sub(wide(h10),b);
    } else if (!greater(z,wide(0))) {
        dx=sub(wide(h10),b);
        height=add(mul(x,dx),b);
        dz=sub(wide(h01),b);
    } else if (greater(wide(1),add(x,z))) {
        dx=sub(wide(h10),b); dz=sub(wide(h01),b);
        height=add(add(mul(x,dx),b),mul(z,dz));
    } else {
        negate=false;
        dx=sub(wide(h01),b); dz=sub(wide(h10),b);
        height=add(add(mul(sub(wide(1),x),dx),b),mul(sub(wide(1),z),dz));
    }
    const Real nx=mul(dx,wide(slope)),nz=mul(dz,wide(slope));
    { Vec3 components(store(negate ? -nx : nx),1,store(negate ? -nz : nz)); normal = components; }
    return height;
}

inline void normalize(Vec3& normal,Real& height)
{
    const Real x=wide(normal.x),y=wide(normal.y),z=wide(normal.z);
    const Real nn=add(add(mul(y,y),mul(x,x)),mul(z,z));
    const Real epsilon=wide(0.00000011920929f);
    if (greater(epsilon,bf2x87::abs(wide(store(sub(nn,wide(1))))))) return;
    if (greater(epsilon,bf2x87::abs(nn))) { { Vec3 components(0,0,0); normal = components; } return; }
    Real root=squareRoot(nn);
    if (isNaN(root)) {
        height=wide(store(height));
        root=wide(::sqrtf(store(nn)));
    }
    const Real inverse=div(wide(1),root);
    { Vec3 components(store(mul(x,inverse)),store(mul(y,inverse)),store(mul(z,inverse))); normal = components; }
}
}
} } }

#endif
