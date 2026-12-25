/* RECON: partial */ #line 1 "Math/FrustumPerspectiveArithmetic.h"
 
#pragma once
#include "Frustum.h"
#include "../Platform/X87Compat.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace frustum_perspective_arithmetic {


 
inline float load(float value)
/* RECON: unverified */ {
#if defined(BF2X87_SOFT_EXTENDED)
    return ((float)((value)));
#else
    volatile float loaded=(value);
    return ((float)(loaded));
#endif
}

 
inline void normalize(Vec3& value)
/* RECON: unverified */ {
    const float x=(value.x),y=(value.y),z=(value.z);
    const float squared=((((z)*(z)))+(((((y)*(y)))+(((x)*(x))))));
    if (((fabsf(((squared)-((1)))))<((0x1p-23f)))) return;
    if (((fabsf(squared))<((0x1p-23f)))) {value=Vec3(0,0,0);return;}
    const float inverse=(((1))/(sqrtf(squared)));  
    value.x=((float)(((x)*(inverse))));value.y=((float)(((y)*(inverse))));value.z=((float)(((z)*(inverse))));
}

 
inline void copy(Mat4& destination,const Mat4& source)
/* RECON: unverified */ {
    for(unsigned row=0;row<16;row+=4)
    {
        const float a=load(source.m[row]),b=source.m[row+1],c=source.m[row+2],d=source.m[row+3];
        destination.m[row]=a;destination.m[row+1]=b;destination.m[row+2]=c;destination.m[row+3]=d;
    }
}

 
inline void center(Vec3& value,const Mat4& transform,float nearDistance,float farDistance)
/* RECON: unverified */ {
    const float sum=(((nearDistance))+((farDistance)));
    (void)((float)(sum));  
    value.x=0;value.y=0;value.z=((float)(((sum)*((.5f)))));
    const float x=(value.x),y=(value.y),z=(value.z);
    const float outX=(((((((((transform.m[4]))*(y)))+((((transform.m[0]))*(x)))))+((((transform.m[8]))*(z)))))+((transform.m[12])));
    const float outY=(((((((transform.m[9]))*(z)))+((((((transform.m[5]))*(y)))+((((transform.m[1]))*(x)))))))+((transform.m[13])));
    const float outZ=((((((z)*((transform.m[10]))))+(((((y)*((transform.m[6]))))+(((x)*((transform.m[2]))))))))+((transform.m[14])));
    value.x=((float)(outX));value.y=((float)(outY));value.z=((float)(outZ));
}
}}}
#endif
