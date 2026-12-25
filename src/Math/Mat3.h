#line 1 "Math/Mat3.h"
 
#ifndef MATH_MAT3_H
#define MATH_MAT3_H

namespace dice {
namespace hfe {

struct Mat3
{
    float m[9];

     
     
    Mat3& setInverse(const Mat3& source);
     
     
    Mat3& mult(const Mat3& lhs, const Mat3& rhs);
     
    Mat3& fullMult(const Mat3& lhs, const Mat3& rhs);
     
    Mat3& rotMult(const Mat3& lhs, const Mat3& rhs);
    Mat3 operator*(const Mat3& rhs) const;
};



}  
}  

#endif  
