/* RECON: partial */ #line 1 "Platform/FloatPrecision.h"
#ifndef BF2_PLATFORM_FLOATPRECISION_H
#define BF2_PLATFORM_FLOATPRECISION_H
#include <cmath>
#include <cfloat>
#include <cstdint>
#include <cstring>

namespace bf2fp24 {
 
inline double oddSum(double a, double b)
/* RECON: unverified */ {
    volatile double sum = a + b;
    if (!(finite)(sum)) return sum;
    volatile double tail = sum - a;
    volatile double head = sum - tail;
    volatile double errorA = a - head;
    volatile double errorB = b - tail;
    const double error = errorA + errorB;
    double odd = sum;
    uint64_t bits;
    std::memcpy(&bits, &odd, sizeof(bits));
    if (error != 0.0 && (bits & 1u) == 0)
        odd = nextafter(odd, error > 0.0 ? INFINITY : -INFINITY);
    return odd;
}
inline double oddDifference(double a, double b)
/* RECON: unverified */ {
    volatile double difference = a - b;
    if (!(finite)(difference)) return difference;
    volatile double virtualB = a - difference;
    volatile double virtualA = difference + virtualB;
    volatile double errorB = virtualB - b;
    volatile double errorA = a - virtualA;
    const double error = errorA + errorB;
    double odd = difference;
    uint64_t bits;
    std::memcpy(&bits, &odd, sizeof(bits));
    if (error != 0.0 && (bits & 1u) == 0)
        odd = nextafter(odd, error > 0.0 ? INFINITY : -INFINITY);
    return odd;
}
inline float storeRounded(double sum)
/* RECON: unverified */ {
    if (!(finite)(sum))
        return static_cast<float>(sum);
    if (sum != 0.0 && std::fabs(sum) < FLT_MIN)
    {
         
        int exponent;
        std::frexp(sum,&exponent);
        const float rounded=static_cast<float>(std::ldexp(sum,-exponent));
        return static_cast<float>(std::ldexp(static_cast<double>(rounded),exponent));
    }
    return static_cast<float>(sum);
}
 
 
 
 
inline float add(double a, double b)
/* RECON: unverified */ {
#if defined(_MSC_VER) && defined(_M_IX86)
    float result;
    __asm {
        fld qword ptr a
        fadd qword ptr b
        fstp dword ptr result
    }
    return result;
#else
    return storeRounded(oddSum(a,b));
#endif
}
inline float sub(double a, double b)
/* RECON: unverified */ {
#if defined(_MSC_VER) && defined(_M_IX86)
    float result;
    __asm {
        fld qword ptr a
        fsub qword ptr b
        fstp dword ptr result
    }
    return result;
#else
     
     
     
    return storeRounded(oddDifference(a,b));
#endif
}

 
 
 
 
inline double subRegister(double a, double b)
/* RECON: unverified */ {
#if defined(_MSC_VER) && defined(_M_IX86)
    double result;
    __asm {
        fld qword ptr a
        fsub qword ptr b
        fstp qword ptr result
    }
    return result;
#else
    const double odd=oddDifference(a,b);
    if (odd==0.0) return odd;
    if (!(finite)(odd)) {
        if (std::isinf(odd) && (finite)(a) && (finite)(b))
            return copysign(DBL_MAX,odd);
        return odd;
    }
    int exponent;
    std::frexp(odd,&exponent);
    const float rounded=static_cast<float>(std::ldexp(odd,-exponent));
    if (exponent==DBL_MAX_EXP && std::fabs(rounded)==1.0f)
        return copysign(DBL_MAX,rounded);
    return std::ldexp(static_cast<double>(rounded),exponent);
#endif
}
#if defined(_MSC_VER) && defined(_M_IX86)
inline bool greaterAfterSub(float threshold, double a, double b)
/* RECON: unverified */ {
    unsigned short status;
    __asm {
        fld qword ptr a
        fsub qword ptr b
        fld dword ptr threshold
        fcompp
        fnstsw ax
        mov status, ax
    }
    return (status & 0x4500u)==0;
}
#endif
}
#endif
