/* RECON: partial */ #line 1 "Animation/BoneAnimation/BoneTickArithmetic.h"
 
 
#ifndef BF2_ANIMATION_BONETICKARITHMETIC_H
#define BF2_ANIMATION_BONETICKARITHMETIC_H
#include "../../Platform/X87Compat.h"
#include "../../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace anim { namespace bone_tick_arithmetic {
using namespace hfe;

 
inline float blend(float a,float b,float weight)
/* RECON: unverified */ { return ((float)((((a))+((((((b))-((a))))*((weight))))))); }
inline Vec3 blend(const Vec3& a,const Vec3& b,float weight)
/* RECON: unverified */ { return Vec3(blend(a.x,b.x,weight),blend(a.y,b.y,weight),blend(a.z,b.z,weight)); }
inline float squared(float x,float y,float z)
/* RECON: unverified */ { return ((((((x)*(x)))+(((y)*(y)))))+(((z)*(z)))); }
 
inline float segment(const Vec3& end,const Vec3& middle)
/* RECON: unverified */ { return sqrtf(squared((((end.x))-((middle.x))),(((end.y))-((middle.y))),(((end.z))-((middle.z))))); }
 
 
inline Vec3 project(const Vec3& start,const Vec3& origin,float& length,bool storedUnitDelta)
/* RECON: unverified */ {
    const float x=(((start.x))-((origin.x))),y=(((start.y))-((origin.y))),z=(((start.z))-((origin.z)));
    Vec3 direction(((float)(x)),((float)(y)),((float)(z)));
    const float sum=squared(x,y,z),epsilon=(1.1920929e-7f);
    float unitDelta=((sum)-((1)));
    if(storedUnitDelta) unitDelta=(((float)(unitDelta)));
    if(!((epsilon)>(fabsf(unitDelta)))) {
        if(((epsilon)>(fabsf(sum)))) direction=Vec3(0,0,0);
        else {
            const float divisor=sqrtf(sum);  
            if(((divisor)!=(divisor))) {
                length=(((float)(length)));  
            }
            const float inverse=(((1))/(divisor));
            direction=Vec3(((float)((((direction.x))*(inverse)))),((float)((((direction.y))*(inverse)))),((float)((((direction.z))*(inverse)))));
        }
    }
    return Vec3(((float)((((((direction.x))*(length)))+((origin.x))))),
        ((float)((((((direction.y))*(length)))+((origin.y))))),
        ((float)((((((direction.z))*(length)))+((origin.z))))));
}
 
inline float translation(float x,float y,float z,float px,float py,float pz,float position)
/* RECON: unverified */ { return ((float)((((((((((x))*((px))))+((((y))*((py))))))+((((z))*((pz))))))+((position))))); }
} } }
#endif
#endif
