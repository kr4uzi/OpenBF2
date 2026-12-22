/* RECON: partial */ #line 1 "Physics/RotationAxisArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace rotation_axis_arithmetic {

struct Settings {
    float acceleration,deceleration,continuous,maximumSpeed,maximumRotation,minimumRotation;
    bool remember,snap,automatic,useDeceleration,cap;
};
 
inline float integrated(float rotation,float speed,float continuous,float dt,bool copyFirst=true)
/* RECON: unverified */ {
    const float first=(((((speed))*((dt))))+((rotation)));
    if (copyFirst) (void)((float)(first));
    return ((first)+((((dt))*((continuous)))));
}
 
 
inline void ramp(float& value,float target,float rate,float dt,bool increase,bool liveTest)
/* RECON: unverified */ {
    const float amount=(((((float)(fabsf((rate))))))*((dt)));
    const float next=increase ? ((amount)+((value))) : (((value))-(amount));
    value=((float)(next));
    const float tested=liveTest ? next : (value);
    if (increase ? ((tested)>(target)) : ((target)>(tested))) value=((float)(target));
}
 
inline void step(const Settings& t,float input,float dt,int oldModel,float capModifier,
                 float& rotation,float& speed,float& excess,bool& settled)
/* RECON: unverified */ {
    const float zero=(0),one=(1);
    if (t.acceleration==0 && t.continuous==0) return;
    float drive=(input);
    if (t.remember && (((((excess))*(drive)))>=(zero))) {
        const float total=(((excess))+(drive));
        excess=((float)(total));
        if (((total)>((40)))) excess=40;
        if ((((-40))>((excess)))) excess=-40;
        drive=(excess);
        if (((drive)>(one))) drive=one;
        else if ((((-1))>(drive))) drive=(-1);
        excess=((float)((((excess))-(drive))));
    } else excess=0;
    if (t.snap && (((((0.05f))>(drive))&&(((rotation))>(zero)))
        || (((drive)>((-0.05f)))&&((zero)>((rotation)))))) rotation=0;
    if (oldModel==1) {
        const float magnitude=t.automatic ? t.maximumRotation : t.maximumSpeed;
        float target=(((t.acceleration))>(zero)) ? ((drive)*((magnitude))) :
            (((zero)>((t.acceleration))) ? ((-drive)*((magnitude))) : zero);
        if (t.cap) {
            const float cap=(((t.maximumSpeed))*((capModifier)));
            const float negativeCap=((-(t.maximumSpeed))*((capModifier)));
            if (((target)>(cap))) target=cap;
            if (((negativeCap)>(target))) target=negativeCap;
        }
        float& value=t.automatic ? rotation : speed;
        if (((target)>((value)))) ramp(value,target,t.acceleration,dt,true,true);
        else if ((((value))>(target)))
            ramp(value,target,t.useDeceleration?t.deceleration:t.acceleration,dt,false,false);
        if (!t.automatic) rotation=((float)(integrated(rotation,speed,t.continuous,dt)));
        if (t.maximumRotation==0 && t.minimumRotation==0) {
            float angle=(rotation);
            if (((angle)>((180)))) { angle=((angle)-((360))); rotation=((float)(angle)); }
            if ((((-180))>(angle))) rotation=((float)(((angle)+((360)))));
            settled=false;
            return;
        }
        if ((((rotation))>((t.maximumRotation)))) { rotation=t.maximumRotation; return; }
        if ((((t.minimumRotation))>((rotation)))) { rotation=t.minimumRotation; return; }
        settled=false;
        return;
    }
    const float epsilon=(0.00000011920929f);
    bool synthesised=false;
    if (t.automatic && ((epsilon)>=(fabsf(drive)))
        && !((epsilon)>=(fabsf((rotation))))) {
        drive=(((rotation))>(zero)) ? (-1) : one;
        synthesised=true;
    }
    const float target=(((t.acceleration))>(zero)) ? ((drive)*((t.maximumSpeed))) :
        (((zero)>((t.acceleration))) ? ((-drive)*((t.maximumSpeed))) : zero);
    if (((target)>=(zero))) {
        if (((target)>((speed)))) {
            const bool use=t.useDeceleration&&((zero)>((rotation)));
            ramp(speed,target,use?t.deceleration:t.acceleration,dt,true,false);
        } else if ((((speed))>(target)))
            ramp(speed,target,t.useDeceleration?t.deceleration:t.acceleration,dt,false,false);
    } else {
        if ((((speed))>(target))) {
            const bool use=t.useDeceleration&&(((rotation))>(zero));
            ramp(speed,target,use?t.deceleration:t.acceleration,dt,false,false);
        } else if (((target)>((speed))))
            ramp(speed,target,t.useDeceleration?t.deceleration:t.acceleration,dt,true,false);
    }
    float angle=integrated(rotation,speed,t.continuous,dt,!(t.automatic&&synthesised));
    if (t.automatic&&synthesised && (((angle)>(zero))!=(((rotation))>=(zero)))) {
        speed=0; angle=zero;
    }
    rotation=((float)(angle));
    if (!((epsilon)>=(fabsf((t.maximumRotation))))) {
        if ((((rotation))>((t.maximumRotation)))) rotation=t.maximumRotation;
        else settled=false;
    }
    if (!((epsilon)>=(fabsf((((float)((((t.minimumRotation))-(zero))))))))) {
        if ((((t.minimumRotation))>((rotation)))) rotation=t.minimumRotation;
        else settled=false;
        return;
    }
    angle=(rotation);
    if (((angle)>((180)))) rotation=((float)(((angle)-((360)))));
    else if ((((-180))>(angle))) rotation=((float)(((angle)+((360)))));
    settled=false;
}
} } } }
#endif
