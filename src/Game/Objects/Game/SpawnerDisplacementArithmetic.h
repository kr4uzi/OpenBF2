/* RECON: partial */ #line 1 "Game/Objects/Game/SpawnerDisplacementArithmetic.h"
 
#pragma once
#include "../../../Physics/ResponseArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace spawner_displacement_arithmetic {
using namespace response_arithmetic;
struct Displacement {Vec3 delta;float distance;};
 
 
inline Displacement displacement(const Vec3& origin,const Vec3& position)
/* RECON: unverified */ {
    const Vector from=load(origin);stored(from);
    const Vector to=load(position);stored(to);
    const float x=((to.x)-(from.x)),y=((to.y)-(from.y)),z=((to.z)-(from.z));
    const Vec3 saved(((float)(x)),((float)(y)),((float)(z)));
    const float sum=((((z)*(z)))+(((((y)*(y)))+(((x)*(x))))));
    float distance=((float)(sqrtf(sum)));
    if((((distance))!=((distance))))distance=std::sqrt(((float)(sum)));  
    { Displacement ret_={saved,distance}; return ret_; }
}
 
 
inline Vec3 normalized(Vec3 value,float square)
/* RECON: unverified */ {
    const float epsilon=(FLT_EPSILON);
    if(((epsilon)>(fabsf((((float)(((square)-((1))))))))))return value;
    if(((epsilon)>(fabsf(square))))return Vec3(0,0,0);
    return stored(times(load(value),(((1))/(sqrtf(square)))));  
}
 
inline Vec3 horizontal(Vec3 value)
/* RECON: unverified */ {
    value.y=0;const float x=(value.x),z=(value.z);
    return normalized(value,((((z)*(z)))+(((((x)*(x)))+((0))))));
}
 
inline Vec3 pushed(const Vec3& position,const Vec3& direction,float inner,float distance)
/* RECON: unverified */ {
    const float scale=(((inner))-((distance)));
    const Vector product={((scale)*((direction.x))),(((direction.y))*(scale)),(((direction.z))*(scale))};stored(product);
    return stored(plus(product,load(position)));
}
 
inline Vec3 flatDifference(const Vec3& position,const Vec3& origin)
/* RECON: unverified */ {return Vec3(((float)((((position.x))-((origin.x))))),0,((float)((((position.z))-((origin.z))))));}
struct Step {Vec3 direction;float budget;};
 
 
inline Step step(const Vec3& direction,float radius)
/* RECON: unverified */ {
    const float x=(direction.x),y=(direction.y),z=(direction.z);
    const float limit=((float)((((radius))+((.5f)))));
    const float distance=sqrtf(((((((x)*(x)))+(((y)*(y)))))+(((z)*(z)))));  
    const float budget=((float)((((limit))-(distance))));
    { Step ret_={normalized(direction,((((z)*(z)))+(((((y)*(y)))+(((x)*(x))))))),budget}; return ret_; }
}
 
 
inline Vec3 stepPosition(const Vec3& direction,const Vec3& start,float budget,int tries,int attempt)
/* RECON: unverified */ {
    const float scale=(((((budget))/((static_cast<float>(tries)))))*((static_cast<float>(attempt))));
    const Vector product={(((direction.x))*(scale)),(((direction.y))*(scale)),((scale)*((direction.z)))};stored(product);
    const float x=((product.x)+((start.x))),y=((product.y)+((start.y))),z=((product.z)+((start.z)));
    const float sy=((float)(y)),sx=((float)(x)),sz=((float)(z));return Vec3(sx,sy,sz);
}
 
 
inline bool unmoved(const Vec3& start,const Vec3& now)
/* RECON: unverified */ {
    const float x=(now.x),y=(now.y),z=(now.z),epsilon=(FLT_EPSILON);
    const float dx=fabsf((((float)((((start.x))-(x))))));
    if(((dx)!=(dx))||((dx)>(epsilon)))return false;
    const float dy=fabsf((((start.y))-(y)));
    if(((dy)!=(dy))||((dy)>(epsilon)))return false;
    const float dz=fabsf((((start.z))-(z)));
    return !((dz)!=(dz))&&!((dz)>(epsilon));
}
}}}}
#endif
