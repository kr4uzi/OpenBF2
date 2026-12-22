/* RECON: partial */ #line 1 "Game/Objects/Fx/EffectMotionArithmetic.h"
 
#pragma once
#include "../../../Math/Mat4.h"
#include "../../../Platform/X87Compat.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace effect_motion_arithmetic {

inline float load(float value)
/* RECON: unverified */ {
#if defined(BF2X87_SOFT_EXTENDED)
    return ((float)((value)));
#else
    volatile float loaded=(value);
    return ((float)(loaded));
#endif
}
inline float magnitude(const Vec3& speed)
/* RECON: unverified */ {
    const float x=(speed.x),y=(speed.y),z=(speed.z);
    const float squared=((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
    const float first=sqrtf(squared);  
    const float second=sqrtf(first);
    const float copy=((float)(second));  
    return ((second)!=(second)) ? ((float)((::sqrtf(((float)(first)))))) : copy;  
}
inline float length(const Vec3& value)
/* RECON: unverified */ {
    const float x=(value.x),y=(value.y),z=(value.z);
    return sqrtf(((((((y)*(y)))+(((x)*(x)))))+(((z)*(z)))));  
}
inline float clampUnit(float value)
/* RECON: unverified */ {
    if (((value)<((0)))) return (0);
    if (((value)>((1)))) return (1);
    return value;
}
inline float property(const Vec2& range,const float (&factors)[6])
/* RECON: unverified */ {
    const int order[]={0,3,4,2,1,5};
    float result=(((range.y))-((range.x)));
    for (int k=0; k<6; ++k)
        result=result*factors[order[k]];
    return ((result)+((range.x)));  
}
inline void normalize(Vec3& speed)
/* RECON: unverified */ {
    const float x=(speed.x),y=(speed.y),z=(speed.z);
    const float squared=((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
    const float difference=((float)(((squared)-((1)))));  
    if (((fabsf((difference)))<((0x1p-23f)))) return;
    if (((fabsf(squared))<((0x1p-23f)))) {speed=Vec3(0,0,0);return;}
    const float inverse=(((1))/(sqrtf(squared)));  
    speed.x=((float)((((speed.x))*(inverse))));
    speed.y=((float)((((speed.y))*(inverse))));
    speed.z=((float)(((inverse)*((speed.z)))));
}
inline Vec3 downDirection(const Mat4& matrix,float distance)
/* RECON: unverified */ {
    const float x=(0),y=(-1),z=(0),scale=(distance);
     
    const float a=(((((((matrix.m[4]))*(y)))+((((matrix.m[0]))*(x)))))+((((matrix.m[8]))*(z))));
    const float b=(((((matrix.m[9]))*(z)))+((((((matrix.m[5]))*(y)))+((((matrix.m[1]))*(x))))));
    const float c=((((z)*((matrix.m[10]))))+(((((y)*((matrix.m[6]))))+(((x)*((matrix.m[2])))))));
    return Vec3(((float)(((a)*(scale)))),((float)(((b)*(scale)))),((float)(((c)*(scale)))));
}
}}}}
#endif
