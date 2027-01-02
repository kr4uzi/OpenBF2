/* RECON: partial */ #line 1 "Math/LocalBoundingBox.h"
 
 

 
 
 

#ifndef MATH_LOCALBOUNDINGBOX_H
#define MATH_LOCALBOUNDINGBOX_H

#include <cmath>
#include "Vec3.h"
#include "Mat4.h"        
#include "../Platform/X87Compat.h"

namespace dice {
namespace hfe {

struct Ray3;
class Frustum;
class BoundingBox;

struct LocalBoundingBox
{
     
     
    LocalBoundingBox()
        : m_min(),
          m_max(),
          m_radiusFromOrigin(0.0f),
          m_radiusFromCentre(0.0f),
          m_derivedDataDirty(true),
          m_size(),
          m_centre()
    /* RECON: unverified */ {
    }

     
    static Vec3 makeVector(const float& x, const float& y, const float& z) // [CHOSEN, not recovered] helper name and signature guessed
    /* RECON: unverified */ { // [CHOSEN, not recovered] body of guessed helper
        return Vec3(x, y, z); // [CHOSEN, not recovered] body of guessed helper
    } // [CHOSEN, not recovered] body of guessed helper

    Vec3 getCorner(int index) const // [CHOSEN, not recovered] helper name and signature guessed
    /* RECON: unverified */ { // [CHOSEN, not recovered] body of guessed helper
        switch (index) // [CHOSEN, not recovered] helper body, jump table in listing
        { // [CHOSEN, not recovered] body of guessed helper
        case 0: return makeVector(m_min.x, m_min.y, m_min.z); // [CHOSEN, not recovered] helper body, values from listing
        case 1: return makeVector(m_min.x, m_min.y, m_max.z); // [CHOSEN, not recovered] helper body, values from listing
        case 2: return makeVector(m_min.x, m_max.y, m_min.z); // [CHOSEN, not recovered] helper body, values from listing
        case 3: return makeVector(m_min.x, m_max.y, m_max.z); // [CHOSEN, not recovered] helper body, values from listing
        case 4: return makeVector(m_max.x, m_min.y, m_min.z); // [CHOSEN, not recovered] helper body, values from listing
        case 5: return makeVector(m_max.x, m_min.y, m_max.z); // [CHOSEN, not recovered] helper body, values from listing
        case 6: return makeVector(m_max.x, m_max.y, m_min.z); // [CHOSEN, not recovered] helper body, values from listing
        case 7: return makeVector(m_max.x, m_max.y, m_max.z); // [CHOSEN, not recovered] helper body, values from listing
        default: return Vec3(0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] helper body, values from listing
        } // [CHOSEN, not recovered] body of guessed helper
    } // [CHOSEN, not recovered] body of guessed helper

    static Vec3 addVectors(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper name and signature guessed
    /* RECON: unverified */ { // [CHOSEN, not recovered] body of guessed helper
        const float* p = &a.x; // [CHOSEN, not recovered] reads through a float pointer
        const float* q = &b.x; // [CHOSEN, not recovered] reads through a float pointer
        return Vec3(p[0] + q[0], p[1] + q[1], p[2] + q[2]); // [CHOSEN, not recovered] body of guessed helper
    } // [CHOSEN, not recovered] body of guessed helper

    static Vec3 subtractVectors(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper name and signature guessed
    /* RECON: unverified */ { // [CHOSEN, not recovered] body of guessed helper
        const float* p = &a.x; // [CHOSEN, not recovered] reads through a float pointer
        const float* q = &b.x; // [CHOSEN, not recovered] reads through a float pointer
        return Vec3(p[0] - q[0], p[1] - q[1], p[2] - q[2]); // [CHOSEN, not recovered] body of guessed helper
    } // [CHOSEN, not recovered] body of guessed helper

    static Vec3 scaleVector(const Vec3& v, float scale) // [CHOSEN, not recovered] helper name and signature guessed
    /* RECON: unverified */ { // [CHOSEN, not recovered] body of guessed helper
        const float* p = &v.x; // [CHOSEN, not recovered] reads through a float pointer
        return Vec3(p[0] * scale, p[1] * scale, p[2] * scale); // [CHOSEN, not recovered] body of guessed helper
    } // [CHOSEN, not recovered] body of guessed helper

    static void assignVector(Vec3& out, const Vec3& v) // [CHOSEN, not recovered] helper name and signature guessed
    /* RECON: unverified */ { // [CHOSEN, not recovered] body of guessed helper
        out.x = v.x; // [CHOSEN, not recovered] body of guessed helper
        out.y = v.y; // [CHOSEN, not recovered] body of guessed helper
        out.z = v.z; // [CHOSEN, not recovered] body of guessed helper
    } // [CHOSEN, not recovered] body of guessed helper

    void calcRadius()
    /* RECON: different 33:34116 */ {
#if DEDICATED && !defined(_MSC_VER)
         
        
        
        int i; // [CHOSEN, not recovered] one counter shared by both loops
        float maximum = 0.0f; // [CHOSEN, not recovered] one maximum shared by both loops
        for (i = 0; i < 8; ++i) // [CHOSEN, not recovered] loop form chosen, function not exact
        {
            const Vec3 corner = getCorner(i); // [CHOSEN, not recovered] helper name and local guessed
            const float square = corner.x * corner.x + corner.y * corner.y + corner.z * corner.z; // [CHOSEN, not recovered] loop form chosen, function not exact
            if (square > maximum) // [CHOSEN, not recovered] loop form chosen, function not exact
                maximum = square; // [CHOSEN, not recovered] loop form chosen, function not exact
        }
        m_radiusFromOrigin = sqrtf(maximum);
        maximum = 0.0f; // [CHOSEN, not recovered] one maximum shared by both loops
        assignVector(m_centre, scaleVector(addVectors(m_min, m_max), 0.5f)); // [CHOSEN, not recovered] guessed helpers, operation names chosen
        for (i = 0; i < 8; ++i) // [CHOSEN, not recovered] loop form chosen, function not exact
        {
            const Vec3 delta = subtractVectors(getCorner(i), m_centre); // [CHOSEN, not recovered] guessed helpers, listing takes member address
            const float square = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z; // [CHOSEN, not recovered] loop form chosen, function not exact
            if (square > maximum) // [CHOSEN, not recovered] loop form chosen, function not exact
                maximum = square; // [CHOSEN, not recovered] loop form chosen, function not exact
        }
        m_radiusFromCentre = sqrtf(maximum);
        assignVector(m_size, subtractVectors(m_max, m_min)); // [CHOSEN, not recovered] guessed helpers for assignment and difference
        m_derivedDataDirty = false;
#else
        float maxOrigin = 0.0f;
        for (int i = 0; i < 8; ++i)
        {
            const float x = (i & 1) ? m_max.x : m_min.x;
            const float y = (i & 2) ? m_max.y : m_min.y;
            const float z = (i & 4) ? m_max.z : m_min.z;
            const float d = x * x + y * y + z * z;
            if (d > maxOrigin) maxOrigin = d;
        }
        m_radiusFromOrigin = sqrtf(maxOrigin);
        m_centre.x = (m_min.x + m_max.x) * 0.5f;
        m_centre.y = (m_min.y + m_max.y) * 0.5f;
        m_centre.z = 0.5f * (m_min.z + m_max.z);
        float maxCentre = 0.0f;
        for (int i = 0; i < 8; ++i)
        {
            const float x = ((i & 1) ? m_max.x : m_min.x) - m_centre.x;
            const float y = ((i & 2) ? m_max.y : m_min.y) - m_centre.y;
            const float z = ((i & 4) ? m_max.z : m_min.z) - m_centre.z;
            const float d = z * z + y * y + x * x;
            if (d > maxCentre) maxCentre = d;
        }
        m_radiusFromCentre = sqrtf(maxCentre);
        m_size.x = m_max.x - m_min.x;
        m_size.y = m_max.y - m_min.y;
        m_size.z = m_max.z - m_min.z;
        m_derivedDataDirty = false;
#endif
    }

     
    bool intersectSphere(const Vec3& centre, float radius) const
    /* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
         
        
        float distance=(0);
        for (int i=0;i<3;++i) {
            const float c=((&centre.x)[i]),lo=((&m_min.x)[i]),hi=((&m_max.x)[i]);
            if (((lo)>(c)) || ((c)>(hi))) {
                const float delta=((c)-(((lo)>(c)) ? lo : hi));
                distance=((distance)+(((delta)*(delta))));
            }
        }
        return (((((radius))*((radius))))>=(distance));
#else
        float d2 = 0.0f;
        const float* p = &centre.x;
        const float* lo = &m_min.x;
        const float* hi = &m_max.x;
        for (int i = 0; i < 3; ++i)
        {
            if (lo[i] > p[i])
                d2 += (p[i] - lo[i]) * (p[i] - lo[i]);
            else if (p[i] > hi[i])
                d2 += (p[i] - hi[i]) * (p[i] - hi[i]);
        }
        return radius * radius >= d2;
#endif
    }

     
    void expand(const Vec3& p)
    {
        if (p.x > m_max.x) m_max.x = p.x;
        if (m_min.x > p.x) m_min.x = p.x;
        if (p.y > m_max.y) m_max.y = p.y;
        if (m_min.y > p.y) m_min.y = p.y;
        if (p.z > m_max.z) m_max.z = p.z;
        if (m_min.z > p.z) m_min.z = p.z;
        m_derivedDataDirty = true;               
    }
     
    void expand(float x, float y, float z)
    /* RECON: unverified */ {
        if (x > m_max.x) m_max.x = x;
        if (m_min.x > x) m_min.x = x;
        if (y > m_max.y) m_max.y = y;
        if (m_min.y > y) m_min.y = y;
        if (z > m_max.z) m_max.z = z;
        if (m_min.z > z) m_min.z = z;
        m_derivedDataDirty = true;
    }

    void expand(const BoundingBox& box);
     
    bool inside(const Frustum* frustum, const Mat4* transform, unsigned char mask) const;
    bool inside(const Frustum& frustum) const;
     
     
    int getMajorAxis() const;
    bool isInside(const Vec3& point, const Vec3& ownerPosition, const Mat4& ownerInverse) const;

     
    const Vec3& getSize()
    /* RECON: unverified */ {
        if (m_derivedDataDirty)
            calcRadius();
        return m_size;
    }

     
     
     
     
    bool isInside(const Vec3& centre, float radius, const Vec3& ownerPosition,
                  const Mat4& ownerInverse) const
    /* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
         
        
        const float dx=(((centre.x))-((ownerPosition.x)));
        const float dy=(((centre.y))-((ownerPosition.y)));
        const float dz=(((centre.z))-((ownerPosition.z)));
        const float* m=ownerInverse.m;
        const float x=(((((((m[4]))*(dy)))+((((m[0]))*(dx)))))+((((m[8]))*(dz))));
        const float y=(((((((m[5]))*(dy)))+((((m[1]))*(dx)))))+((((m[9]))*(dz))));
        const float z=(((((((m[6]))*(dy)))+((((m[2]))*(dx)))))+((((m[10]))*(dz))));
        ((float)(x)); ((float)(y)); ((float)(z));
        const float r=(radius);
        if (!((x)>=((((m_min.x))-(r))))) return false;
        if (!(((((m_max.x))+(r)))>=(x))) return false;
        if (!((y)>=((((m_min.y))-(r))))) return false;
        if (!(((((m_max.y))+(r)))>=(y))) return false;
        if (!((z)>=((((m_min.z))-(r))))) return false;
        return ((((r)+((m_max.z))))>=(z));
#else
        const float dx = centre.x - ownerPosition.x;
        const float dy = centre.y - ownerPosition.y;
        const float dz = centre.z - ownerPosition.z;
        const float* const m = ownerInverse.m;
        const float lx = m[4] * dy + m[0] * dx + m[8]  * dz;
        const float ly = m[9] * dz + (m[5] * dy + m[1] * dx);
        const float lz = dz * m[10] + dy * m[6] + dx * m[2];
        if (!(lx >= m_min.x - radius)) return false;
        if (!(m_max.x + radius >= lx)) return false;
        if (!(ly >= m_min.y - radius)) return false;
        if (!(m_max.y + radius >= ly)) return false;
        if (!(lz >= m_min.z - radius)) return false;
        return radius + m_max.z >= lz;
#endif
    }

     
     
    bool testIntersectWithOBB(const Mat4& thisTransform, const LocalBoundingBox& other,
                              const Mat4& otherTransform, const Vec3& grow) const;

     
     
    bool intersectRay(const Ray3& ray, Vec3& position, Vec3* normal) const;
    bool intersectRay(const Ray3& ray, const Mat4& transform,
                      Vec3& position, Vec3* normal) const;

    Vec3 m_min;                  
    Vec3 m_max;                  
    float m_radiusFromOrigin;    
    float m_radiusFromCentre;    
    bool m_derivedDataDirty;     
    Vec3 m_size;                 
    Vec3 m_centre;               
};



}  
}  

#endif  
