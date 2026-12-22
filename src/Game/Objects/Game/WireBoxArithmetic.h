/* RECON: partial */ #line 1 "Game/Objects/Game/WireBoxArithmetic.h"
 
#pragma once
#include "../../../Platform/X87Compat.h"
#include "../../../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace wire_box_arithmetic {

 
inline Vec3 origin(const Vec3& p,const Vec3& axis,float radius)
/* RECON: unverified */ {
    const float x=(((axis.x))*((radius))),y=(((axis.y))*((radius))),z=(((radius))*((axis.z)));
    ((float)(x)); ((float)(y)); ((float)(z));
    return Vec3(((float)(((x)+((p.x))))),((float)(((y)+((p.y))))),((float)(((z)+((p.z))))));
}
 
 
inline float height(float y,int index,float up)
/* RECON: unverified */ { return ((float)((((((((static_cast<float>(index)))*((0.25f))))*((up))))+((y))))); }
} } } }
#endif
