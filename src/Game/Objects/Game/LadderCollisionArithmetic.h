/* RECON: partial */ #line 1 "Game/Objects/Game/LadderCollisionArithmetic.h"
 
#pragma once
#include "../../../Physics/ResponseArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace ladder_collision_arithmetic {
using namespace response_arithmetic;
 
inline float snapLower(float bottom,float marginal)/* RECON: unverified */ {return ((float)((((bottom))+((marginal)))));}
inline float snapDropped(float y)/* RECON: unverified */ {return ((float)((((y))-((1)))));}
 
 
inline float snapHeight(float lower,float dropped,float top)
/* RECON: unverified */ {
    const float savedTop=((float)((top)));
    const float upper=(((dropped))>((savedTop)))?savedTop:dropped;
    return (((upper))>((lower)))?upper:lower;
}
 
inline Vec3 down(float magnitude)/* RECON: unverified */ {return Vec3(0,((float)((((-1))*((magnitude))))),0);}
 
inline Vec3 away(const Vec3& forward,float offset)
/* RECON: unverified */ {
    Vec3 value(-forward.x,((float)(-(forward.y))),((float)(-(forward.z))));
    const float length=squaredXYZ(load(value));
    if(!((fabsf((((float)(((length)-((1))))))))<((FLT_EPSILON)))){
        if(((fabsf(length))<((FLT_EPSILON))))value=Vec3(0,0,0);
        else value=stored(times(load(value),(((1))/(root(length)))));  
    }
    return stored(times(load(value),(offset)));
}
 
inline void upRay(const Vec3& start,const Vec3& away,float up,bool container,Vec3& from,Vec3& direction)
/* RECON: unverified */ {
    const Vector base=plus(load(start),load(away));from=stored(base);
    if(container)from=Vec3(((float)(((base.x)+((0))))),((float)(((base.y)+((up))))),((float)(((base.z)+((0))))));
    const Vector target={((base.x)+((0))),((base.y)+((((.2f))+((up))))),(((0))+(base.z))};
    stored(base);stored(target);direction=stored(minus(target,load(from)));
}
 
inline Vec3 secondStart(const Vec3& start,float up)
/* RECON: unverified */ {
    const Vector offset={0,up,0};
    return stored(plus(offset,load(start)));
}
 
inline float fallbackFactor(float distance,float span,float minimum)
/* RECON: unverified */ {
    const float quotient=(((distance))/((span)));((float)(quotient));
    const float candidate=(((1))-(quotient));
    return ((float)(((candidate)>((minimum)))?candidate:minimum));
}
 
inline Vec3 fallbackDirection(const Mat4& transform,const Vec3& away,float factor,float offset)
/* RECON: unverified */ {
    const float scale=(((factor))*((offset)));
    const Vector forward={(((transform.m[8]))*(scale)),(((transform.m[9]))*(scale)),((scale)*((transform.m[10])))};
    stored(forward);return stored(minus(forward,load(away)));
}
 
inline Mat4 exitTransform(const Mat4& source)
/* RECON: unverified */ {Mat4 result=source;for(unsigned i=0;i<16;i+=4)result.m[i]=((float)((result.m[i])));return result;}
 
inline bool refusesFacing(float facing,bool front)
/* RECON: unverified */ {return ((((.5f))>(facing))&&front)||(((facing)>((-.5f)))&&!front);}
}}}}
#endif
