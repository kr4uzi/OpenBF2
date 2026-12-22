/* RECON: partial */ #line 1 "Game/Objects/Game/ZiplineEntryArithmetic.h"
 
#pragma once
#include "../../../Platform/X87Compat.h"
#include "../../../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace zipline_entry_arithmetic {

inline float squaredDifference(const Vec3& a,const Vec3& b)
/* RECON: unverified */ {
    const float x=(((a.x))-((b.x))), y=(((a.y))-((b.y))), z=(((a.z))-((b.z)));
    return ((((z)*(z)))+(((((y)*(y)))+(((x)*(x))))));
}
 
 
inline float segmentDistance(const Vec3& start,const Vec3& end,const Vec3& from)
/* RECON: unverified */ {
    const float squared=squaredDifference(end,start);
    if ((((1.1920929e-7f))>(squared))) return (-1);
    const float x=(((end.x))-((start.x))), y=(((end.y))-((start.y))), z=(((end.z))-((start.z)));
    const float t=(((((((((((from.x))-((start.x))))*(x)))+((((((from.y))-((start.y))))*(y)))))+((((((from.z))-((start.z))))*(z)))))/(squared));
    if ((((0))>(t)) || ((t)>((1)))) return (-1);
    const float dx=(((((start.x))+(((x)*(t)))))-((from.x)));
    const float dy=(((((start.y))+(((y)*(t)))))-((from.y)));
    const float dz=(((((start.z))+(((z)*(t)))))-((from.z)));
    return ((((dz)*(dz)))+(((((dy)*(dy)))+(((dx)*(dx))))));
}
 
inline bool longEnough(const Vec3& start,const Vec3& end,float minimum)
/* RECON: unverified */ { return !(((((minimum))*((minimum))))>(squaredDifference(end,start))); }
} } } }
#endif
