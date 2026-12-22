/* RECON: partial */ #line 1 "Game/Objects/Game/ArtilleryArithmetic.h"
 
 
#pragma once
#include "../../../Platform/X87Compat.h"
#include "../../../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace artillery_arithmetic {

 
 
 
 
 
inline float parabolicTime(float gravity, float velocity, float height, float sine)
/* RECON: unverified */ {
    const float heightTerm = (((((height))*((-2.0f))))/((gravity)));
    const float flightTerm = ((((sine)*((((velocity))+((velocity))))))/((gravity)));
    const float storedFlight = ((float)(flightTerm));
    const float negativeHalf = ((float)((((-storedFlight))*((0.5f)))));
    const float half = ((flightTerm)*((0.5f)));
    return ((float)(((sqrtf(((((half)*(half)))-(heightTerm))))+((negativeHalf)))));
}
inline float parabolicDistance(float gravity, float velocity, float height, float sine, float cosine)
/* RECON: unverified */ {
    return ((((cosine)*((velocity))))*((parabolicTime(gravity, velocity, height, sine))));
}
 
inline float heightDifference(float to, float from)
/* RECON: unverified */ {
    return ((float)(fabsf((((to))-((from))))));
}
 
 
inline float horizontalDistance(const Vec3& from, const Vec3& to)
/* RECON: unverified */ {
    const float x = (((to.x))-((from.x)));
    const float z = (((to.z))-((from.z)));
    return ((float)(sqrtf(((((z)*(z)))+(((x)*(x)))))));
}

 
inline float horizontalLength(float x, float z)
/* RECON: unverified */ {
    return ((float)(sqrtf((((((x))*((x))))+((((z))*((z))))))));
}

 
 
 
inline void normalize(Vec3& value, float squared)
/* RECON: unverified */ {
    const float epsilon = (1.192092896e-07f);
    if (((epsilon)>(fabsf((((float)(((squared)-((1))))))))))
        return;
    if (!((epsilon)>(fabsf(squared))))
    {
        const float inverse = (((1))/(sqrtf(squared)));
        value.x = ((float)((((value.x))*(inverse))));
        value.y = ((float)((((value.y))*(inverse))));
        value.z = ((float)(((inverse)*((value.z)))));
    }
    else
        value.x = value.y = value.z = 0.0f;
}

 
 
inline Vec3 direction(const Vec3& from, const Vec3& to)
/* RECON: unverified */ {
    const float x = (((to.x))-((from.x)));
    const float y = (((to.y))-((from.y)));
    const float z = (((to.z))-((from.z)));
    Vec3 result(((float)(x)), ((float)(y)), ((float)(z)));
    normalize(result, ((((((y)*(y)))+(((x)*(x)))))+(((z)*(z)))));
    return result;
}

 
 
inline float launchArgument(float velocity, float gravity, float distance, float height)
/* RECON: unverified */ {
    const float squared = (((velocity))*((velocity)));
    const float factor = ((((squared)+(squared)))/((((gravity))*((distance)))));
    const float half = (((0.5f))*(factor));
    float negativeHalf = (((0.5f))*(-factor));
    const float inner = ((((((squared)*((((height))*((-2.0f))))))/((((((distance))*((distance))))*((gravity))))))+((1)));
    const float discriminant = ((((half)*(half)))-(inner));
    float root = sqrtf(discriminant);
    if (((root)!=(root)))
    {
        negativeHalf = (((float)(negativeHalf)));
        root = (::sqrtf(((float)(discriminant))));
    }
    return ((float)(((negativeHalf)+(root))));
}

 
inline Vec3 horizontalDirection(const Vec3& direction, float transformY)
/* RECON: unverified */ {
    const float x = (direction.x), y = (direction.y), z = (direction.z);
    const float scale = sqrtf(((((((((y)*(y)))-((((transformY))*((transformY))))))/(((((x)*(x)))+(((z)*(z)))))))+((1))));
    return Vec3(((float)(((x)*(scale)))), transformY, ((float)(((z)*(scale)))));
}

 
inline void normalizeVertical(Vec3& value)
/* RECON: unverified */ {
    const float x = (value.x), y = (value.y), z = (value.z);
    normalize(value, ((((((y)*(y)))+(((x)*(x)))))+(((z)*(z)))));
}

 
 
inline float yawArgument(const Vec3& direction)
/* RECON: unverified */ {
    const float x = (direction.x), z = (direction.z);
    const float zeroProduct = ((float)((((0))*(x))));
    const float numerator = ((float)((((zeroProduct))+(z))));
    float cosine = (((numerator))/(sqrtf(((((x)*(x)))+(((z)*(z)))))));
    if ((((-1))>(cosine)))
        cosine = (-1);
    else if (((cosine)>((1))))
        cosine = (1);
    return ((float)(cosine));
}
} } } }
#endif
