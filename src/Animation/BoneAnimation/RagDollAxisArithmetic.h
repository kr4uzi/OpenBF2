/* RECON: partial */ #line 1 "Animation/BoneAnimation/RagDollAxisArithmetic.h"
 
#pragma once
#include "../../Platform/X87Compat.h"
#include "../../Math/Vec3.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace anim { namespace ragdoll_axis_arithmetic {

 
inline hfe::Vec3 normalised(float x, float y, float z)
/* RECON: unverified */ {
    
    hfe::Vec3 result;
    result.x=((float)(x)); const float xx=((x)*(x));
    result.y=((float)(y)); const float yy=((y)*(y));
    result.z=((float)(z)); const float zz=((z)*(z));
    const float squared=((zz)+(((yy)+(xx))));
    const float difference=((float)(((squared)-((1.0f)))));
    const float epsilon=(0x1p-23f);
    if (((epsilon)>((std::fabs(difference))))) return result;
    if (((epsilon)>(fabsf(squared)))) return hfe::Vec3(0,0,0);
    const float inverse=(((1))/(sqrtf(squared)));  
    result.x=((float)((((result.x))*(inverse))));
    result.y=((float)((((result.y))*(inverse))));
    result.z=((float)(((inverse)*((result.z)))));
    return result;
}
}}}
#endif
