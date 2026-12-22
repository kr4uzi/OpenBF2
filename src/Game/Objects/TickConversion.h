/* RECON: partial */ #line 1 "Game/Objects/TickConversion.h"
#ifndef BF2_OBJECTS_TICKCONVERSION_H
#define BF2_OBJECTS_TICKCONVERSION_H
#include "../../Platform/X87Compat.h"
namespace dice { namespace hfe { namespace world { namespace tick_conversion {
 
 
inline int stored(float seconds)
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
    return ((int)((((float)((((seconds))*((30))))))));
#else
    return static_cast<int>(seconds * 30.0f);
#endif
}
 
 
 
inline int unspilled(float seconds)
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
    return ((int)(((long long)((((seconds))*((30)))))));
#else
    return static_cast<int>(seconds * 30.0f);
#endif
}
 
 
 
 
inline unsigned int recoil(float period)
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
    return static_cast<unsigned int>(((long long)((((((period))*((30))))*((0.5f))))));
#elif DEDICATED
    return 0u - static_cast<unsigned int>(((long long)(((static_cast<double>(period)*-30.0)*0.5))));
#else
    volatile float product = period * -30.0f;
    return 0u - static_cast<unsigned int>(((long long)((product * 0.5f))));
#endif
}
inline unsigned int recoilReturn(float period)
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
    return static_cast<unsigned int>(unspilled(period));
#elif DEDICATED
    return 0u - static_cast<unsigned int>(((int)((static_cast<double>(period)*-30.0))));
#else
    volatile float product = period * -30.0f;
    return 0u - static_cast<unsigned int>(((int)((product))));
#endif
}
} } } }
#endif
