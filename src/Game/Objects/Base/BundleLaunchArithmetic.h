/* RECON: partial */ #line 1 "Game/Objects/Base/BundleLaunchArithmetic.h"
 
#pragma once
#include "../../../Physics/ResponseArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace bundle_launch_arithmetic {
using namespace response_arithmetic;
 
inline float doubledRadius(float value)/* RECON: unverified */ {return ((float)((((value))+((value)))));}
inline Vec3 raised(const Vec3& position,float radius)
/* RECON: unverified */ {return Vec3(position.x,((float)((((radius))+((position.y))))),position.z);}
 
 
inline Vec3 launch(const Vec3& position,const Vec3& rootPosition)
/* RECON: unverified */ {
    const Vector delta=difference(position,rootPosition);Vec3 result=stored(delta);
    const float length=squaredXYZ(delta);
    const float difference=(((float)(((length)-((1))))));
    if(!((fabsf(difference))<((FLT_EPSILON)))){
        if(((fabsf(length))<((FLT_EPSILON))))result=Vec3(0,0,0);
        else result=stored(times(load(result),(((1))/(root(length)))));  
    }
    return stored(times(load(result),(10)));
}
}}}}
#endif
