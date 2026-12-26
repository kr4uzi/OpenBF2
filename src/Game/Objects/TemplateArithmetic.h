/* RECON: partial */ #line 1 "Game/Objects/TemplateArithmetic.h"
 
#pragma once
#include "../../Platform/X87Compat.h"
#include "../../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace template_arithmetic {

 
 
inline float expandedPoint(float point,float radius)
/* RECON: unverified */ {
    const float p=(point),r=(radius);
    return ((float)((((0))>(p)) ? ((((p)-(r)))-(r)) : ((((r)+(r)))+(p))));
}
 
 
inline bool differs(float x,float y,float z,float reference)
/* RECON: unverified */ {
    const float r=(reference),epsilon=(0.00000011920929f);
    return !(((epsilon)>=(fabsf((((float)((((x))-(r)))))))) &&
             ((epsilon)>=(fabsf((((y))-(r))))) &&
             ((epsilon)>=(fabsf((((z))-(r))))));
}
 
inline bool differs(const Vec3& value,const Vec3& reference)
/* RECON: unverified */ {
    const float epsilon=0.00000011920929f;
    return !(epsilon>=fabsf((float)(value.x-reference.x)) &&
             epsilon>=fabsf(value.y-reference.y) &&
             epsilon>=fabsf(value.z-reference.z));
}
 
inline bool nonzeroOffset(float x,float y,float z)
/* RECON: unverified */ { return (((((((x))*((x))))+((((y))*((y))))))+((((z))*((z)))))!=(0); }
} } } }
#endif
