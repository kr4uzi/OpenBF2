/* RECON: partial */ #line 1 "Physics/TerrainContactArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#include "../Math/Vec3.h"

namespace dice { namespace hfe { namespace world {
 
 
 
#if DEDICATED && !defined(_MSC_VER)
typedef float TerrainContactHeight;
namespace terrain_contact_arithmetic {

 
inline float triangle(float fx,float fz,float h10,float h01,float base,float slope,Vec3& normal)
/* RECON: unverified */ {
    const float x=(fx),z=(fz),b=(base);
    float height,dx,dz;
    bool negate=true;
    if (!((x)>((0)))) {
        dz=(((h01))-(b));
        height=((z)>((0))) ? ((((z)*(dz)))+(b)) : b;
        dx=(((h10))-(b));
    } else if (!((z)>((0)))) {
        dx=(((h10))-(b));
        height=((((x)*(dx)))+(b));
        dz=(((h01))-(b));
    } else if ((((1))>(((x)+(z))))) {
        dx=(((h10))-(b)); dz=(((h01))-(b));
        height=((((((x)*(dx)))+(b)))+(((z)*(dz))));
    } else {
        negate=false;
        dx=(((h01))-(b)); dz=(((h10))-(b));
        height=(((((((((1))-(x)))*(dx)))+(b)))+((((((1))-(z)))*(dz))));
    }
    const float nx=((dx)*((slope))),nz=((dz)*((slope)));
    normal=Vec3(((float)(negate ? -nx : nx)),1,((float)(negate ? -nz : nz)));
    return height;
}
 
 
inline void normalize(Vec3& normal,float& height)
/* RECON: unverified */ {
    const float x=(normal.x),y=(normal.y),z=(normal.z);
    const float nn=((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
    const float epsilon=(0.00000011920929f);
    if (((epsilon)>(fabsf((((float)(((nn)-((1)))))))))) return;
    if (((epsilon)>(fabsf(nn)))) { normal=Vec3(0,0,0); return; }
    float root=sqrtf(nn);
    if (((root)!=(root))) {
        height=(((float)(height)));
        root=(::sqrtf(((float)(nn))));
    }
    const float inverse=(((1))/(root));
    normal=Vec3(((float)(((x)*(inverse)))),((float)(((y)*(inverse)))),((float)(((z)*(inverse)))));
}
}
#else
typedef float TerrainContactHeight;
#endif
} } }
