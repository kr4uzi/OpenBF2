/* RECON: partial */ #line 1 "Core/ConsoleVectorCopy.h"
 
#ifndef CORE_CONSOLEVECTORCOPY_H
#define CORE_CONSOLEVECTORCOPY_H
#include "../Math/Vec3.h"
#include "../Platform/X87Compat.h"
#include <cstdint>
#include <cstring>

#if !DEDICATED
namespace dice { namespace hfe {
 
 
inline Vec3 copyConsoleVector(const Vec3& value)
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float z = (value.z);
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float y = (value.y);
    uint32_t x;
    std::memcpy(&x, &value.x, sizeof(x));
    Vec3 result;
    std::memcpy(&result.x, &x, sizeof(x));
    result.y = ((float)(y));
    result.z = ((float)(z));
    return result;
}

 
inline Vec2 copyConsoleVector(const Vec2& value)
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float y = (value.y);
    uint32_t x;
    std::memcpy(&x, &value.x, sizeof(x));
    Vec2 result;
    std::memcpy(&result.x, &x, sizeof(x));
    result.y = ((float)(y));
    return result;
}

 
 
inline Vec3 copyConsoleValueVector(const Vec3& value)
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float x = (value.x);
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float y = (value.y);
    uint32_t z;
    std::memcpy(&z, &value.z, sizeof(z));
    Vec3 result;
    result.x = ((float)(x));
    std::memcpy(&result.z, &z, sizeof(z));
    result.y = ((float)(y));
    return result;
}

 
inline Vec3 loadConsoleVector(const Vec3& value)
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float z = (value.z);
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float y = (value.y);
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float x = (value.x);
    Vec3 result;
    result.x = ((float)(x));
    result.y = ((float)(y));
    result.z = ((float)(z));
    return result;
}
} }
#endif
#endif
