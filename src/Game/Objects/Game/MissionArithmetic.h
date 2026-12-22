/* RECON: partial */ #line 1 "Game/Objects/Game/MissionArithmetic.h"
 
#pragma once
#include "../../../Physics/DragArithmetic.h"
#include "../../../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace mission_arithmetic {

 
 
inline float angle(float a0,float a1,float b0,float b1,bool storedResult=false)
/* RECON: unverified */ {
    const float dot=((float)((((((b0))*((a0))))+((((b1))*((a1)))))));
    const float sqA=(((((a1))*((a1))))+((((a0))*((a0)))));
    float rootA=drag_arithmetic::root(sqA);
    const float sqB=(((((b0))*((b0))))+((((b1))*((b1)))));
    float rootB=sqrtf(sqB);
    if (((rootB)!=(rootB))) {
        rootA=(((float)(rootA)));
        rootB=(::sqrtf(((float)(sqB))));
    }
    const float denominator=((rootA)*(rootB));
    if (denominator==(0)) return 0;
    float cosine=(((dot))/(denominator));
    if (((cosine)>((1)))) return 0;
    if ((((-1))>(cosine))) cosine=(-1);
     
    if (storedResult) return (acosf(((float)(cosine))));  
    return acosf(((float)(cosine)));  
}
 
inline bool positiveSide(float fixed,float rotation,float hostRotation,float hostFixed)
/* RECON: unverified */ { return ((((((-(fixed))*((hostRotation))))+((((rotation))*((hostFixed))))))>((0))); }
 
inline float wrapped(float angle,float pi,float negativePi)
/* RECON: unverified */ {
    float value=(angle);
    if (((value)>((pi)))) value=((value)-((pi)));
    if ((((negativePi))>(value))) value=((value)+((pi)));
    return fabsf(value);
}
 
inline float step(int direction,float radians)
/* RECON: unverified */ { return ((float)((((((static_cast<float>(direction)))*((radians))))*((57.295776f))))); }
} } } }
#endif
