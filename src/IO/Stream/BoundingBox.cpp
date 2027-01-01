/* RECON: partial 33:3784 */ #line 1 "IO/Stream/BoundingBox.cpp"
 
#include "../../Math/BoundingBox.h"
#include "../../Math/LocalBoundingBox.h"
#include "../../Math/Frustum.h"

#include <cmath>
 
#include <iostream>

namespace dice {
namespace hfe {

 
static inline void setCorner(Vec3& corner, float x, float y, float z)
/* RECON: unverified */ {
    float* v = &corner.x;
    v[0] = x;
    v[1] = y;
    v[2] = z;
}

void BoundingBox::initWithLocalBoundingBox(const LocalBoundingBox& box)
{
    setCorner(m_corners[0], box.m_min.x, box.m_min.y, box.m_min.z);
    setCorner(m_corners[1], box.m_min.x, box.m_min.y, box.m_max.z);
    setCorner(m_corners[2], box.m_min.x, box.m_max.y, box.m_min.z);
    setCorner(m_corners[3], box.m_min.x, box.m_max.y, box.m_max.z);
    setCorner(m_corners[4], box.m_max.x, box.m_min.y, box.m_min.z);
    setCorner(m_corners[5], box.m_max.x, box.m_min.y, box.m_max.z);
    setCorner(m_corners[6], box.m_max.x, box.m_max.y, box.m_min.z);
    setCorner(m_corners[7], box.m_max.x, box.m_max.y, box.m_max.z);
}

 
void BoundingBox::transform(const Mat4& matrix)
{
    for (int i = 0; i < 8; ++i)
    {
        const float x = m_corners[i].x, y = m_corners[i].y, z = m_corners[i].z;
        const float tx = matrix.m[0] * x + matrix.m[4] * y + matrix.m[8] * z + matrix.m[12];
        const float ty = matrix.m[1] * x + matrix.m[5] * y + matrix.m[9] * z + matrix.m[13];
        const float tz = matrix.m[2] * x + matrix.m[6] * y + matrix.m[10] * z + matrix.m[14];
        m_corners[i].x = tx;
        m_corners[i].y = ty;
        m_corners[i].z = tz;
    }
}

 
bool BoundingBox::outside(const Frustum& frustum) const
{
    return !inside(frustum);
}

 
bool BoundingBox::inside(const Frustum& frustum) const
{
    for (int i = 0; i < 6; ++i)
    {
        const Plane3& plane = frustum.m_planes[i];
        int outsideCount = 0;
        for (int j = 0; j < 8; ++j)
        {
            const Vec3& point = m_corners[j];
            if (plane.normal.x * point.x + plane.normal.y * point.y
              + plane.normal.z * point.z + plane.d > 0.0f)
                ++outsideCount;
        }
        if (outsideCount == 8)
            return false;
    }
    return true;
}

 
Vec3 BoundingBox::getMax() const
{
    float maxX = m_corners[0].x;
    float maxY = m_corners[0].y;
    float maxZ = m_corners[0].z;
    const Vec3* corner = m_corners + 1;
    for (int i = 0; i < 7; ++i, ++corner)
    {
        if (corner->x > maxX) maxX = corner->x;
        if (corner->y > maxY) maxY = corner->y;
        if (corner->z > maxZ) maxZ = corner->z;
    }
    return Vec3(maxX, maxY, maxZ);
}

 
Vec3 BoundingBox::getMin() const
{
    float minX = m_corners[0].x;
    float minY = m_corners[0].y;
    float minZ = m_corners[0].z;
    const Vec3* corner = m_corners + 1;
    for (int i = 0; i < 7; ++i, ++corner)
    {
        if (minX > corner->x) minX = corner->x;
        if (minY > corner->y) minY = corner->y;
        if (minZ > corner->z) minZ = corner->z;
    }
    return Vec3(minX, minY, minZ);
}

 
 
Vec3 BoundingBox::getCentre() const
/* RECON: different 33:30663 */ {
    const float x = (m_corners[7].x + m_corners[0].x) * 0.5f;
    const float y = (m_corners[7].y + m_corners[0].y) * 0.5f;
    const float z = (m_corners[7].z + m_corners[0].z) * 0.5f;
    return Vec3(x, y, z);
}

 
 
 
static inline Vec3 vec3Difference(const Vec3& self, const Vec3& rhs)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    const float* a = &self.x;
    const float* b = &rhs.x;
    return Vec3(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
}

static inline Vec3 vec3Product(const Vec3& self, float scale)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    return Vec3(self.x * scale, self.y * scale, self.z * scale);
}

static inline void vec3Scale(Vec3& self, float scale)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    self.x *= scale;
    self.y *= scale;
    self.z *= scale;
}

static inline float vec3Dot(const Vec3& self, const Vec3& rhs)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    return self.x * rhs.x + self.y * rhs.y + self.z * rhs.z;
}

bool BoundingBox::intersect(const BoundingBox& other) const
{
    Vec3 a[3] = {
        vec3Product(vec3Difference(m_corners[4], m_corners[0]), 0.5f),
        vec3Product(vec3Difference(m_corners[2], m_corners[0]), 0.5f),
        vec3Product(vec3Difference(m_corners[1], m_corners[0]), 0.5f)
    };
    float ah[3] = {
        std::sqrt(a[0].x * a[0].x + a[0].y * a[0].y + a[0].z * a[0].z),
        std::sqrt(a[1].x * a[1].x + a[1].y * a[1].y + a[1].z * a[1].z),
        std::sqrt(a[2].x * a[2].x + a[2].y * a[2].y + a[2].z * a[2].z)
    };
    vec3Scale(a[0], 1.0f / ah[0]);
    vec3Scale(a[1], 1.0f / ah[1]);
    vec3Scale(a[2], 1.0f / ah[2]);
    Vec3 b[3] = {
        vec3Product(vec3Difference(other.m_corners[4], other.m_corners[0]), 0.5f),
        vec3Product(vec3Difference(other.m_corners[2], other.m_corners[0]), 0.5f),
        vec3Product(vec3Difference(other.m_corners[1], other.m_corners[0]), 0.5f)
    };
    float bh[3] = {
        std::sqrt(b[0].x * b[0].x + b[0].y * b[0].y + b[0].z * b[0].z),
        std::sqrt(b[1].x * b[1].x + b[1].y * b[1].y + b[1].z * b[1].z),
        std::sqrt(b[2].x * b[2].x + b[2].y * b[2].y + b[2].z * b[2].z)
    };
    vec3Scale(b[0], 1.0f / bh[0]);
    vec3Scale(b[1], 1.0f / bh[1]);
    vec3Scale(b[2], 1.0f / bh[2]);

    Vec3 delta = vec3Difference(other.getCentre(), getCentre());

    float c[3][3];
    float absC[3][3];
    float ad[3];
    float r, r0, r1, r01;

    // axis A0
    c[0][0] = vec3Dot(a[0], b[0]);
    c[0][1] = vec3Dot(a[0], b[1]);
    c[0][2] = vec3Dot(a[0], b[2]);
    ad[0] = vec3Dot(a[0], delta);
    absC[0][0] = std::fabs(c[0][0]);
    absC[0][1] = std::fabs(c[0][1]);
    absC[0][2] = std::fabs(c[0][2]);
    r = std::fabs(ad[0]);
    r1 = bh[0] * absC[0][0] + bh[1] * absC[0][1] + bh[2] * absC[0][2];
    r01 = ah[0] + r1;
    if (r > r01)
        return false;

    // axis A1
    c[1][0] = vec3Dot(a[1], b[0]);
    c[1][1] = vec3Dot(a[1], b[1]);
    c[1][2] = vec3Dot(a[1], b[2]);
    ad[1] = vec3Dot(a[1], delta);
    absC[1][0] = std::fabs(c[1][0]);
    absC[1][1] = std::fabs(c[1][1]);
    absC[1][2] = std::fabs(c[1][2]);
    r = std::fabs(ad[1]);
    r1 = bh[0] * absC[1][0] + bh[1] * absC[1][1] + bh[2] * absC[1][2];
    r01 = ah[1] + r1;
    if (r > r01)
        return false;

    // axis A2
    c[2][0] = vec3Dot(a[2], b[0]);
    c[2][1] = vec3Dot(a[2], b[1]);
    c[2][2] = vec3Dot(a[2], b[2]);
    ad[2] = vec3Dot(a[2], delta);
    absC[2][0] = std::fabs(c[2][0]);
    absC[2][1] = std::fabs(c[2][1]);
    absC[2][2] = std::fabs(c[2][2]);
    r = std::fabs(ad[2]);
    r1 = bh[0] * absC[2][0] + bh[1] * absC[2][1] + bh[2] * absC[2][2];
    r01 = ah[2] + r1;
    if (r > r01)
        return false;

    // axis B0
    r = std::fabs(vec3Dot(b[0], delta));
    r0 = ah[0] * absC[0][0] + ah[1] * absC[1][0] + ah[2] * absC[2][0];
    r01 = r0 + bh[0];
    if (r > r01)
        return false;

    // axis B1
    r = std::fabs(vec3Dot(b[1], delta));
    r0 = ah[0] * absC[0][1] + ah[1] * absC[1][1] + ah[2] * absC[2][1];
    r01 = r0 + bh[1];
    if (r > r01)
        return false;

    // axis B2
    r = std::fabs(vec3Dot(b[2], delta));
    r0 = ah[0] * absC[0][2] + ah[1] * absC[1][2] + ah[2] * absC[2][2];
    r01 = r0 + bh[2];
    if (r > r01)
        return false;

    // axis A0xB0
    r = std::fabs(ad[2] * c[1][0] - ad[1] * c[2][0]);
    r0 = ah[1] * absC[2][0] + ah[2] * absC[1][0];
    r1 = bh[1] * absC[0][2] + bh[2] * absC[0][1];
    r01 = r0 + r1;
    if (r > r01)
        return false;

    // axis A0xB1
    r = std::fabs(ad[2] * c[1][1] - ad[1] * c[2][1]);
    r0 = ah[1] * absC[2][1] + ah[2] * absC[1][1];
    r1 = bh[0] * absC[0][2] + bh[2] * absC[0][0];
    r01 = r0 + r1;
    if (r > r01)
        return false;

    // axis A0xB2
    r = std::fabs(ad[2] * c[1][2] - ad[1] * c[2][2]);
    r0 = ah[1] * absC[2][2] + ah[2] * absC[1][2];
    r1 = bh[0] * absC[0][1] + bh[1] * absC[0][0];
    r01 = r0 + r1;
    if (r > r01)
        return false;

    // axis A1xB0
    r = std::fabs(ad[0] * c[2][0] - ad[2] * c[0][0]);
    r0 = ah[0] * absC[2][0] + ah[2] * absC[0][0];
    r1 = bh[1] * absC[1][2] + bh[2] * absC[1][1];
    r01 = r0 + r1;
    if (r > r01)
        return false;

    // axis A1xB1
    r = std::fabs(ad[0] * c[2][1] - ad[2] * c[0][1]);
    r0 = ah[0] * absC[2][1] + ah[2] * absC[0][1];
    r1 = bh[0] * absC[1][2] + bh[2] * absC[1][0];
    r01 = r0 + r1;
    if (r > r01)
        return false;

    // axis A1xB2
    r = std::fabs(ad[0] * c[2][2] - ad[2] * c[0][2]);
    r0 = ah[0] * absC[2][2] + ah[2] * absC[0][2];
    r1 = bh[0] * absC[1][1] + bh[1] * absC[1][0];
    r01 = r0 + r1;
    if (r > r01)
        return false;

    // axis A2xB0
    r = std::fabs(ad[1] * c[0][0] - ad[0] * c[1][0]);
    r0 = ah[0] * absC[1][0] + ah[1] * absC[0][0];
    r1 = bh[1] * absC[2][2] + bh[2] * absC[2][1];
    r01 = r0 + r1;
    if (r > r01)
        return false;

    // axis A2xB1
    r = std::fabs(ad[1] * c[0][1] - ad[0] * c[1][1]);
    r0 = ah[0] * absC[1][1] + ah[1] * absC[0][1];
    r1 = bh[0] * absC[2][2] + bh[2] * absC[2][0];
    r01 = r0 + r1;
    if (r > r01)
        return false;

    // axis A2xB2
    r = std::fabs(ad[1] * c[0][2] - ad[0] * c[1][2]);
    r0 = ah[0] * absC[1][2] + ah[1] * absC[0][2];
    r1 = bh[0] * absC[2][1] + bh[1] * absC[2][0];
    r01 = r0 + r1;
    if (r > r01)
        return false;

    return true;
}

}  
}  
