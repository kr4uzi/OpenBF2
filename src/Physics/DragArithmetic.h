/* RECON: partial */ #line 1 "Physics/DragArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#include "../Math/Vec3.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace drag_arithmetic {

struct Vector { float x, y, z; };
inline float squared(const Vector& v)
/* RECON: unverified */ { return ((((((v.y)*(v.y)))+(((v.x)*(v.x)))))+(((v.z)*(v.z)))); }
inline float root(float sq)
/* RECON: unverified */ {
    return sqrtf(sq);
}
 
 
inline Vec3 project(const Vec3& v, const float* axis, bool storedTest)
/* RECON: unverified */ {
    const Vector a={(axis[0]),(axis[1]),(axis[2])};
    const float denominator = squared(a);
    const float tested = storedTest ? (((float)(denominator))) : denominator;
    if (!((fabsf(tested))<=((0.00000011920929f)))) {
        const float dot = (((((((v.y))*(a.y)))+((((v.x))*(a.x)))))+((((v.z))*(a.z))));
        const float k = ((dot)/(denominator));
        return Vec3(((float)(((a.x)*(k)))),((float)(((a.y)*(k)))),((float)(((a.z)*(k)))));
    }
    return Vec3(0,0,0);
}
inline void accumulate(Vec3& sum, const Vec3& projection, float scale)
/* RECON: unverified */ {
    sum.x=((float)((((((projection.x))*(scale)))+((sum.x)))));
    sum.y=((float)((((((projection.y))*(scale)))+((sum.y)))));
    sum.z=((float)(((((scale)*((projection.z))))+((sum.z)))));
}
 
inline float clipped(float speed, float drag)
/* RECON: unverified */ {
    const float s=(speed);
    const bool useDrag=((s)<((0))) ? !((s)>(drag)) : ((s)>(drag));
    return ((float)(useDrag ? drag : s));
}
inline Vector lastStep(const Vec3& sum, const Vec3& projection, float scale)
/* RECON: unverified */ {
    const float step=(0.033333335f);
    { Vector ret_={(((((((projection.x))*(scale)))+((sum.x))))*(step)),
        (((float)((((((((projection.y))*(scale)))+((sum.y))))*(step))))),
        (((float)(((((((scale)*((projection.z))))+((sum.z))))*(step)))))}; return ret_; }
}
} } } }
#endif
