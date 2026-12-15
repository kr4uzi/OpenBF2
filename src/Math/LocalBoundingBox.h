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
    {
        m_min.x = m_min.y = m_min.z = 0.0f;
        m_max.x = m_max.y = m_max.z = 0.0f;
        m_radiusFromOrigin = 0.0f;
        m_radiusFromCentre = 0.0f;
        m_derivedDataDirty = true;
        m_size.x = m_size.y = m_size.z = 0.0f;
        m_centre.x = m_centre.y = m_centre.z = 0.0f;
    }

    void calcRadius()
    {

        using namespace bf2x87;

        Real maximum=wide(0);
        for (int i=0;i<8;++i) {
            const Real x=wide((i&4) ? m_max.x : m_min.x);
            const Real y=wide((i&2) ? m_max.y : m_min.y);
            const Real z=wide((i&1) ? m_max.z : m_min.z);
            const Real square=add(add(mul(x,x),mul(y,y)),mul(z,z));
            if (greater(square,maximum)) maximum=square;
        }
        m_radiusFromOrigin=store(rootFloat(maximum));
        const Real centreX=mul(add(wide(m_min.x),wide(m_max.x)),wide(0.5f));
        m_centre.x=store(centreX);
        m_centre.y=store(mul(add(wide(m_min.y),wide(m_max.y)),wide(0.5f)));
        m_centre.z=store(mul(wide(0.5f),add(wide(m_min.z),wide(m_max.z))));
        maximum=wide(0);
        for (int i=0;i<8;++i) {
            const Real x=sub(wide((i&4) ? m_max.x : m_min.x),centreX);
            const Real y=sub(wide((i&2) ? m_max.y : m_min.y),wide(m_centre.y));
            const Real z=sub(wide((i&1) ? m_max.z : m_min.z),wide(m_centre.z));
            store(x); store(y); store(z);
            const Real square=add(mul(z,z),add(mul(y,y),mul(x,x)));
            if (greater(square,maximum)) maximum=square;
        }
        m_radiusFromCentre=store(rootFloat(maximum));
        m_size.x=store(sub(wide(m_max.x),wide(m_min.x)));
        m_size.z=store(sub(wide(m_max.z),wide(m_min.z)));
        m_size.y=store(sub(wide(m_max.y),wide(m_min.y)));
        m_derivedDataDirty=false;
    }

    bool intersectSphere(const Vec3& centre, float radius) const
    {

        using namespace bf2x87;
        Real distance=wide(0);
        for (int i=0;i<3;++i) {
            const Real c=wide((&centre.x)[i]),lo=wide((&m_min.x)[i]),hi=wide((&m_max.x)[i]);
            if (greater(lo,c) || greater(c,hi)) {
                const Real delta=sub(c,greater(lo,c) ? lo : hi);
                distance=add(distance,mul(delta,delta));
            }
        }
        return greaterEqual(mul(wide(radius),wide(radius)),distance);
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
    {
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
    {
        if (m_derivedDataDirty)
            calcRadius();
        return m_size;
    }

    bool isInside(const Vec3& centre, float radius, const Vec3& ownerPosition,
                  const Mat4& ownerInverse) const
    {

        using namespace bf2x87;
        const Real dx=sub(wide(centre.x),wide(ownerPosition.x));
        const Real dy=sub(wide(centre.y),wide(ownerPosition.y));
        const Real dz=sub(wide(centre.z),wide(ownerPosition.z));
        const float* m=ownerInverse.m;
        const Real x=add(add(mul(wide(m[4]),dy),mul(wide(m[0]),dx)),mul(wide(m[8]),dz));
        const Real y=add(add(mul(wide(m[5]),dy),mul(wide(m[1]),dx)),mul(wide(m[9]),dz));
        const Real z=add(add(mul(wide(m[6]),dy),mul(wide(m[2]),dx)),mul(wide(m[10]),dz));
        store(x); store(y); store(z);
        const Real r=wide(radius);
        if (!greaterEqual(x,sub(wide(m_min.x),r))) return false;
        if (!greaterEqual(add(wide(m_max.x),r),x)) return false;
        if (!greaterEqual(y,sub(wide(m_min.y),r))) return false;
        if (!greaterEqual(add(wide(m_max.y),r),y)) return false;
        if (!greaterEqual(z,sub(wide(m_min.z),r))) return false;
        return greaterEqual(add(r,wide(m_max.z)),z);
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

typedef char check_sizeof_LocalBoundingBox_____0x3C[(sizeof(LocalBoundingBox) == 0x3C) ? 1 : -1];

}
}

#endif
