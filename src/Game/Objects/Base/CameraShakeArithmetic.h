/* RECON: partial */ #line 1 "Game/Objects/Base/CameraShakeArithmetic.h"
 
 
#pragma once
#include "../../../Platform/X87Compat.h"
#include "../../../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace camera_shake_arithmetic {

struct ExplosionShake { float remaining; float amplitude; float argument; };
 
 
inline float closeVehicleStrength(const Vec3& own,const Vec3& other,float range)
/* RECON: unverified */ {
    const float x=(((other.x))-((own.x))),y=(((other.y))-((own.y)));
    const float z=(((other.z))-((own.z)));
    ((float)(x));const float xx=((x)*(x));
    ((float)(y));const float yy=((y)*(y));
    ((float)(z));const float zz=((z)*(z));
    const float distance=sqrtf(((zz)+(((yy)+(xx)))));  
    return (((((range))-(distance)))/((range)));
}
 
inline float speed(const Vec3& velocity)
/* RECON: unverified */ {
    return sqrtf((((((((velocity.x))*((velocity.x))))+((((velocity.y))*((velocity.y))))))+((((velocity.z))*((velocity.z))))));
}
 
inline float speedAmplitude(float speed, float start, float maximum, float amplitude)
/* RECON: unverified */ {
    const float range = (((maximum))-((start)));
    float scale = (1);
    if (((range)>((0))))
    {
        scale = ((((speed)-((start))))/(range));
        if ((((0))>(scale)))
            scale = (0);
        else if (((scale)>((1))))
            scale = (1);
    }
    return ((float)(((scale)*((amplitude)))));
}
 
 
inline float advancePhase(float phase, float deltaTime, float frequency)
/* RECON: unverified */ {
    const float next = (((((deltaTime))*((frequency))))+((phase)));
    float result = ((float)(next));
    if (((next)>((1))))
        result = ((float)(((next)-((1)))));
    return result;
}
 
 
 
inline ExplosionShake explosionShake(float remaining, float deltaTime, float shakeTime,
                                     float amplitude, float magnitude, float twoPi, float frequency)
/* RECON: unverified */ {
    const float left = (((remaining))-((deltaTime)));
    const float progress = (((1.0f))-(((left)/((shakeTime)))));
    { ExplosionShake ret_={((float)(left)),
            ((float)((((((1.0f))-(progress)))*((((amplitude))*((magnitude))))))),
            ((float)(((((progress)*((twoPi))))*((frequency)))))}; return ret_; }
}
} } } }
#endif
