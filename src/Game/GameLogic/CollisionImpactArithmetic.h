/* RECON: partial */ #line 1 "Game/GameLogic/CollisionImpactArithmetic.h"
 
#pragma once
#include "CollisionDirectionArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace collision_impact_arithmetic {

 
inline float incidence(const Vec3& a,const Vec3& b)
/* RECON: unverified */ {
    const float dot=(((((((a.y))*((b.y))))+((((a.x))*((b.x))))))+((((a.z))*((b.z)))));
    return ((float)(fabsf(dot)));
}
 
inline float speed(const Vec3& value)
/* RECON: unverified */ {
    const float squared=(((((((value.x))*((value.x))))+((((value.y))*((value.y))))))+((((value.z))*((value.z)))));
    float result=((float)(sqrtf(squared)));  
    if((((result))!=((result))))result=std::sqrt(((float)(squared)));  
    return result;
}
 
inline float angle(float value,float incidence)
/* RECON: unverified */ {return ((float)((((value))>((incidence)))?(value):(incidence)));}
 
inline float speedTerm(float speed,float limit,bool soldier)
/* RECON: unverified */ {
    return ((float)(soldier?(((((speed))-((limit))))*((speed))):(((speed))*((speed)))));
}
 
inline float damage(float material,float angle,float speed)
/* RECON: unverified */ {return ((float)((((material))*((((angle))*((speed)))))));}
 
inline float excessSpeed(const Vec3& value,float limit)
/* RECON: unverified */ {
    const float squared=(((((((value.x))*((value.x))))+((((value.y))*((value.y))))))+((((value.z))*((value.z)))));
    const float excess=((sqrtf(squared))-((limit)));  
    return ((excess)>((0)))?((float)(excess)):0.f;
}
 
inline float objectSpeedTerm(float excess,float modifier,bool cubic)
/* RECON: unverified */ {
    float power=(((excess))*((excess)));if(cubic)power=((power)*((excess)));
    return ((float)((((modifier))*(power))));
}
 
inline float objectDamage(float material,float isObject,float cosineSquared,float speed,float mass)
/* RECON: unverified */ {
    float product=(((isObject))*((cosineSquared)));product=(((speed))*(product));
    product=((product)*((mass)));return ((float)((((material))*(product))));
}
 
inline float squaredSpeed(const Vec3& value)
/* RECON: unverified */ {return (((((((value.x))*((value.x))))+((((value.y))*((value.y))))))+((((value.z))*((value.z)))));}
inline bool overtakes(float firstSquared,const Vec3& second)
/* RECON: unverified */ {return (((firstSquared))>(squaredSpeed(second)));}
 
inline float soldierDamage(float speed,float mass,float material)
/* RECON: unverified */ {return ((float)((((((speed))*((mass))))*((material)))));}
 
inline float massModifier(float numerator,float denominator)
/* RECON: unverified */ {
    if(!(((denominator))>((0))))return 1.f;
    float ratio=(((numerator))/((denominator)));
    if(((ratio)>((3.f))))ratio=(3.f);
    if(!((ratio)>((.3f))))ratio=(.3f);
    return ((float)(ratio));
}
}}}}
#endif
