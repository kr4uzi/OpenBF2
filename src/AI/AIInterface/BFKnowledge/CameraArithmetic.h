/* RECON: partial */ #line 1 "AI/AIInterface/BFKnowledge/CameraArithmetic.h"
 
 
#ifndef BF2_AI_CAMERAARITHMETIC_H
#define BF2_AI_CAMERAARITHMETIC_H
#if DEDICATED && !defined(_MSC_VER)
#include "../../../Platform/X87Compat.h"
namespace dice { namespace hfe { namespace ai { namespace camera_arithmetic {
 
inline float fold(float angle)
/* RECON: unverified */ {
    
    const float sign=angle>bf2x87::wide(0) ? (1) : (0)>angle ? (-1) : (0);
    return sign*(3.1415927f)-angle;
}

 
inline int primaryBoundary(float value,bool maximum)
/* RECON: unverified */ {
    const double argument=((double)(value));
    const double integral=maximum ? std::ceil(argument) : std::floor(argument);
    const float result=((float)((integral)));
    return ((int)((result)));
}
}}}}
#endif
#endif
