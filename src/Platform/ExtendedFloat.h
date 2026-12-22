/* RECON: partial */ #line 1 "Platform/ExtendedFloat.h"
 
#ifndef BF2_PLATFORM_EXTENDEDFLOAT_H
#define BF2_PLATFORM_EXTENDEDFLOAT_H

#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

namespace bf2x87 {

class ExtendedFloat;
inline ExtendedFloat abs(ExtendedFloat value);

 
 
 
 
class ExtendedFloat {
    typedef unsigned __int128 UInt;
    uint64_t significand_;
    int exponent_;  
    bool negative_;
    static const int special = 32768;

    static int width(UInt value)
    /* RECON: unverified */ {
        const __typeof__(static_cast<uint64_t>(value >> 64)) high = static_cast<uint64_t>(value >> 64);
        return high ? 128 - __builtin_clzll(high) :
            value ? 64 - __builtin_clzll(static_cast<uint64_t>(value)) : 0;
    }
    static UInt jam(UInt value, int shift)
    /* RECON: unverified */ {
        if (shift <= 0) return value;
        if (shift >= 128) return value != 0;
        return (value >> shift) | ((value << (128 - shift)) != 0);
    }
    static bool increment(bool negative, UInt whole, UInt remainder, int shift)
    /* RECON: unverified */ {
        if (!remainder) return false;
        switch (std::fegetround()) {
        case FE_UPWARD: return !negative;
        case FE_DOWNWARD: return negative;
        case FE_TOWARDZERO: return false;
        default:
            if (shift > 128) return false;
            const UInt half = UInt(1) << (shift - 1);
            return remainder > half || (remainder == half && (whole & 1));
        }
    }
    static UInt rounded(bool negative, UInt value, int shift)
    /* RECON: unverified */ {
        if (shift <= 0) return value << -shift;
        const UInt whole = shift >= 128 ? 0 : value >> shift;
        const UInt remainder = shift >= 128 ? value : value & ((UInt(1) << shift) - 1);
        return whole + increment(negative, whole, remainder, shift);
    }
    static ExtendedFloat raw(bool negative, uint64_t sig, int exponent)
    /* RECON: unverified */ {
        ExtendedFloat result;
        result.negative_ = negative; result.significand_ = sig; result.exponent_ = exponent;
        return result;
    }
    static ExtendedFloat pack(bool negative, UInt value, int unit)
    /* RECON: unverified */ {
        if (!value) return raw(negative, 0, 0);
        const int shift = (width(value) - 64 > -16445 - unit) ?
            width(value) - 64 : -16445 - unit;
        UInt sig = rounded(negative, value, shift);
        unit += shift;
        if (!sig) return raw(negative, 0, 0);
        if (width(sig) > 64) { sig >>= 1; ++unit; }
        const int bits = width(sig);
        const int exponent = unit + bits - 1;
        if (exponent > 16383) {
            feraiseexcept(FE_OVERFLOW | FE_INEXACT);
            const int mode = std::fegetround();
            return mode == FE_TOWARDZERO || (mode == FE_DOWNWARD && !negative) ||
                (mode == FE_UPWARD && negative) ? raw(negative, UINT64_MAX, 16383) : infinity(negative);
        }
        return raw(negative, static_cast<uint64_t>(sig) << (64 - bits), exponent);
    }
    template<class T, class Bits, int Precision, int Bias> T narrow() const
    /* RECON: unverified */ {
        const int fraction = Precision - 1;
        const int exponentBits = sizeof(Bits) * 8 - Precision;
        const Bits sign = Bits(negative_) << (sizeof(Bits) * 8 - 1);
        const Bits infinityBits = ((Bits(1) << exponentBits) - 1) << fraction;
        Bits result = sign;
        if (isNaN()) result |= infinityBits | (Bits(1) << (fraction - 1)) |
            (static_cast<Bits>(significand_ >> (63 - fraction)) & ((Bits(1) << fraction) - 1));
        else if (isInf()) result |= infinityBits;
        else if (significand_) {
            const int shift = (64 - Precision > (1 - Bias) - exponent_ + 64 - Precision) ?
                64 - Precision : (1 - Bias) - exponent_ + 64 - Precision;
            UInt sig = rounded(negative_, significand_, shift);
            int exponent = exponent_;
            if (sig >= (UInt(1) << Precision)) { sig >>= 1; ++exponent; }
            if (exponent > Bias) {
                feraiseexcept(FE_OVERFLOW | FE_INEXACT);
                const int mode = std::fegetround();
                result |= mode == FE_TOWARDZERO || (mode == FE_DOWNWARD && !negative_) ||
                    (mode == FE_UPWARD && negative_) ? infinityBits - 1 : infinityBits;
            } else if (sig < (UInt(1) << fraction)) result |= static_cast<Bits>(sig);
            else {
                if (exponent < 1 - Bias) exponent = 1 - Bias;
                result |= (Bits(exponent + Bias) << fraction) |
                    (static_cast<Bits>(sig) & ((Bits(1) << fraction) - 1));
            }
            const bool inexact = shift >= 64 ? significand_ != 0 :
                (UInt(significand_) & ((UInt(1) << shift) - 1)) != 0;
            if (inexact) {
                feraiseexcept(FE_INEXACT);
                if (!(result & infinityBits)) feraiseexcept(FE_UNDERFLOW);
            }
        }
        T output; std::memcpy(&output, &result, sizeof output); return output;
    }
public:
     
    static ExtendedFloat fromBinary80(uint64_t sig,uint16_t se)
    /* RECON: unverified */ {
        const int exp=se&0x7fff;
        if(exp==0x7fff)return raw(se>>15,sig&0x7fffffffffffffffULL,special);
        return pack(se>>15,sig,(exp?exp-16383:-16382)-63);
    }
    ExtendedFloat() /* RECON: unverified */ {}
    ExtendedFloat(double value)
    /* RECON: unverified */ {
        uint64_t bits; std::memcpy(&bits, &value, 8);
        negative_ = bits >> 63;
        const int exponent = (bits >> 52) & 2047;
        const uint64_t fraction = bits & 0xfffffffffffffULL;
        if (exponent == 2047) {
            exponent_ = special; significand_ = fraction << 11;
            if (fraction && !(fraction & (1ULL << 51))) feraiseexcept(FE_INVALID);
        }
        else *this = pack(negative_, exponent ? fraction | (1ULL << 52) : fraction,
                          exponent ? exponent - 1023 - 52 : -1074);
    }
    ExtendedFloat(float value) : ExtendedFloat(static_cast<double>(value)) /* RECON: unverified */ {}
    ExtendedFloat(int value) : ExtendedFloat(static_cast<long long>(value)) /* RECON: unverified */ {}
    ExtendedFloat(unsigned value) : ExtendedFloat(static_cast<unsigned long long>(value)) /* RECON: unverified */ {}
    ExtendedFloat(long value) : ExtendedFloat(static_cast<long long>(value)) /* RECON: unverified */ {}
    ExtendedFloat(unsigned long value) : ExtendedFloat(static_cast<unsigned long long>(value)) /* RECON: unverified */ {}
    ExtendedFloat(long long value)
    /* RECON: unverified */ {
        const __typeof__(static_cast<unsigned long long>(value)) bits = static_cast<unsigned long long>(value);
        *this = pack(value < 0, value < 0 ? 0ULL - bits : bits, 0);
    }
    ExtendedFloat(unsigned long long value) /* RECON: unverified */ { *this = pack(false, value, 0); }
    ExtendedFloat(long double value)
    /* RECON: unverified */ {
#if defined(__x86_64__)
         
        unsigned char bytes[sizeof value]; std::memcpy(bytes, &value, sizeof value);
        uint64_t sig; uint16_t se;
        std::memcpy(&sig, bytes, 8); std::memcpy(&se, bytes + 8, 2);
        const int exp = se & 0x7fff;
        if (exp == 0x7fff) *this = raw(se >> 15, sig & 0x7fffffffffffffffULL, special);
        else *this = pack(se >> 15, sig, (exp ? exp - 16383 : -16382) - 63);
#elif defined(__LDBL_MANT_DIG__) && __LDBL_MANT_DIG__ == 113
         
         
         
         
        


        UInt bits;
        std::memcpy(&bits, &value, sizeof bits);
        const bool negative = (bits >> 127) != 0;
        const int exponent = static_cast<int>((bits >> 112) & 0x7fff);
        const UInt fraction = bits & ((UInt(1) << 112) - 1);
        const UInt discardedMask = (UInt(1) << 49) - 1;
        if (exponent == 0x7fff) {
            if (!fraction) *this = infinity(negative);
            else {
                if (!(fraction & (UInt(1) << 111))) feraiseexcept(FE_INVALID);
                 
                const uint64_t payload = static_cast<uint64_t>(fraction >> 49) |
                    ((fraction & discardedMask) != 0) | (1ULL << 62);
                *this = raw(negative, payload, special);
            }
        } else {
            const UInt sig = exponent ? fraction | (UInt(1) << 112) : fraction;
            *this = pack(negative, sig, (exponent ? exponent - 16383 : -16382) - 112);
            if (fraction & discardedMask) {
                 
                const bool tiny = isFinite() && (!significand_ || exponent_ < -16382);
                feraiseexcept(FE_INEXACT | (tiny ? FE_UNDERFLOW : 0));
            }
        }
#else
        *this = ExtendedFloat(static_cast<double>(value));
#endif
    }
    operator float() const /* RECON: unverified */ { return narrow<float, uint32_t, 24, 127>(); }
    operator double() const /* RECON: unverified */ { return narrow<double, uint64_t, 53, 1023>(); }
    bool isNaN() const /* RECON: unverified */ { return exponent_ == special && significand_ != 0; }
    bool isInf() const /* RECON: unverified */ { return exponent_ == special && significand_ == 0; }
    bool isFinite() const /* RECON: unverified */ { return exponent_ != special; }
    static ExtendedFloat infinity(bool negative = false) /* RECON: unverified */ { return raw(negative, 0, special); }
    static ExtendedFloat invalid()
    /* RECON: unverified */ { feraiseexcept(FE_INVALID); return raw(true, 1ULL << 62, special); }
     
     
     
    ExtendedFloat squareRoot() const
    /* RECON: unverified */ {
        if (isNaN()) {
            if (!(significand_ & (1ULL << 62))) feraiseexcept(FE_INVALID);
            return raw(negative_, significand_ | (1ULL << 62), special);
        }
        if (!isInf() && !significand_) return *this;  
        if (negative_) return invalid();
        if (isInf()) return *this;
        UInt remainder = UInt(significand_) << ((exponent_ % 2) ? 64 : 63);
        UInt root = 0;
        for (UInt bit = UInt(1) << 126; bit; bit >>= 2) {
            if (remainder >= root + bit) {
                remainder -= root + bit;
                root = (root >> 1) + bit;
            } else root >>= 1;
        }
        if (remainder) {
            feraiseexcept(FE_INEXACT);
            const int mode = std::fegetround();
             
             
            if (mode == FE_UPWARD || (mode == FE_TONEAREST && remainder > root)) ++root;
        }
        const int exponent = exponent_ >= 0 ? exponent_ / 2 : (exponent_ - 1) / 2;
        return pack(false, root, exponent - 63);
    }
    ExtendedFloat operator-() const /* RECON: unverified */ { __typeof__(*this) result = *this; result.negative_ = !negative_; return result; }
    friend ExtendedFloat abs(ExtendedFloat value) /* RECON: unverified */ { value.negative_ = false; return value; }
    friend bool operator==(ExtendedFloat a, ExtendedFloat b)
    /* RECON: unverified */ {
        if (a.isNaN() || b.isNaN()) return false;
        if (!a.isInf() && !b.isInf() && !a.significand_ && !b.significand_) return true;
        return a.negative_ == b.negative_ && a.exponent_ == b.exponent_ && a.significand_ == b.significand_;
    }
    friend bool operator!=(ExtendedFloat a, ExtendedFloat b) /* RECON: unverified */ { return !(a == b); }
    friend bool operator<(ExtendedFloat a, ExtendedFloat b)
    /* RECON: unverified */ {
        if (a.isNaN() || b.isNaN()) { feraiseexcept(FE_INVALID); return false; }
        if (a == b) return false;
        if (a.negative_ != b.negative_) return a.negative_;
        const int ae = !a.significand_ && !a.isInf() ? -32768 : a.exponent_;
        const int be = !b.significand_ && !b.isInf() ? -32768 : b.exponent_;
        return a.negative_ ? (ae > be || (ae == be && a.significand_ > b.significand_)) :
            (ae < be || (ae == be && a.significand_ < b.significand_));
    }
    friend bool operator>(ExtendedFloat a, ExtendedFloat b) /* RECON: unverified */ { return b < a; }
    friend bool operator<=(ExtendedFloat a, ExtendedFloat b) /* RECON: unverified */ { return a < b || a == b; }
    friend bool operator>=(ExtendedFloat a, ExtendedFloat b) /* RECON: unverified */ { return a > b || a == b; }
    friend ExtendedFloat operator+(ExtendedFloat a, ExtendedFloat b)
    /* RECON: unverified */ {
        if (a.isNaN()) return a;
        if (b.isNaN()) return b;
        if (a.isInf() || b.isInf()) return a.isInf() && b.isInf() && a.negative_ != b.negative_ ? invalid() : a.isInf() ? a : b;
        if (!a.significand_ && !b.significand_) return raw(a.negative_ == b.negative_ ? a.negative_ : std::fegetround() == FE_DOWNWARD, 0, 0);
        if (!a.significand_) return b;
        if (!b.significand_) return a;
        if (abs(a) < abs(b)) { __typeof__(a) t = a; a = b; b = t; }
        const UInt first = UInt(a.significand_) << 3;
        const UInt second = jam(UInt(b.significand_) << 3, a.exponent_ - b.exponent_);
        if (a.negative_ != b.negative_ && first == second) return raw(std::fegetround() == FE_DOWNWARD, 0, 0);
        return pack(a.negative_, a.negative_ == b.negative_ ? first + second : first - second, a.exponent_ - 66);
    }
    friend ExtendedFloat operator-(ExtendedFloat a, ExtendedFloat b) /* RECON: unverified */ { return a + -b; }
    friend ExtendedFloat operator*(ExtendedFloat a, ExtendedFloat b)
    /* RECON: unverified */ {
        if (a.isNaN()) return a;
        if (b.isNaN()) return b;
        if (a.isInf() || b.isInf()) return (!a.isInf() && !a.significand_) || (!b.isInf() && !b.significand_) ? invalid() : infinity(a.negative_ != b.negative_);
        return pack(a.negative_ != b.negative_, UInt(a.significand_) * b.significand_, a.exponent_ + b.exponent_ - 126);
    }
    friend ExtendedFloat operator/(ExtendedFloat a, ExtendedFloat b)
    /* RECON: unverified */ {
        if (a.isNaN()) return a;
        if (b.isNaN()) return b;
        const bool sign = a.negative_ != b.negative_;
        if (a.isInf() && b.isInf()) return invalid();
        if (a.isInf()) return infinity(sign);
        if (b.isInf()) return raw(sign, 0, 0);
        if (!b.significand_) {
            if (!a.significand_) return invalid();
            feraiseexcept(FE_DIVBYZERO); return infinity(sign);
        }
        UInt numerator = UInt(a.significand_) << 63;
        UInt quotient = numerator / b.significand_, remainder = numerator % b.significand_;
        for (int i = 0; i < 3; ++i) {
            remainder <<= 1; quotient <<= 1;
            if (remainder >= b.significand_) { remainder -= b.significand_; ++quotient; }
        }
        return pack(sign, quotient | (remainder != 0), a.exponent_ - b.exponent_ - 66);
    }
    ExtendedFloat& operator+=(ExtendedFloat value) /* RECON: unverified */ { return *this = *this + value; }
    template<class T> T integer(bool truncate) const
    /* RECON: unverified */ {
        
        if (!isFinite() || exponent_ >= std::numeric_limits<T>::digits + 1) {
            feraiseexcept(FE_INVALID); return std::numeric_limits<T>::min();
        }
        const int shift = 63 - exponent_;
        const UInt magnitude = truncate ? (shift >= 128 ? 0 : shift > 0 ? UInt(significand_) >> shift : UInt(significand_) << -shift) :
            rounded(negative_, significand_, shift);
        const UInt bound = UInt(1) << std::numeric_limits<T>::digits;
        if (magnitude > bound || (magnitude == bound && !negative_)) {
            feraiseexcept(FE_INVALID); return std::numeric_limits<T>::min();
        }
        if (magnitude == bound) return std::numeric_limits<T>::min();
        const T value = static_cast<T>(magnitude); return negative_ ? -value : value;
    }
};
}  
#endif
