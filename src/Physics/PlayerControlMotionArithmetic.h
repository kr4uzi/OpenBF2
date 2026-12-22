#line 1 "Physics/PlayerControlMotionArithmetic.h"
 
#pragma once
#include "DragArithmetic.h"
#include "../Platform/X87Compat.h"
#include "../Math/Mat4.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace player_control_motion_arithmetic {

 
inline Vec3 local(const Mat4& m,const Vec3& v,bool acceleration=false)
{
    const float xy=(((((v.y))*((m.m[1]))))+((((v.x))*((m.m[0])))));
    const float z=(((v.z))*((m.m[2])));
    return Vec3(((float)(acceleration ? ((z)+(xy)) : ((xy)+(z)))),
        ((float)((((((v.z))*((m.m[6]))))+((((((v.y))*((m.m[5]))))+((((v.x))*((m.m[4]))))))))),
        ((float)((((((v.z))*((m.m[10]))))+((((((v.y))*((m.m[9]))))+((((v.x))*((m.m[8]))))))))));
}
inline float unit(float value)
{
    if ((((-1))>(value))) return (-1);
    return ((value)>((1))) ? (1) : value;
}
 
inline float regulate(float acceleration,float accelerationScale,float speed,float scale,float gravity=(0))
{ return ((float)(unit((((((((((acceleration))-(gravity)))*((accelerationScale))))+((speed))))*((scale)))))); }
 
inline float angle(float degrees)
{ return cosf(((float)((((((degrees))*((6.2831855f))))/((360)))))); }  
 
inline float fade(float up,float none,float maximum,float correction)
{ return ((float)((((((((up))-((none))))/((((maximum))-((none))))))*((correction))))); }
 
inline float distanceSquared(const Vec3& a,const Vec3& b)
{
    const float x=(((b.x))-((a.x))),y=(((b.y))-((a.y))),z=(((b.z))-((a.z)));
    return ((((z)*(z)))+(((((y)*(y)))+(((x)*(x))))));
}
} } } }
#endif
