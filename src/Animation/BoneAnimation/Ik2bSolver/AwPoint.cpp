/* RECON: partial 33:3300 */ #line 1 "Animation/BoneAnimation/Ik2bSolver/AwPoint.cpp"
 
 
#include <iostream>
#include "AwPoint.h"

#include <assert.h>

namespace maya {

const AwPoint AwPoint::origin;

AwVector AwPoint::cartesianSub(const AwPoint& rhs) const
{
    const AwPoint lhsCartesian = AwPoint(*this).cartesianize();
    const AwPoint rhsCartesian = AwPoint(rhs).cartesianize();
    return AwVector(lhsCartesian.x - rhsCartesian.x,
                    lhsCartesian.y - rhsCartesian.y,
                    lhsCartesian.z - rhsCartesian.z);
}

#line 89
AwPoint& AwPoint::cartesianize()
{
    if (w != 1.0)
    {
        assert(w != 0.0);
        const double inverseW = 1.0 / w;
        x *= inverseW;
        y *= inverseW;
        z *= inverseW;
        w = 1.0;
    }
    return *this;
}

}  
