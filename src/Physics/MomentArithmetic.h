/* RECON: partial */ #line 1 "Physics/MomentArithmetic.h"
 
#pragma once
#include "DragArithmetic.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace moment_arithmetic {
using namespace drag_arithmetic;
inline Vector load(const Vec3& v) /* RECON: unverified */ { { Vector ret_={(v.x),(v.y),(v.z)}; return ret_; } }
inline Vector difference(const Vec3& a,const Vec3& b)
/* RECON: unverified */ { { Vector ret_={(((a.x))-((b.x))),(((a.y))-((b.y))),(((a.z))-((b.z)))}; return ret_; } }
inline float squaredXYZ(const Vector& v)
/* RECON: unverified */ { return ((((((v.x)*(v.x)))+(((v.y)*(v.y)))))+(((v.z)*(v.z)))); }
inline Vec3 stored(const Vector& v) /* RECON: unverified */ { return Vec3(((float)(v.x)),((float)(v.y)),((float)(v.z))); }
 
inline Vec3 ropeMidpoint(const Vec3& start,const Vec3& end)
/* RECON: unverified */ {
    const Vector d=difference(end,start);
    stored(d);  
    const Vector half={((d.x)*((0.5f))),((d.y)*((0.5f))),((d.z)*((0.5f)))};
    stored(half);
    return Vec3(((float)(((half.x)+((start.x))))),((float)(((half.y)+((start.y))))),
        ((float)(((half.z)+((start.z))))));
}
 
inline float rotorCoast(float& timer,float dt,float speed)
/* RECON: unverified */ {
    const float remaining=(((timer))-((dt)));
    timer=((float)(remaining));
    return ((float)(((((remaining)/((3))))*((speed)))));
}
 
inline float rotorStep(float angle,float modifier,float rate,float frameScale)
/* RECON: unverified */ { return ((float)((((((((modifier))*((rate))))*((frameScale))))+((angle))))); }
 
inline Vec3 springRest(const float* m,const Vec3& deflection,const Vec3& relation)
/* RECON: unverified */ {
    Vec3 result;
    float* out=&result.x;
    const float* r=&relation.x;
    for (int i=0;i<3;++i) {
        const float d=(((((((m[i]))*((deflection.x))))+((((m[4+i]))*((deflection.y))))))+((((m[8+i]))*((deflection.z)))));
        out[i]=((float)((((r[i]))-(d))));
    }
    return result;
}
 
inline float wheelAngle(float angle,float step,float dt)
/* RECON: unverified */ {
    const float next=(((((dt))*((step))))+((angle)));
    if (!((next)>((-3.1415927f)))) return ((float)(((next)+((6.2831855f)))));
    if (!((next)<((3.1415927f)))) return ((float)(((next)-((6.2831855f)))));
    return ((float)(next));
}
 
inline Vector cross(const Vector& a,const Vec3& b)
/* RECON: unverified */ {
    { Vector ret_={((((a.y)*((b.z))))-(((a.z)*((b.y))))),
        ((((a.z)*((b.x))))-(((a.x)*((b.z))))),
        ((((a.x)*((b.y))))-(((a.y)*((b.x)))))}; return ret_; }
}
 
inline void addMoment(Vec3& value,const Vector& moment,bool liveX)
/* RECON: unverified */ {
    const float x=((moment.x)+((value.x)));
    value.x=((float)(x));
    value.y=((float)(((moment.y)+((value.y)))));
    value.z=((float)(((moment.z)+((value.z)))));
    if (((fabsf(liveX ? x : (value.x)))<((0.000001f)))) value.x=0;
    if (((fabsf((value.y)))<((0.000001f)))) value.y=0;
    if (((fabsf((value.z)))<((0.000001f)))) value.z=0;
}
 
inline Vec3 inverseInertia(float x,float y,float z)
/* RECON: unverified */ {
    const float xx=(((float)((((x))*((x))))));
    const float yy=(((y))*((y))),zz=(((z))*((z)));
    return Vec3(((float)((((3))/(((zz)+(yy)))))),((float)((((3))/(((zz)+(xx)))))),
        ((float)((((3))/(((xx)+(yy)))))));
}
inline int increment(int count)
/* RECON: unverified */ {
    const uint32_t bits=static_cast<uint32_t>(count)+1u;
    int result; std::memcpy(&result,&bits,sizeof(result)); return result;
}
 
inline float adjusted(float current,float value)
/* RECON: unverified */ {
    if (current==0.0f) return value;
    if ((((current))>((0)))) {
        if ((((value))>((0))))
            return (((current))>((value))) ? current : value;
    } else if ((((value))<((0)))) {
        return (((current))>((value))) ? value : current;
    }
    return ((float)((((value))+((current)))));
}
 
inline Vec3 adjustmentMean(const Vec3& previous,const Vec3& value,int count)
/* RECON: unverified */ {
    const float n=(static_cast<float>(count)),next=(static_cast<float>(increment(count)));
    const float x=(((((((previous.x))*(n)))+((value.x))))/(next));
    const float y=(((((((previous.y))*(n)))+((value.y))))/(next));
    const float z=((((((n)*((previous.z))))+((value.z))))/(next));
    return Vec3(((fabsf((((float)(x)))))<((0.000001f))) ? 0.0f : ((float)(x)),
        ((fabsf(y))<((0.000001f))) ? 0.0f : ((float)(y)),
        ((fabsf(z))<((0.000001f))) ? 0.0f : ((float)(z)));
}
 
inline Vec3 mean(const Vec3& previous,const Vector& value,int count)
/* RECON: unverified */ {
    const float n=(static_cast<float>(count));
    const float inverse=(((1))/((static_cast<float>(increment(count)))));
    return Vec3(((float)((((((((previous.x))*(n)))+(value.x)))*(inverse)))),
        ((float)((((((((previous.y))*(n)))+(value.y)))*(inverse)))),
        ((float)(((inverse)*((((((previous.z))*(n)))+(value.z)))))));
}
 
inline float closestDistance(const Vec3& point,const Vec3* start,const Vec3* end)
/* RECON: unverified */ {
    const Vector delta=difference(*end,*start);
    const Vec3 direction=stored(delta),offset=stored(difference(point,*start));
    const float length=root(squaredXYZ(delta));
    const float inverse=(((1))/(length));
    const float along=(((((((((direction.y))*((offset.y))))+((((direction.x))*((offset.x))))))+((((direction.z))*((offset.z))))))*(inverse));
    if (((along)<((0)))) return root(squaredXYZ(load(offset)));
    if (((along)>(length))) return root(squaredXYZ(difference(point,*end)));
    const Vector distance={
        (((point.x))-((((((((direction.x))*(along)))*(inverse)))+((start->x))))),
        (((point.y))-((((((((direction.y))*(along)))*(inverse)))+((start->y))))),
        (((point.z))-((((((((direction.z))*(along)))*(inverse)))+((start->z)))))};
    return root(squaredXYZ(distance));
}
} } } }
#endif
