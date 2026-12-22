/* RECON: partial */ #line 1 "Physics/RotationSerializationArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace rotation_serialization_arithmetic {

 
inline bool scalar(float value)
/* RECON: unverified */ { return !(((0.00000011920929f))>=(fabsf((((value))-((0)))))); }
inline bool pair(float x,float y)
/* RECON: unverified */ {
    const float a=fabsf((((x))-((0))));
    const float b=fabsf((((y))-((0))));
    return !(((0.00000011920929f))>=(((b)+(a))));
}
} } } }
#endif
