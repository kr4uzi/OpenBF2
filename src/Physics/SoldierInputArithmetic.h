/* RECON: partial */ #line 1 "Physics/SoldierInputArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#include "SoldierContactArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace soldier_input_arithmetic {

 
inline bool timeoutExpired(float& timeout,float dt)
/* RECON: unverified */ {
    const float remaining=(((timeout))-((dt)));
    timeout=((float)(remaining));
    return (((0))>=(remaining));
}
 
inline float listenerObstruction(const Vec3& velocity)
/* RECON: unverified */ {
    float value=((fabsf(drag_arithmetic::root(
        soldier_contact_arithmetic::squaredXYZ(soldier_contact_arithmetic::load(velocity)))))-((0.1f)));
    if (!((value)>((0)))) value=(0);
    value=((value)/((30)));
    return ((float)(((value)>((1))) ? (1) : value));
}
 
inline int32_t manDownDelay(float seconds)
/* RECON: unverified */ { return ((int)(((long long)((((seconds))*((30))))))); }
inline int32_t manDownDeadline(int32_t delay,unsigned tick)
/* RECON: unverified */ { return ((int)(static_cast<int64_t>(static_cast<unsigned>(delay)+tick))); }
 
inline float ammoAverage(float current,float maximum,float running,bool first)
/* RECON: unverified */ {
    const float ratio=(((current))/((maximum)));
    return ((float)(first ? ratio : ((((ratio)+((running))))*((0.5f)))));
}
 
inline int ammoGauge(float running)
/* RECON: unverified */ {
    float value=(((running))*((15)));
    if ((((0))>(value))) value=(0);
    else value=((value)>((15))) ? (15) : value;
    return ((int)((((float)((::floor(((double)(value)))))))));
}
 
inline bool snapWheel(float position,float extent,float& hit)
/* RECON: unverified */ {
    const float adjusted=(((extent))+((hit)));
    hit=((float)(adjusted));
    return (((1))>(fabsf((((position))-(adjusted)))));
}
 
inline unsigned deadline(unsigned tick,float seconds)
/* RECON: unverified */ { return tick+static_cast<unsigned>(((int)((((float)((((30))*((seconds))))))))); }
 
inline int majorAxis(float draw)
/* RECON: unverified */ {
    const float unit=(((0.000000059604645f))*((draw)));
    const double argument=((double)((((0))+(((unit)+(unit))))));
    return ((int)((((float)((::ceil(argument)))))));
}
 
inline float unmannedAxis(float draw,float bound,float direction,bool major)
/* RECON: unverified */ {
    const float unit=(((0.000000059604645f))*((draw)));
    if (major) return ((float)(((((((unit)*((((1))-((bound))))))+((bound))))*((direction)))));
    const float minimum=-(bound);
    return ((float)(((((unit)*((((bound))-(minimum)))))+(minimum))));
}
} } } }
#endif
