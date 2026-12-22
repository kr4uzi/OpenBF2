/* RECON: partial */ #line 1 "Physics/ControlPointStateArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace control_point_state_arithmetic {

 
 
inline unsigned pack(float value)
/* RECON: unverified */ {
    float t=(((((((value))/((1.25f))))+((1))))*((0.5f)));
    if ((((0))>(t))) t=(0);
    else if (((t)>((1)))) t=(1);
    return static_cast<unsigned>(((long long)(((t)*((65535))))));
}
 
 
inline float unpack(unsigned q,bool storedMagnitude)
/* RECON: unverified */ {
    const float t=((float)((((static_cast<uint64_t>(q)))/((65535.0)))));
    float value=(((((t))+((t))))-((1)));
    const float magnitude=fabsf(storedMagnitude ? (((float)(value))) : value);
    if ((((3.0518044e-05f))>=(magnitude))) value=(0);
    return ((float)(((value)*((1.25f)))));
}
} } }
#endif
