/* RECON: partial */ #line 1 "Physics/SoldierPoseArithmetic.h"
 
#pragma once
#include "SoldierArithmetic.h"
#include "../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace soldier_pose_arithmetic {

inline float unit(float value)
/* RECON: unverified */ {
    if ((((-1))>(value))) return (-1);
    return ((value)>((1))) ? (1) : value;
}
 
inline float lookAngle(const float* mine,const float* camera,bool yaw)
/* RECON: unverified */ {
    const float dot=(((((((mine[1]))*((camera[1]))))+((((mine[0]))*((camera[0]))))))+((((mine[2]))*((camera[2])))));
    const float argument=((float)(unit(unit(dot))));
     
     
    const float angle=yaw ? -(asinf(argument)) : asinf(argument);  
    return ((float)(((angle)*((-57.295776f)))));
}
 
inline bool settle(float& value,float dt)
/* RECON: unverified */ {
    float next=(((value))-((dt)));
    if ((((0))>(next))) next=(0);
    else if (((next)>((value)))) next=(value);
    value=((float)(next));
    return next==(0);
}
 
 
inline float head(float& current,float goal,float dt,float factor)
/* RECON: unverified */ {
    const float target=(goal),before=(current);
    const float rate=((float)(((fabsf(((before)-(target))))*((factor)))));
    float next=before;
    if (((before)>(target))) {
        const float step=((before)-((((rate))*((dt)))));
        next=((target)>(step)) ? target : (((step)>((80))) ? (80) : step);
        current=((float)(next));
    } else if (((target)>(before))) {
        const float step=(((((rate))*((dt))))+(before));
        next=(((-80))>(step)) ? (-80) : (((step)>(target)) ? target : step);
        current=((float)(next));
    }
    if ((((0.001f))>(fabsf((((float)(next))))))) current=0,next=(0);
    return ((float)(next));
}
 
 
inline Vec3 direction(const float* m,const Vec3& p)
/* RECON: unverified */ {
    return Vec3(((float)((((((((m[4]))*((p.y))))+((((m[0]))*((p.x))))))+((((m[8]))*((p.z))))))),
        ((float)((((((m[9]))*((p.z))))+((((((m[5]))*((p.y))))+((((m[1]))*((p.x))))))))),
        ((float)((((((p.z))*((m[10]))))+((((((p.x))*((m[2]))))+((((p.y))*((m[6]))))))))));
}
 
 
inline Vec3 tangentAdjusted(const Vec3& speed,const Vec3& tangent)
/* RECON: unverified */ {
    const float epsilon=(0.00000011920929f);
    if (((epsilon)>=(fabsf((tangent.x))))
        && ((epsilon)>=(fabsf((tangent.y))))
        && ((epsilon)>=(fabsf((tangent.z))))) return speed;
    const float x=(((speed.x))-((tangent.x))),y=(((speed.y))-((tangent.y))),z=(((speed.z))-((tangent.z)));
    const float square=((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
    if ((((0.48999998f))>(square))) return Vec3(0,0,0);
    return Vec3(((float)(x)),((float)(y)),((float)(z)));
}
 
inline void moveSpring(Vec3& displacement,const Vec3& speed,const float* m,const Vec3& scale,float dt)
/* RECON: unverified */ {
    const float side=(((((((((((speed.y))*((m[1]))))+((((speed.x))*((m[0]))))))+((((speed.z))*((m[2]))))))*((dt))))*((scale.x)));
    const float forward=(((((((((((speed.y))*((m[9]))))+((((speed.x))*((m[8]))))))+((((speed.z))*((m[10]))))))*((dt))))*((scale.z)));
    const float vertical=(((((((((speed.z))*((m[6]))))+((((((speed.y))*((m[5]))))+((((speed.x))*((m[4]))))))))*((dt))))*((scale.y)));
    displacement.x=((float)((((displacement.x))+(side))));
    const float y=((((((fabsf(side))*((-0.30000001f))))-(forward)))+((displacement.y)));
    displacement.y=((float)(y));
    displacement.y=((float)(((y)+(vertical))));
}
 
 
inline Vec3 zoomAmplitude(const Vec3& amplitude,const Vec3& damping,float factor,float fov,float camera,float weapon)
/* RECON: unverified */ {
    const float zoom=(((1))-((((((fov))-((weapon))))/((((camera))-((weapon)))))));
    const float unzoomed=(((1))-(zoom));
    const float x=(((factor))*((damping.x)));
    const float y=((float)((((damping.y))*((factor))))),z=((float)((((factor))*((damping.z)))));
    const float dx=((x)>((0))) ? ((float)((((1))/(x)))) : 0;
    const float dy=(((y))>((0))) ? ((float)((((1))/((y))))) : 0;
    const float dz=(((z))>((0))) ? ((float)((((1))/((z))))) : 0;
    return Vec3(((float)((((((((amplitude.x))*(zoom)))*((dx))))+(((unzoomed)*((amplitude.x))))))),
        ((float)(((((unzoomed)*((amplitude.y))))+((((((amplitude.y))*(zoom)))*((dy))))))),
        ((float)(((((unzoomed)*((amplitude.z))))+((((((amplitude.z))*(zoom)))*((dz))))))));
}
 
inline void offsetSpring(float* root,const float* camera,const Vec3& amplitude,const Vec3& displacement)
/* RECON: unverified */ {
    const float x=(((amplitude.x))*((displacement.x)));
    const float y=(((amplitude.y))*((displacement.y)));
    const float z=(((amplitude.z))*((displacement.z)));
    root[12]=((float)((((((((((camera[4]))*(y)))+((((camera[0]))*(x)))))+((((camera[8]))*(z)))))+((root[12])))));
    root[13]=((float)((((((((camera[9]))*(z)))+((((((camera[5]))*(y)))+((((camera[1]))*(x)))))))+((root[13])))));
    root[14]=((float)(((((((((y)*((camera[6]))))+(((x)*((camera[2]))))))+(((z)*((camera[10]))))))+((root[14])))));
}
 
 
inline float lengthSquaredXYZ(const Vec3& v)
/* RECON: unverified */ {
    return (((((((v.x))*((v.x))))+((((v.y))*((v.y))))))+((((v.z))*((v.z)))));
}
 
inline float lengthSquaredYXZ(const Vec3& v)
/* RECON: unverified */ {
    return (((((((v.y))*((v.y))))+((((v.x))*((v.x))))))+((((v.z))*((v.z)))));
}
 
inline bool preferLocal(const Vec3& local,const Vec3& absolute)
/* RECON: unverified */ {
    float a=drag_arithmetic::root(lengthSquaredXYZ(local));
    const float sq=lengthSquaredXYZ(absolute);
    float b=sqrtf(sq);
    if (((b)!=(b))) { a=(((float)(a))); b=(::sqrtf(((float)(sq)))); }
    return ((a)>(((b)*((1.5f)))));
}
inline Vec3 normalized(Vec3 value,float square,bool storedTest)
/* RECON: unverified */ {
    float distance=((square)-((1)));
    if (storedTest) distance=(((float)(distance)));
    const float epsilon=(0.00000011920929f);
    if (((epsilon)>(fabsf(distance)))) return value;
    if (((epsilon)>(fabsf(square)))) return Vec3(0,0,0);
    const float inverse=(((1))/(drag_arithmetic::root(square)));
    return Vec3(((float)((((value.x))*(inverse)))),((float)((((value.y))*(inverse)))),((float)((((value.z))*(inverse)))));
}
 
 
inline Vec3 hitForce(Vec3 value,float up,float force)
/* RECON: unverified */ {
    value=normalized(value,lengthSquaredYXZ(value),false);
    const float y=(((value.y))*((up)));
    value.y=((float)(y));
    const float sq=(((((((value.x))*((value.x))))+(((y)*(y)))))+((((value.z))*((value.z)))));
    value=normalized(value,sq,true);
    return Vec3(((float)((((value.x))*((force))))),((float)((((value.y))*((force))))),((float)((((value.z))*((force))))));
}
 
 
inline Vec3 landingRay(const Vec3& speed,const float& height)
/* RECON: unverified */ {
    const float h=(height),x=(((speed.x))*(h)),y=(((speed.y))*(h)),z=((h)*((speed.z)));
    Vec3 value(((float)(x)),((float)(y)),((float)(z)));
    const float x2=((x)*(x)),z2=((z)*(z));
    float square=((((((y)*(y)))+(x2)))+(z2));
    const float bound=(((height))*((height)));
    if (!((square)>(bound))) {
        if (!((bound)>(square))) return value;
        value.y=-1;
        square=((((x2)+((1))))+(z2));
    }
    value=normalized(value,square,true);
    const float scale=(height);
    return Vec3(((float)((((value.x))*(scale)))),((float)((((value.y))*(scale)))),((float)(((scale)*((value.z))))));
}
} } } }
#endif
