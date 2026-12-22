#line 1 "Math/EventValueArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace event_arithmetic {

 
inline float packetAcceptance(float ratio)
{
    if (ratio > 1) ratio = 1;
    else if (ratio < 0) ratio = 0;
    return ((float)((((((1))-((ratio))))*((100)))));
}
 
inline bool emptySupply(float capacity, float speed, float current, float shared)
{
    if (capacity == -1) return false;
    const float threshold = (((speed))/((5)));
    return !(((current))>(threshold))
        && !(((shared))>(threshold));
}
 
inline float animationEnd(float start, float length) { return (((start))+((length))); }
 
inline int32_t mapSize(float size) { return ((int)((size))); }
 
inline double tickTime(unsigned int count, double step)
{ return ((double)((((static_cast<double>(count)))*((step))))); }
} } }
#endif
