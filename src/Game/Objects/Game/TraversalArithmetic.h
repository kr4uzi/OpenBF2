/* RECON: partial */ #line 1 "Game/Objects/Game/TraversalArithmetic.h"
 
#pragma once
#include "../../../Platform/X87Compat.h"
#include "../../../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace traversal_arithmetic {

inline float clampState(float value)
/* RECON: unverified */ {
    if ((((0))>(value))) return (0);
    return ((value)>((1))) ? (1) : value;
}
 
inline float ladderState(float y,float bottom,float height)
/* RECON: unverified */ { return ((float)(clampState((((((y))-((bottom))))/((height)))))); }
 
inline float ladderPosition(float bottom,float height,float state)
/* RECON: unverified */ { return ((float)((((((height))*((state))))+((bottom))))); }
 
inline float segmentStep(float speed,float length)
/* RECON: unverified */ {
    const float value=(((speed))/((((100))*((length)))));
    const float saved=((float)(value));
    return ((value)>((1))) ? 1.0f : saved;
}
inline float root(float squared)
/* RECON: unverified */ {
    const float value=sqrtf(squared);
    return ((value)!=(value)) ? (std::sqrt(((float)(squared)))) : value;
}
 
 
inline Vec3 normalisedDifference(const Vec3& a,const Vec3& b,bool zFirst=true,bool spillUnitDifference=true)
/* RECON: unverified */ {
    const float x=(((a.x))-((b.x))),y=(((a.y))-((b.y))),z=(((a.z))-((b.z)));
    const Vec3 saved(((float)(x)),((float)(y)),((float)(z)));
    const float xy=zFirst ? ((((y)*(y)))+(((x)*(x)))) : ((((x)*(x)))+(((y)*(y))));
    const float sq=zFirst ? ((((z)*(z)))+(xy)) : ((xy)+(((z)*(z))));
    const float epsilon=(0.00000011920929f);
    const float unitDifference=((sq)-((1)));
    if (((epsilon)>(fabsf(spillUnitDifference ? (((float)(unitDifference))) : unitDifference)))) return saved;
    if (((epsilon)>(fabsf(sq)))) return Vec3(0,0,0);
    const float inverse=(((1))/(root(sq)));
    return Vec3(((float)((((saved.x))*(inverse)))),((float)((((saved.y))*(inverse)))),((float)(((inverse)*((saved.z))))));
}
inline float dot(const Vec3& a,const Vec3& b)
/* RECON: unverified */ { return (((((((a.y))*((b.y))))+((((a.x))*((b.x))))))+((((a.z))*((b.z))))); }
 
 
inline float ziplineLength(const Vec3& a,const Vec3& b)
/* RECON: unverified */ {
    const float x=(((b.x))-((a.x)));
    const float y=(((((b.y))-((0.07f))))-((((a.y))-((0.07f)))));
    const float z=(((b.z))-((a.z)));
    return ((float)(root(((((((y)*(y)))+(((x)*(x)))))+(((z)*(z)))))));
}
 
inline float ziplineState(const Vec3& start,const Vec3& position,float length)
/* RECON: unverified */ {
    const float x=(((position.x))-((start.x)));
    const float y=(((position.y))-((start.y)));
    const float z=(((position.z))-((start.z)));
    return ((float)(clampState(((root(((((z)*(z)))+(((((y)*(y)))+(((x)*(x))))))))/((length))))));
}
 
 
inline Vec3 ziplinePosition(const Vec3& a,const Vec3& b,float state)
/* RECON: unverified */ {
    const float x=(((b.x))-((a.x)));
    const float y=(((((b.y))-((0.07f))))-((((a.y))-((0.07f)))));
    const float z=(((b.z))-((a.z)));
    const Vec3 start(a.x,((float)((((a.y))-((0.07f))))),a.z);
    Vec3 direction(((float)(x)),((float)(y)),((float)(z)));
    const float distance=((float)(((root(((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))))))*((state)))));
    const float dx=(direction.x),dy=(direction.y),dz=(direction.z);
    const float sq=((((((dy)*(dy)))+(((dx)*(dx)))))+(((dz)*(dz))));
    const float epsilon=(0.00000011920929f);
    if (!((epsilon)>(fabsf((((float)(((sq)-((1)))))))))) {
        if (((epsilon)>(fabsf(sq)))) direction=Vec3(0,0,0);
        else {
            const float inverse=(((1))/(root(sq)));
            direction=Vec3(((float)(((dx)*(inverse)))),((float)(((dy)*(inverse)))),((float)(((inverse)*(dz)))));
        }
    }
    return Vec3(((float)((((((direction.x))*((distance))))+((start.x))))),
            ((float)((((((direction.y))*((distance))))+((start.y))))),
            ((float)((((((direction.z))*((distance))))+((start.z))))));
}
 
inline Vec3 rotationalSpeed(const Vec3& current,const Vec3& previous)
/* RECON: unverified */ {
    return Vec3(((float)((((((current.x))-((previous.x))))*((0.033333335f))))),
            ((float)((((((current.y))-((previous.y))))*((0.033333335f))))),
            ((float)((((((current.z))-((previous.z))))*((0.033333335f))))));
}
} } } }
#endif
