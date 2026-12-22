/* RECON: partial */ #line 1 "Scene/Object/GroundContactArithmetic.h"
 
#pragma once
#include "../../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace ground_contact_arithmetic {

 
inline bool close(float height, float y, float radius, float margin)
/* RECON: unverified */ {
    return ((height)>((((((y))-((radius))))+((margin)))));
}
 
inline bool explosionTouchesGround(float height, float y, float radius)
/* RECON: unverified */ {
    return (((height))>=((((y))-((radius)))));
}
struct RayHeight { float offset, end; };
 
inline RayHeight rayHeight(float y, float radius, float margin)
/* RECON: unverified */ {
    const float offset = (((radius))-((margin)));
    { RayHeight ret_={((float)(offset)), ((float)((((y))-(offset))))}; return ret_; }
}
} } } }
#endif
