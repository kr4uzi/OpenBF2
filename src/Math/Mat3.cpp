/* RECON: partial 33:3809 */ #line 1 "Math/Mat3.cpp"
 
#include "Mat3.h"
#include "MatrixArithmetic.h"
#include "../Platform/X87Compat.h"

 
#include <iostream>

namespace dice {
namespace hfe {

 
 
Mat3& Mat3::setInverse(const Mat3& source)
{
    const float r00 = source.m[0];
    m[0] = r00;
    const float r10 = source.m[3];
    m[1] = r10;
    const float r01 = source.m[1];
    m[3] = r01;
    const float r11 = source.m[4];
    m[4] = r11;
#if DEDICATED && !defined(_MSC_VER)
     
    
     
    const float tx = -(r00 * source.m[6] + r01 * source.m[7]);
    m[6]=((float)(tx));
    const float ty = -(r10 * source.m[6] + r11 * source.m[7]);
    m[2]=m[5]=0;
    m[7]=((float)(ty));
#else
    m[6] = -(r00 * source.m[6] + r01 * source.m[7]);
    const float ty = -(r10 * source.m[6] + r11 * source.m[7]);
    m[5] = m[2] = 0.0f;
    m[7] = ty;
#endif
     
    return *this;
}

 
 
Mat3& Mat3::mult(const Mat3& lhs, const Mat3& rhs)
/* RECON: different 33:34328 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    for (int column=0;column<2;++column)
        for (int row=0;row<3;++row) {
            const float value=(((((rhs.m[3+column]))*((lhs.m[row*3+1]))))+((((rhs.m[column]))*((lhs.m[row*3])))));
            m[row*3+column]=((float)(row==2 ? ((value)+((rhs.m[6+column]))) : value));
        }
    m[2]=m[5]=0;
    m[8]=1;
#else
    m[0] = rhs.m[0] * lhs.m[0] + rhs.m[3] * lhs.m[1];
    m[3] = rhs.m[0] * lhs.m[3] + rhs.m[3] * lhs.m[4];
    m[6] = rhs.m[0] * lhs.m[6] + rhs.m[3] * lhs.m[7] + rhs.m[6];
    m[1] = rhs.m[1] * lhs.m[0] + rhs.m[4] * lhs.m[1];
    m[4] = rhs.m[1] * lhs.m[3] + rhs.m[4] * lhs.m[4];
    m[7] = rhs.m[1] * lhs.m[6] + rhs.m[4] * lhs.m[7] + rhs.m[7];
    m[2] = m[5] = 0.0f;
    m[8] = 1.0f;
#endif
    return *this;
}

 
 
Mat3& Mat3::fullMult(const Mat3& lhs, const Mat3& rhs)
/* RECON: different 33:14114 */ {
#if DEDICATED && !defined(_MSC_VER)
    for (int column = 0; column < 3; ++column)
        for (int row = 0; row < 3; ++row)
        {
             
            
            m[row*3+column]=((float)((((((((rhs.m[3+column]))*((lhs.m[row*3+1]))))+((((rhs.m[column]))*((lhs.m[row*3]))))))+((((rhs.m[6+column]))*((lhs.m[row*3+2])))))));
        }
#else
    matrixarith::full3(m, lhs.m, rhs.m, false);
#endif
    return *this;
}

 
 
Mat3& Mat3::rotMult(const Mat3& lhs, const Mat3& rhs)
/* RECON: different 33:67821 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    for (int column=0;column<2;++column)
        for (int row=0;row<2;++row)
            m[row*3+column]=((float)((((((rhs.m[3+column]))*((lhs.m[row*3+1]))))+((((rhs.m[column]))*((lhs.m[row*3])))))));
#else
    m[0] = rhs.m[0] * lhs.m[0] + rhs.m[3] * lhs.m[1];
    m[3] = rhs.m[0] * lhs.m[3] + rhs.m[3] * lhs.m[4];
    m[1] = rhs.m[1] * lhs.m[0] + rhs.m[4] * lhs.m[1];
    m[4] = rhs.m[1] * lhs.m[3] + rhs.m[4] * lhs.m[4];
#endif
    return *this;
}

 
 
Mat3 Mat3::operator*(const Mat3& rhs) const
/* RECON: different 33:25129 */ {
    Mat3 result = {};
#if DEDICATED && !defined(_MSC_VER)
    for (int row = 0; row < 3; ++row)
        for (int column = 0; column < 3; ++column)
        {
             
            
            result.m[row*3+column]=((float)((((((((rhs.m[3+column]))*((m[row*3+1]))))+((((rhs.m[column]))*((m[row*3]))))))+((((rhs.m[6+column]))*((m[row*3+2])))))));
        }
#else
    matrixarith::full3(result.m, m, rhs.m, true);
#endif
    return result;
}

}  
}  
