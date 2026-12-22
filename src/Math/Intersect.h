#line 1 "Math/Intersect.h"
 

#ifndef MATH_INTERSECT_H      
#define MATH_INTERSECT_H

#include "Vec3.h"

namespace dice {
namespace hfe {

struct Plane3;
struct Ray3;
class Frustum;
struct LocalBoundingBox;

 
 
bool findIntersection(const Plane3& plane, const Ray3& ray, Vec3& position);
 
bool intersect(const Frustum& frustum, const LocalBoundingBox& box);

 
 
bool sphereIntersectsAABB(const Vec3& centre, float radius, const Vec3& boxMin, const Vec3& boxMax);

 
 
 
bool rayIntersectsAABB(const Vec3& origin, const Vec3& dir, const Vec3& boxMin, const Vec3& boxMax,
                       float& tMin, float& tMax);

 
 
bool rayRadiusIntersectsAABB(const Vec3& origin, const Vec3& dir, float radius,
                             const Vec3& boxMin, const Vec3& boxMax, float& tMin, float& tMax);

}  
}  

#endif  
