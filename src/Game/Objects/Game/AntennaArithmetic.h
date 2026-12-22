/* RECON: partial */ #line 1 "Game/Objects/Game/AntennaArithmetic.h"
 
#pragma once
#include "LibrarySiteArithmetic.h"
#include "../../../Math/Mat4.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace antenna_arithmetic {

 
inline Vec3 motion(const Vec3& position,const Vec3& previous,const Vec3& oldVelocity,float dt,Vec3& velocity)
/* RECON: unverified */ {
    const float inverse=(((1))/((dt)));
    const float x=(((((position.x))-((previous.x))))*(inverse));
    const float y=(((((position.y))-((previous.y))))*(inverse));
    const float z=(((((position.z))-((previous.z))))*(inverse));
    velocity=Vec3(((float)(x)),((float)(y)),((float)(z)));
    return Vec3(((float)(((x)-((oldVelocity.x))))),((float)(((y)-((oldVelocity.y))))),((float)(((z)-((oldVelocity.z))))));
}
 
inline float rotate(Vec3& v,const Mat4& m)
/* RECON: unverified */ {
    const float x=(v.x),y=(v.y),z=(v.z);
    const float a=(((((((m.m[0]))*(x)))+((((m.m[4]))*(y)))))+((((m.m[8]))*(z))));
    const float b=(((((((m.m[1]))*(x)))+((((m.m[5]))*(y)))))+((((m.m[9]))*(z))));
    const float c=(((((((m.m[2]))*(x)))+((((m.m[6]))*(y)))))+((((m.m[10]))*(z))));
    v=Vec3(((float)(a)),((float)(b)),((float)(c)));return c;
}
 
inline void spring(float& velocity,float& angle,float acceleration,float speed,float accelerationFactor,
                   float speedFactor,float stiffness,float damping,float limit,float dt,bool zSpring)
/* RECON: unverified */ {
    const float drive=zSpring?((((acceleration)*((accelerationFactor))))-(((speed)*((speedFactor)))))
        :add(((speed)*((speedFactor))),((acceleration)*((accelerationFactor))));
    float v=(((velocity))-(drive));velocity=((float)(v));
    v=((v)-((((stiffness))*((angle)))));velocity=((float)(v));
    v=((v)-((((damping))*(v))));velocity=((float)(v));
    if((((.001f))>(fabsf(zSpring?v:wide(velocity)))))velocity=0;
    const float a=(((((dt))*((velocity))))+((angle)));angle=((float)(a));
    if((((.001f))>(fabsf(a))))angle=0;
    angle=((float)(library_site_arithmetic::clamp((angle),-(limit),(limit))));
}
 
inline float target(float angleX,float angleZ)
/* RECON: unverified */ {
    if(!((fabsf((angleX)))>((.5f)))&&!((fabsf((angleZ)))>((.5f))))return (0);
    float x=-angleZ,y=angleX;
    const float xx=(x),yy=(y),sq=((((yy)*(yy)))+(((xx)*(xx))));
    if(!(((FLT_EPSILON))>(fabsf(((sq)-((1))))))) {
        if((((1.4210855e-14f))>(fabsf(sq))))x=y=0;
        else {const float inverse=(((1))/(traversal_arithmetic::root(sq)));x=((float)((((x))*(inverse))));y=((float)(((inverse)*((y)))));}
    }
    float dot=(((((y))*((-1))))+((((x))*((0)))));
    dot=library_site_arithmetic::clamp(dot,(-1),(1));
    dot=library_site_arithmetic::clamp(dot,(-1),(1));
    float degrees=((acosf(((float)(dot))))*((57.295776f)));  
    if((((0))>((x))))degrees=-degrees;
    return library_site_arithmetic::clamp(degrees,(-360),(360));
}
 
inline float heading(float& saved,float target,float wobble,float dt)
/* RECON: unverified */ {
    if((((0))>(target)))target=((target)+((360)));
    float next=(saved);
    if(((fabsf((((float)(((next)-(target)))))))>((.0099999998f)))) {
        const float distance=fabsf(((target)-(next)));
        float direction=library_site_arithmetic::quietLessEqual(distance,(180))||((distance)!=(distance))?(1):wide(-1);
        if(((next)>(target)))direction=-direction;
        const float product=((direction)*(distance)),step=((((product)+(product)))*((dt)));
        if(!library_site_arithmetic::quietGreaterEqual(fabsf(step),distance)) {
            next=((step)+(next));saved=((float)(next));
            if((((0))>(next)))next=((next)+((360)));
            else if(((next)>((360))))next=((next)-((360)));
        } else next=target;
        saved=((float)(next));
    }
    return ((float)(((wobble)+(next))));
}
} } } }
#endif
