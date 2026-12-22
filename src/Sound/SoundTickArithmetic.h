/* RECON: partial */ #line 1 "Sound/SoundTickArithmetic.h"
 
 
#ifndef BF2_SOUND_SOUNDTICKARITHMETIC_H
#define BF2_SOUND_SOUNDTICKARITHMETIC_H
#include "../Platform/X87Compat.h"
#include "../Platform/ObjectTickLibrary.h"
#include "../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace sound_tick_arithmetic {

inline float clamp(float v,float low,float high)
/* RECON: unverified */ { if((((low))>(v)))return (low);return ((v)>((high)))?(high):v; }
 
 
inline void load(float& value,float& first,float& second,bool on,float input)
/* RECON: unverified */ {
    const float target=(((on?1:0))*((input)));
    const float delta=clamp(((target)-((value))),-.2f,.2f);
    const float live=(((value))+(delta));value=((float)(live));
    first=((float)(clamp((((1))-(live)),0,1)));second=((float)(clamp((value),0,1)));
}
 
inline float audioValue(float rpm) /* RECON: unverified */ { return ((float)(clamp((((rpm))/((1.1f))),0,1))); }
inline float legacyValue(float rpm) /* RECON: unverified */ { return std::fabs(((float)((((rpm))/((1.2f)))))); }
 
struct Noise { float lower,span,upper; };
inline Noise noise(float rpm,float wheel,float material,const Vec3& speed)
/* RECON: unverified */ {
    float amount=(((((wheel))*((((.1f))*((material))))))*((((6.5f))/((((((rpm))*((5))))+((1)))))));
    const float squared=(((((((speed.x))*((speed.x))))+((((speed.y))*((speed.y))))))+((((speed.z))*((speed.z)))));
    const float length=sqrtf(squared);
    if(((length)!=(length)))amount=(((float)(amount)));
    const float lower=((amount)*((-.30000001f)));
    const float upper=((((((((length)/((30))))*((23))))+((2))))-((0)));
    { Noise ret_={lower,((amount)-(lower)),upper}; return ret_; }
}
 
inline float noiseValue(const Noise& n,float draw)
/* RECON: unverified */ { return ((float)((((((((draw))*((5.9604645e-08f))))*(n.span)))+(n.lower)))); }
inline int noiseCountdown(const Noise& n,float draw)
/* RECON: unverified */ { return ((int)((((float)((((((((draw))*((5.9604645e-08f))))*(n.upper)))+((0)))))))); }
 
inline float swayTime(int gear,float first,float last)
/* RECON: unverified */ { return ((float)((((((((static_cast<float>(gear-1)))/((5))))*((((last))-((first))))))+((first))))); }
 
inline float amplitude(int gear,int old,bool on,float time,float first,float last)
/* RECON: unverified */ {
    const float live=(((((((((last))-((first))))*((static_cast<float>(gear)))))+((first))))*((time)));
    const float stored=((float)(live));
    if(old>gear)return ((float)(((live)*((.5f)))));
    return on?stored:((float)((((0))*((stored)))));
}
 
 
inline float phase(float remainder,int gear,float first,float last)
/* RECON: unverified */ { return ((float)((((((remainder))*((.85000002f))))*((((((((last))-((first))))*((static_cast<float>(gear)))))+((first))))))); }
 
inline float speed(const Vec3& v)
/* RECON: unverified */ { return ((float)(sqrtf((((((((v.x))*((v.x))))+((((v.y))*((v.y))))))+((((v.z))*((v.z)))))))); }
inline bool phase(float length,float time) /* RECON: unverified */ { return (((((.5f))*((length))))>((time))); }
 
inline bool startWind(float obstruction) /* RECON: unverified */ { return FLT_EPSILON>=obstruction; }
inline bool movementArm(float speed) /* RECON: unverified */ { return !(.1f>speed); }
} } }
#endif
#endif
