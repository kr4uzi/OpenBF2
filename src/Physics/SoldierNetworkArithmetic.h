/* RECON: partial */ #line 1 "Physics/SoldierNetworkArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#include "../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace soldier_network_arithmetic {

 
 
inline bool unchanged(const Vec3& previous,const Vec3& current)
/* RECON: unverified */ {
    const float epsilon=(1.1920929e-7f);
    return ((epsilon)>=(fabsf((((float)((((previous.x))-((current.x)))))))))
        && ((epsilon)>=(fabsf((((previous.y))-((current.y))))))
        && ((epsilon)>=(fabsf((((previous.z))-((current.z))))));
}
 
 
inline unsigned pack(float value,unsigned maximum)
/* RECON: unverified */ {
    if ((((0))>(value))) value=(0);
    else if (((value)>((1)))) value=(1);
    return static_cast<unsigned>(((long long)(((value)*((maximum))))));
}
inline unsigned packSigned(float value,float range,unsigned maximum)
/* RECON: unverified */ { return pack((((((((value))/((range))))+((1))))*((.5f))),maximum); }
 
 
inline float ratio(unsigned value,unsigned maximum)
/* RECON: unverified */ { return ((float)((((static_cast<uint64_t>(value)))/((maximum))))); }
inline float unpackSigned(unsigned value,unsigned maximum,float threshold,float range)
/* RECON: unverified */ {
    const float fraction=ratio(value,maximum);
    float centre=(((((fraction))+((fraction))))-((1)));
    if ((((threshold))>=(fabsf((((float)(centre))))))) centre=(0);
    return ((float)(((centre)*((range)))));
}
 
inline float interpolate(float first,float second,float fraction)
/* RECON: unverified */ { return ((float)((((((((second))-((first))))*((fraction))))+((first))))); }
 
inline float yawRate(float first,float second,float milliseconds)
/* RECON: unverified */ { return ((float)((((((second))-((first))))/(((milliseconds)/((1000))))))); }
 
inline Vec3 extrapolate(const Vec3& position,const Vec3& speed,float elapsed,float span)
/* RECON: unverified */ {
    const float seconds=((span)/((1000)));
    const float fraction=((float)(((elapsed)/(span))));
    return Vec3(((float)((((((((speed.x))*(seconds)))*((fraction))))+((position.x))))),
        ((float)((((((((speed.y))*(seconds)))*((fraction))))+((position.y))))),
        ((float)((((((((speed.z))*(seconds)))*((fraction))))+((position.z))))));
}
} } }
#endif
