/* RECON: partial 33:3794 */ #line 1 "Math/Frustum.cpp"
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../Platform/NumericPolicyCheck.h"
#endif

 

#if !defined(_MSC_VER)
#include "../Platform/X87Compat.h"
#endif
#include "Frustum.h"
#include "PortableX87.h"
#include "FrustumPerspectiveArithmetic.h"
#include "../Core/Debug.h"

#include <cfloat>
#include <cmath>
#include <cstring>
 
#include <iostream>

namespace dice {
namespace hfe {

namespace {
 
 
inline void normalizePlaneNormal(Vec3& n)
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
    frustum_perspective_arithmetic::normalize(n);
#else
    const float lengthSq = n.z * n.z + n.y * n.y + n.x * n.x;
    if (std::fabs(lengthSq - 1.0f) >= 1.1920929e-07f)
    {
        if (std::fabs(lengthSq) >= 1.1920929e-07f)
        {
            const float inv = 1.0f / std::sqrt(lengthSq);
            n.x *= inv; n.y *= inv; n.z *= inv;
        }
        else
        {
            n.x = 0.0f; n.y = 0.0f; n.z = 0.0f;
        }
    }
#endif
}

inline float pairLength(const Plane3& p, const Plane3& q)
/* RECON: unverified */ {
    const float x = p.d * p.normal.x + q.d * q.normal.x;
    const float y = p.d * p.normal.y + q.d * q.normal.y;
    const float z = p.d * p.normal.z + q.d * q.normal.z;
    return std::sqrt(x * x + y * y + z * z);
}
}  

 
 
 
 
Frustum::Frustum()
/* RECON: different 33:48005 */ {
    for (int i = 0; i < 6; ++i)
    {
        m_planes[i].normal.x = m_planes[i].normal.y = m_planes[i].normal.z = 0.0f;
    }
    for (int i = 0; i < 8; ++i)
    {
        m_corners[i].x = m_corners[i].y = m_corners[i].z = 0.0f;
        m_prevCorners[i].x = m_prevCorners[i].y = m_prevCorners[i].z = 0.0f;
    }
     
    for (int i = 0; i < 16; ++i)
        m_transformation.m[i] = 0.0f;
    m_transformation.m[15] = 1.0f;
    m_transformation.m[10] = 1.0f;
    m_transformation.m[5]  = 1.0f;
    m_transformation.m[0]  = 1.0f;
    m_center.x = m_center.y = m_center.z = 0.0f;
    m_cornersDirty = true;                                        
    m_type = 2;                                                   
}

 
Frustum& Frustum::operator=(const Frustum& other)
/* RECON: different 33:39504 */ {
    m_fov        = other.m_fov;
    m_aspect     = other.m_aspect;
    m_dword1D4   = other.m_dword1D4;
    m_dword1D8   = other.m_dword1D8;
    m_nearDist   = other.m_nearDist;
    m_farDist    = other.m_farDist;
    m_type       = other.m_type;
    m_transformation = other.m_transformation;
    reSetup();
    return *this;
}

 
void Frustum::setPerspective(float fov, float aspect, float nearDist, float farDist, const Mat4& m)
/* RECON: different 33:49068 */ {
#if DEDICATED && !defined(_MSC_VER)
    const float fovValue=(frustum_perspective_arithmetic::load(fov));
    const float aspectValue=(frustum_perspective_arithmetic::load(aspect));
    m_fov=((float)(fovValue));
    const float liveHalf=((fovValue)*((.5f)));
    m_aspect=((float)(aspectValue));
    const float nearCopy=frustum_perspective_arithmetic::load(nearDist);
    const float horizontal=((liveHalf)/(aspectValue));  
    m_nearDist=nearCopy;
    const float farCopy=frustum_perspective_arithmetic::load(farDist);
    m_type=0;
    m_farDist=farCopy;
    const float halfFovA=((float)(horizontal));  
    const float halfFov=((float)(liveHalf));  
#else
    m_fov = fov;                                                  
    const float halfFov = fov * 0.5f;
    m_aspect = aspect;                                            
    m_nearDist = nearDist;                                        
    m_type = 0;                                                   
    m_farDist = farDist;                                          
    const float halfFovA = halfFov / aspect;
#endif
#if DEDICATED && !defined(_MSC_VER)
    const float sinA = sinf(halfFovA);  
    const float cosA = cosf(halfFovA);  
    const float sinB = sinf(halfFov);  
    const float cosB = cosf(halfFov);  
#else
     
    float sinA, cosA, sinB, cosB;
    bf2x87::trig(halfFovA, sinA, cosA);
    bf2x87::trig(halfFov, sinB, cosB);
#endif

     
    m_planes[4].normal.x = 0.0f; m_planes[4].normal.y = 0.0f; m_planes[4].normal.z = -1.0f;
#if DEDICATED && !defined(_MSC_VER)
    m_planes[4].d=((float)(-(((((-1))*((nearDist))))+((0)))));
#else
    m_planes[4].d = -(-1.0f * nearDist + 0.0f);
#endif
    m_planes[5].normal.x = 0.0f; m_planes[5].normal.y = 0.0f; m_planes[5].normal.z = 1.0f;
#if DEDICATED && !defined(_MSC_VER)
    m_planes[5].d=((float)(-(((farDist))+((0)))));
#else
    m_planes[5].d = -(farDist + 0.0f);
#endif

     
    m_planes[0].normal.x = -cosA; m_planes[0].normal.y = 0.0f;  m_planes[0].normal.z = -sinA;
    normalizePlaneNormal(m_planes[0].normal);
    m_planes[0].d = -(m_planes[0].normal.y * 0.0f + m_planes[0].normal.x * 0.0f + m_planes[0].normal.z * 0.0f);
    m_planes[1].normal.x = cosA;  m_planes[1].normal.y = 0.0f;  m_planes[1].normal.z = -sinA;
    normalizePlaneNormal(m_planes[1].normal);
    m_planes[1].d = -(m_planes[1].normal.y * 0.0f + m_planes[1].normal.x * 0.0f + m_planes[1].normal.z * 0.0f);
    m_planes[2].normal.x = 0.0f;  m_planes[2].normal.y = cosB;  m_planes[2].normal.z = -sinB;
    normalizePlaneNormal(m_planes[2].normal);
    m_planes[2].d = -(m_planes[2].normal.y * 0.0f + m_planes[2].normal.x * 0.0f + m_planes[2].normal.z * 0.0f);
    m_planes[3].normal.x = 0.0f;  m_planes[3].normal.y = -cosB; m_planes[3].normal.z = -sinB;
    normalizePlaneNormal(m_planes[3].normal);
    m_planes[3].d = -(m_planes[3].normal.y * 0.0f + m_planes[3].normal.x * 0.0f + m_planes[3].normal.z * 0.0f);

     
    for (int i = 0; i < 6; ++i)
    {
        m_planes[i] = Plane3::transform(m_planes[i], m);
         
         
        unsigned int bits[3];
        std::memcpy(bits, &m_planes[i].normal, sizeof(bits));
        m_planeOutcodes[i] = static_cast<int>((bits[0] >> 31)
            | ((bits[1] >> 30) & 2u) | ((bits[2] >> 29) & 4u));
    }
#if DEDICATED && !defined(_MSC_VER)
    frustum_perspective_arithmetic::copy(m_transformation,m);
    frustum_perspective_arithmetic::center(m_center,m,nearDist,farDist);
#else
    m_transformation = m;                                         
     
    const float cy = 0.0f;
    const float cz = (nearDist + farDist) * 0.5f;
    m_center.x = m.m[4] * cy + m.m[0] * 0.0f + m.m[8] * cz + m.m[12];
    m_center.y = m.m[9] * cz + m.m[5] * cy + m.m[1] * 0.0f + m.m[13];
    m_center.z = cz * m.m[10] + cy * m.m[6] + 0.0f * m.m[2] + m.m[14];
#endif
    updateSecondarySizes();
}

 
 
 
void Frustum::setOrtho(float width, float height, float nearDist, float farDist, const Mat4& m)
/* RECON: different 33:49998 */ {
    m_dword1D4 = width;
    m_nearDist = nearDist;
    m_farDist = farDist;
    m_dword1D8 = height;
    m_type = 1;
    m_planes[0].normal.x = -1.0f; m_planes[0].normal.y = 0.0f; m_planes[0].normal.z = 0.0f;
    m_planes[0].d = -((-width * 0.5f) * -1.0f + 0.0f + 0.0f);
    m_planes[1].normal.x = 1.0f; m_planes[1].normal.y = 0.0f; m_planes[1].normal.z = 0.0f;
    m_planes[1].d = -(width * 0.5f + 0.0f + 0.0f);
    m_planes[3].normal.x = 0.0f; m_planes[3].normal.y = -1.0f; m_planes[3].normal.z = 0.0f;
    m_planes[3].d = -(0.0f + (-height * 0.5f) * -1.0f + 0.0f);
    m_planes[2].normal.x = 0.0f; m_planes[2].normal.y = 1.0f; m_planes[2].normal.z = 0.0f;
    m_planes[2].d = -(0.0f + height * 0.5f + 0.0f);
    m_planes[4].normal.x = 0.0f; m_planes[4].normal.y = 0.0f; m_planes[4].normal.z = -1.0f;
    m_planes[4].d = -(0.0f + nearDist * -1.0f);
    m_planes[5].normal.x = 0.0f; m_planes[5].normal.y = 0.0f; m_planes[5].normal.z = 1.0f;
    m_planes[5].d = -(0.0f + farDist);
    for (int i = 0; i < 6; ++i) {
        m_planes[i] = Plane3::transform(m_planes[i], m);
        unsigned int bits[3];
        std::memcpy(bits, &m_planes[i].normal, sizeof(bits));
        m_planeOutcodes[i] = static_cast<int>((bits[0] >> 31)
            | ((bits[1] >> 30) & 2u) | ((bits[2] >> 29) & 4u));
    }
    m_transformation = m;
     
     
     
     
     
#if defined(_MSC_VER) && defined(_M_IX86)
    const float half = 0.5f;
    float* radius = &m_boundingRadius;
    float* radiusSquared = &m_boundingRadiusSq;
    float* center = &m_center.x;
    const float* matrix = m.m;
    __asm {
        fld nearDist
        fadd farDist
        fmul half
        mov ecx, radius
        fst dword ptr [ecx]
        fld st(0)
        fmul st(0), st(1)
        mov ecx, radiusSquared
        fstp dword ptr [ecx]
        mov edx, center
        mov dword ptr [edx], 0
        mov dword ptr [edx+4], 0
        fstp dword ptr [edx+8]
        mov eax, matrix
        fld dword ptr [eax+40]
        fmul dword ptr [edx+8]
        fld dword ptr [eax+24]
        fmul dword ptr [edx+4]
        faddp st(1), st(0)
        fld dword ptr [eax+8]
        fmul dword ptr [edx]
        faddp st(1), st(0)
        fadd dword ptr [eax+56]
        fld dword ptr [eax+36]
        fmul dword ptr [edx+8]
        fld dword ptr [eax+20]
        fmul dword ptr [edx+4]
        faddp st(1), st(0)
        fld dword ptr [eax+4]
        fmul dword ptr [edx]
        faddp st(1), st(0)
        fadd dword ptr [eax+52]
        fld dword ptr [eax]
        fmul dword ptr [edx]
        fld dword ptr [eax+16]
        fmul dword ptr [edx+4]
        faddp st(1), st(0)
        fld dword ptr [eax+32]
        fmul dword ptr [edx+8]
        faddp st(1), st(0)
        fadd dword ptr [eax+48]
        fstp dword ptr [edx]
        fstp dword ptr [edx+4]
        fstp dword ptr [edx+8]
    }
#else
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
     
    const float midpoint = (static_cast<float>(nearDist) + farDist) * float(0.5f);
    m_boundingRadius = static_cast<float>(midpoint);
    m_boundingRadiusSq = static_cast<float>(midpoint * midpoint);
    m_center.x = m_center.y = 0.0f;
    m_center.z = ((float)(midpoint));  
    const float x = m_center.x, y = m_center.y, z = m_center.z;
    m_center.z = ((float)(m.m[10] * z + m.m[6] * y + m.m[2] * x + m.m[14]));  
    m_center.y = ((float)(m.m[9] * z + m.m[5] * y + m.m[1] * x + m.m[13]));  
    m_center.x = ((float)(m.m[0] * x + m.m[4] * y + m.m[8] * z + m.m[12]));  
#else
    const long double midpoint = (static_cast<long double>(nearDist) + farDist) * 0.5L;
    m_boundingRadius = static_cast<float>(midpoint);
    m_boundingRadiusSq = static_cast<float>(midpoint * midpoint);
    m_center.x = m_center.y = 0.0f;
    m_center.z = static_cast<float>(midpoint);
    const long double x = m_center.x, y = m_center.y, z = m_center.z;
    m_center.z = static_cast<float>(m.m[10] * z + m.m[6] * y + m.m[2] * x + m.m[14]);
    m_center.y = static_cast<float>(m.m[9] * z + m.m[5] * y + m.m[1] * x + m.m[13]);
    m_center.x = static_cast<float>(m.m[0] * x + m.m[4] * y + m.m[8] * z + m.m[12]);
#endif
#endif
    updateSecondarySizes();
}

 
void Frustum::expandToEncapsulate(const Frustum& other)
/* RECON: different 33:19919 */ {
    for (int i = 0; i < 6; ++i)
    {
        Plane3& plane = m_planes[i];
        float maximum = -FLT_MAX;
        float minimum = FLT_MAX;
        for (int j = 0; j < 8; ++j)
        {
            const Vec3& corner = other.m_corners[j];
            const float projection = plane.normal.x * corner.x + plane.normal.y * corner.y
                                   + plane.normal.z * corner.z;
            maximum = maximum > projection ? maximum : projection;
            minimum = minimum > projection ? projection : minimum;
        }
         
        plane.d = plane.d > 0.0f ? maximum : minimum;
    }
    m_dword1D4 = pairLength(m_planes[0], m_planes[1]);
    m_dword1D8 = pairLength(m_planes[2], m_planes[3]);
    m_farDist = pairLength(m_planes[5], m_planes[4]);
    m_transformation.m[12] -= m_planes[4].d * m_planes[4].normal.x;
    m_transformation.m[13] -= m_planes[4].d * m_planes[4].normal.y;
    m_transformation.m[14] -= m_planes[4].d * m_planes[4].normal.z;
    reSetup();
}

 
void Frustum::reSetup()
/* RECON: different 33:42344 */ {
    float scratch[84];
    (void)scratch;
    switch (m_type)
    {
    case 0:
        setPerspective(m_fov, m_aspect, m_nearDist, m_farDist, m_transformation);
        break;
    case 1:
        setOrtho(m_dword1D4, m_dword1D8, m_nearDist, m_farDist, m_transformation);
        break;
    }
}

 
void Frustum::setFov(float fov)
{
    m_fov = fov;
    reSetup();
}

 
void Frustum::transform(const Mat4& transformation)
/* RECON: different 33:64249 */ {
    m_transformation = transformation;
    reSetup();
}

 
void Frustum::setFarDist(float distance)
{
    m_farDist = distance;
    reSetup();
}

 
void Frustum::setNearDist(float distance)
{
    m_nearDist = distance;
    reSetup();
}

 
const Vec3& Frustum::getCornerForPlane(unsigned int corner, FrustumPlane plane) const
/* RECON: different 33:27500 */ {
    static const unsigned int corners[6][4] = {
        {5, 4, 0, 1}, {3, 2, 6, 7}, {0, 4, 6, 2},
        {5, 7, 3, 1}, {1, 0, 2, 3}, {7, 6, 4, 5}
    };
    if (static_cast<unsigned int>(plane) < 6 && corner < 4)
        return m_corners[corners[static_cast<unsigned int>(plane)][corner]];
    Debug(DebugTypeError, "Math/Frustum.cpp", 430, "") << "Invalid corner or plane.";
    return m_corners[1];
}

 
unsigned int Frustum::getOutcode(const Vec3& p) const
/* RECON: different 33:68233 */ {
    unsigned int result = 0;
    const int order[6] = {5, 4, 1, 0, 2, 3};
    for (int i = 0; i < 6; ++i)
    {
        const int index = order[i];
        const Plane3& plane = m_planes[index];
        if (plane.normal.x * p.x + plane.normal.y * p.y + plane.normal.z * p.z + plane.d > 0.0f)
            result |= 1u << index;
    }
    return result;
}

 
bool Frustum::inside(const Vec3& p) const
{
    const Plane3& p5 = m_planes[5];
    if (p5.normal.x * p.x + p5.normal.y * p.y + p5.normal.z * p.z + p5.d > 0.0f)
        return false;
    const Plane3& p4 = m_planes[4];
    if (p4.normal.x * p.x + p4.normal.y * p.y + p4.normal.z * p.z + p4.d > 0.0f)
        return false;
    const Plane3& p1 = m_planes[1];
    if (p1.normal.x * p.x + p1.normal.y * p.y + p1.normal.z * p.z + p1.d > 0.0f)
        return false;
    const Plane3& p0 = m_planes[0];
    if (p0.normal.x * p.x + p0.normal.y * p.y + p0.normal.z * p.z + p0.d > 0.0f)
        return false;
    const Plane3& p2 = m_planes[2];
    if (p2.normal.x * p.x + p2.normal.y * p.y + p2.normal.z * p.z + p2.d > 0.0f)
        return false;
    const Plane3& p3 = m_planes[3];
    if (p3.normal.x * p.x + p3.normal.y * p.y + p3.normal.z * p.z + p3.d > 0.0f)
        return false;
    return true;
}


 
 
bool Frustum::inside(const Vec3& p, float radius) const
{
    const Plane3& p5 = m_planes[5];
    if (p5.normal.x * p.x + p5.normal.y * p.y + p5.normal.z * p.z + p5.d > radius)
        return false;
    const Plane3& p4 = m_planes[4];
    if (p4.normal.x * p.x + p4.normal.y * p.y + p4.normal.z * p.z + p4.d > radius)
        return false;
    const Plane3& p1 = m_planes[1];
    if (p1.normal.x * p.x + p1.normal.y * p.y + p1.normal.z * p.z + p1.d > radius)
        return false;
    const Plane3& p0 = m_planes[0];
    if (p0.normal.x * p.x + p0.normal.y * p.y + p0.normal.z * p.z + p0.d > radius)
        return false;
    const Plane3& p2 = m_planes[2];
    if (p2.normal.x * p.x + p2.normal.y * p.y + p2.normal.z * p.z + p2.d > radius)
        return false;
    const Plane3& p3 = m_planes[3];
    if (p3.normal.x * p.x + p3.normal.y * p.y + p3.normal.z * p.z + p3.d > radius)
        return false;
    return true;
}


 
 

bool Frustum::inside(const Vec3& p, float radius, bool& fullyInside) const
/* RECON: different 33:10391 */ {
    const Plane3& pl4 = m_planes[4];
    const float d4 = pl4.normal.x * p.x + pl4.normal.y * p.y + pl4.normal.z * p.z + pl4.d;
    if (d4 > radius)
        return false;

    const Plane3& pl5 = m_planes[5];
    const float d5 = pl5.normal.x * p.x + pl5.normal.y * p.y + pl5.normal.z * p.z + pl5.d;
    if (d5 > radius)
        return false;

    const Plane3& pl0 = m_planes[0];
    const float d0 = pl0.normal.x * p.x + pl0.normal.y * p.y + pl0.normal.z * p.z + pl0.d;
    if (d0 > radius)
        return false;

    const Plane3& pl1 = m_planes[1];
    const float d1 = pl1.normal.x * p.x + pl1.normal.y * p.y + pl1.normal.z * p.z + pl1.d;
    if (d1 > radius)
        return false;

    const Plane3& pl2 = m_planes[2];
    const float d2 = pl2.normal.x * p.x + pl2.normal.y * p.y + pl2.normal.z * p.z + pl2.d;
    if (d2 > radius)
        return false;

    const Plane3& pl3 = m_planes[3];
    const float d3 = pl3.normal.x * p.x + pl3.normal.y * p.y + pl3.normal.z * p.z + pl3.d;
    if (d3 > radius)
        return false;

     
    const float sums[6] = { d0 + radius, d1 + radius, d4 + radius,
                            d5 + radius, d2 + radius, d3 + radius };
    unsigned int all = 0xFFFFFFFFu;
    for (int i = 0; i < 6; ++i)
    {
        unsigned int bits;
        std::memcpy(&bits, &sums[i], sizeof(bits));
        all &= bits;
    }
    fullyInside = (all >> 31) != 0;
    return true;
}

 
 
void Frustum::updateSecondarySizes()
/* RECON: different 33:65696 */ {
    recalcCorners();
    m_boundingRadiusSq = 0.0f;                                    
    float best = 0.0f;
    for (int i = 0; i < 8; ++i)
    {
        const float dx = m_center.x - m_corners[i].x;
        const float dy = m_center.y - m_corners[i].y;
        const float dz = m_center.z - m_corners[i].z;
        const float d = dz * dz + dy * dy + dx * dx;
        if (d > best)
        {
            m_boundingRadiusSq = d;
            best = d;
        }
    }
    m_boundingRadius = std::sqrt(best);                           
    for (int i = 7; i >= 0; --i)
        m_prevCorners[i] = m_corners[i];
    m_cornersDirty = false;                                       
}

 
 
void Frustum::recalcCorners()
/* RECON: different 33:44762 */ {
    m_corners[0] = intersect(m_planes[0], m_planes[2], m_planes[4]);
    m_corners[1] = intersect(m_planes[0], m_planes[3], m_planes[4]);
    m_corners[2] = intersect(m_planes[1], m_planes[2], m_planes[4]);
    m_corners[3] = intersect(m_planes[1], m_planes[3], m_planes[4]);
    m_corners[4] = intersect(m_planes[0], m_planes[2], m_planes[5]);
    m_corners[5] = intersect(m_planes[0], m_planes[3], m_planes[5]);
    m_corners[6] = intersect(m_planes[1], m_planes[2], m_planes[5]);
    m_corners[7] = intersect(m_planes[1], m_planes[3], m_planes[5]);
    m_boundingBox.m_min = m_corners[0];
    m_boundingBox.m_max = m_corners[1];
    m_boundingBox.m_derivedDataDirty = true;                     
    for (int i = 2; i < 8; ++i)
        m_boundingBox.expand(m_corners[i]);
}

}  
}  
