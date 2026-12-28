/* RECON: partial 33:3840 */ #line 1 "Math/Quat.cpp"
 
#include <iostream>
#include <cmath>           

#include "Quat.h"
#include "PortableX87.h"

#include <math.h>

#include "Mat4.h"
#include "../Platform/X87Compat.h"

namespace dice {
namespace hfe {

namespace {
const int nxt[3] = { 1, 2, 0 };
#if !DEDICATED
 
void sphericalWeights(float cosine, float t, float& first, float& second)
/* RECON: unverified */ {
    
    if (cosine >= 1.0f) cosine = 1.0f;
    if (!(cosine >= -1.0f)) cosine = -1.0f;
#if defined(_MSC_VER) && defined(_M_IX86) && !defined(BF2X87_CLIENT_FLOAT)
    float storedTheta, inverseSine;
    const float one = 1.0f;
    float* firstDestination = &first;
    float* secondDestination = &second;
     
    __asm {
        fld cosine
        fld1
        fadd st(0), st(1)
        fld1
        fsub st(0), st(2)
        fmulp st(1), st(0)
        fsqrt
        fxch st(1)
        fpatan
        fst storedTheta
        fsin
        fdivr one
        fstp inverseSine
        fld1
        fsub t
        fmul storedTheta
        fsin
        fmul inverseSine
        mov eax, firstDestination
        fstp qword ptr [eax]
        fld storedTheta
        fmul t
        fsin
        fmul inverseSine
        mov eax, secondDestination
        fstp qword ptr [eax]
    }
#else
    const Operand theta = runtimeArcCosine(cosine);
    const float storedTheta = ((float)(theta));
    const float inverseSine = ((float)(((1.0f)/((theta)))));
    first = (((((((1.0f)-(t)))*(storedTheta))))*(inverseSine));
    second = (((((storedTheta)*(t))))*(inverseSine));
#endif
}
#endif
#if DEDICATED && !defined(_MSC_VER)
 
float quaternionRoot(float value)
/* RECON: unverified */ {
    const __typeof__(sqrtf(value)) root = sqrtf(value);
    return ((root)!=(root)) ? (::sqrtf(((float)(value)))) : root;
}

inline float slerpBlend(float first, float second, float scale0, float scale1)
/* RECON: unverified */ {
    return ((((first)*(scale0)))+(((second)*(scale1))));
}

struct LerpVec
{
    float x, y, z;

    LerpVec(float ix, float iy, float iz) : x(ix), y(iy), z(iz) /* RECON: unverified */ {}
};

inline LerpVec operator*(const LerpVec& v, float s)
/* RECON: unverified */ {
    return LerpVec(v.x * s, v.y * s, v.z * s);
}

inline LerpVec operator+(const LerpVec& a, const LerpVec& b)
/* RECON: unverified */ {
    return LerpVec(a.x + b.x, a.y + b.y, a.z + b.z);
}

inline LerpVec operator-(const LerpVec& a, const LerpVec& b)
/* RECON: unverified */ {
    return LerpVec(a.x - b.x, a.y - b.y, a.z - b.z);
}

inline float quatDot(const LerpVec& a, const LerpVec& b)
/* RECON: unverified */ {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
#endif
}  

 
void Quat::fromMat(const Mat4& m)
/* RECON: different 33:67483 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float trace=(((((m.m[0]))+((m.m[5]))))+((m.m[10])));
    if (((trace)>((0)))) {
        const float s=quaternionRoot(((trace)+((1))));
        const float t=(((0.5f))/(s));
        w=((float)((((0.5f))*(s))));
        x=((float)((((((m.m[9]))-((m.m[6]))))*(t))));
        y=((float)((((((m.m[2]))-((m.m[8]))))*(t))));
        z=((float)((((((m.m[4]))-((m.m[1]))))*(t))));
    } else {
        int i=m.m[5]>m.m[0] ? 1 : 0;
        if (m.m[10]>m.m[5*i]) i=2;
        const int j=nxt[i],k=nxt[j];
        float s=quaternionRoot((((((m.m[5*i]))-((((m.m[5*k]))+((m.m[5*j]))))))+((1))));
        float* const q=&x;
        q[i]=((float)(((s)*((0.5f)))));
        if (((fabsf(s))>((0x1p-22f)))) s=(((0x1p-1f))/(s));
        w=((float)((((((m.m[4*k+j]))-((m.m[4*j+k]))))*(s))));
        q[j]=((float)((((((m.m[4*i+j]))+((m.m[4*j+i]))))*(s))));
        q[k]=((float)((((((m.m[4*i+k]))+((m.m[4*k+i]))))*(s))));
    }
    const float length=quaternionRoot((((((((((w))*((w))))+((((x))*((x))))))+((((y))*((y))))))+((((z))*((z))))));
     
    if (!(((0x1p-23f))>(length))) {
        w=((float)((((w))/(length)))); x=((float)((((x))/(length))));
        y=((float)((((y))/(length)))); z=((float)((((z))/(length))));
    } else { w=1; x=0; y=0; z=0; }
#else
    const float trace = m.m[0] + m.m[5] + m.m[10];

    if (trace > 0.0f)
    {
        const float s = sqrtf(trace + 1.0f);
        const float t = 0.5f / s;
        w = 0.5f * s;
        x = (m.m[9] - m.m[6]) * t;
        y = (m.m[2] - m.m[8]) * t;
        z = t * (m.m[4] - m.m[1]);
    }
    else
    {
         
        int i = (m.m[5] > m.m[0]) ? 1 : 0;
        if (m.m[10] > m.m[5 * i])
            i = 2;
        const int j = nxt[i];
        const int k = nxt[j];

        float s = sqrtf(m.m[5 * i] - (m.m[5 * k] + m.m[5 * j]) + 1.0f);

        float* const q = &x;                                  
        q[i] = s * 0.5f;

         
         
        if (fabsf(s) > 0.00000023841858f)
            s = 0.5f / s;

        w    = (m.m[4 * k + j] - m.m[4 * j + k]) * s;
        q[j] = (m.m[4 * i + j] + m.m[4 * j + i]) * s;
        q[k] = s * (m.m[4 * i + k] + m.m[4 * k + i]);
    }

    const float length = sqrtf(w * w + x * x + y * y + z * z);
    if (length >= 0.00000011920929f)                          
    {
        w /= length;
        x /= length;
        y /= length;
        z /= length;
    }
    else
    {
        w = 1.0f;                                             
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
    }
#endif
}


 

void Quat::toMat(Mat4& out) const
/* RECON: different 33:54524 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float qx=(x),qy=(y),qz=(z),qw=(w);
    const float s=2.0f/(qx*qx + qy*qy + qz*qz + qw*qw);
    const float xs=((qx)*(s)),ys=((qy)*(s)),zs=((s)*(qz));
    const float xw=((qw)*(xs)),zz=((qz)*(zs)),yw=((qw)*(ys)),zw=((qw)*(zs));
    const float savedXw=((float)(xw)),savedYw=((float)(yw));
    const float xx=qx*xs, xy=qx*ys, yy=ys*qy, xz=qx*zs, yz=zs*qy;
    const float savedYy=((float)(yy));
    out.m[0]=((float)((((1))-(((yy)+(zz))))));
    out.m[4]=((float)(((xy)+(zw)))); out.m[1]=((float)(((xy)-(zw))));
    out.m[5]=((float)((((1))-(((zz)+(xx))))));
    out.m[8]=((float)(((xz)-((savedYw))))); out.m[9]=((float)((((savedXw))+(yz))));
    out.m[2]=((float)(((xz)+((savedYw))))); out.m[6]=((float)(((yz)-((savedXw)))));
    out.m[14]=0; out.m[13]=0; out.m[12]=0; out.m[15]=1;
    out.m[11]=0; out.m[7]=0;
    out.m[10]=((float)((((1))-(((xx)+((savedYy))))))); out.m[3]=0;
#else
     
    const float s = 2.0f / (y * y + x * x + z * z + w * w);

    const float xs = x * s, ys = y * s, zs = z * s;
    const float xx = x * xs, yy = y * ys, zz = z * zs;
    const float xy = x * ys, xz = x * zs, yz = z * ys;
    const float xw = w * xs, yw = w * ys, zw = w * zs;

    out.m[0]  = 1.0f - (yy + zz);
    out.m[1]  = xy - zw;
    out.m[2]  = xz + yw;
    out.m[3]  = 0.0f;

    out.m[4]  = xy + zw;
    out.m[5]  = 1.0f - (zz + xx);
    out.m[6]  = yz - xw;
    out.m[7]  = 0.0f;

    out.m[8]  = xz - yw;
    out.m[9]  = xw + yz;
    out.m[10] = 1.0f - (xx + yy);
    out.m[11] = 0.0f;

     
    out.m[12] = 0.0f;
    out.m[13] = 0.0f;
    out.m[14] = 0.0f;
    out.m[15] = 1.0f;
#endif
}


 

void Quat::slerp(const Quat& a, const Quat& b, float t)
/* RECON: different 33:20130 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    const LerpVec& av = *reinterpret_cast<const LerpVec*>(&a.x);
    const LerpVec& bv = *reinterpret_cast<const LerpVec*>(&b.x);
    const float dot = b.y * a.y + b.x * a.x + b.z * a.z + a.w * b.w;
    float scale0, scale1;

    if (dot < 0.0f)
    {
        if (dot + 1.0f > 0.000001)
        {
            float c = -dot;
            if (c < -1.0f) c = -1.0f;
            else if (c > 1.0f) c = 1.0f;
            const float theta = acosf(c);
            const float sinTheta = sinf(theta);
            scale0 = sinf((1.0f - t) * theta) / sinTheta;
            scale1 = sinf(t * theta) / sinTheta;
        }
        else
        {
            scale0 = 1.0f - t;
            scale1 = t;
        }
        w = a.w * scale0 - b.w * scale1;
        const LerpVec r = av * scale0 + bv * -scale1;
        x = r.x;
        y = r.y;
        z = r.z;
    }
    else
    {
        if (1.0f - dot > 0.000001)
        {
            float c = dot;
            if (c < -1.0f) c = -1.0f;
            else if (c > 1.0f) c = 1.0f;
            const float theta = acosf(c);
            const float sinTheta = sinf(theta);
            scale0 = sinf((1.0f - t) * theta) / sinTheta;
            scale1 = sinf(t * theta) / sinTheta;
        }
        else
        {
            scale0 = 1.0f - t;
            scale1 = t;
        }
     
     
        w = a.w * scale0 + b.w * scale1;
        const LerpVec r = av * scale0 + bv * scale1;
        x = r.x;
        y = r.y;
        z = r.z;
    }
#else
#if !DEDICATED
     
    
    const float dot = ((float)(((((((((b.z)*(a.z)))+(((b.y)*(a.y)))))+(((a.x)*(b.x)))))+(((b.w)*(a.w))))));
    float scale0, scale1;
    if (!(dot < 0.0f))
#else
    const float dot = b.y * a.y + b.x * a.x + b.z * a.z + a.w * b.w;

    float scale0;
    float scale1;

    if (dot >= 0.0f)
#endif
    {
#if !DEDICATED
         
        if (!((((1.0f)-(dot)))>((0.000001))))
#else
        if (1.0f - dot <= 0.000001f)
#endif
        {
            scale0 = 1.0f - t;                        
            scale1 = t;
        }
        else
        {
            float c = dot;
            if (dot < -1.0f)      c = -1.0f;          
            else if (dot > 1.0f)  c = 1.0f;

#if !DEDICATED
            sphericalWeights(c, t, scale0, scale1);
#else
            const float theta = acosf(c);
            const float sinTheta = sinf(theta);
            scale0 = sinf((1.0f - t) * theta) / sinTheta;
            scale1 = sinf(t * theta) / sinTheta;
#endif
        }

#if !DEDICATED
        w = ((float)(((((a.w)*(scale0)))+(((b.w)*(scale1))))));
        x = ((float)(((((a.x)*(scale0)))+(((b.x)*(scale1))))));
        y = ((float)(((((a.y)*(scale0)))+(((b.y)*(scale1))))));
        z = ((float)(((((a.z)*(scale0)))+(((b.z)*(scale1))))));
#else
        w = a.w * scale0 + b.w * scale1;
        x = a.x * scale0 + b.x * scale1;
        y = a.y * scale0 + b.y * scale1;
        z = a.z * scale0 + b.z * scale1;
#endif
    }
    else
    {
         
#if !DEDICATED
         
        if (!((((dot)+(1.0f)))>((0.000001))))
#else
        if (dot + 1.0f <= 0.000001f)
#endif
        {
            scale0 = 1.0f - t;
            scale1 = t;
        }
        else
        {
            float c = -dot;
            if (c < -1.0f)      c = -1.0f;
            else if (c > 1.0f)  c = 1.0f;

#if !DEDICATED
            sphericalWeights(c, t, scale0, scale1);
#else
            const float theta = acosf(c);
            const float sinTheta = sinf(theta);
            scale0 = sinf((1.0f - t) * theta) / sinTheta;
            scale1 = sinf(t * theta) / sinTheta;
#endif
        }

#if !DEDICATED
        w = ((float)(((((a.w)*(scale0)))-(((b.w)*(scale1))))));
        x = ((float)(((((a.x)*(scale0)))-(((b.x)*(scale1))))));
        y = ((float)(((((a.y)*(scale0)))-(((b.y)*(scale1))))));
        z = ((float)(((((a.z)*(scale0)))-(((b.z)*(scale1))))));
#else
        w = a.w * scale0 - b.w * scale1;
        x = a.x * scale0 - b.x * scale1;
        y = a.y * scale0 - b.y * scale1;
        z = a.z * scale0 - b.z * scale1;
#endif
    }
#endif
}

 
 
void Quat::lerp(const Quat& a, const Quat& b, float t)
{
#if DEDICATED && !defined(_MSC_VER)
     
    
    const LerpVec& av = *reinterpret_cast<const LerpVec*>(&a.x);
    const LerpVec& bv = *reinterpret_cast<const LerpVec*>(&b.x);
    if (quatDot(av, bv) < 0.0f)
    {
        const float scale = 1.0f - t;
        const LerpVec r = av * scale - bv * t;
        x = r.x;
        y = r.y;
        z = r.z;
        w = a.w * scale - b.w * t;
    }
    else
    {
        const float scale = 1.0f - t;
        const LerpVec r = av * scale + bv * t;
        x = r.x;
        y = r.y;
        z = r.z;
        w = a.w * scale + b.w * t;
    }
#else
    const float ax = a.x, ay = a.y, az = a.z;
    const float bx = b.x, by = b.y, bz = b.z;
    const float dot = ay * by + ax * bx + az * bz;
    const float scale = 1.0f - t;
    if (!(dot < 0.0f))
    {
        x = ax * scale + bx * t;
        y = ay * scale + by * t;
        z = az * scale + bz * t;
        w = a.w * scale + b.w * t;
    }
    else
    {
        x = ax * scale - bx * t;
        y = ay * scale - by * t;
        z = az * scale - bz * t;
        w = a.w * scale - b.w * t;
    }
#endif
}

}  
}  
