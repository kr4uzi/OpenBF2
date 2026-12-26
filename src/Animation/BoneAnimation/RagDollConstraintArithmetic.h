/* RECON: partial */ #line 1 "Animation/BoneAnimation/RagDollConstraintArithmetic.h"
 
#pragma once
#include "../../Physics/DragArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace anim { namespace constraint_arithmetic {

using hfe::Vec3;
typedef hfe::world::drag_arithmetic::Vector Vector;
struct Pair { Vec3 delta; float length; };
 
 
inline float rootAcross(float sq,float* first=0,float* second=0,float* third=0)
/* RECON: unverified */ {
    float result=sqrtf(sq);
    if (((result)!=(result))) {
        if (first) *first=(((float)(*first)));
        if (second) *second=(((float)(*second)));
        if (third) *third=(((float)(*third)));
        result=(std::sqrt(((float)(sq))));
    }
    return result;
}
inline Pair pair(const Vec3& a,const Vec3& b,float* first=0,float* second=0,float* third=0,bool zFirst=false)
/* RECON: unverified */ {
    const Vector v={(((b.x))-((a.x))),(((b.y))-((a.y))),(((b.z))-((a.z)))};
    const float xy=((((v.y)*(v.y)))+(((v.x)*(v.x))));
    const float sq=zFirst ? ((((v.z)*(v.z)))+(xy)) : ((xy)+(((v.z)*(v.z))));
    Pair ret_;
    ret_.delta=Vec3(((float)(v.x)),((float)(v.y)),((float)(v.z)));
    ret_.length=rootAcross(sq,first,second,third);
    return ret_;
}
 
 
inline Pair dihedral(const Vec3& a,const Vec3& b,const Vec3& c,const Vec3& d)
/* RECON: unverified */ {
    const Vector v={(((((((d.x))-((c.x))))+((b.x))))-((a.x))),
        (((((((d.y))-((c.y))))+((b.y))))-((a.y))),
        (((((((d.z))-((c.z))))+((b.z))))-((a.z)))};
    Pair ret_;
    ret_.delta=Vec3(((float)(v.x)),((float)(v.y)),((float)(v.z)));
    ret_.length=rootAcross(((((v.z)*(v.z)))+(((((v.y)*(v.y)))+(((v.x)*(v.x)))))));
    return ret_;
}
 
inline float factor(float length,float target,float inverseA,float inverseB)
/* RECON: unverified */ { return ((((length)-((target))))/(((((inverseA)+(inverseB)))*(length)))); }
 
 
inline void move(Vec3& p,const Vec3& delta,float factor,float inverse,bool subtract)
/* RECON: unverified */ {
    const float x=(((((delta.x))*(factor)))*(inverse));
    const float y=((float)((((((delta.y))*(factor)))*(inverse))));
    const float z=((float)(((inverse)*(subtract ? ((factor)*((delta.z))) : (((delta.z))*(factor))))));
    if (subtract) p=Vec3(((float)((((p.x))-(x)))),((float)((((p.y))-((y))))),((float)((((p.z))-((z))))));
    else p=Vec3(((float)(((x)+((p.x))))),((float)((((y))+((p.y))))),((float)((((z))+((p.z))))));
}
 
 
inline Vec3 normalised(const Vector& v,bool storedTest,bool zFirst=true)
/* RECON: unverified */ {
    const float epsilon=(0.00000011920929f);
    const float xy=((((v.y)*(v.y)))+(((v.x)*(v.x))));
    const float sq=zFirst ? ((((v.z)*(v.z)))+(xy)) : ((xy)+(((v.z)*(v.z))));
    const Vec3 saved(((float)(v.x)),((float)(v.y)),((float)(v.z)));
    float difference=fabsf(((sq)-((1))));
    if (storedTest) difference=(((float)(difference)));
    if (((epsilon)>(difference))) return saved;
    if (((epsilon)>(fabsf(sq)))) return Vec3(0,0,0);
    const float inverse=(((1))/(rootAcross(sq)));
    return Vec3(((float)((((saved.x))*(inverse)))),((float)((((saved.y))*(inverse)))),
        ((float)(((inverse)*((saved.z))))));
}
 
 
inline void legMove(Vec3& first,Vec3& second,const Vec3& axis,float factor,bool subtractFirst)
/* RECON: unverified */ {
    const float x=(((axis.x))*(factor));
    const Vec3 saved(((float)(x)),((float)((((axis.y))*(factor)))),((float)((((axis.z))*(factor)))));
    if (subtractFirst) {
        first=Vec3(((float)((((first.x))-(x)))),((float)((((first.y))-((saved.y))))),((float)((((first.z))-((saved.z))))));
        second=Vec3(((float)((((saved.x))+((second.x))))),((float)((((saved.y))+((second.y))))),((float)((((saved.z))+((second.z))))));
    } else {
        first=Vec3(((float)(((x)+((first.x))))),((float)((((saved.y))+((first.y))))),((float)((((saved.z))+((first.z))))));
        second=Vec3(((float)((((second.x))-((saved.x))))),((float)((((second.y))-((saved.y))))),((float)((((second.z))-((saved.z))))));
    }
}
inline void addStored(Vec3& p,const Vec3& correction,bool subtract)
/* RECON: unverified */ {
    if (subtract) p=Vec3(((float)((((p.x))-((correction.x))))),((float)((((p.y))-((correction.y))))),((float)((((p.z))-((correction.z))))));
    else p=Vec3(((float)((((correction.x))+((p.x))))),((float)((((correction.y))+((p.y))))),((float)((((correction.z))+((p.z))))));
}
 
 
inline void capsuleMove(Vec3& a,Vec3& b,Vec3& c,Vec3& d,const Vec3& normal,float depth)
/* RECON: unverified */ {
    const float penetration=-(depth),half=(0.5f);
    const float x=(((((((normal.x))*(half)))*(penetration)))*(half));
    const Vec3 saved(((float)(x)),((float)((((((((normal.y))*(half)))*(penetration)))*(half)))),
        ((float)(((half)*(((penetration)*((((normal.z))*(half)))))))));
    a=Vec3(((float)(((x)+((a.x))))),((float)((((saved.y))+((a.y))))),((float)((((saved.z))+((a.z))))));
    addStored(b,saved,false); addStored(c,saved,true); addStored(d,saved,true);
}
struct Motion { Vec3 start,direction,normal,sweep,end; };
 
 
inline Motion motion(const Vec3& old,const Vec3& end,float radius,bool land)
/* RECON: unverified */ {
    Motion result;
    result.start=old;
    const Vector raw={(((end.x))-((old.x))),(((end.y))-((old.y))),(((end.z))-((old.z)))};
    result.direction=Vec3(((float)(raw.x)),((float)(raw.y)),((float)(raw.z)));
    const float sq=((((raw.z)*(raw.z)))+(((((raw.y)*(raw.y)))+(((raw.x)*(raw.x))))));
    if ((((0.00000011920929f))>=(sq))) {
        const float y=(((((radius))*((0.5f))))+((end.y)));
        result.start=Vec3(end.x,((float)(y)),end.z);
        result.direction=Vec3(((float)((((end.x))-((end.x))))),((float)((((end.y))-(y)))),((float)((((end.z))-((end.z))))));
    }
    const Vector delta={(((end.x))-((result.start.x))),(((end.y))-((result.start.y))),(((end.z))-((result.start.z)))};
     
    result.direction=Vec3(((float)(delta.x)),((float)(delta.y)),((float)(delta.z)));
    result.normal=normalised(delta,true,land);
    const Vector extension={(((radius))*((result.normal.x))),(((radius))*((result.normal.y))),(((radius))*((result.normal.z)))};
    if (!land) result.sweep=Vec3(((float)((((result.direction.x))+(extension.x)))),((float)((((result.direction.y))+(extension.y)))),((float)((((result.direction.z))+(extension.z)))));
    result.end=Vec3(((float)(((extension.x)+((end.x))))),((float)(((extension.y)+((end.y))))),((float)((((end.z))+(extension.z)))));
    return result;
}
 
 
inline Vec3 collisionPosition(const Vec3& end,const Vec3& normal,float along,float radius,const Vec3& direction)
/* RECON: unverified */ {
    return Vec3(((float)((((((end.x))-((((normal.x))*((along))))))-((((radius))*((direction.x))))))),
        ((float)((((((end.y))-((((normal.y))*((along))))))-((((radius))*((direction.y))))))),
        ((float)((((((end.z))-((((along))*((normal.z))))))-((((radius))*((direction.z))))))));
}
inline float dot(const Vec3& normal,const Vec3& direction)
/* RECON: unverified */ { return (((((((normal.y))*((direction.y))))+((((normal.x))*((direction.x))))))+((((normal.z))*((direction.z))))); }
 
 
inline void waterMove(Vec3& p,float water)
/* RECON: unverified */ {
    const float x=(((((p.x))-((p.x))))*((0.01f)));
    const float y=((float)((((((water))-((p.y))))*((0.01f)))));
    const float z=((float)((((((p.z))-((p.z))))*((0.01f)))));
    p=Vec3(((float)(((x)+((p.x))))),((float)((((y))+((p.y))))),((float)((((z))+((p.z))))));
}
} } }
#endif
