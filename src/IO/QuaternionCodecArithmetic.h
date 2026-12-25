/* RECON: partial */ #line 1 "IO/QuaternionCodecArithmetic.h"
 
#pragma once
#include "../Math/Quat.h"
#include "../Platform/X87Compat.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace io { namespace quaternion_codec_arithmetic {


 
inline float load(float value)
/* RECON: unverified */ {
#if defined(BF2X87_SOFT_EXTENDED)
    return ((float)((value)));
#else
    volatile float loaded=(value);
    return ((float)(loaded));
#endif
}

 
inline void normalize(Quat& value,bool writer)
/* RECON: unverified */ {
    const float x=(value.x),y=(value.y),z=(value.z),w=(value.w);
    const float xx=((x)*(x)),yy=((y)*(y)),zz=((z)*(z)),ww=((w)*(w));
     
    const float squared=writer ? ((((yy)+(((xx)+(ww)))))+(zz)) : ((((((ww)+(xx)))+(yy)))+(zz));
    const float length=sqrtf(squared);  
    if (!((length)<((1.1920928955078125e-7f))))  
    {
        value.w=((float)(((w)/(length))));value.x=((float)(((x)/(length))));
        value.y=((float)(((y)/(length))));value.z=((float)(((z)/(length))));
    }
    else
    {
        value.x=0;value.y=0;value.z=0;value.w=1;
    }
}

 
 
inline uint32_t encode(float value,int bits)
/* RECON: unverified */ {
    float unit=(((((value))+((1))))*((0.5f)));
    if ((((0))>(unit))) unit=(0);
    else if (((unit)>((1)))) unit=(1);
    const uint32_t mask=(1U<<(unsigned(bits)&31))-1U;
    return static_cast<uint32_t>(((long long)(((unit)*((mask))))));
}

 
inline float decode(uint32_t value,int bits)
/* RECON: unverified */ {
    const uint32_t mask=(1U<<(unsigned(bits)&31))-1U;
    const float fraction=((float)((((value))/((mask)))));
    return ((float)((((((fraction))+((fraction))))-((1)))));
}
}}}}
#endif
