/* RECON: partial */ #line 1 "Animation/BoneAnimation/RagDollSimulationArithmetic.h"
 
#pragma once
#include "RagDollConstraintArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace anim { namespace simulation_arithmetic {
using namespace constraint_arithmetic;
 
inline float interpolate(float current,float target,float factor,bool live)
/* RECON: unverified */ {
    const float delta=(((target))-((current))); ((float)(delta));
    const float step=((delta)*((factor)));
    const float saved=((float)(step));
    return ((float)(((live ? step : (saved))+((current)))));
}
 
 
inline float integrate(float current,float previous,float acceleration,float dt,float last,float& displacement,bool live)
/* RECON: unverified */ {
    const float delta=(((current))-((previous))); ((float)(delta));
    const float first=(((acceleration))*((dt))); ((float)(first));
    const float second=((first)*((dt))); ((float)(second));
    const float d=((delta)+(second)); displacement=((float)(d));
    const float mean=((d)+((last))); ((float)(mean));
    const float step=((mean)*((0.5f)));
    const float saved=((float)(step));
    return ((float)(((live ? step : (saved))+((current)))));
}
 
inline Vec3 acceleration(const Vec3& old,const Vec3& force,float mass,float gravity)
/* RECON: unverified */ {
    const float inverse=(((1))/((mass)));
    const float x=(((force.x))*(inverse));
    ((float)(x));
    const float y=((float)((((force.y))*(inverse)))),z=((float)(((inverse)*((force.z)))));
    Vec3 result(((float)(((x)+((old.x))))),((float)((((y))+((old.y))))),((float)((((z))+((old.z))))));
    result.y=((float)(((gravity)+((result.y)))));
    return result;
}
 
inline Vector worldPoint(const float* t,const Vec3& p)
/* RECON: unverified */ {
    { Vector ret_={(((((((((t[0]))*((p.x))))+((((t[4]))*((p.y))))))+((((t[8]))*((p.z))))))+((t[12]))),
        (((((((t[9]))*((p.z))))+((((((t[5]))*((p.y))))+((((t[1]))*((p.x))))))))+((t[13]))),
        (((((((p.z))*((t[10]))))+((((((p.x))*((t[2]))))+((((p.y))*((t[6]))))))))+((t[14])))}; return ret_; }
}
 
inline Vec3 inherited(const Vec3& v,float maximum)
/* RECON: unverified */ {
    const float speed=rootAcross((((((((v.y))*((v.y))))+((((v.x))*((v.x))))))+((((v.z))*((v.z))))));
    if (!((speed)>((maximum)))) return v;
    const float k=(((maximum))/(speed));
    return Vec3(((float)((((v.x))*(k)))),((float)((((v.y))*(k)))),((float)(((k)*((v.z))))));
}
} } }
#endif
