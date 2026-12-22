/* RECON: partial */ #line 1 "Physics/SoldierContactArithmetic.h"
 
#pragma once
#include "DragArithmetic.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace soldier_contact_arithmetic {

typedef drag_arithmetic::Vector Vector;
inline Vector load(const Vec3& v) /* RECON: unverified */ { { Vector ret_={(v.x),(v.y),(v.z)}; return ret_; } }
inline Vec3 stored(const Vector& v) /* RECON: unverified */ { return Vec3(((float)(v.x)),((float)(v.y)),((float)(v.z))); }
inline Vector difference(const Vec3& a,const Vec3& b)
/* RECON: unverified */ { { Vector ret_={(((a.x))-((b.x))),(((a.y))-((b.y))),(((a.z))-((b.z)))}; return ret_; } }
inline float squaredXYZ(const Vector& v)
/* RECON: unverified */ { return ((((((v.x)*(v.x)))+(((v.y)*(v.y)))))+(((v.z)*(v.z)))); }
 
inline Vector rotated(const float* m,const Vector& p)
/* RECON: unverified */ {
    { Vector ret_={(((((((m[4]))*(p.y)))+((((m[0]))*(p.x)))))+((((m[8]))*(p.z)))),
        (((((m[9]))*(p.z)))+((((((m[5]))*(p.y)))+((((m[1]))*(p.x)))))),
        ((((p.z)*((m[10]))))+(((((p.y)*((m[6]))))+(((p.x)*((m[2])))))))}; return ret_; }
}
inline Vector translated(const Vector& v,const Vec3& p)
/* RECON: unverified */ { { Vector ret_={((v.x)+((p.x))),((v.y)+((p.y))),((v.z)+((p.z)))}; return ret_; } }
inline Vector transformed(const float* m,const Vec3& p)
/* RECON: unverified */ { return translated(rotated(m,load(p)),Vec3(m[12],m[13],m[14])); }
 
inline Vec3 travelDirection(const Vec3& travel)
/* RECON: unverified */ {
    const float sq=squaredXYZ(load(travel));
    const float epsilon=(0.00000011920929f);
    if (((epsilon)>(fabsf((((float)(((sq)-((1)))))))))) return travel;
    if (((epsilon)>(fabsf(sq)))) return Vec3(0,0,0);
    const float inverse=(((1))/(drag_arithmetic::root(sq)));
    return Vec3(((float)((((travel.x))*(inverse)))),((float)((((travel.y))*(inverse)))),
        ((float)((((travel.z))*(inverse)))));
}
 
inline float sampleHeight(float position,int index,float step,float base)
/* RECON: unverified */ { return ((float)((((position))+((((((static_cast<float>(index)))*((step))))+((base))))))); }
 
inline void sweep(const Vec3& sample,const Vec3& extension,const Vec3& travel,
                  Vec3& start,Vec3& direction)
/* RECON: unverified */ {
    const Vector s=difference(sample,extension);
    start=stored(s);
    direction=Vec3(((float)(((((s.x)+((travel.x))))-(s.x)))),
        ((float)(((((s.y)+((travel.y))))-(s.y)))),((float)(((((s.z)+((travel.z))))-(s.z)))));
}
} } } }
#endif
