/* RECON: partial */ #line 1 "Game/Objects/SpawnRotationArithmetic.h"
 
#pragma once
#include "../../Math/Vec3.h"
#include "../../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace spawn_rotation_arithmetic {

 
 
 
inline Vec3 direction(const Vec3& position, const Vec3& offset, const Vec3& last, bool& near)
/* RECON: unverified */ {
    const float x = (((((offset.x))+((position.x))))-((last.x)));
    const float y = (((((offset.y))+((position.y))))-((last.y)));
    const float z = (((((offset.z))+((position.z))))-((last.z)));
    Vec3 result(((float)(x)), ((float)(y)), ((float)(z)));
    near = (((1))>(sqrtf(((((((y)*(y)))+(((x)*(x)))))+(((z)*(z)))))));
    if (near)
        return result;
    const float rx = (result.x), ry = (result.y), rz = (result.z);
    const float squared = ((((((ry)*(ry)))+(((rx)*(rx)))))+(((rz)*(rz))));
    const float epsilon = (1.192092896e-07f);
    if (!((epsilon)>(fabsf((((float)(((squared)-((1))))))))))
    {
        if (!((epsilon)>(fabsf(squared))))
        {
            const float inverse = (((1))/(sqrtf(squared)));
            result.x = ((float)(((rx)*(inverse))));
            result.y = ((float)(((ry)*(inverse))));
            result.z = ((float)(((inverse)*(rz))));
        }
        else
            result.x = result.y = result.z = 0.0f;
    }
    return result;
}
} } }
#endif
