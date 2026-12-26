/* RECON: partial */ #line 1 "Animation/BoneAnimation/Ik2bSolver/AwMath.h"
 
 

#ifndef ANIMATION_BONEANIMATION_IK2BSOLVER_AWMATH_H
#define ANIMATION_BONEANIMATION_IK2BSOLVER_AWMATH_H

#include <math.h>

namespace maya {

static const double kPi               = 3.14159265358979323846;
static const float  kFloatEpsilon     = 1.0e-5f;
static const double kDoubleEpsilon    = 1.0e-10;
static const double kDoubleEpsilonSqr = 1.0e-20;
static const double kEpsilon          = 1.0e-5;

inline double absoluteValue(double value)
/* RECON: unverified */ {
    return value < 0.0 ? -value : value;
}

inline bool equivalent(double lhs, double rhs, double tolerance = kDoubleEpsilon)
/* RECON: unverified */ {
    return lhs > rhs ? lhs - rhs <= tolerance : rhs - lhs <= tolerance;
}

inline double clamp(double value, double minimum, double maximum)
/* RECON: unverified */ {
    return value < minimum ? minimum : (value > maximum ? maximum : value);
}

}  

#endif  
