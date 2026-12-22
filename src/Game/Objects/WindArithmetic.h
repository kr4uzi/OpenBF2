#line 1 "Game/Objects/WindArithmetic.h"
 
#pragma once
#include "../../Physics/DragArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace wind_arithmetic {

typedef drag_arithmetic::Vector Vector;
inline Vector difference(const Vec3& a,const Vec3& b)
{ { Vector ret_={(((a.x))-((b.x))),(((a.y))-((b.y))),(((a.z))-((b.z)))}; return ret_; } }
inline Vec3 stored(const Vector& v) { return Vec3(((float)(v.x)),((float)(v.y)),((float)(v.z))); }
 
inline Vec3 rotated(const float* m,const Vec3& p)
{
    return Vec3(((float)((((((((m[4]))*((p.y))))+((((m[0]))*((p.x))))))+((((m[8]))*((p.z))))))),
        ((float)((((((m[9]))*((p.z))))+((((((m[5]))*((p.y))))+((((m[1]))*((p.x))))))))),
        ((float)((((((p.z))*((m[10]))))+((((((p.y))*((m[6]))))+((((p.x))*((m[2]))))))))));
}
inline float squared(const Vector& v)
{ return ((((v.z)*(v.z)))+(((((v.y)*(v.y)))+(((v.x)*(v.x)))))); }
 
inline float factor(float ratio) { return (((1))-((((1))>(ratio)) ? ratio : (1))); }
 
inline float attenuation(const Vec3& position,const Vec3& centre,float falloff)
{ return factor(((wind_arithmetic::squared(difference(centre,position)))/((((falloff))*((falloff)))))); }
 
 
inline Vector normalised(const Vector& v,float sq)
{
    const float epsilon=(0.00000011920929f);
    if (((epsilon)>(fabsf((((float)(((sq)-((1)))))))))) return v;
    if (((epsilon)>(fabsf(sq)))) { Vector ret_={(0),(0),(0)}; return ret_; }
    const Vec3 saved=stored(v);
    const float inverse=(((1))/(drag_arithmetic::root(sq)));
    { Vector ret_={(((float)((((saved.x))*(inverse))))),(((float)((((saved.y))*(inverse))))),
        (((float)(((inverse)*((saved.z))))))}; return ret_; }
}
 
inline float axialDistance(const Vector& delta,const Vec3& axis)
{ return ((((delta.z)*((axis.z))))+(((((delta.y)*((axis.y))))+(((delta.x)*((axis.x))))))); }
inline Vector radial(const Vec3& delta,const Vec3& axis,float axial)
{ { Vector ret_={(((delta.x))-((((axis.x))*(axial)))),(((delta.y))-((((axis.y))*(axial)))),
    (((delta.z))-(((axial)*((axis.z)))))}; return ret_; } }
 
inline float radialSquared(const Vector& v)
{ return ((((((v.x)*(v.x)))+(((v.y)*(v.y)))))+(((v.z)*(v.z)))); }
 
inline float blend(float sq,float falloffSq)
{
    const float ratio=((((sq)/(falloffSq)))+((0.2f)));
    return ((float)((((1))>(ratio)) ? ratio : (1)));
}
 
inline Vec3 blended(const Vector& radial,const Vec3& axis,float blend)
{
    const float other=(((1))-((blend)));
    return Vec3(((float)(((((radial.x)*((blend))))+((((axis.x))*(other)))))),
        ((float)(((((radial.y)*((blend))))+((((axis.y))*(other)))))),
        ((float)(((((radial.z)*((blend))))+(((other)*((axis.z))))))));
}
} } } }
#endif
