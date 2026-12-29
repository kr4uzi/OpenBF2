/* RECON: partial 33:3799 */ #line 1 "Math/Intersect.cpp"
 

#include "Intersect.h"
#include "Frustum.h"
#include "Ray3.h"
#include "../Physics/ResponseArithmetic.h"

#include <cfloat>
#include <cmath>
 
#include <iostream>

namespace dice {
namespace hfe {

namespace {

inline float dotProduct(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 directionStep(const Vec3& direction, float amount)
/* RECON: unverified */ {
    Vec3 result( direction.x * amount, direction.y * amount, direction.z * amount );
    return result;
}

inline void assignVec3(Vec3& destination, const Vec3& source)
/* RECON: unverified */ {
    destination.x = source.x;
    destination.y = source.y;
    destination.z = source.z;
}

}  

 
 
 
bool findIntersection(const Plane3& plane, const Ray3& ray, Vec3& position)
/* RECON: different 33:17510 */ {
    const float denominator = dotProduct(plane.normal, ray.direction);
    if (std::fabs(denominator) < FLT_EPSILON)
        return false;
    const float amount = -(dotProduct(plane.normal, ray.origin) + plane.d) / denominator;
    assignVec3(position, vec3Sum(ray.origin, directionStep(ray.direction, amount)));
    return true;
}

 
bool intersect(const Frustum& frustum, const LocalBoundingBox& box)
{
    for (unsigned int i = 0; i < 6; ++i)
    {
        Vec3 point;
        switch (frustum.m_planeOutcodes[i])
        {
        case 0:
            point.x = box.m_min.x;
            point.y = box.m_min.y;
            point.z = box.m_min.z;
            break;
        case 1:
            point.x = box.m_max.x;
            point.y = box.m_min.y;
            point.z = box.m_min.z;
            break;
        case 2:
            point.x = box.m_min.x;
            point.y = box.m_max.y;
            point.z = box.m_min.z;
            break;
        case 3:
            point.x = box.m_max.x;
            point.y = box.m_max.y;
            point.z = box.m_min.z;
            break;
        case 4:
            point.x = box.m_min.x;
            point.y = box.m_min.y;
            point.z = box.m_max.z;
            break;
        case 5:
            point.x = box.m_max.x;
            point.y = box.m_min.y;
            point.z = box.m_max.z;
            break;
        case 6:
            point.x = box.m_min.x;
            point.y = box.m_max.y;
            point.z = box.m_max.z;
            break;
        case 7:
            point.x = box.m_max.x;
            point.y = box.m_max.y;
            point.z = box.m_max.z;
            break;
        default:
            point.x = 0.0f;
            point.y = 0.0f;
            point.z = 0.0f;
            break;
        }
        const Plane3& plane = frustum.m_planes[i];
        if (dotProduct(plane.normal, point) + plane.d > 0.0f)
            return false;
    }
    return true;
}

 
bool sphereIntersectsAABB(const Vec3& centre, float radius, const Vec3& boxMin, const Vec3& boxMax)
/* RECON: different 33:37181 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    float distance=(0);
    for (int i=0;i<3;++i) {
        const float c=((&centre.x)[i]),lo=((&boxMin.x)[i]),hi=((&boxMax.x)[i]);
        if (((lo)>(c)) || ((c)>(hi))) {
            const float delta=((c)-(((lo)>(c)) ? lo : hi));
            distance=((distance)+(((delta)*(delta))));
        }
    }
    return (((((radius))*((radius))))>=(distance));
#else
    const float* c  = &centre.x;
    const float* lo = &boxMin.x;
    const float* hi = &boxMax.x;
    float d = 0.0f;
    for (int i = 0; i < 3; ++i)
    {
        if (lo[i] > c[i])
            d += (c[i] - lo[i]) * (c[i] - lo[i]);
        else if (c[i] > hi[i])
            d += (c[i] - hi[i]) * (c[i] - hi[i]);
    }
    return radius * radius >= d;
#endif
}

namespace {

 
inline bool slabTest(const Vec3& origin, const Vec3& dir, const float* lo, const float* hi,
                     float& tMin, float& tMax)
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    float inverse[3];
    for (int i=0;i<3;++i) inverse[i]=((float)((((1))/(((&dir.x)[i])))));
    float nearValue=(0),farValue=(0);
    for (int i=0;i<3;++i) {
        const float inv=(inverse[i]);
        const bool negative=!((inv)>=((0)));
        const float o=((&origin.x)[i]);
        const float nearAxis=(((((negative ? hi[i] : lo[i]))-(o)))*(inv));
        const float farAxis=(((((negative ? lo[i] : hi[i]))-(o)))*(inv));
        if (i==0) { nearValue=nearAxis; farValue=farAxis; }
        else {
            if (((nearValue)>(farAxis)) || ((nearAxis)>(farValue))) return false;
            if (((nearAxis)>(nearValue))) nearValue=nearAxis;
            if (((farValue)>(farAxis))) farValue=farAxis;
        }
    }
    const bool withinEnd=(((1))>=(nearValue));
    tMin=((float)(nearValue));
    tMax=((float)(farValue));
    return withinEnd && ((farValue)>=((0)));
#else
    const float* o = &origin.x;
    const float* d = &dir.x;
    float inv[3];
    for (int i = 0; i < 3; ++i)
        inv[i] = 1.0f / d[i];                        

     
    float t0, t1;
    if (inv[0] < 0.0f) { t0 = (hi[0] - o[0]) * inv[0]; t1 = (lo[0] - o[0]) * inv[0]; }
    else               { t0 = (lo[0] - o[0]) * inv[0]; t1 = (hi[0] - o[0]) * inv[0]; }
     
    float ty0, ty1;
    if (inv[1] < 0.0f) { ty0 = (hi[1] - o[1]) * inv[1]; ty1 = (lo[1] - o[1]) * inv[1]; }
    else               { ty0 = (lo[1] - o[1]) * inv[1]; ty1 = (hi[1] - o[1]) * inv[1]; }
    if (t0 > ty1) return false;
    if (ty0 > t1) return false;
    if (!(ty0 <= t0)) t0 = ty0;                      
    if (t1 > ty1)     t1 = ty1;                      
     
    float tz0, tz1;
    if (inv[2] < 0.0f) { tz0 = (hi[2] - o[2]) * inv[2]; tz1 = (lo[2] - o[2]) * inv[2]; }
    else               { tz0 = (lo[2] - o[2]) * inv[2]; tz1 = (hi[2] - o[2]) * inv[2]; }
    if (t0 > tz1) return false;
    if (tz0 > t1) return false;
    if (!(tz0 <= t0)) t0 = tz0;
    if (t1 > tz1)     t1 = tz1;

    tMin = t0;                                       
    tMax = t1;
    if (t0 <= 1.0f)
        return t1 >= 0.0f;
    return false;
#endif
}

}  

 
 
 
bool rayIntersectsAABB(const Vec3& origin, const Vec3& dir, const Vec3& boxMin, const Vec3& boxMax,
                       float& tMin, float& tMax)
/* RECON: different 33:30460 */ {
    return slabTest(origin, dir, &boxMin.x, &boxMax.x, tMin, tMax);
}

 
 
bool rayRadiusIntersectsAABB(const Vec3& origin, const Vec3& dir, float radius,
                             const Vec3& boxMin, const Vec3& boxMax, float& tMin, float& tMax)
/* RECON: different 33:49952 */ {
#if DEDICATED && !defined(_MSC_VER)
    
    float lo[3],hi[3];
     
    for (int i=0;i<3;++i) lo[i]=((float)(((((&boxMin.x)[i]))-((radius)))));
    for (int i=0;i<3;++i) hi[i]=((float)(((((&boxMax.x)[i]))+((radius)))));
#else
    float lo[3] = { boxMin.x - radius, boxMin.y - radius, boxMin.z - radius };
    float hi[3] = { boxMax.x + radius, boxMax.y + radius, boxMax.z + radius };
#endif
    return slabTest(origin, dir, lo, hi, tMin, tMax);
}

}  
}  
