/* RECON: partial */ #line 1 "Physics/EngineArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace engine_arithmetic {

 
inline bool braking(float throttle,float input)
/* RECON: unverified */ { return ((((throttle))<((-0.1))) && input>0) || ((((throttle))>((0.1))) && input<0); }
 
inline float clutchStep(float& dt,float duration)
/* RECON: unverified */ {
    const float doubled=(((dt))+((dt)));
    dt=((float)(doubled));
    return ((doubled)/((duration)));
}
 
inline float propellerScalar(float input,float density,float projection,float noEffectAt)
/* RECON: unverified */ {
    const float relative=(((input))-((((((density))*(projection)))/((noEffectAt)))));
    const float quadratic=((float)(((fabsf(relative))*(relative))));
    return (((((std::fabs(input)))*((0.1f))))+((quadratic)));
}
 
inline int shiftedGear(int gear,int change)
/* RECON: unverified */ {
    const uint32_t sum=static_cast<uint32_t>(gear)+static_cast<uint32_t>(change);
    int result; std::memcpy(&result,&sum,sizeof(result)); return result;
}
 
 
inline float curveSample(float coordinate,const float* samples)
/* RECON: unverified */ {
    const int index=((int)((((float)(coordinate)))));
    const float fraction=((coordinate)-((static_cast<float>(index))));
    return ((((fraction)*((samples[index+1]))))+((((((1))-(fraction)))*((samples[index])))));
}
 
inline float gearCurve(int gear,int gears,const float* samples)
/* RECON: unverified */ {
    const int selected=gear<0 ? 0 : gear>gears ? gears : gear;
    float ratio=(((static_cast<float>(selected)))/((static_cast<float>(gears))));
    if (((ratio)>((1)))) ratio=(1);
    return curveSample(((ratio)*((100))),samples);
}
 
inline float torqueCurve(float rpm,const float* samples,float torque)
/* RECON: unverified */ {
    const float magnitude=(std::fabs(rpm));
    return ((curveSample(((((magnitude)<((1))) ? magnitude : (1))*((100))),samples))*((torque)));
}
 
inline float carTorqueFactor(int gear,float throttle,unsigned char clutch,float soundInput)
/* RECON: unverified */ {
    float value=(throttle);
    if (gear>0 ? !((value)>((0))) : ((value)>((0)))) value=(0);
    if (clutch) value=((value)*((soundInput)));
    return ((float)(value));
}
 
inline float fixedGearRatio(int gear)
/* RECON: unverified */ {
    const float ratios[5]={4,2,1.5f,1.25f,1};
    return ratios[gear<=0 ? 0 : gear>=6 ? 4 : gear-1];
}
 
inline float wantedAngle(float input,float maximum,float initial)
/* RECON: unverified */ {
    float value=(input);
    if (((value)<((-1)))) value=(-1);
    if (((value)>((1)))) value=(1);
    const float mapped=(((((((maximum))-((initial))))*(value)))+((initial)));
    return ((((((mapped)+(mapped)))*((3.1415927f))))/((360)));
}
 
inline float approachAngle(float wanted,float dt,float angle,float speed)
/* RECON: unverified */ {
    const float step=(((((0.01745329238474369f))*((speed))))*((dt)));
    if ((((angle))>((wanted)))) {
        const float next=(((angle))-(step));
        return !(((wanted))>(next)) ? next : (wanted);
    }
    const float next=(((angle))+(step));
    return (((wanted))>(next)) ? next : (wanted);
}
 
inline float airDensity(float height,float zeroAt)
/* RECON: unverified */ {
    const float ratio=(((height))/(zeroAt));
    if (((ratio)<((0)))) return (1);
    return (((1))-(((ratio)>((1))) ? (1) : ratio));
}
 
inline float accumulatedInput(float previous,float input,float dt)
/* RECON: unverified */ {
    const float sum=(((((((input))*((2.5f))))*((dt))))+((previous)));
    ((float)(sum));
    return ((sum)<((-1))) ? (-1) : ((sum)>((1))) ? (1) : sum;
}
} } } }
#endif
