// Selective stores in aerial obstacle sampling.
#ifndef BF2_AI_AERIALARITHMETIC_H
#define BF2_AI_AERIALARITHMETIC_H
#if DEDICATED && !defined(_MSC_VER)
#include "../../../../Platform/X87Compat.h"
#include "../../../../Math/Vec3.h"
namespace dice { namespace hfe { namespace ai { namespace aerial_arithmetic {
using bf2x87::wide;
using R = bf2x87::Real;

// ELF 002CA024..002CA04F.
inline R dot(const Vec3& a, const Vec3& b)
{
    return (wide(a.y) * wide(b.y) + wide(a.x) * wide(b.x)) + wide(a.z) * wide(b.z);
}

// ELF 002CA0CB..002CA0FA and 002CA150..002CA16C.
inline R dotXFirst(const Vec3& a, const Vec3& b)
{
    return (wide(a.x) * wide(b.x) + wide(a.y) * wide(b.y)) + wide(a.z) * wide(b.z);
}

// ELF 002CA2D7..002CA326: non-popping product stores precede the reciprocal.
inline Vec3 direction(const Vec3& facing, float speed)
{
    const R x = wide(facing.x) * wide(speed), y = wide(facing.y) * wide(speed),
            z = wide(facing.z) * wide(speed);
    if (wide(speed) > wide(0.00001f))
    {
        const R inverse = wide(1.0f) / wide(speed);
        return {static_cast<float>(x * inverse), static_cast<float>(y * inverse),
                static_cast<float>(z * inverse)};
    }
    return {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)};
}

// ELF 002CA329..002CA363: float quotient before CVTTSS2SI and signed minimum count.
inline int count(float speed, float safety)
{
    const float quotient = static_cast<float>((wide(speed) * wide(safety) * wide(speed)) / wide(15.0f));
    const int value = bf2x87::toIntTruncate(wide(quotient)) + 2;
    return value < 5 ? 5 : value;
}

// ELF 002CA380..002CA3EE / 002CA640..002CA6AE: both multiplications stay live.
inline float sample(float direction, float index, float step, float origin)
{
    return static_cast<float>((wide(direction) * wide(index)) * wide(step) + wide(origin));
}

// ELF 002CA578..002CA5A4 / 002CA5F1..002CA633: facing has already spilled.
inline float side(float facing, float axis, bool right)
{
    const R offset = wide(0.1f) * wide(axis);
    return static_cast<float>(right ? offset + wide(facing) : wide(facing) - offset);
}

// ELF 002CA176..002CA1CF: factor consumes the live dot before the argument store.
inline float gain(R forward, float range, float addition, float minimum)
{
    R factor = wide(0.0f);
    if (forward > wide(0.1f))
    {
        factor = bf2x87::abs(forward) / wide(range);
        if (factor > wide(1.0f)) factor = wide(1.0f);
    }
    return static_cast<float>(factor * wide(addition) + wide(minimum));
}
}}}}
#endif
#endif
