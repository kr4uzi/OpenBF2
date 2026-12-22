/* RECON: partial */ #line 1 "Game/Objects/Game/TriggerArithmetic.h"
 
#pragma once
#include "../../../Platform/X87Compat.h"
#include "../../../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace trigger_arithmetic {

 
inline float distance(const Vec3& position,const Vec3& point)
/* RECON: unverified */ {
    const float x=(((position.x))-((point.x)));
    const float y=(((position.y))-((point.y)));
    const float z=(((position.z))-((point.z)));
    (void)((float)(x));const float xx=((x)*(x));
    (void)((float)(y));const float yy=((y)*(y));
    (void)((float)(z));const float zz=((z)*(z));
    return sqrtf(((zz)+(((yy)+(xx)))));
}
 
inline float speed(const Vec3& value)
/* RECON: unverified */ {
    return sqrtf((((((((value.x))*((value.x))))+((((value.y))*((value.y))))))+((((value.z))*((value.z))))));
}
 
inline float elapsed(float ticks,double tickTime)
/* RECON: unverified */ {
    const float step=((float)((tickTime)));
    return ((float)((((ticks))*((step)))));
}
 
 
inline float chance(float ticks,double tickTime,float probability,float average)
/* RECON: unverified */ {
    float duration=(((((float)((tickTime)))))*((ticks)));
    float denominator=(average);
    if((((1))>(denominator)))denominator=(1);
    const float base=(((1))-((((probability))/(denominator))));
    if((((0))>(duration)))duration=(0);
    else if(((duration)>((100))))duration=(100);
    const float storedBase=((float)(base));
    const float exponent=((float)(duration));
    return ((float)((((1))-(powf(storedBase,exponent)))));  
}
} } } }
#endif
