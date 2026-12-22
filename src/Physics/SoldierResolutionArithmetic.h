/* RECON: partial */ #line 1 "Physics/SoldierResolutionArithmetic.h"
 
#pragma once
#include "SoldierContactArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace soldier_resolution_arithmetic {

 
inline float closingSquared(const Vec3& tangent,const Vec3& speed)
/* RECON: unverified */ {
    const __typeof__(soldier_contact_arithmetic::difference(tangent,speed)) d = soldier_contact_arithmetic::difference(tangent,speed);
    (void)((float)(d.x)); const float x=((d.x)*(d.x));
    (void)((float)(d.y)); const float y=((d.y)*(d.y));
    (void)((float)(d.z)); const float z=((d.z)*(d.z));
    return ((z)+(((x)+(y))));
}
 
 
inline float reachSquared(const Vec3& velocity,const Vec3& otherVelocity,
                          float radius,float otherRadius,float dt)
/* RECON: unverified */ {
    const __typeof__(soldier_contact_arithmetic::difference(velocity,otherVelocity)) difference = soldier_contact_arithmetic::difference(velocity,otherVelocity);
    (void)((float)(difference.y)); (void)((float)(difference.z)); (void)((float)(difference.x));
    const float root=drag_arithmetic::root(drag_arithmetic::squared(difference));
    const float reach=(((((radius))+((otherRadius))))-(((root)*((dt)))));
    return ((float)(((reach)*(reach))));
}
 
 
inline Vec3 accumulatedImpulse(const Vec3& speed,float elasticity,float modifier)
/* RECON: unverified */ {
    const float bounce=(((elasticity))+((1)));
    const float x=(((speed.x))*(bounce)),y=(((speed.y))*(bounce)),z=(((speed.z))*(bounce));
    (void)((float)(x)); (void)((float)(y)); (void)((float)(z));
    return Vec3(((float)(((x)*((modifier))))),((float)(((y)*((modifier))))),((float)(((z)*((modifier))))));
}
 
inline Vec3 foot(const float* matrix,const float* vertex,float scale,const Vec3& position)
/* RECON: unverified */ {
    const soldier_contact_arithmetic::Vector scaled={(((scale))*((vertex[0]))),
        (((scale))*((vertex[1]))),(((scale))*((vertex[2])))};
    (void)soldier_contact_arithmetic::stored(scaled);
    const __typeof__(soldier_contact_arithmetic::rotated(matrix,scaled)) rotated = soldier_contact_arithmetic::rotated(matrix,scaled);
    (void)soldier_contact_arithmetic::stored(rotated);
    return soldier_contact_arithmetic::stored(soldier_contact_arithmetic::translated(rotated,position));
}
} } } }
#endif
