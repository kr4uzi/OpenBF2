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
{
    m[0] = lhs.m[0] * rhs.m[0] + lhs.m[1] * rhs.m[3];
    m[3] = lhs.m[3] * rhs.m[0] + lhs.m[4] * rhs.m[3];
    m[6] = lhs.m[6] * rhs.m[0] + lhs.m[7] * rhs.m[3] + rhs.m[6];
    m[1] = lhs.m[0] * rhs.m[1] + lhs.m[1] * rhs.m[4];
    m[4] = lhs.m[3] * rhs.m[1] + lhs.m[4] * rhs.m[4];
    m[7] = lhs.m[6] * rhs.m[1] + lhs.m[7] * rhs.m[4] + rhs.m[7];
    m[5] = m[2] = 0.0f;
    m[8] = 1.0f;
    return *this;
}

 
 
Mat3& Mat3::fullMult(const Mat3& lhs, const Mat3& rhs)
{
    m[0] = lhs.m[0] * rhs.m[0] + lhs.m[1] * rhs.m[3] + lhs.m[2] * rhs.m[6];
    m[3] = lhs.m[3] * rhs.m[0] + lhs.m[4] * rhs.m[3] + lhs.m[5] * rhs.m[6];
    m[6] = lhs.m[6] * rhs.m[0] + lhs.m[7] * rhs.m[3] + lhs.m[8] * rhs.m[6];
    m[1] = lhs.m[0] * rhs.m[1] + lhs.m[1] * rhs.m[4] + lhs.m[2] * rhs.m[7];
    m[4] = lhs.m[3] * rhs.m[1] + lhs.m[4] * rhs.m[4] + lhs.m[5] * rhs.m[7];
    m[7] = lhs.m[6] * rhs.m[1] + lhs.m[7] * rhs.m[4] + lhs.m[8] * rhs.m[7];
    m[2] = lhs.m[0] * rhs.m[2] + lhs.m[1] * rhs.m[5] + lhs.m[2] * rhs.m[8];
    m[5] = lhs.m[3] * rhs.m[2] + lhs.m[4] * rhs.m[5] + lhs.m[5] * rhs.m[8];
    m[8] = lhs.m[6] * rhs.m[2] + lhs.m[7] * rhs.m[5] + lhs.m[8] * rhs.m[8];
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

 
 
namespace {

struct Mat3Row
{
    float x, y, z;

    Mat3Row(float ax, float ay, float az) : x(ax), y(ay), z(az) /* RECON: unverified */ {}
};

inline Mat3Row& rowOf(Mat3& matrix, int index)
/* RECON: unverified */ {
    return reinterpret_cast<Mat3Row*>(matrix.m)[index];
}

inline void setRow(Mat3& matrix, int index, const Mat3Row& row)
/* RECON: unverified */ {
    rowOf(matrix, index) = row;
}

}

Mat3 Mat3::operator*(const Mat3& rhs) const
/* RECON: different 33:25129 */ {
    Mat3Row r0(rhs.m[0] * m[0] + rhs.m[3] * m[1] + rhs.m[6] * m[2],
               rhs.m[1] * m[0] + rhs.m[4] * m[1] + rhs.m[7] * m[2],
               rhs.m[2] * m[0] + rhs.m[5] * m[1] + rhs.m[8] * m[2]);
    Mat3Row r1(rhs.m[0] * m[3] + rhs.m[3] * m[4] + rhs.m[6] * m[5],
               rhs.m[1] * m[3] + rhs.m[4] * m[4] + rhs.m[7] * m[5],
               rhs.m[2] * m[3] + rhs.m[5] * m[4] + rhs.m[8] * m[5]);
    Mat3Row r2(rhs.m[0] * m[6] + rhs.m[3] * m[7] + rhs.m[6] * m[8],
               rhs.m[1] * m[6] + rhs.m[4] * m[7] + rhs.m[7] * m[8],
               rhs.m[2] * m[6] + rhs.m[5] * m[7] + rhs.m[8] * m[8]);
    Mat3 result;
    Mat3Row* row = &rowOf(result, 0);
    for (int i = 2; i != -1; --i, ++row)
    {
        row->x = 0.0f;
        row->y = 0.0f;
        row->z = 0.0f;
    }
    setRow(result, 0, r0);
    setRow(result, 1, r1);
    setRow(result, 2, r2);
    return result;
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:3813 */ { int a[40]; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
