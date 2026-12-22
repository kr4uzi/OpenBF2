/* RECON: partial */ #line 1 "Physics/ResponseArithmetic.h"
 
#pragma once
#include "MomentArithmetic.h"
#include "../Math/Mat4.h"
#include <cfloat>

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace response_arithmetic {
using namespace moment_arithmetic;
inline Vector plus(const Vector& a,const Vector& b)
/* RECON: unverified */ { { Vector ret_={((a.x)+(b.x)),((a.y)+(b.y)),((a.z)+(b.z))}; return ret_; } }
inline Vector minus(const Vector& a,const Vector& b)
/* RECON: unverified */ { { Vector ret_={((a.x)-(b.x)),((a.y)-(b.y)),((a.z)-(b.z))}; return ret_; } }
inline Vector times(const Vector& a,float b)
/* RECON: unverified */ { { Vector ret_={((a.x)*(b)),((a.y)*(b)),((a.z)*(b))}; return ret_; } }
 
inline float rotateLane(const Mat4& t,const Vec3& v,int i)
/* RECON: unverified */ {
    return (((((((t.m[4+i]))*((v.y))))+((((t.m[i]))*((v.x))))))+((((t.m[8+i]))*((v.z)))));
}
inline Vector rotate(const Mat4& t,const Vec3& v)
/* RECON: unverified */ {
    { Vector ret_={rotateLane(t,v,0),rotateLane(t,v,1),rotateLane(t,v,2)}; return ret_; }
}
inline Vector translation(const Mat4& t) /* RECON: unverified */ { { Vector ret_={(t.m[12]),(t.m[13]),(t.m[14])}; return ret_; } }
inline Vector transform(const Mat4& t,const Vec3& v) /* RECON: unverified */ { return plus(rotate(t,v),translation(t)); }
 
inline Vector firstTreeVertex(const Mat4& t,const Vec3& v)
/* RECON: unverified */ {
    Vector out=transform(t,v);
    const float x=((float)((((t.m[0]))*((v.x)))));
    const float xy=((float)((((((t.m[4]))*((v.y))))+((x)))));
    out.x=(((float)((((((((t.m[8]))*((v.z))))+((xy))))+((t.m[12]))))));
    return out;
}
 
inline float dot(const Vector& a,const Vector& b)
/* RECON: unverified */ { return ((((((a.y)*(b.y)))+(((a.x)*(b.x)))))+(((a.z)*(b.z)))); }
 
inline void normalize(Vec3& v,float length)
/* RECON: unverified */ {
    if (((fabsf(((length)-((1)))))<((FLT_EPSILON)))) return;
    if (((fabsf(length))<((FLT_EPSILON)))) { v=Vec3(0,0,0); return; }
    v=stored(times(load(v),(((1))/(root(length)))));
}
inline void normalize(Vec3& v) /* RECON: unverified */ { normalize(v,squaredXYZ(load(v))); }
 
inline float clampedShare(float share,float minimum)
/* RECON: unverified */ {
    const float s=(share),low=(minimum),high=(((1))-(low));
    if (((low)>(s))) return low;
    return ((s)>(high)) ? high : s;
}
 
 
inline Vector projectOn(const Vector& value,const Vector& axis,bool spillTest=true)
/* RECON: unverified */ {
    const float denominator=squaredXYZ(axis);
    const float tested=spillTest ? (((float)(denominator))) : denominator;
    if (((fabsf(tested))<=((FLT_EPSILON)))) { Vector ret_={(0),(0),(0)}; return ret_; }
    return times(axis,((dot(value,axis))/(denominator)));
}
 
inline float snapLane(float x)
/* RECON: unverified */ {
    return ((fabsf(x))<((0.001f))) ? 0.0f : ((float)(x));
}
inline Vec3 snappedDifference(const Vec3& a,const Vec3& b)
/* RECON: unverified */ {
    Vector d=difference(a,b);
    return Vec3(snapLane(d.x),snapLane(d.y),snapLane(d.z));
}
 
inline float contactDrive(float slip,float spin,float y,float slopeGain)
/* RECON: unverified */ {
    float drive=((float)(slip));
    if (std::fabs(spin)>0.1f) {
        const float ratio=((slip)/((spin)));
        const float saved=((float)(ratio));
        drive=((float)(((((((ratio)*(ratio)))*((saved))))*((spin)))));
    }
    float gain=(y);
    if (!((gain)<((1)))) gain=(1);
    if (((gain)<((-1)))) gain=(-1);
    return ((float)(((((((gain)*((slopeGain))))+((1))))*((drive)))));
}
 
inline float contactNormalPower(float normal,int extra)
/* RECON: unverified */ {
    const float ny=(((normal))<((0))) ? (0) : (normal);
    float power=ny;
    for (int i=extra;i>0;--i) power=((power)*(ny));
    return power;
}
 
inline bool clipContactFriction(Vec3& saved,const Vector& live,float limit)
/* RECON: unverified */ {
    const float length=squaredXYZ(live);
    if (!((length)>(((limit)*(limit)))) || !((length)>((0.0000010000001f)))) return false;
    float denominator=sqrtf(length);
    if (((denominator)!=(denominator))) { limit=(((float)(limit))); denominator=(::sqrtf(((float)(length)))); }
    saved=stored(times(load(saved),((fabsf(limit))/(denominator))));
    return true;
}
 
inline float frictionCurveExtended(float slip,float peakAt,float minimum)
/* RECON: unverified */ {
    const float s=(slip),peak=(peakAt),floor=(minimum),one=(1);
    const float sign=((s)>((0))) ? one : ((s)<((0))) ? (-1) : (0);
    const float magnitude=(std::fabs(slip));
    float value;
    if (!((peak)>=(magnitude))) {
        value=((((((((one)-(floor)))/(((peak)-(one)))))*(((magnitude)-(one)))))+(floor));
        if (!((value)>(floor))) value=floor;
    } else value=((magnitude)/(peak));
    return ((value)*(sign));
}
 
inline float wheelSpeedExtended(float spin,float torque,float friction,float inertia,float dt)
/* RECON: unverified */ {
    const float next=((((((torque)/((inertia))))*((dt))))+((spin)));
    const float sign=((next)>((0))) ? (1) : ((next)<((0))) ? (-1) : (0);
    const float drag=(((((friction))/((inertia))))*((dt)));
    const float magnitude=((fabsf(next))-(drag));
    return ((((magnitude)>((0))) ? magnitude : (0))*(sign));
}
 
inline float slopeTorqueExtended(const Vec3& n,const Vec3& f,float radius,float mass,float gravity)
/* RECON: unverified */ {
    const float g=((gravity)*((mass))),zero=(0);
    const float along=(((((((n.y))*(g)))+((((n.x))*(zero)))))+(((zero)*((n.z)))));
    return ((((((((((g)-((((n.y))*(along)))))*((f.y))))+(((((zero)-((((n.x))*(along)))))*((f.x))))))+(((((zero)-((((n.z))*(along)))))*((f.z))))))*((radius)));
}
 
inline void wheelNormal(Vec3& n)
/* RECON: unverified */ {
    const float length=squared(load(n));
    if ((((std::fabs(((float)(((length)-((1))))))))<((FLT_EPSILON)))) return;
    if (((fabsf(length))<((FLT_EPSILON)))) { n=Vec3(0,1,0); return; }
    const float inverse=(((1))/(root(length)));
    n.y=((float)((((n.y))*(inverse))));
    n.z=((float)((((n.z))*(inverse))));
    n.x=((float)((((n.x))*(inverse))));
}
 
inline Vector wheelAdjust(const Vec3& position,const Vec3& rootPosition,const float* d)
/* RECON: unverified */ {
    const float p=(((((((position.y))*((d[1]))))+((((position.x))*((d[0]))))))+((((position.z))*((d[2])))));
    const float r=(((((((rootPosition.x))*((d[0]))))+((((rootPosition.y))*((d[1]))))))+((((rootPosition.z))*((d[2])))));
    float t=((p)-(r));
    if (!((t)<((1)))) t=(1);
    if (!((t)>((0)))) t=(0);
    { Vector ret_={(((d[0]))*(t)),(((d[1]))*(t)),(((d[2]))*(t))}; return ret_; }
}
 
inline Vec3 contactImpulse(const Vec3& negativeSpeed,const Vec3& normal,float normalSpeed,
                           float inverseTotal,float elasticity,float friction,
                           float frictionScale,float elasticityScale,float maximum)
/* RECON: unverified */ {
    const float w=(((normalSpeed))>((0))) ? (normalSpeed) : (0);
    const Vector weighted={(((negativeSpeed.x))*(w)),(((negativeSpeed.y))*(w)),
        (((negativeSpeed.z))*(w))};
     
    stored(weighted);
    const Vector v={((weighted.x)*((inverseTotal))),((weighted.y)*((inverseTotal))),
        ((weighted.z)*((inverseTotal)))};
    const Vec3 saved=stored(v);
    const float s=((((w)*((normalSpeed))))*((inverseTotal)));
    const Vector normalPart=times(load(normal),s);
    ((float)(normalPart.x));
    const Vector tangent=minus(v,normalPart);
    Vec3 direction=stored(tangent);
    const float xy=((((tangent.y)*(tangent.y)))+(((tangent.x)*(tangent.x))));
    const float zz=((tangent.z)*(tangent.z));
    ((float)(normalPart.y));  
    const float tangentSquared=((zz)+(xy));
    ((float)(normalPart.z));  
    if (!((tangentSquared)>((0.001f)))) direction=Vec3(0,0,0);
    else {
        const float inverse=(((1))/(root(tangentSquared)));
        direction=Vec3(((float)((((direction.x))*(inverse)))),((float)((((direction.y))*(inverse)))),
            ((float)(((inverse)*((direction.z))))));
        Vec3 vn=saved;
        const Vector savedV=load(vn);
        const float vv=((((savedV.z)*(savedV.z)))+(((((savedV.y)*(savedV.y)))+(((savedV.x)*(savedV.x))))));
        if (!(((std::fabs(((float)(((vv)-((1))))))))<((FLT_EPSILON)))) {
            if (!((fabsf(vv))<((FLT_EPSILON)))) {
                const float iv=(((1))/(root(vv)));
                vn=Vec3(((float)((((vn.x))*(iv)))),((float)((((vn.y))*(iv)))),((float)(((iv)*((vn.z))))));
            } else vn=Vec3(0,0,0);
        }
        const float d=(((((((normal.y))*((vn.y))))+((((normal.x))*((vn.x))))))+((((normal.z))*((vn.z)))));
        const float scaledFriction=(((((1))-(((((d)*(d)))*(d)))))*((friction)));
        ((float)(scaledFriction));
        friction=((float)(((scaledFriction)*((frictionScale)))));
    }
    const float bounce=(((((elasticity))*((elasticityScale))))+((1)));
    const float scale=((s)*(bounce));
    ((float)(bounce));
    const Vector sliding={(((friction))*((direction.x))),(((friction))*((direction.y))),
        (((friction))*((direction.z)))};
    stored(sliding);
    const Vector combined={((sliding.x)+((normal.x))),((sliding.y)+((normal.y))),
        ((sliding.z)+((normal.z)))};
    stored(combined);
    const Vector impulse={((combined.x)*(scale)),((combined.y)*(scale)),((scale)*(combined.z))};
    Vec3 result=stored(impulse);
    const float impulseSquared=squared(impulse);
    if (((impulseSquared)>((((maximum))*((maximum)))))) {
        const float k=root((((maximum))/(impulseSquared)));
        result=Vec3(((float)((((result.x))*(k)))),((float)((((result.y))*(k)))),((float)(((k)*((result.z))))));
    }
    return result;
}
} } } }
#endif
