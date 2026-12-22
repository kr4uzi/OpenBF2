/* RECON: partial */ #line 1 "Math/ProportionalArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace proportional_arithmetic {

 
 
inline void step(float target,float rate,int steps,float& value)
/* RECON: unverified */ {
    const float previous=(value);
    const float error=(((target))-(previous));
    if ((((0.0000099999997f))>(fabsf((((float)(error))))))) return;
    float change;
    if (((error)>((0)))) {
        const float count=static_cast<float>(steps);  
        change=(((((count))*(error)))*((rate)));
        if (((change)>(error))) change=error;
    } else if ((((0))>(error))) {
        const float count=static_cast<float>(steps);
        change=(((((count))*(error)))*((rate)));
        if (!((change)>(error))) change=error;
    } else return;
    const float next=((previous)+(change));
    value=((float)(next));
    if ((((0.000099999997f))>(fabsf(next)))) value=0;
}
} } }
#endif
