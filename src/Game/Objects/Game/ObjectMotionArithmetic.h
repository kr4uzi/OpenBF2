/* RECON: partial */ #line 1 "Game/Objects/Game/ObjectMotionArithmetic.h"
 
#pragma once
#include "../../../Physics/DragArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace object_motion_arithmetic {
using namespace drag_arithmetic;
inline float squaredDifference(const Vec3& a,const Vec3& b)
/* RECON: unverified */ {
    const Vector d={(((a.x))-((b.x))),(((a.y))-((b.y))),(((a.z))-((b.z)))};
    ((float)(d.x)); ((float)(d.y)); ((float)(d.z));
    return ((((((d.x)*(d.x)))+(((d.y)*(d.y)))))+(((d.z)*(d.z))));
}
 
inline bool stationary(const Vec3& previous,const Vec3& current)
/* RECON: unverified */ {
    return (((0.01f))>(squaredDifference(current,previous)));
}
} } } }
#endif
