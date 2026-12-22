/* RECON: partial */ #line 1 "Physics/CameraStateArithmetic.h"
 
#pragma once
#include "RotationNetworkArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace camera_state_arithmetic {

 
inline unsigned pack(float value,float speed)
/* RECON: unverified */ { return soldier_network_arithmetic::pack((((((((value))/(speed)))+((1))))*((.5f))),255); }
 
inline float unpack(unsigned code,float speed)
/* RECON: unverified */ {
    const float unit=soldier_network_arithmetic::ratio(code,255);
    float centre=(((((unit))+((unit))))-((1)));
    if ((((0.0078431377f))>=(fabsf((((float)(centre))))))) centre=(0);
    return ((float)(((centre)*((speed)))));
}
 
inline bool interpolate(float time,float lowerTime,float upperTime,const Vec3& lower,
                        const Vec3& upper,float maximum,Vec3& result)
/* RECON: unverified */ {
    const float span=(((upperTime))-((lowerTime)));
    const float x=(((upper.x))-((lower.x))),y=(((upper.y))-((lower.y))),z=(((upper.z))-((lower.z)));
    const float square=((((((x)*(x)))+(((y)*(y)))))+(((z)*(z))));
    if (!((span)>((0))) || !(((500))>(span))
        || !(((((maximum))*((maximum))))>(square))) return false;
    const float fraction=(((1))>=(span)) ? (1) : (((((time))-((lowerTime))))/(span));
    result=Vec3(((float)(((((x)*(fraction)))+((lower.x))))),((float)(((((y)*(fraction)))+((lower.y))))),
        ((float)(((((z)*(fraction)))+((lower.z))))));
    return true;
}
 
inline bool extrapolate(float time,float newest,unsigned maximum,const Vec3& position,
                        float panX,float panZ,Vec3& result)
/* RECON: unverified */ {
    const float elapsed=((time)-((newest)));
    if (!(((maximum))>=(elapsed))) return false;
    const float stored=(((float)(elapsed)));
    const float seconds=((((stored)>((maximum)))?(maximum):stored)/((1000)));
    result=Vec3(((float)((((position.x))+(((seconds)*((panX))))))),((float)((((0))+((position.y))))),
        ((float)(((((seconds)*((panZ))))+((position.z))))));
    return true;
}
} } }
#endif
