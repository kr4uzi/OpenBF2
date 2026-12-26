/* RECON: partial */ #line 1 "Game/Common/PlayerActionArithmetic.h"
 
#pragma once
#include "../../Platform/X87Compat.h"
namespace dice { namespace hfe {
 
#if DEDICATED && !defined(_MSC_VER)
typedef float ActionAxisResult;
#else
typedef float ActionAxisResult;
#endif
} }
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace action_arithmetic {

 
inline float quantize(float value)
/* RECON: unverified */ {
    float scaled=(((value))*((100)));
    if (((scaled)>((32767)))) scaled=(32767);
    else if ((((-32767))>(scaled))) scaled=(-32767);
    const int integerValue=((int)((((float)(scaled)))));
    const short word=static_cast<short>(integerValue);
    return static_cast<float>(word) / 100.0f;
}
 
inline short encodeQuantized(float quotient)
/* RECON: unverified */ {
    return static_cast<short>(((int)((((float)(((quotient)*((100)))))))));
}
} } }
#endif
