/* RECON: partial */ #line 1 "Game/Objects/ActiveObjectArithmetic.h"
 
 
#ifndef BF2_GAME_OBJECTS_ACTIVEOBJECTARITHMETIC_H
#define BF2_GAME_OBJECTS_ACTIVEOBJECTARITHMETIC_H
#include "../../Platform/X87Compat.h"
#include "../../Platform/ObjectTickLibrary.h"
#include "../../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace active_object_arithmetic {

 
inline float gasDistanceSquared(float x,float y,float z)
/* RECON: unverified */ { return (((((((x))*((x))))+((((y))*((y))))))+((((z))*((z))))); }
inline bool gasNear(float radiusSquared,float distanceSquared)
/* RECON: unverified */ { return ((((radiusSquared)*((5))))>(distanceSquared)); }
inline bool gasInside(float radiusSquared,float distanceSquared)
/* RECON: unverified */ { return ((radiusSquared)>(distanceSquared)); }
 
inline float tickProduct(float dt,float rate) /* RECON: unverified */ { return ((float)((((dt))*((rate))))); }
 
inline float vertexComponent(float x,float y,float z,const float* v)
/* RECON: unverified */ { return ((float)((((((((x))*((v[0]))))+((((y))*((v[1]))))))+((((z))*((v[2]))))))); }
 
inline void soldierSweep(float objectY,const Vec3& position,bool extend,Vec3& center,Vec3& sweep)
/* RECON: unverified */ {
    float bottom=(1),top=(-1);
    if(extend) {
        const float first=(((objectY))-((position.y)));
        bottom=(((-1))>(first))?first:(-1);
        const float second=(((objectY))-((position.y)));
        top=(((1))>(second))?(1):second;
    }
    sweep=Vec3(0,((float)(((top)-(bottom)))),0);
    center=Vec3(((float)((((position.x))+((0))))),((float)(((bottom)+((position.y))))),
        ((float)((((position.z))+((0))))));
}
 
inline float decay(float& timer,float dt)
/* RECON: unverified */ { const float live=(((timer))-((dt))); timer=((float)(live)); return live; }
inline float blur(float timer,float duration)
/* RECON: unverified */ { return ((float)(((timer)/((duration))))); }
 
inline bool refreshNightVision(double time,float stamp)
/* RECON: unverified */ { return (((((time))-((stamp))))>=((1))); }
 
inline float nightVisionStamp(double time)
/* RECON: unverified */ {
#if defined(BF2X87_SOFT_EXTENDED)
    const float live=(time);
#else
    const volatile float live=(time);
#endif
    return ((float)(live));
}
 
inline void nightVisionTimer(float& timer,float dt)
/* RECON: unverified */ { if((((timer))>((0))))timer=((float)((((timer))-((dt))))); }
 
inline float distance(const Vec3& a,const Vec3& b)
/* RECON: unverified */ {
    const float x=(((b.x))-((a.x))),y=(((b.y))-((a.y))),z=(((b.z))-((a.z)));
    return sqrtf(((((((x)*(x)))+(((y)*(y)))))+(((z)*(z)))));
}
 
inline Vec3 scale(const Vec3& v,float factor)
/* RECON: unverified */ { return Vec3(((float)((((v.x))*((factor))))),((float)((((v.y))*((factor))))),((float)((((v.z))*((factor)))))); }
inline Vec3 offset(const Vec3& a,const Vec3& b)
/* RECON: unverified */ { return Vec3(((float)((((a.x))+((b.x))))),((float)((((a.y))+((b.y))))),((float)((((a.z))+((b.z)))))); }
inline Vec3 difference(const Vec3& a,const Vec3& b)
/* RECON: unverified */ { return Vec3(((float)((((a.x))-((b.x))))),((float)((((a.y))-((b.y))))),((float)((((a.z))-((b.z)))))); }
inline bool terrainSnap(float bottom,float y,float height)
/* RECON: unverified */ { return ((-(bottom))>((((y))-(height)))); }
 
inline float spawnerDistance(const Vec3& a,const Vec3& b,Vec3& delta)
/* RECON: unverified */ {
    const float x=(((b.x))-((a.x))),y=(((b.y))-((a.y))),z=(((b.z))-((a.z)));
    delta=Vec3(((float)(x)),((float)(y)),((float)(z)));
    return ((float)(sqrtf(((((((x)*(x)))+(((y)*(y)))))+(((z)*(z)))))));
}
 
inline void normalizeLive(Vec3& v,float x,float y,float z)
/* RECON: unverified */ {
    const float squared=((((((x)*(x)))+(((y)*(y)))))+(((z)*(z))));
    const float epsilon=(1.1920929e-7f);
    if (((epsilon)>(fabsf((((float)(((squared)-((1)))))))))) return;
    if (((epsilon)>(fabsf(squared)))) { v=Vec3(0,0,0); return; }
    const float inverse=(((1))/(sqrtf(squared)));
    v=Vec3(((float)((((v.x))*(inverse)))),((float)((((v.y))*(inverse)))),((float)((((v.z))*(inverse)))));
}
inline void normalize(Vec3& v) /* RECON: unverified */ { normalizeLive(v,(v.x),(v.y),(v.z)); }
 
inline void targetDirection(Vec3& result,const Vec3& finish,const Vec3& current)
/* RECON: unverified */ {
    const float x=(((finish.x))-((current.x))),y=(((finish.y))-((current.y))),z=(((finish.z))-((current.z)));
    result=Vec3(((float)(x)),((float)(y)),((float)(z)));
    normalizeLive(result,x,y,z);
}
 
inline bool targetTranslation(Vec3& current,const Vec3& finish,const Vec3& direction,float dt,float speed)
/* RECON: unverified */ {
    const float amount=(((dt))*((speed)));
    float remaining=distance(current,finish);
    const Vec3 step(((float)(((amount)*((direction.x))))),((float)(((amount)*((direction.y))))),((float)(((amount)*((direction.z))))));
    const float squared=gasDistanceSquared(step.x,step.y,step.z);
    float stepLength=sqrtf(squared);
     
    if (((stepLength)!=(stepLength)))
    {
        remaining=(((float)(remaining)));  
        stepLength=(::sqrtf(((float)(squared))));  
    }
     
    if (!((stepLength)>=(remaining))) { current=offset(step,current); return false; }
    current=finish; return true;
}
 
inline float targetRotation(float current,float direction,float speed,float dt)
/* RECON: unverified */ {
    float value=(((((((direction))*((speed))))*((dt))))+((current)));
    float stored=((float)(value));
    if (((value)>((360)))) stored=((float)(((value)-((360)))));
    if ((((-360))>((stored)))) stored=((float)((((stored))+((360)))));
    return stored;
}
 
inline void closeShake(float& value,const Vec3& own,const Vec3& other,float range)
/* RECON: unverified */ {
    const float strength=(((((range))-(distance(own,other))))/((range)));
    if (((strength)>((value)))) value=((float)(strength));
}
 
inline float effectIntensity(float value)
/* RECON: unverified */ {
    if ((((0))>(value))) value=(0);
    else if (((value)>((1)))) value=(1);
    return ((float)(value));
}
 
inline float effectSpeed(const Vec3& speed)
/* RECON: unverified */ { return ((float)(sqrtf(sqrtf(gasDistanceSquared(speed.x,speed.y,speed.z))))); }
 
inline float effectForward(const Vec3& speed,const Vec3& forward)
/* RECON: unverified */ {
    float value=((float)((((speed.x))*((forward.x)))));
    value=((float)((((((speed.y))*((forward.y))))+((value)))));
    return ((float)((((((speed.z))*((forward.z))))+((value)))));
}
 
inline float effectScale(float low,float high,const float (&factors)[6])
/* RECON: unverified */ {
    float value=(((high))-((low)));
    value=((value)*((factors[0])));
    value=((value)*((factors[3])));
    value=((value)*((factors[4])));
    value=((value)*((factors[2])));
    value=((value)*((factors[1])));
    value=((value)*((factors[5])));
    return ((value)+((low)));
}
inline Vec3 advance(const Vec3& base,const Vec3& direction,float amount)
/* RECON: unverified */ { return Vec3(((float)((((((direction.x))*(amount)))+((base.x))))),((float)((((((direction.y))*(amount)))+((base.y))))),((float)((((((direction.z))*(amount)))+((base.z)))))); }
 
inline float step(float remaining,int tries,int attempt)
/* RECON: unverified */ { return (((((remaining))/((static_cast<float>(tries)))))*((static_cast<float>(attempt)))); }
 
inline bool unmoved(const Vec3& a,const Vec3& b)
/* RECON: unverified */ {
    const float epsilon=(1.1920929e-7f);
    return ((epsilon)>=(fabsf((((float)((((a.x))-((b.x)))))))))
        && ((epsilon)>=(fabsf((((a.y))-((b.y))))))
        && ((epsilon)>=(fabsf((((a.z))-((b.z))))));
}
 
inline int damagePercent(float hitPoints,float maximum)
/* RECON: unverified */ {
    const double argument=((double)((((((hitPoints))/(maximum)))*((100)))));
    const double ceiling = ceil(argument);
    return ((int)((((float)(ceiling)))));
}
 
inline bool upsideDown(const Vec3& up,const Vec3& normal)
/* RECON: unverified */ {
    const float dot=(((((((up.y))*((normal.y))))+((((up.x))*((normal.x))))))+((((up.z))*((normal.z)))));
    return (((.30000001f))>(dot));
}
 
inline bool upsideDamage(float rate) /* RECON: unverified */ { return !(((.0099999998f))>=((rate))); }
 
inline bool kitRateMustAbort(float rate) /* RECON: unverified */ { return !(rate<.2f); }
 
inline bool after(float time,float delay,float stamp)
/* RECON: unverified */ { return (((time))>((((delay))+((stamp))))); }
 
inline float waterCheckTime(float time,int draw)
/* RECON: unverified */ {
    const float roll=(((static_cast<float>(draw)))*((5.9604645e-08f)));
    return ((float)((((time))-(((((roll)*((.30000001f))))+((0)))))));
}
 
inline float wreckRemaining(float duration,float stamp,float time,bool& expired)
/* RECON: unverified */ {
    float left=(((((duration))+((stamp))))-((time)));
    if (!((left)>((0)))) left=(0);
    expired=(((0))>=(left));
    return ((float)(left));
}
 
inline float wreckBleed(float hp,float duration)
/* RECON: unverified */ { return ((float)((((hp))/((((30))*((duration))))))); }
 
inline float normalScale(double radius,float logarithm)
/* RECON: unverified */ { return ((float)(sqrt(((((logarithm)*((-2))))/((radius)))))); }
 
inline float regenerate(float stock,float dt,float rate,float maximum)
/* RECON: unverified */ {
    const float result=((float)((((stock))+((((dt))*((rate)))))));
    return (((result))>((maximum))) ? maximum : result;
}
 
inline float regenerateHealth(float stock,float dt,float rate,float maximum)
/* RECON: unverified */ {
    const float result=(((stock))+((((dt))*((rate)))));
    const float stored=((float)(result));
    return ((result)>((maximum))) ? maximum : stored;
}
 
inline int depotAmount(float time,float rate) /* RECON: unverified */ { return ((int)((((float)(((-(time))*((rate)))))))); }
inline float depotTime(float time,int amount,float inverse)
/* RECON: unverified */ { return ((float)((((((static_cast<float>(amount)))*((inverse))))+((time))))); }
 
inline float ammoLeft(float stock,int requested,unsigned unused,bool limited)
/* RECON: unverified */ {
    const float spent=((limited ? (stock) : (static_cast<float>(requested)))-((unused)));
    return ((float)((((stock))-(spent))));
}
 
inline bool limitedAmmo(float stock,int requested)
/* RECON: unverified */ { return !(((stock))>((static_cast<float>(requested)))); }
inline bool limitedRepair(float stock,float rate) /* RECON: unverified */ { return !(((stock))>((rate))); }
 
inline float repairStock(float stock,int spent)
/* RECON: unverified */ { return ((float)((((stock))-((static_cast<float>(spent)))))); }
 
inline int repairLeftover(float amount,float maximum,float current)
/* RECON: unverified */ { return ((int)((((float)((((amount))-((((maximum))-((current)))))))))); }
inline int repairUsed(float amount,int leftover)
/* RECON: unverified */ { return leftover<0 ? ((int)((amount))) : ((int)((((float)((((amount))-((static_cast<float>(leftover))))))))); }
} } }
#endif
#endif
