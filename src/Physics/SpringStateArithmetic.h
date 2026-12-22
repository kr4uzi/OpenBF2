/* RECON: partial */ #line 1 "Physics/SpringStateArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#include "../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace spring_state_arithmetic {

 
 
inline unsigned pack(float value)
/* RECON: unverified */ {
    float t=(((((((value))/((256))))+((1))))*((0.5f)));
    if ((((0))>(t))) t=(0);
    else if (((t)>((1)))) t=(1);
    return static_cast<unsigned>(((long long)(((t)*((65535))))));
}
 
 
inline float unpack(unsigned q)
/* RECON: unverified */ {
    const float t=((float)((((static_cast<uint64_t>(q)))/((65535)))));
    float value=(((((t))+((t))))-((1)));
    const float magnitude=fabsf((((float)(value))));
    if ((((3.0518044e-05f))>=(magnitude))) value=(0);
    return ((float)(((value)*((256)))));
}
 
inline bool unchanged(const Vec3& next,const Vec3& previous)
/* RECON: unverified */ {
    const float epsilon=(0.00000011920929f);
    return ((epsilon)>=(fabsf((((float)((((next.x))-((previous.x)))))))))
        && ((epsilon)>=(fabsf((((next.y))-((previous.y))))))
        && ((epsilon)>=(fabsf((((next.z))-((previous.z))))));
}
} } }
#endif
