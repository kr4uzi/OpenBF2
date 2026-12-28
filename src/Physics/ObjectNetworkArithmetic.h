/* RECON: partial */ #line 1 "Physics/ObjectNetworkArithmetic.h"
 
#pragma once
#include "DragArithmetic.h"
#include "../Math/Quat.h"
#include "../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace object_network_arithmetic {

 
inline bool unchanged(const Vec3& current,const Vec3& previous)
/* RECON: unverified */ {
    const float epsilon=(1.1920929e-7f);
    return ((epsilon)>=(fabsf((((float)((((current.x))-((previous.x)))))))))
        && ((epsilon)>=(fabsf((((current.y))-((previous.y))))))
        && ((epsilon)>=(fabsf((((current.z))-((previous.z))))));
}

inline bool changed(const Vec3& current, const Vec3& previous)
/* RECON: unverified */ {
    return !unchanged(current, previous);
}
 
 
inline void normalize(Quat& q)
/* RECON: unverified */ {
    const float sum=(((((((((q.w))*((q.w))))+((((q.x))*((q.x))))))+((((q.y))*((q.y))))))+((((q.z))*((q.z)))));
    const float length=world::drag_arithmetic::root(sum);
    if (length < 1.1920929e-7f)
    {
        q.w = 1.0f;
        q.x = 0.0f;
        q.y = 0.0f;
        q.z = 0.0f;
    }
    else
    {
        q.w /= length;
        q.x /= length;
        q.y /= length;
        q.z /= length;
    }
}
 
 
inline int ceiledHealth(float value)
/* RECON: unverified */ { return ((int)((((float)((::ceil(static_cast<double>(value)))))))); }
inline int truncated(float value) /* RECON: unverified */ { return ((int)((value))); }
inline int addInteger(int a,int b) /* RECON: unverified */ { return ((int)(static_cast<int64_t>(static_cast<unsigned>(a)+static_cast<unsigned>(b)))); }
inline int subtractInteger(int a,int b) /* RECON: unverified */ { return ((int)(static_cast<int64_t>(static_cast<unsigned>(a)-static_cast<unsigned>(b)))); }
 
 
 
inline unsigned rangeBits(unsigned span)
/* RECON: unverified */ {
    const unsigned bound=span+1u;
    unsigned bits=0;
    if (bound)
        do { ++bits; } while (bound>((1u<<(bits&31u))-1u));
    return bits;
}
 
inline Vec3 velocity(const Vec3& current,const Vec3& previous,float span)
/* RECON: unverified */ {
    if (!((span)>((0)))) return Vec3(0,0,0);
    const float inverse=(((1))/(((span)/((1000)))));
    return Vec3(((float)((((((current.x))-((previous.x))))*(inverse)))),
        ((float)((((((current.y))-((previous.y))))*(inverse)))),
        ((float)((((((current.z))-((previous.z))))*(inverse)))));
}
 
inline float interpolate(float first,float second,float fraction)
/* RECON: unverified */ { return ((float)((((((((second))-((first))))*((fraction))))+((first))))); }
 
inline Vec3 extrapolate(const Vec3& position,const Vec3& speed,float milliseconds)
/* RECON: unverified */ {
    const float seconds=((milliseconds)/((1000)));
    return Vec3(((float)((((((speed.x))*(seconds)))+((position.x))))),
        ((float)((((((speed.y))*(seconds)))+((position.y))))),
        ((float)((((((speed.z))*(seconds)))+((position.z))))));
}
 
 
inline Vec3 extrapolateMotion(const Vec3& position,const Vec3& speed,float time,float newest,float span)
/* RECON: unverified */ {
    const float seconds=((span)/((1000)));
    const float fraction=(((((time))-((newest))))/(span));
    return Vec3(((float)((((((((speed.x))*(seconds)))*(fraction)))+((position.x))))),
        ((float)((((((((speed.y))*(seconds)))*(fraction)))+((position.y))))),
        ((float)((((((((speed.z))*(seconds)))*(fraction)))+((position.z))))));
}
} } }
#endif
