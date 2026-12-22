/* RECON: partial */ #line 1 "Game/Objects/Game/LibrarySiteArithmetic.h"
 
#pragma once
#include "TraversalArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world {

inline float wide(float x)
/* RECON: unverified */ { return x; }
inline float add(float a,float b)
/* RECON: unverified */ { return a+b; }

namespace library_site_arithmetic {

 
inline bool quietLessEqual(float a,float b)
/* RECON: unverified */ { return !((a)!=(a))&&!((b)!=(b))&&a<=b; }
inline bool quietGreaterEqual(float a,float b)
/* RECON: unverified */ { return !((a)!=(a))&&!((b)!=(b))&&a>=b; }
inline float clamp(float x,float low,float high)
/* RECON: unverified */ { return ((low)>(x))?low:(((x)>(high))?high:x); }
 
inline Vec3 ropeHorizontal(Vec3 v)
/* RECON: unverified */ {
    v.y=0;
    const float x=(v.x),y=(v.y),z=(v.z);
    const float sq=((((((x)*(x)))+(((y)*(y)))))+(((z)*(z))));
    const float epsilon=(0.00000011920929f);
    if(((epsilon)>(fabsf((((float)(((sq)-((1))))))))))return v;
    if(((epsilon)>(fabsf(sq))))return Vec3(0,0,0);
    const float inverse=(((1))/(traversal_arithmetic::root(sq)));
    return Vec3(((float)(((x)*(inverse)))),((float)(((y)*(inverse)))),((float)(((inverse)*(z)))));
}
 
inline float ropeYaw(const Vec3& v)
/* RECON: unverified */ {
    const float argument=((float)(clamp((v.x),(-1),(1))));
    float angle=((asinf(argument))*((57.295776f)));  
    return (((0))>((v.z)))?(((180))-(angle)):angle;
}
inline float entryScore(float yaw,float facing,float distance)
/* RECON: unverified */ {
    if((((0))>(yaw)))yaw=((yaw)+((360)));
    return ((((fabsf(((yaw)-((facing)))))/((100))))+((distance)));
}
struct EntryDistance { Vec3 delta;float distance;float storedSquare; };
 
inline EntryDistance entryDistance(const Vec3& midpoint,const Vec3& position)
/* RECON: unverified */ {
    const float x=(((midpoint.x))-((position.x)));
    const float y=(((midpoint.y))-((position.y)));
    const float z=(((midpoint.z))-((position.z)));
    const Vec3 delta(((float)(x)),((float)(y)),((float)(z)));
    const float live=((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
    const float dx=(delta.x),dy=(delta.y),dz=(delta.z);
    float distance=((float)(sqrtf(live)));  
    if((((distance))!=((distance))))distance=std::sqrt(((float)(live)));  
    { EntryDistance ret_={delta,distance,((((((dx)*(dx)))+(((dy)*(dy)))))+(((dz)*(dz))))}; return ret_; }
}
 
inline float uavArgument(float speed,float radius)
/* RECON: unverified */ { return ((float)(clamp((((speed))/((((radius))*((30))))),(-1),(1)))); }
inline float uavRadius(float radius,float& saved)
/* RECON: unverified */ { const float value=(((5))+((radius)));saved=((float)(value));return value; }
 
inline float uavHeight(float maximum,float candidate)
/* RECON: unverified */ { return ((float)(((candidate)>((maximum)))?candidate:wide(maximum))); }
 
inline Vec3 uavSample(const Vec3& p,float radius,float square,float resolution,float index,float xs,float zs)
/* RECON: unverified */ {
    const float i=(index);
    const float x=((((traversal_arithmetic::root((((square))+(i))))*((xs))))+((p.x)));
    const float z=((((((((i)/((resolution))))*((radius))))*((zs))))+((p.z)));
    return Vec3(((float)(x)),p.y,((float)(z)));
}
} } } }
#endif
