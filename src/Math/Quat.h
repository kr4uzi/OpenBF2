/* RECON: partial */ #line 1 "Math/Quat.h"
 

 

#ifndef MATH_QUAT_H                  
#define MATH_QUAT_H

#include <cmath>
#include <cstring>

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

    void normalize(float epsilon)
    /* RECON: unverified */ {
        const float len = std::sqrt(w * w + x * x + y * y + z * z);
        if (len < epsilon)
        {
            w = 1.0f;
            x = 0.0f;
            y = 0.0f;
            z = 0.0f;
        }
        else
        {
            w /= len;
            x /= len;
            y /= len;
            z /= len;
        }
    }

    bool operator!=(const Quat& other) const
    /* RECON: unverified */ {
        return std::memcmp(this, &other, 0x10) != 0;
    }
};

}  
}  

#endif
