/* RECON: partial */ #line 1 "Game/GameLogic/CollisionTypeArithmetic.h"
 
#pragma once
#include "../../Math/Vec3.h"
#include "../../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace collision_type_arithmetic {

struct Arguments { float output, angle, incidence; };
 
 
 
inline Arguments arguments(const Vec3& speed, const Vec3& normal, float hardness)
/* RECON: unverified */ {
    float incidence = -(((((((normal.y))*((speed.y))))+((((normal.x))*((speed.x))))))+((((normal.z))*((speed.z)))));
    const float square = (((1))-(((incidence)*(incidence))));
    float root = sqrtf(square);
    if (((root)!=(root)))
    {
        incidence = (((float)(incidence)));
        root = (::sqrtf(((float)(square))));
    }
    const float output = ((root)*((hardness)));
    { Arguments ret_={((float)(output)), ((float)((((((1))-(output)))*((1.5707964f))))), ((float)(incidence))}; return ret_; }
}
} } } }
#endif
