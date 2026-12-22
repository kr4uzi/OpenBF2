/* RECON: partial */ #line 1 "Game/Objects/Game/WindowEffectArithmetic.h"
 
#pragma once
#include "../../../Physics/ResponseArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace window_effect_arithmetic {
using namespace response_arithmetic;
 
 
inline Vec3 normal(const Vec3& a,const Vec3& b,const Vec3& c)
/* RECON: unverified */ {
    const Vector ab=minus(load(b),load(a));stored(ab);
    const Vector ac=minus(load(c),load(a));stored(ac);
    const float x=((((ab.y)*(ac.z)))-(((ab.z)*(ac.y))));
    const float y=((((ab.z)*(ac.x)))-(((ac.z)*(ab.x))));
    const float z=((((ab.x)*(ac.y)))-(((ab.y)*(ac.x))));
    Vec3 value(((float)(x)),((float)(y)),((float)(z)));
    const float square=((((z)*(z)))+(((((y)*(y)))+(((x)*(x))))));
    if((((FLT_EPSILON))>(fabsf((((float)(((square)-((1))))))))))return value;
    if((((FLT_EPSILON))>(fabsf(square))))return Vec3(0,0,0);
    return stored(times(load(value),(((1))/(sqrtf(square)))));  
}
 
inline Vec3 centre(const Mat4& m,const Vec3& c)
/* RECON: unverified */ {
    const float x=(((((((((m.m[4]))*((c.y))))+((((m.m[0]))*((c.x))))))+((((m.m[8]))*((c.z))))))+((m.m[12])));
    const float y=(((((((m.m[9]))*((c.z))))+((((((m.m[5]))*((c.y))))+((((m.m[1]))*((c.x))))))))+((m.m[13])));
    const float z=(((((((c.z))*((m.m[10]))))+((((((c.y))*((m.m[6]))))+((((c.x))*((m.m[2]))))))))+((m.m[14])));
    return Vec3(((float)(x)),((float)(y)),((float)(z)));
}
 
inline Mat4 effectCopy(const Mat4& source)
/* RECON: unverified */ {
    Mat4 result=source;result.m[6]=((float)((source.m[6])));result.m[10]=((float)((source.m[10])));
    result.m[14]=((float)((source.m[14])));return result;
}
 
inline int effectIndex(float width,float height,const Vec3& sizes)
/* RECON: unverified */ {
    int horizontal=0,vertical=0;
    const float limits[]={sizes.x,sizes.y,sizes.z};
    for(int i=2;i>=0;--i)if((((width))>((limits[i])))){horizontal=i;break;}
    for(int i=2;i>=0;--i)if(((height)>((limits[i])))){vertical=i;break;}
    return horizontal*3+vertical;
}
}}}}
#endif
