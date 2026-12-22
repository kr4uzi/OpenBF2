/* RECON: partial */ #line 1 "Game/Objects/Base/DeathCameraArithmetic.h"
 
#pragma once
#include "../../../Platform/X87Compat.h"
#include "../../../Math/Vec3.h"
#include <cfloat>
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace death_camera_arithmetic {

 
inline bool first(const Vec3& value)
/* RECON: unverified */ {
    const float x=(value.x),y=(value.y),z=(value.z);
    const float sum=((((((x)*(x)))+(((y)*(y)))))+(((z)*(z))));
    return !((sum)!=(sum))&&sum<=(0);
}
 
inline Vec3 normalized(Vec3 saved,float square)
/* RECON: unverified */ {
    const float epsilon=(FLT_EPSILON);
    const float difference=fabsf((((float)(((square)-((1)))))));
    if(((epsilon)>(difference)))return saved;
    if(((epsilon)>(fabsf(square))))return Vec3(0,0,0);
    const float inverse=(((1))/(sqrtf(square)));  
    return Vec3(((float)((((saved.x))*(inverse)))),((float)((((saved.y))*(inverse)))),
            ((float)(((inverse)*((saved.z))))));
}
 
inline Vec3 wanted(const Vec3& direction)
/* RECON: unverified */ {
    const float nx=-(direction.x),ny=-(direction.y),nz=-(direction.z);
    ((float)(nx));((float)(ny));((float)(nz));
    const float zero=(((0))*((.3f)));
    const float x=((nx)+(zero)),y=((ny)+((.3f))),z=((nz)+(zero));
    const Vec3 saved(((float)(x)),((float)(y)),((float)(z)));
    return normalized(saved,((((z)*(z)))+(((((y)*(y)))+(((x)*(x)))))));
}
 
inline Vec3 blended(const Vec3& value)
/* RECON: unverified */ {
    const float x=(value.x),y=(value.y),z=(value.z);
    return normalized(value,((((((y)*(y)))+(((x)*(x)))))+(((z)*(z)))));
}
 
inline Vec3 traced(const Vec3& position,const Vec3& target)
/* RECON: unverified */ {
    const float x=(((position.x))-((target.x))),y=(((position.y))-((target.y)));
    const float z=(((position.z))-((target.z)));((float)(y));
    const Vec3 saved(((float)(x)),0,((float)(z)));
    return normalized(saved,((((z)*(z)))+(((((x)*(x)))+((((0))*((0))))))));
}
 
inline bool follows(float radius,float maximum)
/* RECON: unverified */ {return (((radius))>((((.8f))*((maximum)))));}
inline float turn(float time,float stiffness)
/* RECON: unverified */ {
    float value=(((time))*((stiffness)));
    if((((0))>(value)))return 0;
    if(((value)>((1))))value=(1);
    return ((float)(value));
}
 
inline Vec3 anchor(const Vec3& old,const Vec3& target,float time,float stiffness)
/* RECON: unverified */ {
    float factor=(((time))*((stiffness)));
    if(((factor)>((1))))factor=(1);
    const float x=(((target.x))-((old.x))),y=(((target.y))-((old.y)));
    const float z=(((target.z))-((old.z)));((float)(x));((float)(y));((float)(z));
    const float px=((x)*(factor)),py=((y)*(factor)),pz=((factor)*(z));
    ((float)(px));((float)(py));((float)(pz));
    return Vec3(((float)((((old.x))+(px)))),((float)(((py)+((old.y))))),((float)(((pz)+((old.z))))));
}
struct Eye {float radius;Vec3 position;};
 
inline Eye eye(const Vec3& anchor,const Vec3& direction,float maximum,float previous,float turn)
/* RECON: unverified */ {
    const float radius=(((((((1))-((turn))))*((previous))))+((((turn))*((maximum)))));
    const float x=(((direction.x))*(radius));const float saved=((float)(radius));
    const float y=(((direction.y))*(radius)),z=((radius)*((direction.z)));
    ((float)(x));((float)(y));((float)(z));
    Eye ret_;
    ret_.radius=saved;
    ret_.position=Vec3(((float)(((x)+((anchor.x))))),((float)(((y)+((anchor.y))))),((float)(((z)+((anchor.z))))));
    return ret_;
}
 
inline float ground(float height,float offset,float eyeY)
/* RECON: unverified */ {
    const float candidate=((height)+((offset)));
    return ((float)((((eyeY))>(candidate))?(eyeY):candidate));
}
}}}}
#endif
