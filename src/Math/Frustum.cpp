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

inline Vec3 planeScaled(const Vec3& self, float scale)
/* RECON: unverified */ {
    Vec3 result(self.x * scale, self.y * scale, self.z * scale);
    return result;
}

inline Vec3 planePoint(const Plane3& plane) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    const float* v = &plane.normal.x;
    return Vec3(v[0] * v[3], v[1] * v[3], v[2] * v[3]);
}

inline Vec3 planeSum(const Vec3& self, const Vec3& rhs)
/* RECON: unverified */ {
    return Vec3(rhs.x + self.x, rhs.y + self.y, rhs.z + self.z);
}

inline float pairLength(const Plane3& p, const Plane3& q) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    const Vec3 sum = planePoint(p).plus(planePoint(q));
    return std::sqrt(sum.x * sum.x + sum.y * sum.y + sum.z * sum.z);
}
}  

 
 
 
 
Frustum::Frustum()
/* RECON: different 33:48005 */ {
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
        m_planes[i].transform(m_planes[i], m);
         
         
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

 
 
 
const Vec3& Frustum::getCornerForPlane(unsigned int corner, FrustumPlane plane) const // [CHOSEN, not recovered] placement to match scratch register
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

static inline void setOrthoPlane(Plane3& plane, const Vec3& normal, const Vec3& point) // [CHOSEN, not recovered] local substitute for missing plane setter
/* RECON: unverified */ { // [CHOSEN, not recovered] begin local plane setter
    float* n = &plane.normal.x; // [CHOSEN, not recovered] address plane normal as contiguous components
    n[0] = normal.x; // [CHOSEN, not recovered] copy first normal component through pointer
    n[1] = normal.y; // [CHOSEN, not recovered] copy second normal component through pointer
    n[2] = normal.z; // [CHOSEN, not recovered] copy third normal component through pointer
    plane.d = -(normal.x * point.x + normal.y * point.y + normal.z * point.z); // [CHOSEN, not recovered] dot product inferred from plane distances
} // [CHOSEN, not recovered] end local plane setter

static inline void setOrthoRow(float* row, float x, float y, float z, float w) // [CHOSEN, not recovered] group four matrix reads before stores
/* RECON: unverified */ { // [CHOSEN, not recovered] begin local row setter
    row[0] = x; // [CHOSEN, not recovered] first component through row pointer
    row[1] = y; // [CHOSEN, not recovered] second component through row pointer
    row[2] = z; // [CHOSEN, not recovered] third component through row pointer
    row[3] = w; // [CHOSEN, not recovered] fourth component through row pointer
} // [CHOSEN, not recovered] end local row setter

void Frustum::setOrtho(float width, float height, float nearDist, float farDist, const Mat4& m) // [CHOSEN, not recovered] keep reconstructed parameter names
{
    m_dword1D4 = width; // [CHOSEN, not recovered] retain offset based width name
    m_dword1D8 = height; // [CHOSEN, not recovered] retain offset based height name
    m_nearDist = nearDist; // [CHOSEN, not recovered] keep existing distance member name
    m_farDist = farDist; // [CHOSEN, not recovered] keep existing distance member name
    Plane3& left = m_planes[0]; // [CHOSEN, not recovered] name side planes like recalcCorners
    Plane3& right = m_planes[1]; // [CHOSEN, not recovered] bind right plane before type store
    m_type = 1; // [CHOSEN, not recovered] set type after distance members

    setOrthoPlane(left, Vec3(-1.0f, 0.0f, 0.0f), Vec3(-width * 0.5f, 0.0f, 0.0f)); // [CHOSEN, not recovered] infer left normal and half width
    setOrthoPlane(right, Vec3(1.0f, 0.0f, 0.0f), Vec3(width * 0.5f, 0.0f, 0.0f)); // [CHOSEN, not recovered] infer right point and half width
    setOrthoPlane(m_planes[3], Vec3(0.0f, -1.0f, 0.0f), Vec3(0.0f, -height * 0.5f, 0.0f)); // [CHOSEN, not recovered] infer bottom normal and half height
    setOrthoPlane(m_planes[2], Vec3(0.0f, 1.0f, 0.0f), Vec3(0.0f, height * 0.5f, 0.0f)); // [CHOSEN, not recovered] infer top point and half height
    setOrthoPlane(m_planes[4], Vec3(0.0f, 0.0f, -1.0f), Vec3(0.0f, 0.0f, nearDist)); // [CHOSEN, not recovered] infer near normal and point
    setOrthoPlane(m_planes[5], Vec3(0.0f, 0.0f, 1.0f), Vec3(0.0f, 0.0f, farDist)); // [CHOSEN, not recovered] infer far normal and point

    for (unsigned int i = 0; i < 6; ++i) // [CHOSEN, not recovered] choose unsigned for loop spelling
    {
        m_planes[i].transform(m_planes[i], m);
        const unsigned int* bits = reinterpret_cast<const unsigned int*>(&m_planes[i].normal.x); // [CHOSEN, not recovered] read sign bits like inside
        m_planeOutcodes[i] = ((bits[0] & 0x80000000u) >> 31) // [CHOSEN, not recovered] express outcode as one assignment
                           | ((bits[1] & 0x80000000u) >> 30) // [CHOSEN, not recovered] unsigned view of normal components
                           | ((bits[2] & 0x80000000u) >> 29); // [CHOSEN, not recovered] unsigned view of normal components
    }
    setOrthoRow(&m_transformation.m[0], m.m[0], m.m[1], m.m[2], m.m[3]); // [CHOSEN, not recovered] use local row setter
    setOrthoRow(&m_transformation.m[4], m.m[4], m.m[5], m.m[6], m.m[7]); // [CHOSEN, not recovered] use local row setter
    setOrthoRow(&m_transformation.m[8], m.m[8], m.m[9], m.m[10], m.m[11]); // [CHOSEN, not recovered] use local row setter
    setOrthoRow(&m_transformation.m[12], m.m[12], m.m[13], m.m[14], m.m[15]); // [CHOSEN, not recovered] use local row setter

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
#elif DEDICATED // [CHOSEN, not recovered] isolate dedicated build like setPerspective
    m_boundingRadius = (nearDist + farDist) * 0.5f; // [CHOSEN, not recovered] midpoint scale inferred from previous code
    m_boundingRadiusSq = m_boundingRadius * m_boundingRadius; // [CHOSEN, not recovered] reuse radius for square
    m_center.set(0.0f, 0.0f, m_boundingRadius); // [CHOSEN, not recovered] existing setter for local center
    const float x = m_center.x, y = m_center.y, z = m_center.z; // [CHOSEN, not recovered] cache coordinates before overwriting center
    const float outX = m.m[0] * x + m.m[4] * y + m.m[8] * z + m.m[12]; // [CHOSEN, not recovered] name first transformed coordinate
    const float outY = m.m[1] * x + m.m[5] * y + m.m[9] * z + m.m[13]; // [CHOSEN, not recovered] name second transformed coordinate
    const float outZ = m.m[2] * x + m.m[6] * y + m.m[10] * z + m.m[14]; // [CHOSEN, not recovered] name third transformed coordinate
    m_center.set(outX, outY, outZ); // [CHOSEN, not recovered] use Vec3 setter for result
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

 
void Frustum::updateSecondarySizes()
/* RECON: different 33:65696 */ {
    recalcCorners();
    m_boundingRadiusSq = 0.0f;
    const Vec3& center = m_center;
    float best = 0.0f;
    for (unsigned int i = 0; i < 8; ++i)
    {
        const Vec3 corner(m_corners[i].x, m_corners[i].y, m_corners[i].z);
        const Vec3 diff(center.x - corner.x, center.y - corner.y, center.z - corner.z);
        const float d = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
        if (d > best)
        {
            m_boundingRadiusSq = d;
            best = d;
        }
    }
    m_boundingRadius = std::sqrt(best);                           
    for (int i = 0; i < 8; ++i)
        m_prevCorners[i].set(m_corners[i].x, m_corners[i].y, m_corners[i].z);
    m_cornersDirty = false;                                       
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
    const Vec3 offset = planePoint(m_planes[4]);
    Vec3& translation = *reinterpret_cast<Vec3*>(&m_transformation.m[12]);
    translation.x -= offset.x;
    translation.y -= offset.y;
    translation.z -= offset.z;
    reSetup();
}

 
void Frustum::recalcCorners()
/* RECON: different 33:44762 */ {
    const Plane3& left = m_planes[0];
    const Plane3& right = m_planes[1];
    const Plane3& top = m_planes[2];
    const Plane3& bottom = m_planes[3];
    const Plane3& nearPlane = m_planes[4];
    const Plane3& farPlane = m_planes[5];
    Vec3& c0 = m_corners[0];
    c0 = intersect(left, top, nearPlane);
    Vec3& c1 = m_corners[1];
    c1 = intersect(left, bottom, nearPlane);
    Vec3& c2 = m_corners[2];
    c2 = intersect(right, top, nearPlane);
    Vec3& c3 = m_corners[3];
    c3 = intersect(right, bottom, nearPlane);
    Vec3& c4 = m_corners[4];
    c4 = intersect(left, top, farPlane);
    Vec3& c5 = m_corners[5];
    c5 = intersect(left, bottom, farPlane);
    Vec3& c6 = m_corners[6];
    c6 = intersect(right, top, farPlane);
    Vec3& c7 = m_corners[7];
    c7 = intersect(right, bottom, farPlane);
    LocalBoundingBox& box = m_boundingBox;
    const Vec3 first = m_corners[0];
    const Vec3 second = m_corners[1];
    box.m_min = first;
    box.m_max = second;
    box.m_derivedDataDirty = true;                     
    for (int i = 2; i < 8; ++i)
        box.expand(m_corners[i]);
}

 
void Frustum::reSetup()
{
    float scratch[80];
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

 
void Frustum::transform(const Mat4& transformation)
/* RECON: different 33:64249 */ {
    m_transformation = transformation;
    reSetup();
}

 
void Frustum::setFov(float fov)
{
    m_fov = fov;
    reSetup();
}

 
void Frustum::setNearDist(float distance)
{
    m_nearDist = distance;
    reSetup();
}

 
void Frustum::setFarDist(float distance)
{
    m_farDist = distance;
    reSetup();
}

 

 
static int stub_15(int*) /* RECON: stub 33:27500 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_15(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_15(a); } return x+y+z; }  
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
{
    float dist[6];

    const Plane3& pl4 = m_planes[4];
    dist[2] = pl4.normal.x * p.x + pl4.normal.y * p.y + pl4.normal.z * p.z + pl4.d;
    if (dist[2] > radius)
        return false;

    const Plane3& pl5 = m_planes[5];
    dist[3] = pl5.normal.x * p.x + pl5.normal.y * p.y + pl5.normal.z * p.z + pl5.d;
    if (dist[3] > radius)
        return false;

    const Plane3& pl0 = m_planes[0];
    dist[0] = pl0.normal.x * p.x + pl0.normal.y * p.y + pl0.normal.z * p.z + pl0.d;
    if (dist[0] > radius)
        return false;

    const Plane3& pl1 = m_planes[1];
    dist[1] = pl1.normal.x * p.x + pl1.normal.y * p.y + pl1.normal.z * p.z + pl1.d;
    if (dist[1] > radius)
        return false;

    const Plane3& pl2 = m_planes[2];
    dist[4] = pl2.normal.x * p.x + pl2.normal.y * p.y + pl2.normal.z * p.z + pl2.d;
    if (dist[4] > radius)
        return false;

    const Plane3& pl3 = m_planes[3];
    dist[5] = pl3.normal.x * p.x + pl3.normal.y * p.y + pl3.normal.z * p.z + pl3.d;
    if (dist[5] > radius)
        return false;

    dist[0] += radius;
    dist[1] += radius;
    dist[2] += radius;
    dist[3] += radius;
    dist[4] += radius;
    dist[5] += radius;
    const unsigned int* bits = reinterpret_cast<const unsigned int*>(dist);
    const unsigned int all = bits[0] & bits[1] & bits[2] & bits[3] & bits[4] & bits[5];
    fullyInside = (all & 0x80000000u) != 0;
    return true;
}

 
 
unsigned int Frustum::getOutcode(const Vec3& p) const
{
    unsigned char result = 0;
    const Plane3& p5 = m_planes[5];
    if (p5.normal.x * p.x + p5.normal.y * p.y + p5.normal.z * p.z + p5.d > 0.0f)
        result |= 0x20;
    const Plane3& p4 = m_planes[4];
    if (p4.normal.x * p.x + p4.normal.y * p.y + p4.normal.z * p.z + p4.d > 0.0f)
        result |= 0x10;
    const Plane3& p1 = m_planes[1];
    if (p1.normal.x * p.x + p1.normal.y * p.y + p1.normal.z * p.z + p1.d > 0.0f)
        result |= 0x2;
    const Plane3& p0 = m_planes[0];
    if (p0.normal.x * p.x + p0.normal.y * p.y + p0.normal.z * p.z + p0.d > 0.0f)
        result |= 0x1;
    const Plane3& p2 = m_planes[2];
    if (p2.normal.x * p.x + p2.normal.y * p.y + p2.normal.z * p.z + p2.d > 0.0f)
        result |= 0x4;
    const Plane3& p3 = m_planes[3];
    if (p3.normal.x * p.x + p3.normal.y * p.y + p3.normal.z * p.z + p3.d > 0.0f)
        result |= 0x8;
    return result;
}

}  
}  
