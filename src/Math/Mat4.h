/* RECON: partial */ #line 1 "Math/Mat4.h"
 

#ifndef MATH_MAT4_H      
#define MATH_MAT4_H

#include <iosfwd>

#include "Vec3.h"        

namespace dice {
namespace hfe {


 
 

struct Mat4
{
    float m[16];

    const Vec3& getTranslation() const
    /* RECON: unverified */ {
        return *reinterpret_cast<const Vec3*>(&m[12]);
    }

    static const Mat4& getIdentity();
    static const Mat4& getZero();        
                                         
    static const Mat4& getTexScaleBias();
    Mat4 operator*(const Mat4& rhs) const;
#if !DEDICATED
    void operator*=(const Mat4& rhs);
    void transformPoint(Vec3& point) const;
#endif
    void transformPoint(const Vec3& point, Vec3& out) const;
    Mat4& mult(const Mat4& lhs, const Mat4& rhs);

     
    Mat4& fullMult(const Mat4& lhs, const Mat4& rhs);

    void setInverse(const Mat4& source);

     
     
    Mat4& scale(const Vec3& factors);
    Mat4& rotScale(const Vec3& factors);
     
    Mat4& setTranspose(const Mat4& source);

     
    Mat4& rotMult(const Mat4& lhs, const Mat4& rhs);
};


 
 
 

std::istream& operator>>(std::istream& in, Mat4& m);
std::ostream& operator<<(std::ostream& out, const Mat4& m);

 
void getRotationZXY(const Mat4& m, float& zDegrees, float& xDegrees, float& yDegrees);
void setRotationZXY(Mat4& m, float zDegrees, float xDegrees, float yDegrees);
#if !DEDICATED
 
void setObjectRotation(Mat4& m, const Vec3& rotation);
#endif

 
Mat4& setRotateXDeg(Mat4& m, float degrees);

 
Mat4& setRotateYDeg(Mat4& m, float degrees);

 
 
Mat4& setRotateZDeg(Mat4& m, float degrees);


 
 

void setRotateAboutLine(Mat4& m, float degrees, const Vec3& axis);


 

Mat4& calcLookAtMatrix(Mat4& m, const Vec3& eye, const Vec3& target, const Vec3& up); // [CHOSEN, not recovered] matrix address returned like rotation functions

 
 
int calcProjectionMatrix(Mat4& m, float fov, float aspectScale, float nearDistance, float farDistance);

 
 
Mat4& calcRotationMatrixFromAllVectors(Mat4& m, const Vec3& forward, const Vec3& up,
                                       const Vec3& right, const Vec3& eye);

 
 
void fullInvert(const Mat4& source, Mat4& destination);

}  
}  

#endif  
