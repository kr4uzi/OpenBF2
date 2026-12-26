/* RECON: partial */ #line 1 "Animation/BoneAnimation/Ik2bSolver/AwQuaternion.h"
 

#ifndef ANIMATION_BONEANIMATION_IK2BSOLVER_AWQUATERNION_H
#define ANIMATION_BONEANIMATION_IK2BSOLVER_AWQUATERNION_H

namespace maya {

class AwMatrix;
class AwVector;

class AwQuaternion
{
public:
    AwQuaternion() : x(0.0), y(0.0), z(0.0), w(1.0) /* RECON: unverified */ {}
    AwQuaternion(double xx, double yy, double zz, double ww)
        : x(xx), y(yy), z(zz), w(ww) /* RECON: unverified */ {}
    AwQuaternion(const AwVector& from, const AwVector& to);
    ~AwQuaternion() /* RECON: unverified */ {}

    AwQuaternion& operator=(const AwQuaternion& other)
    /* RECON: unverified */ {
        w = other.w;
        x = other.x;
        y = other.y;
        z = other.z;
        return *this;
    }

    AwQuaternion(double angle, const AwVector& axis)
        : x(0.0), y(0.0), z(0.0), w(1.0)
    /* RECON: unverified */ {
        setAxisAngle(axis, angle);
    }

    AwQuaternion operator*(const AwQuaternion& rhs) const;
    void convertToMatrix(AwMatrix& matrix) const;
    AwQuaternion& setAxisAngle(const AwVector& axis, double angle);
    bool getAxisAngle(AwVector& axis, double& angle) const;

    static const AwQuaternion identity;

    double x;
    double y;
    double z;
    double w;
};

}  

#endif  
