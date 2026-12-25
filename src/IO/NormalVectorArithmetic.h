/* RECON: partial */ #line 1 "IO/NormalVectorArithmetic.h"
 
#pragma once
#include "../Math/Vec3.h"
#include "../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace io { namespace normal_vector_arithmetic {

 
 
inline float shrinkAngle(float radians, int bits)
/* RECON: unverified */ {
    float value = ((radians)/((3.1415927410125732f)));
    if ((((-1))>(value))) value = (-1);
    else if (((value)>((1)))) value = (1);
    value = ((((value)+((1))))*((0.5f)));
    if ((((0))>(value))) value = (0);
    else if (((value)>((1)))) value = (1);
    const uint32_t mask = bits == 32 ? 0xffffffffU : (1U << (unsigned(bits) & 31)) - 1U;
    const uint32_t integer = static_cast<uint32_t>(((long long)(((value)*((mask))))));
    const float quotient = ((float)((((integer))/((mask)))));
    return ((float)((((((((quotient))+((quotient))))-((1))))*((3.1415927410125732f)))));
}
 
 
inline Vec3 decode(float azimuth, float elevation)
/* RECON: unverified */ {
    const float firstSine = sinf(elevation);  
    const float x = ((float)(((cosf(azimuth))*((firstSine)))));  
    const float secondSine = sinf(elevation);  
    const float y = ((float)(((sinf(azimuth))*((secondSine)))));  
    const float z = cosf(elevation);  
    return Vec3(x, y, z);
}
} } } }
#endif
