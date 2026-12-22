/* RECON: partial */ #line 1 "Physics/RotationLimitArithmetic.h"
 
#pragma once
#include "DragArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace rotation_arithmetic {

 
inline float squared(const Vec3& v)
/* RECON: unverified */ { return (((((((v.x))*((v.x))))+((((v.y))*((v.y))))))+((((v.z))*((v.z))))); }
 
inline float coastingSquared(const Vec3& continuous,const Vec3& speed)
/* RECON: unverified */ {
    const float x=((fabsf((continuous.x)))+(fabsf((speed.x))));
    const float y=((fabsf((speed.y)))+(fabsf((continuous.y))));
    const float z=((fabsf((continuous.z)))+(fabsf((speed.z))));
    return ((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
}
 
inline float storedDot(const float* a,const float* b)
/* RECON: unverified */ {
    float result=((float)((((a[0]))*((b[0])))));
    result=((float)((((((a[1]))*((b[1]))))+((result)))));
    return ((float)((((((a[2]))*((b[2]))))+((result)))));
}
 
inline float dot(const float* a,const float* b)
/* RECON: unverified */ { return (((((((a[1]))*((b[1]))))+((((a[0]))*((b[0]))))))+((((a[2]))*((b[2]))))); }
 
inline float regulated(float acceleration,float perSecond,float speed,float scale)
/* RECON: unverified */ {
    float value=(((((((acceleration))*((perSecond))))+((speed))))*((scale)));
    if ((((-1))>(value))) value=(-1);
    return ((float)(!((value)>((1))) ? value : (1)));
}
 
inline bool unchanged(const Vec3& current,const Vec3& previous)
/* RECON: unverified */ {
    return (((0.00000011920929f))>=(fabsf((((float)((((current.x))-((previous.x)))))))))
        && (((0.00000011920929f))>=(fabsf((((current.y))-((previous.y))))))
        && (((0.00000011920929f))>=(fabsf((((current.z))-((previous.z))))));
}
} } } }
#endif
