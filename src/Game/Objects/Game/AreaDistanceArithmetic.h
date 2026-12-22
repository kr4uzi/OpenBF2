/* RECON: partial */ #line 1 "Game/Objects/Game/AreaDistanceArithmetic.h"
 
#pragma once
#include "../../../Platform/X87Compat.h"
#include "../../../Math/Vec3.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace area_distance_arithmetic {

 
inline float distance(const Vec3& from,const Vec3& to)
/* RECON: unverified */ {
    
    const float x=(((to.x))-((from.x))), y=(((to.y))-((from.y)));
    const float z=(((to.z))-((from.z)));
    (void)((float)(x));const float xx=((x)*(x));
    (void)((float)(y));const float yy=((y)*(y));
    (void)((float)(z));const float zz=((z)*(z));
    return sqrtf(((zz)+(((yy)+(xx)))));  
}

 
inline Vec3 direction(const Vec3& from,const Vec3& to)
/* RECON: unverified */ {
    
    const float x=(((to.x))-((from.x))),y=(((to.y))-((from.y)));
    const float z=(((to.z))-((from.z)));
    Vec3 result;
    result.x=((float)(x));const float xx=((x)*(x));
    result.y=((float)(y));const float yy=((y)*(y));
    result.z=((float)(z));const float zz=((z)*(z));
    const float squared=((zz)+(((yy)+(xx))));
    const float signedDifference=((float)(((squared)-((1)))));  
    if (!((fabsf((signedDifference)))<((0x1p-23f))))
    {
        if (((fabsf(squared))<((0x1p-23f)))) result=Vec3(0,0,0);
        else
        {
            const float scale=(((1))/(sqrtf(squared)));  
            result.x=((float)((((result.x))*(scale))));
            result.y=((float)((((result.y))*(scale))));
            result.z=((float)((((result.z))*(scale))));
        }
    }
    return result;
}
}}}}
#endif
