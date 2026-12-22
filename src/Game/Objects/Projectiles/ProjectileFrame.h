#line 1 "Game/Objects/Projectiles/ProjectileFrame.h"
#ifndef BF2_PROJECTILEFRAME_H
#define BF2_PROJECTILEFRAME_H

#include "../../../Math/Vec3.h"
#include "../../../Platform/X87Compat.h"
#include <cfloat>

namespace dice { namespace hfe { namespace world { namespace projectile_frame {

 
 
#if DEDICATED
typedef float Real;







#else
typedef float Real;
inline Real ((Real a)+(Real b)) { volatile Real r = a + b; return r; }
inline Real ((Real a)-(Real b)) { volatile Real r = a - b; return r; }
inline Real ((Real a)*(Real b)) { volatile Real r = a * b; return r; }
inline Real ((Real a)/(Real b)) { volatile Real r = a / b; return r; }
inline float ((float)(Real a)) { return a; }
inline Real fabsf(Real a) { return std::fabs(a); }
inline Real sqrtf(Real a) { return std::sqrt(a); }
#endif

struct Registers { Real x, y, z; };
inline bool greaterThan(Real a, Real b)
{ return (((a))>((b))); }
inline Registers load(const Vec3& v) { { Registers ret_={Real(v.x), Real(v.y), Real(v.z)}; return ret_; } }
inline Vec3 stored(const Registers& v)
{
    Vec3 result;
    result.x = ((float)(v.x)); result.y = ((float)(v.y)); result.z = ((float)(v.z));
    return result;
}
inline Registers cross(const Registers& a, const Registers& b)
{
    { Registers ret_={((((a.y)*(b.z)))-(((a.z)*(b.y)))),
            ((((a.z)*(b.x)))-(((a.x)*(b.z)))),
            ((((a.x)*(b.y)))-(((a.y)*(b.x))))}; return ret_; }
}
inline Real lengthZYX(const Registers& v)
{ return ((((v.z)*(v.z)))+(((((v.y)*(v.y)))+(((v.x)*(v.x)))))); }
inline float speed(Real length)
{
    float value = ((float)(sqrtf(length)));
#if DEDICATED && !defined(_MSC_VER)
     
     
    if (isnan(value)) value = std::sqrt(((float)(length)));
#endif
    return value;
}

 
 
 
 
inline void normalise(Vec3& v, Real length, bool spillDifference, Real* retained = 0)
{
    const Real difference = ((length)-(Real(1)));
    const Real tested = spillDifference ? Real(((float)(difference))) : difference;
     
     
    if (greaterThan(Real(FLT_EPSILON),fabsf(tested))) return;
    if (greaterThan(Real(FLT_EPSILON),fabsf(length))) {
        v.x = v.y = v.z = 0.0f;
        return;
    }
    Real root = sqrtf(length);
#if DEDICATED && !defined(_MSC_VER)
     
    if (((root)!=(root))) {
         
        if (retained) *retained = Real(((float)(*retained)));
        root = Real(std::sqrt(((float)(length))));
    }
#endif
    const Real inverse = ((Real(1))/(root));
    Registers n;
    n.x = ((Real(v.x))*(inverse));
    n.y = ((Real(v.y))*(inverse));
    n.z = ((Real(v.z))*(inverse));
    v = stored(n);
}

 
inline void normalisePe(Vec3& v)
{
     
     
    const Registers a = load(v);
    const float length = ((float)(((((((a.x)*(a.x)))+(((a.y)*(a.y)))))+(((a.z)*(a.z))))));
    normalise(v,Real(length),false);
}

 
 
inline void rebuild(Vec3& right, Vec3& up, const Vec3& forward, bool penetration)
{
    const Registers f = load(forward);
    const Registers r = cross(load(up),f);
    right = stored(r);
#if DEDICATED && !defined(_MSC_VER)
    const Real rightLength = penetration
        ? ((((r.z)*(r.z)))+(((((r.x)*(r.x)))+(((r.y)*(r.y)))))) : lengthZYX(r);
    normalise(right,rightLength,false);
    const Registers rr = load(right);
    Registers u;
     
     
    u.x = ((penetration ? Real(((float)(((f.y)*(rr.z))))) : ((f.y)*(rr.z)))-(((f.z)*(rr.y))));
    u.y = ((((f.z)*(rr.x)))-(((f.x)*(rr.z))));
    u.z = ((((f.x)*(rr.y)))-(((f.y)*(rr.x))));
    up = stored(u);
    const Real upLength = penetration
        ? ((((((u.y)*(u.y)))+(((Real(up.x))*(Real(up.x))))))+(((u.z)*(u.z)))) : lengthZYX(u);
    normalise(up,upLength,true);
#else
    normalisePe(right);
    up = stored(cross(f,load(right)));
    normalisePe(up);
#endif
}

} } } }
#endif
