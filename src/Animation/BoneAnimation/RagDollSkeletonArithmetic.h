/* RECON: partial */ #line 1 "Animation/BoneAnimation/RagDollSkeletonArithmetic.h"
 
#pragma once
#include "RagDollConstraintArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace anim { namespace skeleton_arithmetic {
using namespace constraint_arithmetic;
inline Vector difference(const Vec3& a,const Vec3& b)
/* RECON: unverified */ { { Vector ret_={(((a.x))-((b.x))),(((a.y))-((b.y))),(((a.z))-((b.z)))}; return ret_; } }
 
inline float distance(const Vec3& a,const Vec3& b)
/* RECON: unverified */ {
    const Vector d=difference(a,b); ((float)(d.x)); ((float)(d.y)); ((float)(d.z));
    return rootAcross(((((((d.y)*(d.y)))+(((d.x)*(d.x)))))+(((d.z)*(d.z)))));
}
 
 
inline Vec3 normal(const Vector& v,bool arm=false)
/* RECON: unverified */ {
    const Vec3 saved(((float)(v.x)),((float)(v.y)),((float)(v.z)));
    const float xx=((v.x)*(v.x)),yy=((v.y)*(v.y)),zz=((v.z)*(v.z));
    const float sq=arm ? ((((zz)+(yy)))+(xx)) : ((zz)+(((yy)+(xx))));
    const float epsilon=(0.00000011920929f);
    if (((epsilon)>(fabsf(((sq)-((1))))))) return saved;
    if (((epsilon)>(fabsf(sq)))) return Vec3(0,0,0);
    const float inverse=(((1))/(rootAcross(sq)));
    return Vec3(((float)((((saved.x))*(inverse)))),((float)((((saved.y))*(inverse)))),((float)(((inverse)*((saved.z))))));
}
 
inline Vec3 legNormal(const Vec3& a,const Vec3& b,const Vec3& origin)
/* RECON: unverified */ {
    const Vector av=difference(a,origin),bv=difference(b,origin);
    ((float)(av.x)); ((float)(av.y)); ((float)(av.z)); ((float)(bv.x)); ((float)(bv.z));
    const float by=(((float)(bv.y)));
    const Vector n={((((bv.y)*(av.z)))-(((av.y)*(bv.z)))),
        ((((bv.z)*(av.x)))-(((av.z)*(bv.x)))),((((bv.x)*(av.y)))-(((av.x)*(by))))};
    return normal(n);
}
 
 
inline Vec3 armNormal(const Vec3& a,const Vec3& b,const Vec3& origin)
/* RECON: unverified */ {
    const Vector av=difference(a,origin),bv=difference(b,origin);
    ((float)(av.x)); ((float)(av.y)); ((float)(bv.x)); ((float)(bv.y)); ((float)(bv.z));
    const float az=(((float)(av.z)));
    const Vector n={((((av.z)*(bv.y)))-(((bv.z)*(av.y)))),
        ((((bv.z)*(av.x)))-(((az)*(bv.x)))),((((av.y)*(bv.x)))-(((av.x)*(bv.y))))};
    return normal(n,true);
}
 
inline Vec3 hint(const Vec3& n,const Vec3& d)
/* RECON: unverified */ {
    return Vec3(((float)((((((n.y))*((d.z))))-((((n.z))*((d.y))))))),
        ((float)((((((n.z))*((d.x))))-((((d.z))*((n.x))))))),
        ((float)((((((d.y))*((n.x))))-((((d.x))*((n.y))))))));
}
 
inline Vec3 translate(const Vec3& p,const Vec3& d,float distance)
/* RECON: unverified */ {
    const Vector v={(((d.x))*(distance)),(((d.y))*(distance)),((distance)*((d.z)))};
    ((float)(v.x)); ((float)(v.y)); ((float)(v.z));
    return Vec3(((float)(((v.x)+((p.x))))),((float)(((v.y)+((p.y))))),((float)(((v.z)+((p.z))))));
}
} } }
#endif
