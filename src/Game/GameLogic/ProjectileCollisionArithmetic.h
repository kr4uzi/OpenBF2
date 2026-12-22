/* RECON: partial */ #line 1 "Game/GameLogic/ProjectileCollisionArithmetic.h"
 
#pragma once
#include "CollisionDirectionArithmetic.h"
#include <cstdint>
#include <cstring>
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace projectile_collision_arithmetic {

struct Prelude {Vec3 direction;float incidence;bool impact;};
 
 
inline Prelude prepare(const Vec3& velocity,const Vec3& normal)
/* RECON: unverified */ {
    const float x=(velocity.x),y=(velocity.y),z=(velocity.z);
    Vec3 direction(((float)(x)),((float)(y)),((float)(z)));
    const float square=((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
    if(!(((FLT_EPSILON))>(fabsf(((square)-((1)))))))
    {
        if((((FLT_EPSILON))>(fabsf(square))))direction=Vec3(0,0,0);
        else
        {
            const float inverse=(((1))/(sqrtf(square)));  
            direction=Vec3(((float)((((direction.x))*(inverse)))),((float)((((direction.y))*(inverse)))),((float)(((inverse)*((direction.z))))));
        }
    }
    const float nx=(normal.x),ny=(normal.y),nz=(normal.z);
    const float savedNormalX=((float)(nx));
    float incidence=((float)(((nx)*((direction.x)))));
    incidence=((float)(((((ny)*((direction.y))))+((incidence)))));
    incidence=((float)(((((nz)*((direction.z))))+((incidence)))));
    uint32_t bits;std::memcpy(&bits,&incidence,4);bits^=0x80000000u;std::memcpy(&incidence,&bits,4);
    const float speed=sqrtf(((((((x)*(x)))+(((y)*(y)))))+(((z)*(z)))));  
    const float dot=((((nz)*(z)))+(((((x)*((savedNormalX))))+(((ny)*(y))))));
    { Prelude ret_={direction,incidence,(((-.5f))>(dot))||((speed)>((10)))}; return ret_; }
}
 
 
inline float detonationSpeed(const Vec3& velocity)
/* RECON: unverified */ {
    const float x=(velocity.x),y=(velocity.y),z=(velocity.z);
    return ((float)(sqrtf(((((((x)*(x)))+(((y)*(y)))))+(((z)*(z)))))));  
}
 
 
inline float angleTerm(float angle,float incidence,float choke)
/* RECON: unverified */ {
    float value=(((angle))>((incidence)))?(angle):(incidence);
    value=((value)+((.44999999f)));if(((value)>((1))))value=(1);
    return ((float)((((1))-((((((1))-(((value)*(value)))))*((choke)))))));
}
 
inline float damage(float material,float term,float base)
/* RECON: unverified */ {return ((float)((((material))*((((term))*((base)))))));}
}}}}
#endif
