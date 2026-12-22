/* RECON: partial */ #line 1 "Physics/SoldierRayArithmetic.h"
 
#pragma once
#include "SoldierContactArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace soldier_ray_arithmetic {

 
 
inline bool entersSphere(Vec3* position,Vec3* normal,const Vec3& start,const Vec3& end,
                         const Vec3& center,float radius)
/* RECON: unverified */ {
    using soldier_contact_arithmetic::Vector;
    const Vector p=soldier_contact_arithmetic::difference(start,center);
    (void)soldier_contact_arithmetic::stored(p);
    const float c=((((((p.z)*(p.z)))+(((((p.y)*(p.y)))+(((p.x)*(p.x)))))))-((((radius))*((radius)))));
    if ((((0))>=(c))) return false;
    const Vector q=soldier_contact_arithmetic::difference(end,center);
    (void)soldier_contact_arithmetic::stored(q);
    const Vector d={((q.x)-(p.x)),((q.y)-(p.y)),((q.z)-(p.z))};
    const Vec3 direction=soldier_contact_arithmetic::stored(d);
    const float xx=((float)(((d.x)*(d.x))));
    const float xy=((float)(((((d.y)*(d.y)))+((xx)))));
    const float a=((((d.z)*(d.z)))+((xy)));
    const float savedA=((float)(a));
    float b=((((p.z)*(d.z)))+(((((p.y)*(d.y)))+(((p.x)*(d.x))))));
    b=((b)+(b));
    const float discriminant=((((b)*(b)))-(((c)*(((a)*((4)))))));
    if ((((0))>=(discriminant))) return false;
    float root,numerator;
    if ((((0))>(b))) {
        const float negativeB=-((float)(b));
        root=drag_arithmetic::root(discriminant);
        numerator=(((negativeB))-(root));
    } else {
        root=sqrtf(discriminant);
        if (((root)!=(root))) {
            b=(((float)(b)));
            root=(::sqrtf(((float)(discriminant))));
        }
        numerator=((root)-(b));
    }
    const float fraction=((numerator)/((((savedA))+((savedA)))));
    if (!(((1))>(fraction)) || !((fraction)>=((0)))) return false;
    if (position) {
        position->x=((float)((((((direction.x))*(fraction)))+((start.x)))));
        position->y=((float)((((((direction.y))*(fraction)))+((start.y)))));
        position->z=((float)(((((fraction)*((direction.z))))+((start.z)))));
    }
    if (normal) *normal=soldier_contact_arithmetic::travelDirection(
        Vec3(-direction.x,-direction.y,-direction.z));
    return true;
}
} } } }
#endif
