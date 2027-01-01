/* RECON: partial */ #line 1 "Animation/BoneAnimation/Ik2bSolver/AwMatrix.h"
 
 

#ifndef ANIMATION_BONEANIMATION_IK2BSOLVER_AWMATRIX_H
#define ANIMATION_BONEANIMATION_IK2BSOLVER_AWMATRIX_H

namespace maya {

class AwMatrix
{
public:
    AwMatrix()
    /* RECON: unverified */ {
        matrix[0][1] = matrix[0][2] = matrix[0][3] =
        matrix[1][0] = matrix[1][2] = matrix[1][3] =
        matrix[2][0] = matrix[2][1] = matrix[2][3] =
        matrix[3][0] = matrix[3][1] = matrix[3][2] = 0.0;
        matrix[0][0] = matrix[1][1] = matrix[2][2] = matrix[3][3] = 1.0;
    }

    double* operator[](unsigned row) /* RECON: unverified */ { return matrix[row]; }  // [CHOSEN, not recovered] invented helper operator
    const double* operator[](unsigned row) const /* RECON: unverified */ { return matrix[row]; }  // [CHOSEN, not recovered] invented helper operator

    double matrix[4][4];
};

}  

#endif  
