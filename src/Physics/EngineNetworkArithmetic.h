/* RECON: partial */ #line 1 "Physics/EngineNetworkArithmetic.h"
 
#pragma once
#include "SoldierNetworkArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace engine_network_arithmetic {

 
 
inline float range(float minimum,float maximum)
/* RECON: unverified */ {
    const float low=fabsf((minimum)),high=fabsf((maximum));
    return ((float)(((low)>(high)) ? low : high));
}
 
inline unsigned pack(float value,float scale,unsigned maximum)
/* RECON: unverified */ { return soldier_network_arithmetic::pack((((((((value))/(scale)))+((1))))*((.5f))),maximum); }
 
 
 
inline float unpack(unsigned value,unsigned maximum,float scale,bool storedMagnitude)
/* RECON: unverified */ {
    const float fraction=soldier_network_arithmetic::ratio(value,maximum);
    float centre=(((((fraction))+((fraction))))-((1)));
    const float magnitude=fabsf(storedMagnitude ? (((float)(centre))) : centre);
    const float threshold=(maximum==65535 ? 3.0518044e-05f : .00048840052f);
    if (((threshold)>=(magnitude))) centre=(0);
    return ((float)(((centre)*((scale)))));
}
 
 
inline float rpm(unsigned value,float lower,float span,bool negative)
/* RECON: unverified */ {
    float result=(((((soldier_network_arithmetic::ratio(value,65535)))*((span))))+((lower)));
    if (negative) result=-result;
    return ((float)(result));
}
} } }
#endif
