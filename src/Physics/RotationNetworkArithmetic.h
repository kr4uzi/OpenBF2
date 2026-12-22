/* RECON: partial */ #line 1 "Physics/RotationNetworkArithmetic.h"
 
#pragma once
#include "SoldierNetworkArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace rotation_network_arithmetic {

 
 
inline float fold(float value)
/* RECON: unverified */ {
    if ((((value))>((180)))) {
        const int turns=((int)((((float)((((value))/((180))))))));
        return ((float)((((value))-((((180))*((((float)((turns))))))))));
    }
    if ((((-180))>((value)))) {
        const int turns=((int)((((float)(((-(value))/((180))))))));
        return ((float)((((value))+((((180))*((((float)((turns))))))))));
    }
    return value;
}
 
 
inline unsigned pack(float value,float range,unsigned width)
/* RECON: unverified */ {
    return soldier_network_arithmetic::pack((((((((value))/(range)))+((1))))*((.5f))),(1u<<width)-1u);
}
 
 
inline float unpack(unsigned value,unsigned width,float range,bool fixedThreshold=false)
/* RECON: unverified */ {
    const unsigned maximum=(1u<<width)-1u;
    const float fraction=soldier_network_arithmetic::ratio(value,maximum);
    float centre=(((((fraction))+((fraction))))-((1)));
    const float threshold=fixedThreshold ? (3.0518044e-05f) : (((2))/((maximum)));
    if (((threshold)>=(fabsf((((float)(centre))))))) centre=(0);
    return ((float)(((centre)*((range)))));
}
 
 
 
inline float interpolate(float first,float second,float fraction)
/* RECON: unverified */ {
    float low=first,high=second;
    if (((fabsf((((float)((((first))-((second))))))))>((180)))) {
        if ((((0))>((low)))) low=((float)((((low))+((360)))));
        if ((((0))>((high)))) high=((float)((((high))+((360)))));
    }
    return ((float)((((((((high))-((low))))*(fraction)))+((first)))));
}
 
inline float extrapolate(float value,float delta,float fraction)
/* RECON: unverified */ { return ((float)((((((delta))*(fraction)))+((value))))); }
inline float extrapolatePair(float current,float previous,float fraction)
/* RECON: unverified */ { return ((float)((((((((current))-((previous))))*(fraction)))+((current))))); }
} } }
#endif
