/* RECON: partial */ #line 1 "Game/GameLogic/CollisionFrameArithmetic.h"
 
#pragma once
#include "../../Math/Mat4.h"
#include "../../Platform/X87Compat.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace collision_frame_arithmetic {


inline Vec3 upAxis(float x, float y, float z)
/* RECON: unverified */ {
    Vec3 value(((float)(x)),((float)(y)),((float)(z)));
    const float squared=((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
     
    if ((((((float)(fabsf(((squared)-((1))))))))<((0x1p-23f)))) return value;
    if ((((((float)(fabsf(squared)))))<((0x1p-23f)))) return Vec3(0,0,0);
    const float inverse=(((1))/(sqrtf(squared)));  
    value.x=((float)((((value.x))*(inverse))));
    value.y=((float)((((value.y))*(inverse))));
    value.z=((float)(((inverse)*((value.z)))));
    return value;
}

inline Vec3 crossAxis(float x, float y, float z)
/* RECON: unverified */ {
    Vec3 value(((float)(x)),((float)(y)),((float)(z)));
    const float squared=((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
     
    if (((fabsf((((float)(((squared)-((1))))))))<((0x1p-23f)))) return value;
    if (((fabsf(squared))<((0x1p-23f)))) return Vec3(0,0,0);
    const float inverse=(((1))/(sqrtf(squared)));  
    value.x=((float)((((value.x))*(inverse))));
    value.y=((float)((((value.y))*(inverse))));
    value.z=((float)(((inverse)*((value.z)))));
    return value;
}

 
inline void build(Mat4& output,const Vec3& up,const Vec3& normal)
/* RECON: unverified */ {
    const float ux=(up.x),uy=(up.y),uz=(up.z);
    const float nx=(normal.x),ny=(normal.y),nz=(normal.z);
    const float dot=((((((uy)*(ny)))+(((ux)*(nx)))))+(((uz)*(nz))));
    if (((fabsf(dot))>((0.99989998f)))) return;
    const Vec3 y=upAxis(ux,uy,uz);
    const Vec3 x=crossAxis(((((ny)*(uz)))-(((nz)*(uy)))),
                           ((((nz)*(ux)))-(((nx)*(uz)))),
                           ((((nx)*(uy)))-(((ny)*(ux)))));
    const float zx=(((((x.y))*(uz)))-((((x.z))*(uy))));
    const float zy=(((((x.z))*(ux)))-((((x.x))*(uz))));
    const float zz=(((((x.x))*(uy)))-((((x.y))*(ux))));
    output.m[4]=y.x;output.m[5]=y.y;output.m[6]=y.z;
    output.m[0]=x.x;output.m[1]=x.y;output.m[2]=x.z;
    output.m[8]=((float)(zx));output.m[9]=((float)(zy));output.m[10]=((float)(zz));
}
}}}}
#endif
