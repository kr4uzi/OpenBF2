/* RECON: partial */ #line 1 "Game/Objects/ObjectTickArithmetic.h"
 
#pragma once
#include "../../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace object_tick_arithmetic {

 
inline float depotPhase(int draw)
/* RECON: unverified */ {
    return ((float)((((draw%30))/((30)))));
}
 
inline float capture(float rate,float dt,float previous,float& stored)
/* RECON: unverified */ {
    const float result=(((((rate))*((dt))))+((previous)));
    stored=((float)(result));
    return result;
}
 
inline float flagHeight(float counter,float low,float high,float height)
/* RECON: unverified */ {
    float t=(counter);
    if ((((0))>(t))) t=(0);
    else if (((t)>((1)))) t=(1);
    return ((float)((((((((((high))-((low))))*(t)))+((low))))*((height)))));
}
 
inline float targetDeadline(float delay,unsigned int emptySince)
/* RECON: unverified */ {
    return ((float)((((((delay))*((30))))+((emptySince)))));
}
inline bool targetExpired(unsigned int now,float deadline)
/* RECON: unverified */ {
    return (((now))>((deadline)));
}
 
inline float flickerFactor(float random,float flicker)
/* RECON: unverified */ {
    return (((((((random))-((1))))*((flicker))))+((1)));
}
 
inline void scaleRanges(float& first,float& second,float intensity)
/* RECON: unverified */ {
    const float scale=(intensity);
    const float a=(((first))*(scale));
    const float b=((scale)*((second)));
    first=((float)(a));
    second=((float)(b));
}
 
inline bool hasLook(float x,float y)
/* RECON: unverified */ {
    return !(((FLT_EPSILON))>=(((fabsf((x)))+(fabsf((y))))));
}
} } } }
#endif
