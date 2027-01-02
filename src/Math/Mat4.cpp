/* RECON: partial 33:3814 */ #line 1 "Math/Mat4.cpp"
 

 
#include <iostream>

#include "Mat4.h"
#include "MatrixArithmetic.h"
#include "PortableX87.h"

#include <cfloat>
#include <istream>       
#include <math.h>
#include <ostream>

namespace dice {
namespace hfe {

static inline void setMatrixRow(float* row, float x, float y, float z, float w) // [CHOSEN, not recovered] moved existing setter before constructor calls
/* RECON: unverified */ { // [CHOSEN, not recovered] pointer stores preserve identity row order
    row[0] = x; // [CHOSEN, not recovered] pointer stores preserve identity row order
    row[1] = y; // [CHOSEN, not recovered] pointer stores preserve identity row order
    row[2] = z; // [CHOSEN, not recovered] pointer stores preserve identity row order
    row[3] = w; // [CHOSEN, not recovered] pointer stores preserve identity row order
} // [CHOSEN, not recovered] pointer stores preserve identity row order

namespace {
 
 
 
#if !DEDICATED || defined(_MSC_VER)
void matrixSineCosine(float radians, float& sine, float& cosine)
/* RECON: unverified */ {
    bf2x87::trig(radians, sine, cosine);
}
#endif

struct MatrixRow
{
    float x, y, z, w;

    MatrixRow(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) /* RECON: unverified */ {}

    void set(float ax, float ay, float az, float aw)
    /* RECON: unverified */ {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }

    MatrixRow& operator=(const MatrixRow& other)
    /* RECON: unverified */ {
        x = other.x;
        y = other.y;
        z = other.z;
        w = other.w;
        return *this;
    }
};

inline MatrixRow& matrixRow(Mat4& m, int index)
/* RECON: unverified */ {
    return reinterpret_cast<MatrixRow*>(m.m)[index];
}

struct MatrixRowData
{
    float values[4];
};

inline void copyMatrixRow(Mat4& m, int index, const MatrixRow& row)
/* RECON: unverified */ {
    const float x = row.x;
    const float y = row.y;
    const float z = row.z;
    const float w = row.w;
    float* target = &m.m[index * 4];
    target[0] = x;
    target[1] = y;
    target[2] = z;
    target[3] = w;
}

inline void setMatrixRows(Mat4& m, const MatrixRow& row0, const MatrixRow& row1,
                          const MatrixRow& row2, const MatrixRow& row3)
/* RECON: unverified */ {
    copyMatrixRow(m, 0, row0);
    copyMatrixRow(m, 1, row1);
    copyMatrixRow(m, 2, row2);
    copyMatrixRow(m, 3, row3);
}

struct MatrixValue
{
    Mat4 value;

    MatrixValue(const MatrixRow& row0, const MatrixRow& row1,
                const MatrixRow& row2, const MatrixRow& row3)
    /* RECON: unverified */ {
        MatrixRow* row = reinterpret_cast<MatrixRow*>(value.m);
        for (int i = 3; i != -1; --i, ++row)
            row->set(0.0f, 0.0f, 0.0f, 0.0f);
        copyMatrixRow(value, 0, row0);
        copyMatrixRow(value, 1, row1);
        copyMatrixRow(value, 2, row2);
        copyMatrixRow(value, 3, row3);
    }

    MatrixValue(const Vec3& right, const Vec3& up, const Vec3& line) // [CHOSEN, not recovered] model zeroing and loading the basis rows
    /* RECON: unverified */ { // [CHOSEN, not recovered] model zeroing and loading the basis rows
        MatrixRow* row = reinterpret_cast<MatrixRow*>(value.m); // [CHOSEN, not recovered] model zeroing and loading the basis rows
        for (int i = 3; i != -1; --i, ++row) // [CHOSEN, not recovered] model zeroing and loading the basis rows
            row->set(0.0f, 0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] model zeroing and loading the basis rows
        const float* v = &right.x; // [CHOSEN, not recovered] model zeroing and loading the basis rows
        setMatrixRow(&value.m[0], v[0], v[1], v[2], 0.0f); // [CHOSEN, not recovered] model zeroing and loading the basis rows
        v = &up.x; // [CHOSEN, not recovered] model zeroing and loading the basis rows
        setMatrixRow(&value.m[4], v[0], v[1], v[2], 0.0f); // [CHOSEN, not recovered] model zeroing and loading the basis rows
        v = &line.x; // [CHOSEN, not recovered] model zeroing and loading the basis rows
        setMatrixRow(&value.m[8], v[0], v[1], v[2], 0.0f); // [CHOSEN, not recovered] model zeroing and loading the basis rows
        setMatrixRow(&value.m[12], 0.0f, 0.0f, 0.0f, 1.0f); // [CHOSEN, not recovered] model zeroing and loading the basis rows
    } // [CHOSEN, not recovered] model zeroing and loading the basis rows

    explicit MatrixValue(const Mat4& source) // [CHOSEN, not recovered] model zeroing then copying each row
    /* RECON: unverified */ { // [CHOSEN, not recovered] model zeroing then copying each row
        MatrixRow* row = reinterpret_cast<MatrixRow*>(value.m); // [CHOSEN, not recovered] model zeroing then copying each row
        for (int i = 3; i != -1; --i, ++row) // [CHOSEN, not recovered] model zeroing then copying each row
            row->set(0.0f, 0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] model zeroing then copying each row
        setMatrixRow(&value.m[0], source.m[0], source.m[1], source.m[2], source.m[3]); // [CHOSEN, not recovered] model zeroing then copying each row
        setMatrixRow(&value.m[4], source.m[4], source.m[5], source.m[6], source.m[7]); // [CHOSEN, not recovered] model zeroing then copying each row
        setMatrixRow(&value.m[8], source.m[8], source.m[9], source.m[10], source.m[11]); // [CHOSEN, not recovered] model zeroing then copying each row
        setMatrixRow(&value.m[12], source.m[12], source.m[13], source.m[14], source.m[15]); // [CHOSEN, not recovered] model zeroing then copying each row
    } // [CHOSEN, not recovered] model zeroing then copying each row
};

inline float eyeOffset(const Vec3& eye, const Vec3& axis)
/* RECON: unverified */ {
    const float sum = axis.x * eye.x + axis.y * eye.y + axis.z * eye.z;
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile float value = -sum;
    return float(value);
#else
    return -sum;
#endif
}
}

#if !DEDICATED
 
void Mat4::transformPoint(Vec3& point) const /* RECON: unverified */ { transformPoint(point, point); }
#endif

 
 
void Mat4::transformPoint(const Vec3& point, Vec3& out) const
/* RECON: unverified */ {
    const float z = m[2] * point.x + m[10] * point.z + m[6] * point.y + m[14];
    const float y = m[1] * point.x + m[9] * point.z + m[5] * point.y + m[13];
    const float x = m[8] * point.z + m[4] * point.y + m[0] * point.x + m[12];
    out.x = ((float)(x));
    out.y = ((float)(y));
    out.z = ((float)(z));
}

#if !DEDICATED
 
void Mat4::operator*=(const Mat4& rhs)
/* RECON: unverified */ {
    const Mat4 copy = *this;
    mult(copy, rhs);
}

 
 
void setObjectRotation(Mat4& m, const Vec3& rotation)
/* RECON: unverified */ {
    const float x = ((float)(-(rotation.x)));
    const float y = ((float)(-(rotation.y)));
    const float z = ((float)(-(rotation.z)));
    setRotationZXY(m, z, y, x);
}
#endif

 
 
const Mat4& Mat4::getIdentity()
/* RECON: unverified 33:40726 */ {
    static const MatrixValue identity(
        MatrixRow(1.0f, 0.0f, 0.0f, 0.0f),
        MatrixRow(0.0f, 1.0f, 0.0f, 0.0f),
        MatrixRow(0.0f, 0.0f, 1.0f, 0.0f),
        MatrixRow(0.0f, 0.0f, 0.0f, 1.0f));
    return identity.value;
}

 
 
const Mat4& Mat4::getZero()
/* RECON: unverified 33:53784 */ {
    static const MatrixValue zero(
        MatrixRow(0.0f, 0.0f, 0.0f, 0.0f),
        MatrixRow(0.0f, 0.0f, 0.0f, 0.0f),
        MatrixRow(0.0f, 0.0f, 0.0f, 0.0f),
        MatrixRow(0.0f, 0.0f, 0.0f, 0.0f));
    return zero.value;
}

 
 
Mat4 Mat4::operator*(const Mat4& rhs) const // [CHOSEN, not recovered] retain original parameter name and placement
{
    Mat4 result; // [CHOSEN, not recovered] named result for hidden return storage
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retain existing platform split
    const Vec4 row0( // [CHOSEN, not recovered] use vector for four product components
        m[0] * rhs.m[0] + m[1] * rhs.m[4] + m[2] * rhs.m[8] + m[3] * rhs.m[12], // [CHOSEN, not recovered] retain existing dot product expression
        m[4] * rhs.m[0] + m[5] * rhs.m[4] + m[6] * rhs.m[8] + m[7] * rhs.m[12], // [CHOSEN, not recovered] retain existing dot product expression
        m[8] * rhs.m[0] + m[9] * rhs.m[4] + m[10] * rhs.m[8] + m[11] * rhs.m[12], // [CHOSEN, not recovered] retain existing dot product expression
        m[12] * rhs.m[0] + m[13] * rhs.m[4] + m[14] * rhs.m[8] + m[15] * rhs.m[12]); // [CHOSEN, not recovered] retain existing dot product expression
    const Vec4 row1( // [CHOSEN, not recovered] use vector for four product components
        m[0] * rhs.m[1] + m[1] * rhs.m[5] + m[2] * rhs.m[9] + m[3] * rhs.m[13], // [CHOSEN, not recovered] retain existing dot product expression
        m[4] * rhs.m[1] + m[5] * rhs.m[5] + m[6] * rhs.m[9] + m[7] * rhs.m[13], // [CHOSEN, not recovered] retain existing dot product expression
        m[8] * rhs.m[1] + m[9] * rhs.m[5] + m[10] * rhs.m[9] + m[11] * rhs.m[13], // [CHOSEN, not recovered] retain existing dot product expression
        m[12] * rhs.m[1] + m[13] * rhs.m[5] + m[14] * rhs.m[9] + m[15] * rhs.m[13]); // [CHOSEN, not recovered] retain existing dot product expression
    const Vec4 row2( // [CHOSEN, not recovered] use vector for four product components
        m[0] * rhs.m[2] + m[1] * rhs.m[6] + m[2] * rhs.m[10] + m[3] * rhs.m[14], // [CHOSEN, not recovered] retain existing dot product expression
        m[4] * rhs.m[2] + m[5] * rhs.m[6] + m[6] * rhs.m[10] + m[7] * rhs.m[14], // [CHOSEN, not recovered] retain existing dot product expression
        m[8] * rhs.m[2] + m[9] * rhs.m[6] + m[10] * rhs.m[10] + m[11] * rhs.m[14], // [CHOSEN, not recovered] retain existing dot product expression
        m[12] * rhs.m[2] + m[13] * rhs.m[6] + m[14] * rhs.m[10] + m[15] * rhs.m[14]); // [CHOSEN, not recovered] retain existing dot product expression
    const Vec4 row3( // [CHOSEN, not recovered] use vector for four product components
        m[0] * rhs.m[3] + m[1] * rhs.m[7] + m[2] * rhs.m[11] + m[3] * rhs.m[15], // [CHOSEN, not recovered] retain existing dot product expression
        m[4] * rhs.m[3] + m[5] * rhs.m[7] + m[6] * rhs.m[11] + m[7] * rhs.m[15], // [CHOSEN, not recovered] retain existing dot product expression
        m[8] * rhs.m[3] + m[9] * rhs.m[7] + m[10] * rhs.m[11] + m[11] * rhs.m[15], // [CHOSEN, not recovered] retain existing dot product expression
        m[12] * rhs.m[3] + m[13] * rhs.m[7] + m[14] * rhs.m[11] + m[15] * rhs.m[15]); // [CHOSEN, not recovered] retain existing dot product expression

    const float* const r0 = &row0.x; // [CHOSEN, not recovered] keep addresses for grouped component loads
    const float* const r1 = &row1.x; // [CHOSEN, not recovered] keep addresses for grouped component loads
    const float* const r2 = &row2.x; // [CHOSEN, not recovered] keep addresses for grouped component loads
    const float* const r3 = &row3.x; // [CHOSEN, not recovered] keep addresses for grouped component loads
    MatrixRow* row = reinterpret_cast<MatrixRow*>(result.m); // [CHOSEN, not recovered] retain existing row clearing loop
    for (int i = 3; i != -1; --i, ++row) // [CHOSEN, not recovered] retain existing row clearing loop
        row->set(0.0f, 0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] retain existing row clearing loop
    setMatrixRow(&result.m[0], r0[0], r0[1], r0[2], r0[3]); // [CHOSEN, not recovered] use existing setter for grouped stores
    setMatrixRow(&result.m[4], r1[0], r1[1], r1[2], r1[3]); // [CHOSEN, not recovered] use existing setter for grouped stores
    setMatrixRow(&result.m[8], r2[0], r2[1], r2[2], r2[3]); // [CHOSEN, not recovered] use existing setter for grouped stores
    setMatrixRow(&result.m[12], r3[0], r3[1], r3[2], r3[3]); // [CHOSEN, not recovered] use existing setter for grouped stores
#else // [CHOSEN, not recovered] retain existing alternate build path
    matrixarith::returned4(result.m, m, rhs.m); // [CHOSEN, not recovered] retain existing alternate build path
#endif // [CHOSEN, not recovered] retain existing alternate build path
    return result; // [CHOSEN, not recovered] return the named matrix by value
}

 
 
 
Mat4& Mat4::fullMult(const Mat4& lhs, const Mat4& rhs)
{
#if DEDICATED && !defined(_MSC_VER)
     
    
    m[0] = lhs.m[0] * rhs.m[0] + lhs.m[1] * rhs.m[4] + lhs.m[2] * rhs.m[8] + lhs.m[3] * rhs.m[12];
    m[4] = lhs.m[4] * rhs.m[0] + lhs.m[5] * rhs.m[4] + lhs.m[6] * rhs.m[8] + lhs.m[7] * rhs.m[12];
    m[8] = lhs.m[8] * rhs.m[0] + lhs.m[9] * rhs.m[4] + lhs.m[10] * rhs.m[8] + lhs.m[11] * rhs.m[12];
    m[12] = lhs.m[12] * rhs.m[0] + lhs.m[13] * rhs.m[4] + lhs.m[14] * rhs.m[8] + lhs.m[15] * rhs.m[12];
    m[1] = lhs.m[0] * rhs.m[1] + lhs.m[1] * rhs.m[5] + lhs.m[2] * rhs.m[9] + lhs.m[3] * rhs.m[13];
    m[5] = lhs.m[4] * rhs.m[1] + lhs.m[5] * rhs.m[5] + lhs.m[6] * rhs.m[9] + lhs.m[7] * rhs.m[13];
    m[9] = lhs.m[8] * rhs.m[1] + lhs.m[9] * rhs.m[5] + lhs.m[10] * rhs.m[9] + lhs.m[11] * rhs.m[13];
    m[13] = lhs.m[12] * rhs.m[1] + lhs.m[13] * rhs.m[5] + lhs.m[14] * rhs.m[9] + lhs.m[15] * rhs.m[13];
    m[2] = lhs.m[0] * rhs.m[2] + lhs.m[1] * rhs.m[6] + lhs.m[2] * rhs.m[10] + lhs.m[3] * rhs.m[14];
    m[6] = lhs.m[4] * rhs.m[2] + lhs.m[5] * rhs.m[6] + lhs.m[6] * rhs.m[10] + lhs.m[7] * rhs.m[14];
    m[10] = lhs.m[8] * rhs.m[2] + lhs.m[9] * rhs.m[6] + lhs.m[10] * rhs.m[10] + lhs.m[11] * rhs.m[14];
    m[14] = lhs.m[12] * rhs.m[2] + lhs.m[13] * rhs.m[6] + lhs.m[14] * rhs.m[10] + lhs.m[15] * rhs.m[14];
    m[3] = lhs.m[0] * rhs.m[3] + lhs.m[1] * rhs.m[7] + lhs.m[2] * rhs.m[11] + lhs.m[3] * rhs.m[15];
    m[7] = lhs.m[4] * rhs.m[3] + lhs.m[5] * rhs.m[7] + lhs.m[6] * rhs.m[11] + lhs.m[7] * rhs.m[15];
    m[11] = lhs.m[8] * rhs.m[3] + lhs.m[9] * rhs.m[7] + lhs.m[10] * rhs.m[11] + lhs.m[11] * rhs.m[15];
    m[15] = lhs.m[12] * rhs.m[3] + lhs.m[13] * rhs.m[7] + lhs.m[14] * rhs.m[11] + lhs.m[15] * rhs.m[15];
#else
    matrixarith::full4(m, lhs.m, rhs.m);
#endif
    return *this;
}

 
 
Mat4& Mat4::mult(const Mat4& lhs, const Mat4& rhs)
{
#if DEDICATED && !defined(_MSC_VER)
     
    
    m[0] = lhs.m[0] * rhs.m[0] + lhs.m[1] * rhs.m[4] + lhs.m[2] * rhs.m[8];
    m[4] = lhs.m[4] * rhs.m[0] + lhs.m[5] * rhs.m[4] + lhs.m[6] * rhs.m[8];
    m[8] = lhs.m[8] * rhs.m[0] + lhs.m[9] * rhs.m[4] + lhs.m[10] * rhs.m[8];
    m[12] = lhs.m[12] * rhs.m[0] + lhs.m[13] * rhs.m[4] + lhs.m[14] * rhs.m[8] + rhs.m[12];
    m[1] = lhs.m[0] * rhs.m[1] + lhs.m[1] * rhs.m[5] + lhs.m[2] * rhs.m[9];
    m[5] = lhs.m[4] * rhs.m[1] + lhs.m[5] * rhs.m[5] + lhs.m[6] * rhs.m[9];
    m[9] = lhs.m[8] * rhs.m[1] + lhs.m[9] * rhs.m[5] + lhs.m[10] * rhs.m[9];
    m[13] = lhs.m[12] * rhs.m[1] + lhs.m[13] * rhs.m[5] + lhs.m[14] * rhs.m[9] + rhs.m[13];
    m[2] = lhs.m[0] * rhs.m[2] + lhs.m[1] * rhs.m[6] + lhs.m[2] * rhs.m[10];
    m[6] = lhs.m[4] * rhs.m[2] + lhs.m[5] * rhs.m[6] + lhs.m[6] * rhs.m[10];
    m[10] = lhs.m[8] * rhs.m[2] + lhs.m[9] * rhs.m[6] + lhs.m[10] * rhs.m[10];
    m[14] = lhs.m[12] * rhs.m[2] + lhs.m[13] * rhs.m[6] + lhs.m[14] * rhs.m[10] + rhs.m[14];
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[11] = 0.0f;
    m[15] = 1.0f;
#else
    matrixarith::affine4(m, lhs.m, rhs.m, false);
#endif
    return *this;
}

 
void Mat4::setInverse(const Mat4& source)
/* RECON: different 33:18877 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float a00 = source.m[0]; m[0] = a00;
    const float a10 = source.m[4]; m[1] = a10;
    const float a20 = source.m[8]; m[2] = a20;
    const float a01 = source.m[1]; m[4] = a01;
    const float a11 = source.m[5]; m[5] = a11;
    const float a21 = source.m[9]; m[6] = a21;
    const float a02 = source.m[2]; m[8] = a02;
    const float a12 = source.m[6]; m[9] = a12;
    const float a22 = source.m[10]; m[10] = a22;
    m[12] = -(a00 * source.m[12] + a01 * source.m[13] + a02 * source.m[14]);
    m[13] = -(a10 * source.m[12] + a11 * source.m[13] + a12 * source.m[14]);
    m[14] = -(a20 * source.m[12] + a21 * source.m[13] + a22 * source.m[14]);
    m[3] = m[7] = m[11] = 0; m[15] = 1;
#else
     
    m[0] = source.m[0]; m[1] = source.m[4]; m[2] = source.m[8];
    m[4] = source.m[1]; m[5] = source.m[5]; m[6] = source.m[9];
    m[8] = source.m[2]; m[9] = source.m[6]; m[10] = source.m[10];
    m[12] = -((source.m[12] * m[0] + m[4] * source.m[13]) + source.m[14] * m[8]);
    m[13] = -((source.m[14] * m[9] + m[5] * source.m[13]) + source.m[12] * m[1]);
    m[14] = -((source.m[14] * m[10] + source.m[13] * m[6]) + source.m[12] * m[2]);
    m[11] = m[7] = m[3] = 0.0f;
    m[15] = 1.0f;
#endif
}

 
 
Mat4& Mat4::scale(const Vec3& factors)
{
    m[0] = m[0] * factors.x;
    m[4] = m[4] * factors.x;
    m[8] = m[8] * factors.x;
    m[12] = m[12] * factors.x;
    m[1] = m[1] * factors.y;
    m[5] = m[5] * factors.y;
    m[9] = m[9] * factors.y;
    m[13] = m[13] * factors.y;
    m[2] = m[2] * factors.z;
    m[6] = m[6] * factors.z;
    m[10] = m[10] * factors.z;
    m[14] = m[14] * factors.z;
    return *this;
}

 
 
Mat4& Mat4::rotScale(const Vec3& factors)
{
    m[0] = m[0] * factors.x;
    m[4] = m[4] * factors.x;
    m[8] = m[8] * factors.x;
    m[1] = m[1] * factors.y;
    m[5] = m[5] * factors.y;
    m[9] = m[9] * factors.y;
    m[2] = m[2] * factors.z;
    m[6] = m[6] * factors.z;
    m[10] = m[10] * factors.z;
    return *this;
}

 
 
Mat4& Mat4::setTranspose(const Mat4& source)
{
    m[0] = source.m[0];
    m[1] = source.m[4];
    m[2] = source.m[8];
    m[3] = source.m[12];
    m[4] = source.m[1];
    m[5] = source.m[5];
    m[6] = source.m[9];
    m[7] = source.m[13];
    m[8] = source.m[2];
    m[9] = source.m[6];
    m[10] = source.m[10];
    m[11] = source.m[14];
    m[12] = source.m[3];
    m[13] = source.m[7];
    m[14] = source.m[11];
    m[15] = source.m[15];
    return *this;
}

 
 
const Mat4& Mat4::getTexScaleBias()
/* RECON: unverified 33:60059 */ {
    static const MatrixValue scalebias(
        MatrixRow(0.5f, 0.0f, 0.0f, 0.0f),
        MatrixRow(0.0f, -0.5f, 0.0f, 0.0f),
        MatrixRow(0.0f, 0.0f, 1.0f, 0.0f),
        MatrixRow(0.5f, 0.5f, 0.0f, 1.0f));
    return scalebias.value;
}

 
 
int calcProjectionMatrix(Mat4& m, float fov, float aspectScale,
                         float nearDistance, float farDistance)
{
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float distance=((float)((((farDistance))-((nearDistance)))));
    if ((((distance))<((FLT_EPSILON)))) return -20000;
    const float half=((float)((((fov))*((0.5f)))));
    const float sine=sinf(half);  
    const float cosine=(cosf(half));  
    const float depth=(((farDistance))/((distance)));
    const float cotangent=((cosine)/((sine)));
    const float x=((cotangent)*((aspectScale)));
    if (depth == 1.0f)
    {
        setMatrixRows(m,
                      MatrixRow(x, 0.0f, 0.0f, 0.0f),
                      MatrixRow(0.0f, cotangent, 0.0f, 0.0f),
                      MatrixRow(0.0f, 0.0f, 1.0f, 1.0f),
                      MatrixRow(0.0f, 0.0f, -nearDistance, 0.0f));
    }
    else
    {
        setMatrixRows(m,
                      MatrixRow(x, 0.0f, 0.0f, 0.0f),
                      MatrixRow(0.0f, cotangent, 0.0f, 0.0f),
                      MatrixRow(0.0f, 0.0f, depth, 1.0f),
                      MatrixRow(0.0f, 0.0f, -depth * nearDistance, 0.0f));
    }
    return 0;
#else
    const float distance = farDistance - nearDistance;
    if (distance < FLT_EPSILON)
        return -20000;

    const float halfAngle = fov * 0.5f;
    float sine, cosine;
    matrixSineCosine(halfAngle, sine, cosine);
    const float cotangent = cosine / sine;
    const float depth = farDistance / distance;
    const float x = cotangent * aspectScale;
    if (depth == 1.0f)
    {
        const Mat4 result = {{x, 0.0f, 0.0f, 0.0f,
                              0.0f, cotangent, 0.0f, 0.0f,
                              0.0f, 0.0f, 1.0f, 1.0f,
                              0.0f, 0.0f, -nearDistance, 0.0f}};
        m = result;
    }
    else
    {
        const Mat4 result = {{x, 0.0f, 0.0f, 0.0f,
                              0.0f, cotangent, 0.0f, 0.0f,
                              0.0f, 0.0f, depth, 1.0f,
                              0.0f, 0.0f, -depth * nearDistance, 0.0f}};
        m = result;
    }
    return 0;
#endif
}

 
static int stub_17(int*) /* RECON: stub 33:49906 */ { int a[40]; a[0] = 0; a[1] = 0; stub_17(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_17(a); } return x+y+z; }  
Mat4& calcRotationMatrixFromAllVectors(Mat4& m, const Vec3& forward, const Vec3& up,
                                       const Vec3& right, const Vec3& eye)
{
#if DEDICATED && !defined(_MSC_VER)
     
    
    m.m[0]=right.x; m.m[4]=right.y; m.m[8]=right.z;
    m.m[12]=eyeOffset(eye, right);
    m.m[1]=up.x; m.m[5]=up.y; m.m[9]=up.z;
    m.m[13]=eyeOffset(eye, up);
    m.m[2]=forward.x; m.m[6]=forward.y; m.m[10]=forward.z;
    const float z=eyeOffset(eye, forward);
    m.m[11]=m.m[7]=m.m[3]=0;
    m.m[15]=1;
    m.m[14]=((float)(z));
    return m;
#else
    m.m[0] = right.x;
    m.m[4] = right.y;
    m.m[8] = right.z;
    m.m[12] = -(eye.x * right.x + eye.y * right.y + eye.z * right.z);
    m.m[1] = up.x;
    m.m[5] = up.y;
    m.m[9] = up.z;
    m.m[13] = -(eye.x * up.x + eye.y * up.y + eye.z * up.z);
    m.m[2] = forward.x;
    m.m[6] = forward.y;
    m.m[10] = forward.z;
    const float z = -(eye.x * forward.x + eye.y * forward.y + eye.z * forward.z);
    m.m[3] = m.m[7] = m.m[11] = 0.0f;
    m.m[15] = 1.0f;
    m.m[14] = z;
    return m;
#endif
}

namespace {

const float s_degreesToRadians = 0.0174532924f;  
float s_radiansToDegrees = 57.2957764f;

struct Rotation3
{
    float m[9];
};

Rotation3 identityRotation()
/* RECON: unverified */ {
    Rotation3 result = {
        1.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 1.0f
    };
    return result;
}

Rotation3 multiply(const Rotation3& lhs, const Rotation3& rhs)
/* RECON: unverified */ {
    Rotation3 result;
#if DEDICATED && !defined(_MSC_VER)
    for (int row = 0; row != 3; ++row)
    {
        for (int column = 0; column != 3; ++column)
        {
#if DEDICATED && !defined(_MSC_VER)
             
            
            result.m[row*3+column]=((float)((((((((lhs.m[row*3+1]))*((rhs.m[3+column]))))+((((lhs.m[row*3]))*((rhs.m[column]))))))+((((lhs.m[row*3+2]))*((rhs.m[6+column])))))));
#else
            result.m[row * 3 + column] =
                lhs.m[row * 3 + 0] * rhs.m[0 * 3 + column] +
                lhs.m[row * 3 + 1] * rhs.m[1 * 3 + column] +
                lhs.m[row * 3 + 2] * rhs.m[2 * 3 + column];
#endif
        }
    }
#else
     
    matrixarith::full3(result.m, lhs.m, rhs.m, true);
#endif
    return result;
}

 
 
bool hasDirection(float first, float second)
/* RECON: unverified */ {
    return !(fabsf(first) < FLT_EPSILON) || !(fabsf(second) < FLT_EPSILON);
}

float rotationArcTangentDegrees(float y, float x)
/* RECON: unverified */ {
#if !DEDICATED || defined(_WIN32)
     
     
    return ((float)(((bf2x87::arcTangentOperand((y), (x)))*(s_radiansToDegrees))));
#else
    return atan2f(y, x) * s_radiansToDegrees;
#endif
}

inline bool hasAxisDirection(float a, float b)
/* RECON: unverified */ {
    return !(fabsf(a) < FLT_EPSILON) || !(fabsf(b) < FLT_EPSILON);
}

inline float axisAngleDegrees(float y, float x, bool negative)
/* RECON: unverified */ {
    float value = atan2f(y, x);
    if (negative)
        value = -value;
    return value * s_radiansToDegrees;
}

float clampUnit(float value)
/* RECON: unverified */ {
    if (value < -1.0f)
        return -1.0f;
    if (value > 1.0f)
        return 1.0f;
    return value;
}

}  

 
 
void setRotationZXY(Mat4& matrix, float zDegrees, float xDegrees, float yDegrees)
/* RECON: different 33:55906 */ {
    Rotation3 rotateZ = identityRotation();
    Rotation3 rotateX = identityRotation();
    Rotation3 rotateY = identityRotation();
    unsigned int present = 0;

    if (zDegrees != 0.0f)
    {
        const float radians = zDegrees * s_degreesToRadians;
#if DEDICATED && !defined(_MSC_VER)
        const float sine = sinf(radians);  
        const float cosine = cosf(radians);  
#else
        float sine, cosine;
        matrixSineCosine(radians, sine, cosine);
#endif
        rotateZ.m[0] = cosine;
        rotateZ.m[1] = -sine;
        rotateZ.m[3] = sine;
        rotateZ.m[4] = cosine;
        present |= 1;
    }

    if (xDegrees != 0.0f)
    {
        const float radians = xDegrees * s_degreesToRadians;
#if DEDICATED && !defined(_MSC_VER)
        const float sine = sinf(radians);  
        const float cosine = cosf(radians);  
#else
        float sine, cosine;
        matrixSineCosine(radians, sine, cosine);
#endif
        rotateX.m[4] = cosine;
        rotateX.m[5] = -sine;
        rotateX.m[7] = sine;
        rotateX.m[8] = cosine;
        present |= 2;
    }

    if (yDegrees != 0.0f)
    {
        const float radians = yDegrees * s_degreesToRadians;
#if DEDICATED && !defined(_MSC_VER)
        const float sine = sinf(radians);  
        const float cosine = cosf(radians);  
#else
        float sine, cosine;
        matrixSineCosine(radians, sine, cosine);
#endif
        rotateY.m[0] = cosine;
        rotateY.m[2] = sine;
        rotateY.m[6] = -sine;
        rotateY.m[8] = cosine;
        present |= 4;
    }

    Rotation3 rotation;
    switch (present)
    {
    case 0: rotation = identityRotation(); break;
    case 1: rotation = rotateZ; break;
    case 2: rotation = rotateX; break;
    case 3: rotation = multiply(rotateZ, rotateX); break;
    case 4: rotation = rotateY; break;
    case 5: rotation = multiply(rotateZ, rotateY); break;
    case 6: rotation = multiply(rotateX, rotateY); break;
    default: rotation = multiply(rotateZ, multiply(rotateX, rotateY)); break;
    }

    matrix.m[0] = rotation.m[0];
    matrix.m[1] = rotation.m[1];
    matrix.m[2] = rotation.m[2];
    matrix.m[4] = rotation.m[3];
    matrix.m[5] = rotation.m[4];
    matrix.m[6] = rotation.m[5];
    matrix.m[8] = rotation.m[6];
    matrix.m[9] = rotation.m[7];
    matrix.m[10] = rotation.m[8];
}

 
 
 
 
 
void getRotationZXY(const Mat4& matrix, float& zDegrees, float& xDegrees, float& yDegrees)
/* RECON: different 33:20335 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float sine = matrix.m[9];
    if (sine < 1.0f)
    {
        if (sine > -1.0f)
        {
            if (fabsf(matrix.m[1]) < FLT_EPSILON &&
                fabsf(matrix.m[5]) < FLT_EPSILON)
                zDegrees = 0.0f;
            else
                zDegrees = atan2f(-matrix.m[1], matrix.m[5]) * s_radiansToDegrees;
         
            float argument = matrix.m[9];
            if (argument < -1.0f)
                argument = -1.0f;
            else if (argument > 1.0f)
                argument = 1.0f;
            xDegrees = asinf(argument) * s_radiansToDegrees;
            if (fabsf(matrix.m[8]) < FLT_EPSILON &&
                fabsf(matrix.m[10]) < FLT_EPSILON)
                yDegrees = 0.0f;
            else
                yDegrees = atan2f(-matrix.m[8], matrix.m[10]) * s_radiansToDegrees;
        }
        else
        {
            if (fabsf(matrix.m[2]) < FLT_EPSILON &&
                fabsf(matrix.m[0]) < FLT_EPSILON)
                zDegrees = 0.0f;
            else
                zDegrees = -atan2f(matrix.m[2], matrix.m[0]) * s_radiansToDegrees;
            xDegrees = -90.0f;
            yDegrees = 0.0f;
        }
    }
    else
    {
        if (fabsf(matrix.m[2]) < FLT_EPSILON &&
            fabsf(matrix.m[0]) < FLT_EPSILON)
            zDegrees = 0.0f;
        else
            zDegrees = atan2f(matrix.m[2], matrix.m[0]) * s_radiansToDegrees;
        xDegrees = 90.0f;
        yDegrees = 0.0f;
    }
#else
    const float sineX = matrix.m[9];

     
     
    if (!(sineX < 1.0f))
    {
        zDegrees = hasDirection(matrix.m[2], matrix.m[0])
            ? rotationArcTangentDegrees(matrix.m[2], matrix.m[0])
            : 0.0f;
        xDegrees = 90.0f;
        yDegrees = 0.0f;
        return;
    }

    if (sineX <= -1.0f)
    {
        zDegrees = hasDirection(matrix.m[2], matrix.m[0])
            ? -rotationArcTangentDegrees(matrix.m[2], matrix.m[0])
            : 0.0f;
        xDegrees = -90.0f;
        yDegrees = 0.0f;
        return;
    }

    zDegrees = hasDirection(matrix.m[1], matrix.m[5])
        ? rotationArcTangentDegrees(-matrix.m[1], matrix.m[5])
        : 0.0f;
#if !DEDICATED || defined(_WIN32)
     
    xDegrees = ((float)(((bf2x87::runtimeArcSine(clampUnit(sineX)))*(s_radiansToDegrees))));
#else
    xDegrees = asinf(clampUnit(sineX)) * s_radiansToDegrees;
#endif
    yDegrees = hasDirection(matrix.m[8], matrix.m[10])
        ? rotationArcTangentDegrees(-matrix.m[8], matrix.m[10])
        : 0.0f;
#endif
}


 

 
 
namespace {
float s_rotateXDegreesToRadians = 0.0174532924f;
}

Mat4& setRotateXDeg(Mat4& m, float degrees)
/* RECON: different 33:51970 */ {
    matrixRow(m, 0).set(1.0f, 0.0f, 0.0f, 0.0f);
    matrixRow(m, 1).set(0.0f, 1.0f, 0.0f, 0.0f);
    matrixRow(m, 2).set(0.0f, 0.0f, 1.0f, 0.0f);
    matrixRow(m, 3).set(0.0f, 0.0f, 0.0f, 1.0f);

    const float radians = degrees * s_rotateXDegreesToRadians;
#if DEDICATED && !defined(_MSC_VER)
    const float sine = sinf(radians);  
    const float cosine = cosf(radians);  
#else
    float sine, cosine;
    matrixSineCosine(radians, sine, cosine);
#endif

    m.m[5] = cosine;
    m.m[6] = sine;
    m.m[9] = -sine;
    m.m[10] = cosine;
    return m;
}


 

 
 
Mat4& setRotateYDeg(Mat4& m, float degrees)
/* RECON: different 33:35791 */ {
    matrixRow(m, 0).set(1.0f, 0.0f, 0.0f, 0.0f);
    matrixRow(m, 1).set(0.0f, 1.0f, 0.0f, 0.0f);
    matrixRow(m, 2).set(0.0f, 0.0f, 1.0f, 0.0f);
    matrixRow(m, 3).set(0.0f, 0.0f, 0.0f, 1.0f);

    const float radians = degrees * s_rotateXDegreesToRadians;
#if DEDICATED && !defined(_MSC_VER)
    const float sine = sinf(radians);  
    const float cosine = cosf(radians);  
#else
    float sine, cosine;
    matrixSineCosine(radians, sine, cosine);
#endif

    m.m[0] = cosine;
    m.m[2] = -sine;
    m.m[8] = sine;
    m.m[10] = cosine;
    return m;
}

 
 
 
Mat4& setRotateZDeg(Mat4& m, float degrees)
/* RECON: different 33:37332 */ {
    matrixRow(m, 0).set(1.0f, 0.0f, 0.0f, 0.0f);
    matrixRow(m, 1).set(0.0f, 1.0f, 0.0f, 0.0f);
    matrixRow(m, 2).set(0.0f, 0.0f, 1.0f, 0.0f);
    matrixRow(m, 3).set(0.0f, 0.0f, 0.0f, 1.0f);

    const float radians = degrees * s_rotateXDegreesToRadians;
#if DEDICATED && !defined(_MSC_VER)
    const float sine = sinf(radians);  
    const float cosine = cosf(radians);  
#else
    float sine, cosine;
    matrixSineCosine(radians, sine, cosine);
#endif

    m.m[0] = cosine;
    m.m[1] = -sine;
    m.m[4] = sine;
    m.m[5] = cosine;
    return m;
}

 
 
 
 
Mat4& Mat4::rotMult(const Mat4& lhs, const Mat4& rhs)
{
    m[0] = lhs.m[0] * rhs.m[0] + lhs.m[1] * rhs.m[4] + lhs.m[2] * rhs.m[8];
    m[4] = lhs.m[4] * rhs.m[0] + lhs.m[5] * rhs.m[4] + lhs.m[6] * rhs.m[8];
    m[8] = lhs.m[8] * rhs.m[0] + lhs.m[9] * rhs.m[4] + lhs.m[10] * rhs.m[8];
    m[1] = lhs.m[0] * rhs.m[1] + lhs.m[1] * rhs.m[5] + lhs.m[2] * rhs.m[9];
    m[5] = lhs.m[4] * rhs.m[1] + lhs.m[5] * rhs.m[5] + lhs.m[6] * rhs.m[9];
    m[9] = lhs.m[8] * rhs.m[1] + lhs.m[9] * rhs.m[5] + lhs.m[10] * rhs.m[9];
    m[2] = lhs.m[0] * rhs.m[2] + lhs.m[1] * rhs.m[6] + lhs.m[2] * rhs.m[10];
    m[6] = lhs.m[4] * rhs.m[2] + lhs.m[5] * rhs.m[6] + lhs.m[6] * rhs.m[10];
    m[10] = lhs.m[8] * rhs.m[2] + lhs.m[9] * rhs.m[6] + lhs.m[10] * rhs.m[10];
    return *this;
}

 
 
 
 
void setRotateAboutLine(Mat4& m, float degrees, const Vec3& axis) // [CHOSEN, not recovered] retain declared void return type
{
    Vec3 up(0.0f, 0.0f, 1.0f); // [CHOSEN, not recovered] construct initial up vector directly
    Vec3 line = axis; // [CHOSEN, not recovered] copy constructor fits three component loads
    if (fabsf(line.x) < 0.1f && fabsf(line.y) < 0.1f) // [CHOSEN, not recovered] retain existing tolerance for both comparisons
    {
        up.y = 1.0f; // [CHOSEN, not recovered] retain separate fallback component stores
        up.z = 0.0f; // [CHOSEN, not recovered] retain separate fallback component stores
    }

    Vec3 right; // [CHOSEN, not recovered] constructor supplies all three zero stores
    Vec3& forward = line; // [CHOSEN, not recovered] use line as mutable forward vector
    right.makeOrthonormalBasis(forward, up); // [CHOSEN, not recovered] use line as mutable forward vector

    MatrixValue basis(right, up, forward); // [CHOSEN, not recovered] local constructor for three basis vectors
    m.setInverse(basis.value); // [CHOSEN, not recovered] use matrix inside basis wrapper

    Mat4 rotation; // [CHOSEN, not recovered] local matrix for Z rotation
    MatrixRow* row = reinterpret_cast<MatrixRow*>(rotation.m); // [CHOSEN, not recovered] follow operator multiply row initialization
    for (int i = 3; i != -1; --i, ++row) // [CHOSEN, not recovered] follow operator multiply row initialization
        row->set(0.0f, 0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] follow operator multiply row initialization
    rotation.m[0] = rotation.m[5] = rotation.m[10] = rotation.m[15] = 1.0f; // [CHOSEN, not recovered] chained assignment for descending diagonal stores
    setRotateZDeg(rotation, degrees);

    m.rotMult(MatrixValue(m).value, rotation); // [CHOSEN, not recovered] copy matrix before rotation multiply
    m.mult(MatrixValue(m).value, basis.value); // [CHOSEN, not recovered] copy matrix before affine multiply
}

 
 
 
std::istream& operator>>(std::istream& in, Mat4& m)
/* RECON: unverified */ {
#if !DEDICATED
     
    Vec4 value(0.0f, 0.0f, 0.0f, 0.0f);
    char separator;
    for (int row = 0; row < 4; ++row)
    {
        in >> separator >> value >> separator;
        m.m[row * 4] = value.x;
        m.m[row * 4 + 1] = value.y;
        m.m[row * 4 + 2] = value.z;
        m.m[row * 4 + 3] = value.w;
    }
#else
    for (int row = 0; row < 4; ++row)
    {
        char sep = 0;
        float f = 0.0f;
        in >> sep;                           
        in >> f; in >> sep; m.m[row * 4 + 0] = f;
        in >> f; in >> sep; m.m[row * 4 + 1] = f;
        in >> f; in >> sep; m.m[row * 4 + 2] = f;
        in >> f;            m.m[row * 4 + 3] = f;
        in >> sep;                           
    }
#endif
    return in;
}

 
std::ostream& operator<<(std::ostream& out, const Mat4& m)
/* RECON: unverified */ {
    for (int row = 0; row < 4; ++row)
    {
        out << '[' << m.m[row * 4 + 0] << '/' << m.m[row * 4 + 1] << '/'
            << m.m[row * 4 + 2] << '/' << m.m[row * 4 + 3] << ']';
    }
    return out;
}


 
 
Mat4& calcLookAtMatrix(Mat4& m, const Vec3& eye, const Vec3& target, const Vec3& up) // [CHOSEN, not recovered] matrix address returned like rotation functions
/* RECON: different 33:19670 */ {
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retained existing platform split
    setMatrixRow(&m.m[0], 1.0f, 0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] row helper with inferred identity values
    setMatrixRow(&m.m[4], 0.0f, 1.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] row helper with inferred identity values
    setMatrixRow(&m.m[8], 0.0f, 0.0f, 1.0f, 0.0f); // [CHOSEN, not recovered] row helper with inferred identity values
    setMatrixRow(&m.m[12], 0.0f, 0.0f, 0.0f, 1.0f); // [CHOSEN, not recovered] row helper with inferred identity values

    const float* from = &eye.x; // [CHOSEN, not recovered] component pointers model direction temporary
    const float* to = &target.x; // [CHOSEN, not recovered] component pointers model direction temporary
    const Vec3 direction(to[0] - from[0], to[1] - from[1], to[2] - from[2]); // [CHOSEN, not recovered] component pointers model direction temporary
    float* const row = &m.m[8]; // [CHOSEN, not recovered] model temporary and three component stores
    const float* delta = &direction.x; // [CHOSEN, not recovered] copy all three coordinates before scaling
    const float x = delta[0], y = delta[1], z = delta[2]; // [CHOSEN, not recovered] copy all three coordinates before scaling
    row[0] = x; // [CHOSEN, not recovered] copy all three coordinates before scaling
    row[1] = y; // [CHOSEN, not recovered] copy all three coordinates before scaling
    row[2] = z; // [CHOSEN, not recovered] copy all three coordinates before scaling
    const float length = sqrtf(row[0] * row[0] + row[1] * row[1] + row[2] * row[2]); // [CHOSEN, not recovered] chosen component order for squared length
    if (length < FLT_EPSILON) // [CHOSEN, not recovered] tolerance follows nearby matrix tests
    {
        setMatrixRow(&m.m[0], 1.0f, 0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] row helper with inferred identity values
        setMatrixRow(&m.m[4], 0.0f, 1.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] row helper with inferred identity values
        setMatrixRow(&m.m[8], 0.0f, 0.0f, 1.0f, 0.0f); // [CHOSEN, not recovered] row helper with inferred identity values
        setMatrixRow(&m.m[12], 0.0f, 0.0f, 0.0f, 1.0f); // [CHOSEN, not recovered] row helper with inferred identity values
        return m; // [CHOSEN, not recovered] early return for short direction
    }

    const float inverse = 1.0f / length; // [CHOSEN, not recovered] assume reciprocal and in-place scaling
    Vec3& forward = *reinterpret_cast<Vec3*>(&m.m[8]); // [CHOSEN, not recovered] row reference form follows getTranslation
    forward.x *= inverse; // [CHOSEN, not recovered] assume reciprocal and in-place scaling
    forward.y *= inverse; // [CHOSEN, not recovered] assume reciprocal and in-place scaling
    forward.z *= inverse; // [CHOSEN, not recovered] assume reciprocal and in-place scaling

    const float* upAxis = &up.x; // [CHOSEN, not recovered] component pointer for successive up loads
    const float dot = forward.x * upAxis[0] + forward.y * upAxis[1] + forward.z * upAxis[2]; // [CHOSEN, not recovered] chosen operand order for dot product
    if (fabsf(dot - 1.0f) < FLT_EPSILON || fabsf(dot + 1.0f) < FLT_EPSILON) // [CHOSEN, not recovered] assume unit parallel tests and tolerance
        return m; // [CHOSEN, not recovered] assume unit parallel tests and tolerance

    float* const right = &m.m[0]; // [CHOSEN, not recovered] use first row for right axis
    right[0] = upAxis[1] * forward.z - upAxis[2] * forward.y; // [CHOSEN, not recovered] component order follows cross product stores
    right[1] = upAxis[2] * forward.x - upAxis[0] * forward.z; // [CHOSEN, not recovered] component order follows cross product stores
    right[2] = upAxis[0] * forward.y - upAxis[1] * forward.x; // [CHOSEN, not recovered] component order follows cross product stores
    const float rightSquare = right[0] * right[0] + right[1] * right[1] + right[2] * right[2]; // [CHOSEN, not recovered] chosen component order for squared length
    if (!(fabsf(rightSquare - 1.0f) < FLT_EPSILON)) // [CHOSEN, not recovered] assume unit and zero tests with tolerance
    {
        if (fabsf(rightSquare) < FLT_EPSILON) // [CHOSEN, not recovered] assume unit and zero tests with tolerance
            reinterpret_cast<Vec3*>(right)->set(0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] set matches three ordered zero stores
        else // [CHOSEN, not recovered] assume reciprocal and in-place scaling
        {
            const float k = 1.0f / sqrtf(rightSquare); // [CHOSEN, not recovered] assume reciprocal and in-place scaling
            right[0] *= k; // [CHOSEN, not recovered] assume reciprocal and in-place scaling
            right[1] *= k; // [CHOSEN, not recovered] assume reciprocal and in-place scaling
            right[2] *= k; // [CHOSEN, not recovered] assume reciprocal and in-place scaling
        }
    }

    float* const actualUp = &m.m[4]; // [CHOSEN, not recovered] address axes for second cross product
    actualUp[0] = forward.y * right[2] - forward.z * right[1]; // [CHOSEN, not recovered] component order follows cross product stores
    actualUp[1] = forward.z * right[0] - forward.x * right[2]; // [CHOSEN, not recovered] component order follows cross product stores
    actualUp[2] = forward.x * right[1] - forward.y * right[0]; // [CHOSEN, not recovered] component order follows cross product stores
    const float upSquare = actualUp[0] * actualUp[0] + actualUp[1] * actualUp[1] + actualUp[2] * actualUp[2]; // [CHOSEN, not recovered] chosen component order for squared length
#if defined(BF2_IMAGE_AIDLL) // [CHOSEN, not recovered] retain existing image-specific unit comparison
    const float difference = upSquare - 1.0f; // [CHOSEN, not recovered] retain existing image-specific unit comparison
    const float magnitude = float(upSquare); // [CHOSEN, not recovered] retain existing image-specific unit comparison
#else // [CHOSEN, not recovered] retain existing image-specific unit comparison
    const float difference = float(upSquare - 1.0f); // [CHOSEN, not recovered] retain existing image-specific unit comparison
    const float magnitude = upSquare; // [CHOSEN, not recovered] retain existing image-specific unit comparison
#endif // [CHOSEN, not recovered] retain existing image-specific unit comparison
    if (!(fabsf(difference) < FLT_EPSILON)) // [CHOSEN, not recovered] assume unit and zero tests with tolerance
    {
        if (fabsf(magnitude) < FLT_EPSILON) // [CHOSEN, not recovered] assume unit and zero tests with tolerance
            reinterpret_cast<Vec3*>(&m.m[4])->set(0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] set matches three ordered zero stores
        else // [CHOSEN, not recovered] assume reciprocal and in-place scaling
        {
            const float k = 1.0f / sqrtf(upSquare); // [CHOSEN, not recovered] assume reciprocal and in-place scaling
            actualUp[0] *= k; // [CHOSEN, not recovered] assume reciprocal and in-place scaling
            actualUp[1] *= k; // [CHOSEN, not recovered] assume reciprocal and in-place scaling
            actualUp[2] *= k; // [CHOSEN, not recovered] assume reciprocal and in-place scaling
        }
    }

    reinterpret_cast<Vec3*>(&m.m[12])->set(&eye.x); // [CHOSEN, not recovered] load all coordinates before copying
#else // [CHOSEN, not recovered] retained alternate build outside this listing
    float* f = m.m; // [CHOSEN, not recovered] retained alternate build outside this listing
    for (int i = 0; i < 16; ++i) // [CHOSEN, not recovered] retained alternate build outside this listing
        f[i] = 0.0f; // [CHOSEN, not recovered] retained alternate build outside this listing
    f[0] = 1.0f; f[5] = 1.0f; f[10] = 1.0f; f[15] = 1.0f; // [CHOSEN, not recovered] retained alternate build outside this listing

    const float fy = target.y - eye.y; // [CHOSEN, not recovered] retained alternate build outside this listing
    const float fz = target.z - eye.z; // [CHOSEN, not recovered] retained alternate build outside this listing
    const float fx = target.x - eye.x; // [CHOSEN, not recovered] retained alternate build outside this listing
    f[8] = fx; f[9] = fy; f[10] = fz; // [CHOSEN, not recovered] retained alternate build outside this listing
    const float len = sqrtf(fz * fz + fy * fy + fx * fx); // [CHOSEN, not recovered] retained alternate build outside this listing
    if (len >= FLT_EPSILON) // [CHOSEN, not recovered] retained alternate build outside this listing
    {
        const float inv = 1.0f / len; // [CHOSEN, not recovered] retained alternate build outside this listing
        f[8] = f[8] * inv; // [CHOSEN, not recovered] retained alternate build outside this listing
        f[9] = f[9] * inv; // [CHOSEN, not recovered] retained alternate build outside this listing
        f[10] = inv * f[10]; // [CHOSEN, not recovered] retained alternate build outside this listing
        const float d = f[9] * up.y + f[8] * up.x + f[10] * up.z; // [CHOSEN, not recovered] retained alternate build outside this listing
        if (fabsf(d - 1.0f) >= FLT_EPSILON && fabsf(d + 1.0f) >= FLT_EPSILON) // [CHOSEN, not recovered] retained alternate build outside this listing
        {
             
            f[0] = up.y * f[10] - up.z * f[9]; // [CHOSEN, not recovered] retained alternate build outside this listing
            f[1] = up.z * f[8] - f[10] * up.x; // [CHOSEN, not recovered] retained alternate build outside this listing
            f[2] = f[9] * up.x - up.y * f[8]; // [CHOSEN, not recovered] retained alternate build outside this listing
            float lenSq = f[1] * f[1] + f[0] * f[0] + f[2] * f[2]; // [CHOSEN, not recovered] retained alternate build outside this listing
            if (fabsf(lenSq - 1.0f) >= FLT_EPSILON) // [CHOSEN, not recovered] retained alternate build outside this listing
            {
                if (fabsf(lenSq) >= FLT_EPSILON) // [CHOSEN, not recovered] retained alternate build outside this listing
                {
                    const float k = 1.0f / sqrtf(lenSq); // [CHOSEN, not recovered] retained alternate build outside this listing
                    f[0] = f[0] * k; // [CHOSEN, not recovered] retained alternate build outside this listing
                    f[1] = f[1] * k; // [CHOSEN, not recovered] retained alternate build outside this listing
                    f[2] = k * f[2]; // [CHOSEN, not recovered] retained alternate build outside this listing
                }
                else // [CHOSEN, not recovered] retained alternate build outside this listing
                {
                    f[0] = 0.0f; f[1] = 0.0f; f[2] = 0.0f; // [CHOSEN, not recovered] retained alternate build outside this listing
                }
            }
             
            f[4] = f[9] * f[2] - f[1] * f[10]; // [CHOSEN, not recovered] retained alternate build outside this listing
            f[5] = f[0] * f[10] - f[2] * f[8]; // [CHOSEN, not recovered] retained alternate build outside this listing
            f[6] = f[8] * f[1] - f[9] * f[0]; // [CHOSEN, not recovered] retained alternate build outside this listing
            lenSq = f[4] * f[4] + f[5] * f[5] + f[6] * f[6]; // [CHOSEN, not recovered] retained alternate build outside this listing
            if (fabsf(lenSq - 1.0f) >= FLT_EPSILON) // [CHOSEN, not recovered] retained alternate build outside this listing
            {
                if (fabsf(lenSq) >= FLT_EPSILON) // [CHOSEN, not recovered] retained alternate build outside this listing
                {
                    const float k = 1.0f / sqrtf(lenSq); // [CHOSEN, not recovered] retained alternate build outside this listing
                    f[4] = f[4] * k; // [CHOSEN, not recovered] retained alternate build outside this listing
                    f[5] = f[5] * k; // [CHOSEN, not recovered] retained alternate build outside this listing
                    f[6] = k * f[6]; // [CHOSEN, not recovered] retained alternate build outside this listing
                }
                else // [CHOSEN, not recovered] retained alternate build outside this listing
                {
                    f[4] = 0.0f; f[5] = 0.0f; f[6] = 0.0f; // [CHOSEN, not recovered] retained alternate build outside this listing
                }
            }
            f[12] = eye.x; f[13] = eye.y; f[14] = eye.z; // [CHOSEN, not recovered] retained alternate build outside this listing
        }
    }
    else // [CHOSEN, not recovered] retained alternate build outside this listing
    {
        for (int i = 0; i < 16; ++i) // [CHOSEN, not recovered] retained alternate build outside this listing
            f[i] = 0.0f; // [CHOSEN, not recovered] retained alternate build outside this listing
        f[0] = 1.0f; f[5] = 1.0f; f[10] = 1.0f; f[15] = 1.0f; // [CHOSEN, not recovered] retained alternate build outside this listing
    }
#endif // [CHOSEN, not recovered] retained alternate build outside this listing
    return m; // [CHOSEN, not recovered] follow reference return of rotation functions
}

}  
}  
