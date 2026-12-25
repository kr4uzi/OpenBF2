/* RECON: partial */ #line 1 "IO/VectorCodecArithmetic.h"
 
#pragma once
#include "../Math/Vec3.h"
#include "../Platform/X87Compat.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace io { namespace vector_codec_arithmetic {

struct Values { float inverse;Vec3 delta;float length; };

 
inline Values values(const Vec3& value,const Vec3& reference,float scale)
/* RECON: unverified */ {
    Values result;
    result.inverse=((float)((((1))/((scale)))));  
    const float x=(((value.x))-((reference.x))),y=(((value.y))-((reference.y)));
    const float z=(((value.z))-((reference.z)));
    result.delta.x=((float)(x));const float xx=((x)*(x));
    result.delta.y=((float)(y));const float yy=((y)*(y));
    result.delta.z=((float)(z));const float zz=((z)*(z));
    result.length=sqrtf(((((yy)+(xx)))+(zz)));  
    return result;
}

 
inline int32_t component(float delta,float inverse)
/* RECON: unverified */ {
    return ((int)((((float)((((delta))*((inverse))))))));  
}
}}}}
#endif
