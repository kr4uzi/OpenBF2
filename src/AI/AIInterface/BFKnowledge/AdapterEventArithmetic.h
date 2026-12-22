/* RECON: partial */ #line 1 "AI/AIInterface/BFKnowledge/AdapterEventArithmetic.h"
 
 
#pragma once
#if DEDICATED && !defined(_MSC_VER)
#include "../../../Platform/X87Compat.h"
namespace dice { namespace hfe { namespace ai { namespace adapter_event_arithmetic {



 
 
inline float rotationDegrees(float degrees)
/* RECON: unverified */ {
    float value=(degrees)*(.017453292f);
    if ((-3.1415927f)>value) value=(-3.1415927f);
    else if (value>bf2x87::wide(3.1415927f)) value=(3.1415927f);
    return ((float)(value));
}

 
 
inline float botDeviation(double now,double since,float correction,float skill,float deviation,float scale)
/* RECON: unverified */ {
    const float elapsed=((float)((now)-(since)));
    float rate=(elapsed)*(correction);
    if (rate>bf2x87::wide(1)) rate=(1);
    float factor=(1)-rate;
    float strength=(1)-(skill);
    factor=factor*(.5f);
    strength=strength*(deviation);
    factor=factor+(.5f);
    strength=strength*(scale);
    return ((float)(factor*strength));
}

 
 
inline float switchTeamRatio(float percent)
/* RECON: unverified */ {
    return ((float)(((1)/((percent)*(.0099999998f)))*(100)));
}
}}}}
#endif
