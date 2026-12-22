/* RECON: partial */ #line 1 "Platform/X87Compat.h"
#ifndef BF2_PLATFORM_X87COMPAT_H
#define BF2_PLATFORM_X87COMPAT_H
#include <fenv.h>
#include <cfloat>
#include <cmath>
#include <stdint.h>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <limits>
namespace bf2x87 {
typedef long double Real;
inline bool isNaN(Real value) /* RECON: unverified */ { return value != value; }
inline bool isFinite(Real value) /* RECON: unverified */ { return value <= LDBL_MAX && value >= -LDBL_MAX; }
inline Real abs(Real value) /* RECON: unverified */ { return std::fabs(value); }
inline Real squareRoot(Real value)
/* RECON: unverified */ {
    return std::sqrt(value);
}
inline Real sinValue(Real value) /* RECON: unverified */ { return std::sin(value); }
inline Real cosValue(Real value) /* RECON: unverified */ { return std::cos(value); }
inline Real atanValue(Real a, Real b) /* RECON: unverified */ { return std::atan2(a,b); }
typedef Real Operand;
typedef Real BF2_X87_LIBRARY_RESULT;
inline Real libSinf(float a) /* RECON: unverified */ { return ::sinf(a); }
template<class T> inline Real wide(T value)
/* RECON: unverified */ {
    return Real(value);
}
template<class T> inline Operand wideExact(T value)
/* RECON: unverified */ {
    return Operand(value);
}
template<class T> inline Operand wideQuiet(T value)
/* RECON: unverified */ {
    return Operand(value);
}
inline Real add(Real a, Real b) /* RECON: unverified */ { return a + b; }
inline Real sub(Real a, Real b) /* RECON: unverified */ { return a - b; }
inline Real mul(Real a, Real b) /* RECON: unverified */ { return a * b; }
inline Real div(Real a, Real b) /* RECON: unverified */ { return a / b; }
inline float store(Real value) /* RECON: unverified */ { volatile float r = static_cast<float>(value); return r; }
inline double storeDouble(Real value) /* RECON: unverified */ { volatile double r = static_cast<double>(value); return r; }
inline Real rootFloat(Real argument)
/* RECON: unverified */ {
    const Real result=squareRoot(argument);
    return isNaN(result) ? wide(::sqrtf(store(argument))) : result;
}
inline Real rootDouble(Real argument)
/* RECON: unverified */ {
    const Real result=squareRoot(argument);
    return isNaN(result) ? wide(::sqrt(storeDouble(argument))) : result;
}
inline void perspectiveScales(float fov, float aspect, float& x, float& y)
/* RECON: unverified */ {
    const double tangent = std::tan(static_cast<double>(mul(wide(fov), wide(0.5f))));
    const Real cotangent = div(wide(1.0f), wideExact(tangent));
    x = store(mul(cotangent, wide(aspect)));
    y = store(cotangent);
}
inline bool unordered(Operand a, Operand b) /* RECON: unverified */ { return isNaN(a) || isNaN(b); }
inline bool ordered(Operand a, Operand b) /* RECON: unverified */ { return !unordered(a,b); }
inline void compare(Operand a, Operand b) /* RECON: unverified */ { if (unordered(a,b)) ::feraiseexcept(FE_INVALID); }
inline bool less(Operand a, Operand b) /* RECON: unverified */ { return ordered(a,b) && a < b; }
inline bool lessEqual(Operand a, Operand b) /* RECON: unverified */ { return ordered(a,b) && a <= b; }
inline bool greater(Operand a, Operand b) /* RECON: unverified */ { return ordered(a,b) && a > b; }
inline bool greaterEqual(Operand a, Operand b) /* RECON: unverified */ { return ordered(a,b) && a >= b; }
inline bool quietLess(Operand a, Operand b) /* RECON: unverified */ { return !isNaN(a) && !isNaN(b) && a < b; }
inline bool quietGreater(Operand a, Operand b) /* RECON: unverified */ { return !isNaN(a) && !isNaN(b) && a > b; }
inline bool notLess(Operand a, Operand b) /* RECON: unverified */ { return !less(a,b); }
inline bool greaterOrUnordered(Operand a, Operand b) /* RECON: unverified */ { return !lessEqual(a,b); }
template<class T> inline T integer(Operand value, bool truncate = true)
/* RECON: unverified */ {
    const Operand rounded = truncate ? ::truncl(value) : ::rintl(value);
    const Operand bound = std::ldexp(1.0L, std::numeric_limits<T>::digits);
    if (!(rounded >= -bound && rounded < bound)) {
        ::feraiseexcept(FE_INVALID);
        return (std::numeric_limits<T>::min)();
    }
    return static_cast<T>(rounded);
}
inline ::int32_t toIntTruncate(Operand value) /* RECON: unverified */ { return integer< ::int32_t>(value); }
inline ::int32_t toIntRound(Operand value) /* RECON: unverified */ { return integer< ::int32_t>(value, false); }
inline ::int64_t toInt64Truncate(Operand value) /* RECON: unverified */ { return integer< ::int64_t>(value); }
inline ::int32_t lowWord(::int64_t value)
/* RECON: unverified */ {
    const ::uint32_t bits = static_cast< ::uint32_t>(value);
    ::int32_t result;
    std::memcpy(&result, &bits, sizeof(result));
    return result;
}

inline ::uint32_t lowUInt32(Operand value)
/* RECON: unverified */ {
    return static_cast< ::uint32_t>(toInt64Truncate(value));
}
inline short lowShort(::int64_t value)
/* RECON: unverified */ {
    const ::uint16_t bits = static_cast< ::uint16_t>(value);
    short result;
    std::memcpy(&result, &bits, sizeof(result));
    return result;
}

}
#endif
