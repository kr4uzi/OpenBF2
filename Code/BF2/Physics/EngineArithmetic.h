// [INFERRED] Shared placement for the ELF engine control expressions.
#pragma once
#include "../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace engine_arithmetic {
using namespace bf2x87;
// ELF 082A2FA0..082A2FF9; double the mapped angle, multiply by float pi, divide by 360.
inline Real wantedAngle(float input,float maximum,float initial)
{
    Real value=wide(input);
    if (less(value,wide(-1))) value=wide(-1);
    if (greater(value,wide(1))) value=wide(1);
    const Real mapped=add(mul(sub(wide(maximum),wide(initial)),value),wide(initial));
    return div(mul(add(mapped,mapped),wide(3.1415927f)),wide(360));
}
// ELF 082A3000..082A302F; the step and selected angle never spill.
inline Real approachAngle(float wanted,float dt,float angle,float speed)
{
    const Real step=mul(mul(wide(0.01745329238474369f),wide(speed)),wide(dt));
    if (greater(wide(angle),wide(wanted))) {
        const Real next=sub(wide(angle),step);
        return !greater(wide(wanted),next) ? next : wide(wanted);
    }
    const Real next=add(wide(angle),step);
    return greater(wide(wanted),next) ? next : wide(wanted);
}
// ELF 082A1703..082A1727; unordered ratio passes through the upper clamp.
inline Real airDensity(float height,Real zeroAt)
{
    const Real ratio=div(wide(height),zeroAt);
    if (less(ratio,wide(0))) return wide(1);
    return sub(wide(1),greater(ratio,wide(1)) ? wide(1) : ratio);
}
} } } }
#endif
