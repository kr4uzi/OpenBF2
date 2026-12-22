/* RECON: partial */ #line 1 "Game/Objects/Game/CommanderArithmetic.h"
 
 
#pragma once
#include "../../../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace commander_arithmetic {
 
inline int distance(int draw,int maximum,int minimum)
/* RECON: unverified */ {
    const uint32_t difference=uint32_t(maximum)-uint32_t(minimum);
    int divisor;std::memcpy(&divisor,&difference,4);
    const int remainder=draw%divisor;
    const uint32_t sum=uint32_t(minimum)+uint32_t(remainder);
    int result;std::memcpy(&result,&sum,4);return result;
}
 
 
inline double dropAngle(int degrees)
/* RECON: unverified */ {
    
    return ((double)((((((degrees))/((360.0f))))*((6.28)))));
}
} } } }
#endif
