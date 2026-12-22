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
    /* RECON: unverified */ {
        m_min.x = m_min.y = m_min.z = 0.0f;
        m_max.x = m_max.y = m_max.z = 0.0f;
        m_radiusFromOrigin = 0.0f;
        m_radiusFromCentre = 0.0f;
        m_derivedDataDirty = true;
        m_size.x = m_size.y = m_size.z = 0.0f;
        m_centre.x = m_centre.y = m_centre.z = 0.0f;
    }

     
    void calcRadius()
    /* RECON: different 33:34116 */ {
#if DEDICATED && !defined(_MSC_VER)
         
        
        
        float maximum=(0);
        for (int i=0;i<8;++i) {
            const float x=((i&4) ? m_max.x : m_min.x);
            const float y=((i&2) ? m_max.y : m_min.y);
            const float z=((i&1) ? m_max.z : m_min.z);
            const float square=((((((x)*(x)))+(((y)*(y)))))+(((z)*(z))));
            if (((square)>(maximum))) maximum=square;
        }
        m_radiusFromOrigin=((float)(sqrtf(maximum)));
        const float centreX=(((((m_min.x))+((m_max.x))))*((0.5f)));
        m_centre.x=((float)(centreX));
        m_centre.y=((float)((((((m_min.y))+((m_max.y))))*((0.5f)))));
        m_centre.z=((float)((((0.5f))*((((m_min.z))+((m_max.z)))))));
        maximum=(0);
        for (int i=0;i<8;++i) {
            const float x=((((i&4) ? m_max.x : m_min.x))-(centreX));
            const float y=((((i&2) ? m_max.y : m_min.y))-((m_centre.y)));
            const float z=((((i&1) ? m_max.z : m_min.z))-((m_centre.z)));
            ((float)(x)); ((float)(y)); ((float)(z));
            const float square=((((z)*(z)))+(((((y)*(y)))+(((x)*(x))))));
            if (((square)>(maximum))) maximum=square;
        }
        m_radiusFromCentre=((float)(sqrtf(maximum)));
        m_size.x=((float)((((m_max.x))-((m_min.x)))));
#if defined(BF2_IMAGE_AIDLL)
        m_size.y=((float)((((m_max.y))-((m_min.y)))));
        m_size.z=((float)((((m_max.z))-((m_min.z)))));
#else
        m_size.z=((float)((((m_max.z))-((m_min.z)))));
        m_size.y=((float)((((m_max.y))-((m_min.y)))));
#endif
        m_derivedDataDirty=false;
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
    /* RECON: unverified */ {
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
