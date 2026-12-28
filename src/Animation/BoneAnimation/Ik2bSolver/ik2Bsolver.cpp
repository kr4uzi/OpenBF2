/* RECON: partial 33:3323 */ #line 1 "Animation/BoneAnimation/Ik2bSolver/ik2Bsolver.cpp"
 
#include <iostream>
#include "Ik2bSolver.h"
#include "../../../Platform/X87Compat.h"

#include <math.h>

#include "AwMath.h"
#include "AwMatrix.h"
#include "AwPoint.h"
#include "AwQuaternion.h"
#include "AwVector.h"

namespace maya {
static int stub_0(int*) /* RECON: stub 33:67321 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_0(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_0(a); } return x+y+z; }
void solveIK(const AwPoint& startJointPosition,
             const AwPoint& midJointPosition,
             const AwPoint& effectorPosition,
             const AwPoint& handlePosition,
             const AwVector& poleVector,
             double twist,
             AwQuaternion& startJointRotation,
             AwQuaternion& midJointRotation)
{
    AwVector firstSegment = midJointPosition - startJointPosition;
    AwVector secondSegment = effectorPosition - midJointPosition;
    AwVector handleVector = handlePosition - startJointPosition;
    AwVector effectorVector = effectorPosition - startJointPosition;

    const double firstLength = firstSegment.length();
    const double secondLength = secondSegment.length();
    const double handleLength = handleVector.length();

    const AwVector orthogonal =
        firstSegment - effectorVector * ((firstSegment * effectorVector)
                                       / (effectorVector * effectorVector));

#if DEDICATED && !defined(_MSC_VER)
     
    const double currentAngle = ((double)(firstSegment.angle(secondSegment)));
#else
    const double currentAngle = firstSegment.angle(secondSegment);
#endif
    const AwVector bendAxis = firstSegment ^ secondSegment;
    const double handleLengthSquared = handleLength * handleLength;

    double extensionCosine =
        (handleLengthSquared - firstLength * firstLength - secondLength * secondLength)
        / (2.0 * firstLength * secondLength);
    if (extensionCosine > 1.0)
        extensionCosine = 1.0;
    else if (extensionCosine < -1.0)
        extensionCosine = -1.0;

#if DEDICATED && !defined(_MSC_VER)
     
    const double bendAngle = ((double)(((acos(extensionCosine))-((currentAngle)))));  
    const AwQuaternion bendRotation(bendAngle, bendAxis);
#else
    const double extensionAngle = acos(extensionCosine);
    const AwQuaternion bendRotation(extensionAngle - currentAngle, bendAxis);
#endif

    secondSegment = secondSegment.rotateBy(bendRotation);
    effectorVector = firstSegment + secondSegment;
    const AwQuaternion handleRotation(effectorVector, handleVector);

    firstSegment = firstSegment.rotateBy(handleRotation);
    if (firstSegment.isParallel(handleVector))
        firstSegment = orthogonal.rotateBy(handleRotation);

    AwQuaternion planeRotation;
    if (!poleVector.isParallel(handleVector) && handleLengthSquared != 0.0)
    {
        const AwVector planeNormal =
            firstSegment - handleVector * ((firstSegment * handleVector) / handleLengthSquared);
        const AwVector projectedPole =
            poleVector - handleVector * ((poleVector * handleVector) / handleLengthSquared);
        const double planeDot = (planeNormal * projectedPole)
                              / (planeNormal.length() * projectedPole.length());

        const double planeOffset = planeDot + 1.0;
        if ((planeOffset < 0.0 ? -planeOffset : planeOffset) < kEpsilon)
            planeRotation = AwQuaternion(kPi, handleVector);
        else
            planeRotation = AwQuaternion(planeNormal, projectedPole);
    }

    const AwQuaternion twistRotation(twist, handleVector);
    midJointRotation = bendRotation;
    startJointRotation = handleRotation * planeRotation * twistRotation;
}

void applyIK2BoneSolver(const dice::hfe::Vec3& pole,
                        const dice::hfe::Vec3& start,
                        const dice::hfe::Vec3& mid,
                        const dice::hfe::Vec3& effector,
                        const dice::hfe::Vec3& handle,
                        dice::hfe::Mat4& startRotation,
                        dice::hfe::Mat4& midRotation)
/* RECON: different 33:67321 */ {
    AwQuaternion startQuaternion;
    AwQuaternion midQuaternion;
    solveIK(AwPoint(start.x, start.y, start.z),
            AwPoint(mid.x, mid.y, mid.z),
            AwPoint(effector.x, effector.y, effector.z),
            AwPoint(handle.x, handle.y, handle.z),
            AwVector(pole.x, pole.y, pole.z), 0.0,
            startQuaternion, midQuaternion);

    AwMatrix startMatrix;
    startQuaternion.convertToMatrix(startMatrix);

    AwVector midAxis;
    double midAngle;
    midQuaternion.getAxisAngle(midAxis, midAngle);
    midQuaternion.setAxisAngle(midAxis, midAngle * 0.5);
    AwMatrix midMatrix;
    midQuaternion.convertToMatrix(midMatrix);

    for (int row = 0; row < 4; ++row)
    {
        float* startRow = startRotation.m + row * 4;
        float* midRow = midRotation.m + row * 4;
        double* startMatrixRow = startMatrix.matrix[row];
        double* midMatrixRow = midMatrix.matrix[row];
        for (int column = 0; column < 4; ++column)
        {
            startRow[column] = static_cast<float>(startMatrixRow[column]);
            midRow[column] = static_cast<float>(midMatrixRow[column]);
        }
    }
}

}  
