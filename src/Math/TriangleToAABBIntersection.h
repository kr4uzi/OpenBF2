#line 1 "Math/TriangleToAABBIntersection.h"
 
#ifndef MATH_TRIANGLETOAABBINTERSECTION_H
#define MATH_TRIANGLETOAABBINTERSECTION_H

#include "Vec3.h"

namespace dice { namespace hfe {

 
bool triangleToAABBIntersection(float* center, float* halfSize, float (*triangle)[3]);

 
bool triangleToAABBIntersection(const Vec3& boxMin, const Vec3& boxMax,
                                const Vec3& v0, const Vec3& v1, const Vec3& v2);

} }

#endif
