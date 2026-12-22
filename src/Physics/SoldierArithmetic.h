/* RECON: partial */ #line 1 "Physics/SoldierArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#include "../Math/Vec3.h"
#include "DragArithmetic.h"
#include <cstdint>
#include <cstring>
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace soldier_arithmetic {

 
inline float cameraAngle(float delta,float modifier,float factor,float angle)
/* RECON: unverified */ { return ((float)((((((((delta))*((modifier))))*((factor))))+((angle))))); }
 
inline float landedThreshold(unsigned int tick,float delay)
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
     
     
     
    volatile float exactTick=(tick);
    const float saved=((float)(exactTick));
#else
    const float saved=((float)((tick)));
#endif
    return ((float)((((((30))*((delay))))+((saved)))));
}
 
inline float smoothedInput(float input,float current,float rate)
/* RECON: unverified */ { return (((((((input))-((current))))*((rate))))+((current))); }
 
inline float poseSpeed(float target,float from,float progress,float duration,float& savedProgress)
/* RECON: unverified */ {
    const float product=(((((target))-((from))))*(progress));
    savedProgress=((float)(progress));
    return ((((product)/((duration))))+((from)));
}
 
inline Vec3 direction(const Vec3& forward,float forwardInput,const Vec3& strafe,float strafeInput)
/* RECON: unverified */ {
    return Vec3(((float)((((((forward.x))*((forwardInput))))+((((strafe.x))*((strafeInput))))))),
        ((float)((((((forward.y))*((forwardInput))))+((((strafe.y))*((strafeInput))))))),
        ((float)((((((forward.z))*((forwardInput))))+((((strafe.z))*((strafeInput))))))));
}
 
inline Vec3 skeletonPoint(const float* m,const Vec3& p)
/* RECON: unverified */ {
    return Vec3(((float)((((((((((m[4]))*((p.y))))+((((m[0]))*((p.x))))))+((((m[8]))*((p.z))))))+((m[12]))))),
        ((float)((((((((m[9]))*((p.z))))+((((((m[5]))*((p.y))))+((((m[1]))*((p.x))))))))+((m[13]))))),
        ((float)((((((((p.z))*((m[10]))))+((((((p.x))*((m[2]))))+((((p.y))*((m[6]))))))))+((m[14]))))));
}
 
 
inline int ammoGauge(float current,float maximum)
/* RECON: unverified */ {
    if (!(((maximum))>=((1)))) return 0;
    float value=(((((current))/((maximum))))*((15)));
    if ((((0))>(value))) value=(0);
    else value=(((15))>(value)) ? value : (15);
    const float floored=((float)((::floor(((double)(value))))));
    return ((int)((floored)));
}
 
inline Vec3 frictionMean(const Vec3& previous,const Vec3& value,int count)
/* RECON: unverified */ {
    const float n=(static_cast<float>(count));
    const float px=(((previous.x))*(n)),py=(((previous.y))*(n)),pz=(((previous.z))*(n));
    const float x=((px)+((value.x))),y=((py)+((value.y))),z=((pz)+((value.z)));
    const uint32_t bits=static_cast<uint32_t>(count)+1u;
    int next; std::memcpy(&next,&bits,sizeof(next));
    const float inverse=(((1))/((static_cast<float>(next))));
    return Vec3(((float)(((x)*(inverse)))),((float)(((y)*(inverse)))),((float)(((z)*(inverse)))));
}
 
inline float interpolate(float older,float newer,float blend)
/* RECON: unverified */ { return ((float)((((older))+((((((newer))-((older))))*((blend))))))); }
 
inline float heightStep(float height,float radius,int count)
/* RECON: unverified */ { return ((float)((((((height))-(((radius)+(radius)))))/((static_cast<float>(count-1)))))); }
 
inline Vec3 impulseProjection(const Vec3& speed,const Vec3& normal)
/* RECON: unverified */ {
    const float x=(normal.x),y=(normal.y),z=(normal.z);
    const float nn=((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
    if (!(((0.00000011920929f))>=(fabsf((((float)(nn))))))) {
        const float dot=((((((-(speed.y))*(y)))+(((-(speed.x))*(x)))))+(((-(speed.z))*(z))));
        const float k=((dot)/(nn));
        return Vec3(((float)(((x)*(k)))),((float)(((y)*(k)))),((float)(((k)*(z)))));
    }
    return Vec3(0,0,0);
}
 
inline float materialMean(float first,float second)
/* RECON: unverified */ { return ((float)((((((second))+((first))))*((0.5f))))); }
 
 
inline float frictionCap(float friction,float normal,bool kinetic)
/* RECON: unverified */ {
    const float n=(normal),n2=((n)*(n)),n5=((n)*(((n2)*(n2))));
    float coefficient=(((friction))*((kinetic ? 4.8000002f : 7.1999998f)));
    if (!kinetic) coefficient=(((float)(coefficient)));
    const float numerator=((float)(((((coefficient)*((9.8199997f))))*(n5))));
    return ((float)((((numerator))/((30)))));
}
 
 
inline bool clipFriction(Vec3& demand,float cap)
/* RECON: unverified */ {
    const float x=(demand.x),y=(demand.y),z=(demand.z);
    const float sq=((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
    if (!(((sq)>((((cap))*((cap))))) && ((sq)>((0.0000010000001f))))) return false;
    const float k=((fabsf((cap)))/(drag_arithmetic::root(sq)));
    demand=Vec3(((float)(((x)*(k)))),((float)(((y)*(k)))),((float)(((k)*(z)))));
    return true;
}
 
inline bool canGoProne(float radius,float y,float clearance,float water,float timer0,float timer3)
/* RECON: unverified */ {
    return !((water)>((((((radius))+((y))))-((clearance)))))
        && (((timer0))<=((0))) && (((0))>=((timer3)));
}
 
inline float spring(float stiffness,float displacement,float dt,float minimum)
/* RECON: unverified */ {
    float step=(((((((displacement))*((displacement))))*((stiffness))))*((dt)));
    if ((((minimum))>(step))) step=(minimum);
    if ((((displacement))>((0)))) {
        const float value=(((displacement))-(step));
        return !(((0.0001f))>=(value)) ? ((float)(value)) : 0.0f;
    }
    if ((((0))>((displacement)))) {
        const float value=(((displacement))+(step));
        return !((value)>=((-0.0001f))) ? ((float)(value)) : 0.0f;
    }
    return displacement;
}
} } } }
#endif
