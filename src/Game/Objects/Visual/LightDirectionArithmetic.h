/* RECON: partial */ #line 1 "Game/Objects/Visual/LightDirectionArithmetic.h"
 
#pragma once
#include "../../../Platform/X87Compat.h"
#include "../../../Math/Vec3.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace light_direction_arithmetic {

 
inline void set(Vec3& output, const Vec3& input)
/* RECON: unverified */ {
    
    const float x=(input.x), y=(input.y), z=(input.z);
    output.x=((float)(x)); const float xx=((x)*(x));
    output.y=((float)(y)); const float yy=((y)*(y));
    output.z=((float)(z)); const float zz=((z)*(z));
    const float squared=((zz)+(((yy)+(xx))));
    const float difference=((float)(((squared)-((1.0f)))));
    if (!(((1.1920929e-07f))>((std::fabs(difference)))))
    {
        if ((((1.1920929e-07f))>(fabsf(squared))))
            output=Vec3(0,0,0);
        else
        {
            const float inverse=(((1.0f))/(sqrtf(squared)));  
            output.x=((float)((((output.x))*(inverse))));
            output.y=((float)((((output.y))*(inverse))));
            output.z=((float)(((inverse)*((output.z)))));
        }
    }
}
}}}}
#endif
