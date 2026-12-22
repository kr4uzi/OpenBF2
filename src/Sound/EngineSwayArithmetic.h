/* RECON: partial */ #line 1 "Sound/EngineSwayArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#include "../Math/Vec3.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace engine_sway_arithmetic {


struct Noise { float low, range, delay; };

 
inline Noise noiseParameters(float rpm, float material, float wheel, const Vec3& velocity)
/* RECON: unverified */ {
    const float reciprocal = (((6.5f))/((((((rpm))*((5.0f))))+((1.0f)))));
    float amount = ((reciprocal)*((((((0.1f))*((material))))*((wheel)))));
    const float squared = (((((((velocity.x))*((velocity.x))))+((((velocity.y))*((velocity.y))))))+((((velocity.z))*((velocity.z)))));
    float speed = sqrtf(squared);
    if (((speed)!=(speed)))
    {
        amount = (((float)(amount)));
        speed = (std::sqrt(((float)(squared))));  
    }
    const float low = ((amount)*((-0.30000001f)));
    float delay = ((speed)/((30.0f)));
    const float range = ((amount)-(low));
    delay = ((((((delay)*((23.0f))))+((2.0f))))-((0.0f)));
    { Noise ret_={low, range, delay}; return ret_; }
}

inline float noise(const Noise& parameters, float draw)
/* RECON: unverified */ {
    const float unit = (((draw))*((0.000000059604645f)));
    return ((float)(((((parameters.range)*(unit)))+(parameters.low))));
}

inline int countdown(const Noise& parameters, float draw)
/* RECON: unverified */ {
    const float unit = (((draw))*((0.000000059604645f)));
    const float value = ((float)(((((parameters.delay)*(unit)))+((0.0f)))));
    return ((int)((value)));
}

 
inline float duration(float gearMinusOne, float first, float last)
/* RECON: unverified */ {
    const float factor = (((gearMinusOne))/((5.0f)));
    return ((float)((((first))+(((factor)*((((last))-((first)))))))));
}

 
inline float amplitude(float gear, float first, float last, float time,
                       bool downshift, bool engineOn)
/* RECON: unverified */ {
    const float value = (((((((((last))-((first))))*((gear))))+((first))))*((time)));
    const float copy = ((float)(value));
    if (downshift)
        return ((float)(((value)*((0.5f)))));
    return engineOn ? copy : ((float)((((0.0f))*((copy)))));
}

 
inline float phase(float remainder, float gear, float first, float last)
/* RECON: unverified */ {
    const float scaled = (((remainder))*((0.85000002f)));
    const float frequency = (((((((last))-((first))))*((gear))))+((first)));
    return ((float)(((scaled)*(frequency))));
}
}}}
#endif
