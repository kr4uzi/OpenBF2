/* RECON: partial */ #line 1 "Animation/BoneAnimation/AnimationSampleArithmetic.h"
 
#pragma once
#include "../../Math/Vec3.h"
#include "../../Platform/X87Compat.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace anim { namespace sample_arithmetic {

inline float load(float value)
/* RECON: unverified */ {
#if defined(BF2X87_SOFT_EXTENDED)
    return ((float)((value)));
#else
    volatile float loaded=(value);
    return ((float)(loaded));
#endif
}
inline void frames(float time,float inverse,int count,bool loops,float& last,
                   int& first,float& fraction,int& second)
/* RECON: unverified */ {
    const float input=(time),previous=(last);
    if (input==previous) return;
    last=load(time);
    const float phase=((input)*((inverse)));
    const int span=loops?count:count-1;
    first=-1;
     
    if (!loops)
    {
        if (((phase)>=((1)))) {fraction=1;first=count-2;second=count-1;}
        else if (((phase)<=((0)))) {fraction=0;first=0;second=1;}
    }
    if (first!=-1) return;
    float integral;
    float remainder=(::modff(((float)(phase)),&integral));  
    if (((remainder)<((0)))) remainder=((remainder)+((1)));
    const float scaled=((float)(((remainder)*((static_cast<float>(span))))));
    fraction=load(::modff(scaled,&integral));  
    first=((int)((integral)));
    if (first>=count)first=0;
    second=first+1;
    if (second>=count)second=0;
}
inline bool same(const hfe::Vec3& a,const hfe::Vec3& b)
/* RECON: unverified */ {
    const float x=((float)((((a.x))-((b.x)))));  
    if (!((fabsf((x)))<=((0x1p-23f))))return false;
    if (!((fabsf((((a.y))-((b.y)))))<=((0x1p-23f))))return false;
    return ((fabsf((((a.z))-((b.z)))))<=((0x1p-23f)));
}
inline void interpolate(hfe::Vec3& output,const hfe::Vec3& a,const hfe::Vec3& b,float fraction)
/* RECON: unverified */ {
     
     
    const float x=(a.x),y=(a.y),z=(a.z),weight=(fraction);
    output.x=((float)(x));output.y=((float)(y));output.z=((float)(z));
    const float dx=(((b.x))-(x)),dy=(((b.y))-(y)),dz=(((b.z))-(z));
    (void)((float)(dx));(void)((float)(dy));(void)((float)(dz));
    const float px=((dx)*(weight)),py=((dy)*(weight)),pz=((dz)*(weight));
    const float rx=((px)+(x));
    (void)((float)(px));(void)((float)(py));(void)((float)(pz));
    const float ry=((py)+((output.y))),rz=((pz)+((output.z)));
    output.x=((float)(rx));output.y=((float)(ry));output.z=((float)(rz));
}
inline float amplitude(float jitter,float scale) /* RECON: unverified */ {return ((float)((((jitter))*((scale)))));}
inline float jitter(float position,float amplitude,int draw,bool y)
/* RECON: unverified */ {
    const float sample=static_cast<float>(draw%256-128);
    const float product=y?(sample*amplitude):(amplitude*sample);
    const float offset=y?(0x1p-8f*product):(product*0x1p-8f);
    if(y)(void)((float)(offset));  
    return ((float)(((offset)+((position)))));  
}
}}}
#endif
