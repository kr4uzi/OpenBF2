/* RECON: partial */ #line 1 "Game/GameLogic/CollisionDirectionArithmetic.h"
 
#pragma once
#include "../../Platform/X87Compat.h"
#include "../../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace collision_direction_arithmetic {

 
 
 
inline Vec3 normal(const Vec3& value,bool spillUnitDifference=true,bool forwardSum=false)
/* RECON: unverified */ {
    const float x=(value.x),y=(value.y),z=(value.z);
    Vec3 result;
    result.x=((float)(x));const float xx=((x)*(x));
    result.y=((float)(y));const float yy=((y)*(y));
    result.z=((float)(z));const float zz=((z)*(z));
    const float squared=forwardSum?((((xx)+(yy)))+(zz)):((zz)+(((yy)+(xx))));
    const float difference=((squared)-((1)));
     
    const float compared=spillUnitDifference?(((float)(difference))):difference;
    if((((0x1p-23f))>(fabsf(compared))))return result;
    if((((0x1p-23f))>(fabsf(squared))))return Vec3(0,0,0);
    const float inverse=(((1))/(sqrtf(squared)));  
    result.x=((float)((((result.x))*(inverse))));
    result.y=((float)((((result.y))*(inverse))));
    result.z=((float)(((inverse)*((result.z)))));
    return result;
}
 
inline Vec3 contact(const Vec3& offset,const Vec3& position,bool zFirst=false)
/* RECON: unverified */ {
    if(zFirst){
         
        const float z=(((offset.z))+((position.z)));
        const float x=(((offset.x))+((position.x))),y=(((offset.y))+((position.y)));
        Vec3 out;out.z=((float)(z));out.x=((float)(x));out.y=((float)(y));return out;
    }
    const float x=(((offset.x))+((position.x))),y=(((offset.y))+((position.y)));
    const float z=(((offset.z))+((position.z)));
    return Vec3(((float)(x)),((float)(y)),((float)(z)));
}
}}}}
#endif
