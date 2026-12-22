/* RECON: partial */ #line 1 "Math/SmoothingArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
namespace dice { namespace hfe {
 
#if DEDICATED && !defined(_MSC_VER)
typedef float SmoothingResult;
namespace smoothing_arithmetic {

 
 
inline float step(float current,float target,float* velocity,float smoothTime,float dt)
/* RECON: unverified */ {
    float time=(smoothTime);
#if defined(BF2X87_NATIVE_EXTENDED)
     
     
    volatile float loadedTime=time;
    time=loadedTime;
#endif
    const float omega=(((2))/(time));
    const float x=(((dt))*(omega));
    const float denominator=((((((x)+((1))))+(((((x)*((0.47999999f))))*(x)))))+(((((((x)*((0.235f))))*(x)))*(x))));
    const float decay=(((1))/(denominator));
    float change=(((current))-((target)));
    const float epsilon=(0.000099999997f);
    if (((epsilon)>(fabsf((((float)(change))))))) change=(0);
    const float temp=((((((omega)*(change)))+((*velocity))))*((dt)));
    const float next=(((((*velocity))-(((temp)*(omega)))))*(decay));
    *velocity=((float)(next));
    if (((epsilon)>(fabsf(next)))) *velocity=0;
    return ((((((temp)+(change)))*(decay)))+((target)));
}
}
#else
typedef float SmoothingResult;
#endif
} }
