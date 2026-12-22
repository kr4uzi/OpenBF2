/* RECON: partial */ #line 1 "Game/Objects/Game/ZiplineCollisionArithmetic.h"
 
#pragma once
#include "TraversalArithmetic.h"
#include "../../../Math/Mat4.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace zipline_collision_arithmetic {

inline float squared(const Vec3& p,bool yFirst=false)
/* RECON: unverified */ {
    const float x=(((p.x))*((p.x))),y=(((p.y))*((p.y)));
    return ((yFirst ? ((y)+(x)) : ((x)+(y)))+((((p.z))*((p.z)))));
}
 
inline Vec3 normal(const Vec3& v,bool yFirst=false)
/* RECON: unverified */ {
    const float sq=squared(v,yFirst),epsilon=(0.00000011920929f);
    if (((epsilon)>(fabsf((((float)(((sq)-((1)))))))))) return v;
    if (((epsilon)>(fabsf(sq)))) return Vec3(0,0,0);
    const float inverse=(((1))/(traversal_arithmetic::root(sq)));
    return Vec3(((float)((((v.x))*(inverse)))),((float)((((v.y))*(inverse)))),((float)(((inverse)*((v.z))))));
}
 
 
inline Vec3 objectNormal(const Vec3& v)
/* RECON: unverified */ {
    const float x=(v.x),y=(v.y),z=(v.z);
    const Vec3 saved(((float)(x)),((float)(y)),((float)(z)));
    const float square=((((z)*(z)))+(((((y)*(y)))+(((x)*(x))))));
    if((((FLT_EPSILON))>(fabsf((((float)(((square)-((1))))))))))return saved;
    if((((FLT_EPSILON))>(fabsf(square))))return Vec3(0,0,0);
    const float inverse=(((1))/(sqrtf(square)));  
    return Vec3(((float)((((saved.x))*(inverse)))),((float)((((saved.y))*(inverse)))),((float)(((inverse)*((saved.z))))));
}
 
 
inline float objectDistance(const Vec3& start,const Vec3& position)
/* RECON: unverified */ {
    const float px=(position.x),py=(position.y),pz=(position.z);
    ((float)(px));((float)(py));((float)(pz));
    const float x=(((start.x))-(px)),y=(((start.y))-(py)),z=(((start.z))-(pz));
    ((float)(x));((float)(y));((float)(z));
    const float square=((((z)*(z)))+(((((y)*(y)))+(((x)*(x))))));
    const float result=((float)(sqrtf(square)));
    return isnan(result)?((float)((::sqrtf(((float)(square)))))):result;  
}
 
inline Vec3 snapshot(const Vec3& value)
/* RECON: unverified */ {return Vec3(((float)((value.x))),((float)((value.y))),((float)((value.z))));}
 
 
inline Vec3 animationDirection(const Vec3& end,const Vec3& start)
/* RECON: unverified */ {
    const float x=(((end.x))-((start.x))),y=(((end.y))-((start.y))),z=(((end.z))-((start.z)));
    const Vec3 saved(((float)(x)),((float)(y)),((float)(z)));
    (void)traversal_arithmetic::root(((((((y)*(y)))+(((x)*(x)))))+(((z)*(z)))));  
    return normal(saved,true);  
}
 
inline float animationDistance(const Vec3& end,const Vec3& position)
/* RECON: unverified */ {
    const float x=(((end.x))-((position.x))),y=(((end.y))-((position.y))),z=(((end.z))-((position.z)));
    ((float)(x));((float)(y));((float)(z));
    return traversal_arithmetic::root(((((((y)*(y)))+(((x)*(x)))))+(((z)*(z)))));  
}
 
inline Vec3 down(float height)
/* RECON: unverified */ { return Vec3(((float)((((height))*((0))))),((float)((((height))*((-1))))),((float)((((height))*((0)))))); }
 
inline Vec3 terrainEnd(const Vec3& p,const Vec3& down,const Vec3& axis)
/* RECON: unverified */ { return Vec3(((float)((((((down.x))+((p.x))))-((axis.x))))),
    ((float)((((((down.y))+((p.y))))-((axis.y))))),((float)((((((down.z))+((p.z))))-((axis.z)))))); }
 
inline void advance(Vec3& motion,const Vec3& d,float dt)
/* RECON: unverified */ {
    const float slope=fabsf((((((((0))*((d.x))))+((((0.98000002f))*((d.y))))))+((((0))*((d.z))))));
    const float x=(((d.x))*(slope)),y=((slope)*((d.y))),z=(((d.z))*(slope));
    ((float)(x));((float)(y));((float)(z));
    const float dx=((x)*((dt))),dy=((y)*((dt))),dz=((z)*((dt)));
    ((float)(dx));((float)(dy));((float)(dz));
    motion=Vec3(((float)(((dx)+((motion.x))))),((float)(((dy)+((motion.y))))),((float)(((dz)+((motion.z))))));
}
 
 
inline Mat4 animationTranslation(const Mat4& matrix,const Vec3& motion,const Vec3& current)
/* RECON: unverified */ {
    Mat4 result=matrix;result.m[7]=((float)((matrix.m[7])));result.m[11]=((float)((matrix.m[11])));
    const float x=(((motion.x))+((current.x))),y=(((motion.y))+((current.y))),z=(((motion.z))+((current.z)));
    ((float)(x));((float)(y));((float)(z));
    result.m[12]=((float)(x));result.m[13]=((float)(y));result.m[14]=((float)(z));return result;
}
 
inline void fallback(const Vec3& p,const Vec3& axis,const Vec3& down,Vec3& from,Vec3& direction)
/* RECON: unverified */ {
    float* out=&from.x; float* delta=&direction.x;
    const float* pos=&p.x; const float* n=&axis.x; const float* d=&down.x;
    for (int i=0;i<3;++i) {
        const float product=(((n[i]))*((0.1f))); ((float)(product));
        const float start=(((pos[i]))-(product)); out[i]=((float)(start));
        const float difference=((start)-((pos[i]))); ((float)(difference));
        delta[i]=((float)(((difference)+((d[i])))));
    }
}
} } } }
#endif
