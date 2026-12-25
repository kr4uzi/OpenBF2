/* RECON: partial */ #line 1 "Math/MatrixArithmetic.h"
 
#ifndef BF2_MATH_MATRIXARITHMETIC_H
#define BF2_MATH_MATRIXARITHMETIC_H

namespace dice { namespace hfe { namespace matrixarith {

 
 
template<unsigned int Size, unsigned int Terms>
inline float dot(const float* left, const float* right, unsigned int row, unsigned int column,
                 const unsigned char (&order)[Terms])
/* RECON: unverified */ {
    float value = left[row * Size + order[0]] * right[order[0] * Size + column];
    for (unsigned int i = 1; i < Terms; ++i)
        value = value + left[row * Size + order[i]] * right[order[i] * Size + column];
    return value;
}

 
inline void full4(float* out, const float* left, const float* right)
/* RECON: unverified */ {
    static const unsigned char order[16][4] = {
        {0,2,1,3}, {3,1,0,2}, {3,1,0,2}, {0,3,2,1},
        {1,2,3,0}, {1,0,3,2}, {1,0,3,2}, {2,1,0,3},
        {3,0,2,1}, {1,0,3,2}, {1,0,3,2}, {0,1,3,2},
        {2,1,3,0}, {0,3,2,1}, {0,3,2,1}, {2,3,1,0}
    };
    for (unsigned int column = 0; column < 4; ++column)
        for (unsigned int row = 0; row < 4; ++row)
            out[row * 4 + column] = dot<4>(left, right, row, column, order[row * 4 + column]);
}

 
inline void affine4(float* out, const float* left, const float* right, bool rotationOnly)
/* RECON: unverified */ {
    static const unsigned char affineOrder[12][3] = {
        {0,1,2}, {1,0,2}, {0,2,1},
        {2,1,0}, {2,1,0}, {0,2,1},
        {2,1,0}, {2,1,0}, {0,2,1},
        {2,1,0}, {2,1,0}, {0,2,1}
    };
    static const unsigned char rotationZ[3][3] = {{0,1,2}, {2,1,0}, {2,1,0}};
    for (unsigned int column = 0; column < 3; ++column)
        for (unsigned int row = 0; row < (rotationOnly ? 3u : 4u); ++row)
        {
            const unsigned char (&order)[3] = rotationOnly && column == 2
                ? rotationZ[row] : affineOrder[row * 3 + column];
             
            float value = left[row * 4 + order[0]] * right[order[0] * 4 + column];
            for (unsigned int i = 1; i < 3; ++i)
                value = value + left[row * 4 + order[i]] * right[order[i] * 4 + column];
            if (row == 3)
                value = value + right[12 + column];
            out[row * 4 + column] = value;
        }
    if (!rotationOnly)
    {
        out[3] = out[7] = out[11] = 0.0f;
        out[15] = 1.0f;
    }
}

 
inline void returned4(float* out, const float* left, const float* right)
/* RECON: unverified */ {
    static const unsigned char order[16][4] = {
        {2,0,1,3}, {2,0,1,3}, {2,0,1,3}, {2,1,3,0},
        {3,2,1,0}, {3,2,1,0}, {3,2,1,0}, {2,0,3,1},
        {1,3,2,0}, {1,3,2,0}, {1,3,2,0}, {1,3,2,0},
        {3,2,1,0}, {3,2,1,0}, {3,2,1,0}, {2,0,1,3}
    };
    float result[16];
    for (int column = 3; column >= 0; --column)
        for (unsigned int row = 0; row < 4; ++row)
            result[column * 4 + row] = dot<4>(left, right, row, column, order[row * 4 + column]);
    for (unsigned int i = 0; i < 16; ++i)
        out[i] = result[i];
}

 
inline void full3(float* out, const float* left, const float* right, bool byValue)
/* RECON: unverified */ {
    static const unsigned char mutating[9][3] = {
        {0,1,2}, {1,2,0}, {0,1,2}, {1,0,2}, {2,1,0}, {2,1,0}, {1,0,2}, {2,1,0}, {2,1,0}
    };
    static const unsigned char returned[9][3] = {
        {0,2,1}, {2,1,0}, {0,2,1}, {2,1,0}, {2,1,0}, {2,1,0}, {1,2,0}, {1,0,2}, {1,2,0}
    };
    if (byValue)
    {
        for (int row = 2; row >= 0; --row)
            for (unsigned int column = 0; column < 3; ++column)
                out[row * 3 + column] = dot<3>(left, right, row, column, returned[row * 3 + column]);
    }
    else
    {
        for (unsigned int column = 0; column < 3; ++column)
            for (unsigned int row = 0; row < 3; ++row)
                out[row * 3 + column] = dot<3>(left, right, row, column, mutating[row * 3 + column]);
    }
}

}}}  
#endif
