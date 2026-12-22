#line 1 "Math/Quat.h"
 

 

#ifndef MATH_QUAT_H                  
#define MATH_QUAT_H

namespace dice {
namespace hfe {

struct Mat4;

 
struct Quat
{
      float x;
      float y;
      float z;
      float w;     


     

    void fromMat(const Mat4& m);


     

    void toMat(Mat4& out) const;


     

    void slerp(const Quat& a, const Quat& b, float t);

     
    void lerp(const Quat& a, const Quat& b, float t);
};

}  
}  

#endif
