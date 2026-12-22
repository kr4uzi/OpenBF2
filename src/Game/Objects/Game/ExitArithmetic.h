/* RECON: partial */ #line 1 "Game/Objects/Game/ExitArithmetic.h"
 
#pragma once
#include "../../../Physics/DragArithmetic.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace exit_arithmetic {

 
inline int parachuteTrigger(float y, float height, float timer, float openHeight)
/* RECON: unverified */ {
    const float clearance=(((y))-(height));
    if ((((timer))>((0)))) return 4;
    return (((openHeight))>(clearance)) ? 2 : 1;
}
 
 
inline Vec3 outward(const Vec3& exit,const Vec3& position)
/* RECON: unverified */ {
    const drag_arithmetic::Vector v={(((exit.x))-((position.x))),
        (((exit.y))-((position.y))),(((exit.z))-((position.z)))};
    Vec3 result(((float)(v.x)),((float)(v.y)),((float)(v.z)));
    const float squared=((((v.z)*(v.z)))+(((((v.y)*(v.y)))+(((v.x)*(v.x))))));
    const float epsilon=(0.00000011920929f);
    if (((epsilon)>(fabsf((((float)(((squared)-((1)))))))))) return result;
    if (((epsilon)>(fabsf(squared)))) return Vec3(0,0,0);
    const float inverse=(((1))/(drag_arithmetic::root(squared)));
    return Vec3(((float)((((result.x))*(inverse)))),((float)((((result.y))*(inverse)))),
        ((float)(((inverse)*((result.z))))));
}
 
inline float clearance(float y) /* RECON: unverified */ { return ((float)((((y))-((0.5f))))); }
 
inline void supportRay(const Vec3& exit,const Vec3& direction,Vec3& start,Vec3& end)
/* RECON: unverified */ {
    const float x=(((((direction.x))*((0.25f))))+((exit.x)));
    const float y=(((((direction.y))*((0.25f))))+((exit.y)));
    const float z=(((((0.25f))*((direction.z))))+((exit.z)));
    start=Vec3(((float)(x)),((float)(y)),((float)(z)));
    end=Vec3(((float)(((x)+((0))))),((float)(((y)+((-5))))),((float)(((z)+((0))))));
}
 
inline Vec3 transformed(const float* m,const Vec3& p)
/* RECON: unverified */ {
    return Vec3(((float)((((((((((m[4]))*((p.y))))+((((m[0]))*((p.x))))))+((((m[8]))*((p.z))))))+((m[12]))))),
        ((float)((((((((m[9]))*((p.z))))+((((((m[5]))*((p.y))))+((((m[1]))*((p.x))))))))+((m[13]))))),
        ((float)((((((((p.z))*((m[10]))))+((((((p.y))*((m[6]))))+((((p.x))*((m[2]))))))))+((m[14]))))));
}
} } } }
#endif
