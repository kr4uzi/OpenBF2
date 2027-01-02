/* RECON: partial */ #line 1 "Math/Vec3.h"
 

#ifndef MATH_VEC3_H      
#define MATH_VEC3_H

#include <iosfwd>
#if DEDICATED && !defined(_MSC_VER)
#include "../Platform/X87Compat.h"
#endif

namespace dice {
namespace hfe {
 
 
#if DEDICATED && defined(BF2X87_NATIVE_EXTENDED)
typedef float CoordinateScalar;
#else
typedef float CoordinateScalar;
#endif


struct Vec3
{
    float x, y, z; Vec3() : x(0), y(0), z(0) /* RECON: unverified */ {} Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) /* RECON: unverified */ {} Vec3(const Vec3& v) /* RECON: unverified */ { set(&v.x); } // [CHOSEN, not recovered] copy constructor form chosen by trial

    void set(float x_, float y_, float z_) /* RECON: unverified */ { x = x_; y = y_; z = z_; } void set(const float* v) /* RECON: unverified */ { set(v[0], v[1], v[2]); } // [CHOSEN, not recovered] mirrors the recovered Vec2 form

    Vec3(const Vec3& v, float scale) : x(v.x * scale), y(v.y * scale), z(v.z * scale) /* RECON: unverified */ {}

    Vec3 scaledBy(float scale) const /* RECON: unverified */ { return Vec3(*this, scale); }
    Vec3 plus(const Vec3& rhs) const /* RECON: unverified */ { return Vec3(x + rhs.x, y + rhs.y, z + rhs.z); }


    static const Vec3& getZero();
    static const Vec3& getIdentity();


     
     
    int makeOrthonormalBasis(Vec3& forward, Vec3& up);
#if !DEDICATED
    void setScaledSum(const Vec3& a, const Vec3& b, float scale);
#endif
};


 
 

std::istream& operator>>(std::istream& in, Vec3& v);
std::ostream& operator<<(std::ostream& out, const Vec3& v);

 
struct Vec2;
std::istream& operator>>(std::istream& in, Vec2& v);
std::ostream& operator<<(std::ostream& out, const Vec2& v);

 
struct Vec4;
std::istream& operator>>(std::istream& in, Vec4& v);
std::ostream& operator<<(std::ostream& out, const Vec4& v);

 
struct Vec4
{
    float x, y, z, w; Vec4() : x(0), y(0), z(0), w(0) /* RECON: unverified */ {} Vec4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) /* RECON: unverified */ {}
#if !DEDICATED
    Vec4 lerp(float t, Vec4 other) const;
#endif
};

struct Vec2
{
    float x, y; Vec2() : x(0), y(0) /* RECON: unverified */ {} Vec2(float x_, float y_) : x(x_), y(y_) /* RECON: unverified */ {}
    Vec2(const Vec2& other) /* RECON: unverified */ { set(&other.x); }

    void set(float x_, float y_) /* RECON: unverified */ { x = x_; y = y_; }
    void set(const float* v) /* RECON: unverified */ { set(v[0], v[1]); }

    Vec2& operator=(const Vec2& other)
    /* RECON: unverified */ {
        x = other.x;
        y = other.y;
        return *this;
    }
#if !DEDICATED
    bool operator==(const Vec2& other) const;
     
    bool differsBeyondEpsilon(const Vec2& other) const;
#endif
};

 
 
 
inline Vec3 vec3Sum(const Vec3& self, const Vec3& rhs)
/* RECON: unverified */ {
    Vec3 result( rhs.x + self.x, rhs.y + self.y, rhs.z + self.z );
    return result;
}

 
inline Vec3 vec3Scaled(const Vec3& self, float scale)
/* RECON: unverified */ {
    Vec3 result( scale * self.x, scale * self.y, scale * self.z );
    return result;
}

 
inline void vec4Assign(Vec4& self, const Vec4& rhs)
/* RECON: unverified */ {
    self.x = rhs.x;
    self.y = rhs.y;
    self.z = rhs.z;
    self.w = rhs.w;
}

 
inline Vec4 vec4Scaled(const Vec4& self, float scale)
/* RECON: unverified */ {
    Vec4 result( scale * self.x, scale * self.y, scale * self.z, scale * self.w );
    return result;
}

 
 
struct Vec3ColorFloatIntensity
{
    float r, g, b;
    float intensity;
};

  

 
typedef Vec3 Vec3;
typedef Vec2 Vec2;
typedef Vec4 Vec4;


 
 

Vec2& vec3ToVec2XZ(const Vec3& in, Vec2& out);
Vec3& vec2ToVec3XZ(const Vec2& in, Vec3& out);
 
 
 
Vec2& vec3ToVec2XY(const Vec3& in, Vec2& out);
Vec3& vec2ToVec3XY(const Vec2& in, Vec3& out);
Vec2& vec3ToVec2YZ(const Vec3& in, Vec2& out);
Vec3& vec2ToVec3YZ(const Vec2& in, Vec3& out);
 
void addVec3ToVec2XZ(const Vec3& in, Vec2& out);
 
void subVec3ToVec2XZ(const Vec3& in, Vec2& out);
 
void addVec2ToVec3XZ(const Vec2& in, Vec3& out);
 
void subVec2ToVec3XZ(const Vec2& in, Vec3& out);
 
void addVec2ToPos3XZ(const Vec2& in, Vec3& out);
void subVec2ToPos3XZ(const Vec2& in, Vec3& out);
 
void getVectorToXZ(const Vec3& from, const Vec3& to, Vec2& out);
void getVectorToXY(const Vec3& from, const Vec3& to, Vec2& out);
void getVectorToYZ(const Vec3& from, const Vec3& to, Vec2& out);
void flipVec3XZ(Vec3& value);
 
 
void rotateXY(const Vec3& in, Vec3& out, float radians);
void rotateYZ(const Vec3& in, Vec3& out, float radians);
 
void rotateXZ(const Vec3& in, Vec3& out, float radians);
 
CoordinateScalar distXZSqr(const Vec3& a, const Vec3& b);
CoordinateScalar distXZ(const Vec3& a, const Vec3& b);
CoordinateScalar distXY(const Vec3& a, const Vec3& b);
CoordinateScalar distXYSqr(const Vec3& a, const Vec3& b);
CoordinateScalar distYZ(const Vec3& a, const Vec3& b);
CoordinateScalar distYZSqr(const Vec3& a, const Vec3& b);
CoordinateScalar magnitudeXY(const Vec3& value);
CoordinateScalar magnitudeXYSqr(const Vec3& value);
CoordinateScalar magnitudeXZ(const Vec3& value);
CoordinateScalar magnitudeXZSqr(const Vec3& value);
CoordinateScalar magnitudeYZ(const Vec3& value);
CoordinateScalar magnitudeYZSqr(const Vec3& value);
 
void getNormal(const Vec2& in, Vec2& out);
 
void getVec2NormalFromVec3XZ(const Vec3& in, Vec2& out);
 
 
bool lineIntersect(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d, float& t, float& s);
 
 
bool lineIntersect(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, Vec3& output);
 
bool linePointOnSegment(const Vec3& point, const Vec3& a, const Vec3& b);
 
 
bool lineSegmentIntersect(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d);
bool lineSegmentIntersect(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, Vec3& output);
 
bool allPointsOnSameLine(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d);
 
 
 
bool pointWithinPolygon2d(const Vec3& point, Vec3* polygon, int count);
bool pointWithinPolygon2d(const Vec2& point, Vec2* polygon, int count);

 
 
Vec2& getBoxMaxCorner(const Vec2& minimum, const Vec2& centre, Vec2& output);
 
bool insideCentreBox(const Vec2& point, const Vec2& minimum, const Vec2& centre);
 
bool insideCornerBox(const Vec2& point, const Vec2& minimum, const Vec2& maximum);
 
void getBoxCentre(const Vec2& minimum, Vec2& centre, const Vec2& maximum);
 
 
 
int getLineIntersections(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d,
                          Vec2& outFirst, Vec2& outSecond, bool& overlap, int firstAxis, int secondAxis);
 
 
bool getBoxIntersections(const Vec2& firstMinimum, const Vec2& firstMaximum,
                         const Vec2& secondMinimum, const Vec2& secondMaximum,
                         Vec2& outMinimum, Vec2& outMaximum);
 
 
 
void getIntersection(const Vec2& minimum, const Vec2& maximum, const Vec2& normal,
                     const Vec2& point, Vec2& out);
 
CoordinateScalar getSignedDiffAngleToDir(const Vec2& a, const Vec2& b);
 
 
CoordinateScalar getSignedDiffAngleToDirWithNormal(const Vec2& a, const Vec2& normal, const Vec2& b);
 
CoordinateScalar getSignedDiffAngleToDirXZ(const Vec3& a, const Vec3& b);
CoordinateScalar getSignedDiffAngleToDirYZ(const Vec3& a, const Vec3& b);

}  
}  

#endif  
