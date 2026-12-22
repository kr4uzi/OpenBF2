/* RECON: partial */ #line 1 "Game/GameLogic/CollisionProjectionArithmetic.h"
 
#pragma once
#include "../../Platform/X87Compat.h"
#include "../../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace collision_projection_arithmetic {

 
 
inline float contactSquared(float x,float y,float z)
/* RECON: unverified */ {
    return ((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
}

inline Vec3 contactProjection(const Vec3& velocity,float length,bool first,float x,float y,float z)
/* RECON: unverified */ {
    const float numerator=(((((((velocity.x))*(x)))+((((velocity.y))*(y)))))+((((velocity.z))*(z))));
    const float scale=((numerator)/(length));
    return Vec3(((float)(((x)*(scale)))),((float)(((y)*(scale)))),((float)(first?((scale)*(z)):((z)*(scale)))));
}

inline float vectorNormSquared(const Vec3& v)
/* RECON: unverified */ {
    return (((((((v.x))*((v.x))))+((((v.y))*((v.y))))))+((((v.z))*((v.z)))));
}

inline bool selfProjectionFaster(const Vec3& self,const Vec3& other,const Vec3& contact)
/* RECON: unverified */ {
    const float x=(contact.x),y=(contact.y),z=(contact.z);
    const float firstLength=contactSquared(x,y,z);
    const float copiedMagnitude=fabsf((((float)(firstLength))));  
    Vec3 first(0,0,0);
    if(!(copiedMagnitude<=(0x1p-23f)))
        first=contactProjection(self,firstLength,true,x,y,z);
    const float secondLength=contactSquared(x,y,z),magnitude=fabsf(secondLength);
    Vec3 second(0,0,0);
    if(!(magnitude<=(0x1p-23f)))
        second=contactProjection(other,secondLength,false,x,y,z);
    float a=sqrtf(vectorNormSquared(first));  
    const float secondSquared=vectorNormSquared(second);float b=sqrtf(secondSquared);
    if(((b)!=(b))){
        a=(((float)(a)));  
        b=(std::sqrt(((float)(secondSquared))));  
    }
    return ((a)>(b));
}
}}}}
#endif
