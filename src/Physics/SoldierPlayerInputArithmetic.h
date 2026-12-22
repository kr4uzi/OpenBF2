/* RECON: partial */ #line 1 "Physics/SoldierPlayerInputArithmetic.h"
 
#pragma once
#include "DragArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace soldier_player_input_arithmetic {

 
inline void decay(float& value,float dt)
/* RECON: unverified */ {
    if ((((value))>((0)))) {
        const float remaining=(((value))-((dt)));
        value=((float)(remaining));
        if ((((0))>=(remaining))) value=-1;
    }
}
 
inline float axis(float value)
/* RECON: unverified */ {
    float v=(value);
    if ((((-1))>(v))) v=(-1);
    else if (((v)>((1)))) v=(1);
    const float sign=((v)>((0))) ? (1) : ((((0))>(v)) ? (-1) : (0));
    const float square=((((v)*(v)))*(sign));
    const float saved=((float)(square));
    return (((0.001f))>(fabsf(square))) ? 0.0f : saved;
}
 
 
inline Vec3 flattened(float x,float z,bool storedTest)
/* RECON: unverified */ {
    Vec3 result(x,0,z);
    const float square=(((((z))*((z))))+((((((x))*((x))))+((0)))));
    float distance=((square)-((1)));
    if (storedTest) distance=(((float)(distance)));
    const float epsilon=(0.00000011920929f);
    if (!((epsilon)>(fabsf(distance)))) {
        if (!((epsilon)>(fabsf(square)))) {
            const float inverse=(((1))/(drag_arithmetic::root(square)));
            result=Vec3(((float)((((x))*(inverse)))),((float)((((0))*(inverse)))),((float)((((z))*(inverse)))));
        } else result=Vec3(0,0,0);
    }
    return result;
}
struct Jump { Vec3 velocity; float length; };
 
 
inline Jump jump(const Vec3& speed,const Vec3& forward,const Vec3& strafe,float factor)
/* RECON: unverified */ {
    const float f=(((((((((speed.y))*((forward.y))))+((((speed.x))*((forward.x))))))+((((speed.z))*((forward.z))))))*((factor)));
    const float s=(((((((((speed.y))*((strafe.y))))+((((speed.x))*((strafe.x))))))+((((speed.z))*((strafe.z))))))*((factor)));
    const float x=(((((((forward.x))*(f)))+((0))))+((((strafe.x))*(s))));
    const float y=(((((((forward.y))*(f)))+((0))))+((((strafe.y))*(s))));
    const float z=(((((0))+((((forward.z))*(f)))))+((((strafe.z))*(s))));
    const float square=((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
    Jump ret_;
    ret_.velocity=Vec3(((float)(x)),((float)(y)),((float)(z)));
    ret_.length=((float)(drag_arithmetic::root(square)));
    return ret_;
}
 
inline void clipJump(Jump& value,float speed,float factor)
/* RECON: unverified */ {
    const float maximum=(((speed))*((factor)));
    if ((((value.length))>(maximum))) {
        const float scale=((maximum)/((value.length)));
        value.velocity=Vec3(((float)((((value.velocity.x))*(scale)))),((float)((((value.velocity.y))*(scale)))),
                            ((float)((((value.velocity.z))*(scale)))));
    }
}
 
 
inline float facing(float current,float delta,float minimum,float maximum)
/* RECON: unverified */ {
    float value=(((delta))+((current)));
    const float initial=((float)(value));
    float positive=initial;
    if (((value)>=((360)))) {
        do { value=((value)-((360))); } while (((value)>=((360))));
        positive=((float)(value));
    }
    value=(positive);
    while ((((-360))>=(value))) value=((value)+((360)));
    float result=((float)(value));
    if ((((minimum))>(value))) result=minimum;
    else if (((value)>((maximum)))) result=maximum;
    return result;
}
} } } }
#endif
