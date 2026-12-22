/* RECON: partial */ #line 1 "Physics/RotationSoundArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#include "../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace rotation_sound_arithmetic {

 
 
inline float target(const Vec3& speed,const Vec3& continuous,const Vec3& maximum)
/* RECON: unverified */ {
    const float x=((fabsf((speed.x)))+(fabsf((continuous.x))));
    const float y=((fabsf((continuous.y)))+(fabsf((speed.y))));
    const float z=((fabsf((speed.z)))+(fabsf((continuous.z))));
    const float saved[]={((float)(x)),((float)(y)),((float)(z))};
    const int axis=((x)>(y))&&((x)>(z)) ? 0 :
        (!(((saved[1]))>((saved[2]))) ? 2 : 1);
    const float caps[]={maximum.x,maximum.y,maximum.z};
    const float offsets[]={continuous.x,continuous.y,continuous.z};
    const float range=((fabsf((caps[axis])))+(fabsf((offsets[axis]))));
    return ((range)>((0))) ? ((float)((((saved[axis]))/(((range)*((3))))))) : 0;
}
} } } }
#endif
