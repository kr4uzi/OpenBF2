/* RECON: partial */ #line 1 "Platform/ObjectTickLibrary.h"
 
#ifndef BF2_PLATFORM_OBJECTTICKLIBRARY_H
#define BF2_PLATFORM_OBJECTTICKLIBRARY_H
#include "X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace bf2x87 {
 
 
inline BF2_X87_LIBRARY_RESULT wallClockQuotient(unsigned long long elapsed,unsigned long long frequency)
/* RECON: unverified */ {
    const double numerator=storeDouble(wide(elapsed));
    const double denominator=storeDouble(wide(frequency));
    return BF2_X87_LIBRARY_RESULT(div(wide(numerator),wide(denominator)));
}
 
 
 
inline BF2_X87_LIBRARY_RESULT libCeil(double argument)
/* RECON: unverified */ {
#if defined(BF2X87_SOFT_EXTENDED)
    const Real result=wide(std::ceil(argument));
#else
    const volatile Real result=wide(std::ceil(argument));
#endif
    return BF2_X87_LIBRARY_RESULT(result);
}
 
 
 
inline BF2_X87_LIBRARY_RESULT libFmodf(float numerator,float denominator)
/* RECON: unverified */ { return BF2_X87_LIBRARY_RESULT(wide(::fmodf(numerator,denominator))); }
}
#endif
#endif
