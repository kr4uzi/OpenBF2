#line 1 "Math/Plane3.h"
 


#ifndef MATH_PLANE3_H      
#define MATH_PLANE3_H

#include "Vec3.h"

namespace dice {
namespace hfe {

struct Mat4;

struct Plane3
{
    Vec3  normal;                                               
    float d;                                                    

     
    static Plane3 transform(const Plane3& plane, const Mat4& m);
     
     
    void projectVector(const Vec3& v, Vec3& out);
     
     
    bool intersectLine(const Vec3& a, const Vec3& b, Vec3& out, bool& insideSegment);
};

 
Vec3 intersect(const Plane3& p1, const Plane3& p2, const Plane3& p3);

}  
}  

#endif  
