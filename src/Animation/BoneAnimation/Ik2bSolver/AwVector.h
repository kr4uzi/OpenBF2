/* RECON: partial */ #line 1 "Animation/BoneAnimation/Ik2bSolver/AwVector.h"
 

#ifndef ANIMATION_BONEANIMATION_IK2BSOLVER_AWVECTOR_H
#define ANIMATION_BONEANIMATION_IK2BSOLVER_AWVECTOR_H

#include <math.h>

#include "AwMath.h"
#include "../../../Platform/X87Compat.h"

namespace maya {

class AwQuaternion;

#if DEDICATED && !defined(_MSC_VER)
 
typedef double VectorAngleScalar;
#else
typedef double VectorAngleScalar;
#endif

class AwVector
{
public:
    AwVector() : x(0.0), y(0.0), z(0.0) /* RECON: unverified */ {}
    AwVector(double xx, double yy, double zz) : x(xx), y(yy), z(zz) /* RECON: unverified */ {}
    AwVector(const AwVector& other) : x(other.x), y(other.y), z(other.z) /* RECON: unverified */ {}

    AwVector& operator=(const AwVector& other)
    /* RECON: unverified */ {
        x = other.x;
        y = other.y;
        z = other.z;
        return *this;
    }

    double& operator[](unsigned index) /* RECON: unverified */ { return (&x)[index]; }
    double operator[](unsigned index) const /* RECON: unverified */ { return (&x)[index]; }

    AwVector operator+(const AwVector& rhs) const
    /* RECON: unverified */ {
        return AwVector(x + rhs.x, y + rhs.y, z + rhs.z);
    }

    AwVector operator-(const AwVector& rhs) const
    /* RECON: unverified */ {
        return AwVector(x - rhs.x, y - rhs.y, z - rhs.z);
    }

    AwVector operator*(double scalar) const
    /* RECON: unverified */ {
        return AwVector(x * scalar, y * scalar, z * scalar);
    }

    double operator*(const AwVector& rhs) const
    /* RECON: unverified */ {
        return x * rhs.x + y * rhs.y + z * rhs.z;
    }

    AwVector operator^(const AwVector& rhs) const
    /* RECON: unverified */ {
        return AwVector(y * rhs.z - z * rhs.y,
                        z * rhs.x - x * rhs.z,
                        x * rhs.y - y * rhs.x);
    }

    double dotProduct(const AwVector& rhs) const /* RECON: unverified */ { return *this * rhs; }
    double norm() const /* RECON: unverified */ { return x * x + y * y + z * z; }
    double length() const /* RECON: unverified */ { return sqrt(norm()); }

    AwVector& normalize();
    AwVector normal() const /* RECON: unverified */ { return AwVector(*this).normalize(); }
    AwVector rotateBy(const AwQuaternion& rotation) const;
    bool isParallel(const AwVector& rhs,
                    double tolerance = kDoubleEpsilon) const;
    unsigned dominantAxis() const;
    VectorAngleScalar angle(const AwVector& rhs) const;

    double x;
    double y;
    double z;
};

inline AwVector operator*(double scalar, const AwVector& vector)
/* RECON: unverified */ {
    return vector * scalar;
}

}  

#endif  
