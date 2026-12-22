/* RECON: partial */ #line 1 "Physics/SoldierAnimationArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#include "../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace soldier_animation_arithmetic {

 
inline float blend(float target,float previous,float factor)
/* RECON: unverified */ { return ((float)(((((((target)-((previous))))*(factor)))+((previous))))); }
 
inline bool hitFromFront(const float* forward,const Vec3& hit)
/* RECON: unverified */ {
    const float dot=(((((((forward[1]))*((hit.y))))+((((forward[0]))*((hit.x))))))+((((forward[2]))*((hit.z)))));
    return (((0))>(dot));
}
 
inline bool driven(float value) /* RECON: unverified */ { return !(((0.001f))>=(fabsf((value)))); }
 
inline float accumulatedRotation(float current,float low,float high,float sum)
/* RECON: unverified */ {
    float value;
    if (driven(low)||driven(high)) {
        const float mid=(((((((high))-((low))))*((0.5f))))+((low)));
        const float offset=(((current))-(mid));
        const float span=(((0))>(offset)) ? ((mid)-((low))) : (((high))-(mid));
        value=((offset)/(fabsf(span)));
    } else value=(((current))/((180)));
    return ((float)(((value)+((sum)))));
}
} } } }
#endif
