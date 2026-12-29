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

 
 
 
bool BoundingBox::intersect(const BoundingBox& other) const
/* RECON: different 33:26445 */ {
    Vec3 a[3] = {
        vec3Scaled(Vec3(m_corners[4].x - m_corners[0].x,
                        m_corners[4].y - m_corners[0].y,
                        m_corners[4].z - m_corners[0].z), 0.5f),
        vec3Scaled(Vec3(m_corners[2].x - m_corners[0].x,
                        m_corners[2].y - m_corners[0].y,
                        m_corners[2].z - m_corners[0].z), 0.5f),
        vec3Scaled(Vec3(m_corners[1].x - m_corners[0].x,
                        m_corners[1].y - m_corners[0].y,
                        m_corners[1].z - m_corners[0].z), 0.5f)
    };
    float ah[3] = {
        std::sqrt(a[0].x * a[0].x + a[0].y * a[0].y + a[0].z * a[0].z),
        std::sqrt(a[1].x * a[1].x + a[1].y * a[1].y + a[1].z * a[1].z),
        std::sqrt(a[2].x * a[2].x + a[2].y * a[2].y + a[2].z * a[2].z)
    };
    a[0] = vec3Scaled(a[0], 1.0f / ah[0]);
    a[1] = vec3Scaled(a[1], 1.0f / ah[1]);
    a[2] = vec3Scaled(a[2], 1.0f / ah[2]);
    Vec3 b[3] = {
        vec3Scaled(Vec3(other.m_corners[4].x - other.m_corners[0].x,
                        other.m_corners[4].y - other.m_corners[0].y,
                        other.m_corners[4].z - other.m_corners[0].z), 0.5f),
        vec3Scaled(Vec3(other.m_corners[2].x - other.m_corners[0].x,
                        other.m_corners[2].y - other.m_corners[0].y,
                        other.m_corners[2].z - other.m_corners[0].z), 0.5f),
        vec3Scaled(Vec3(other.m_corners[1].x - other.m_corners[0].x,
                        other.m_corners[1].y - other.m_corners[0].y,
                        other.m_corners[1].z - other.m_corners[0].z), 0.5f)
    };
    float bh[3] = {
        std::sqrt(b[0].x * b[0].x + b[0].y * b[0].y + b[0].z * b[0].z),
        std::sqrt(b[1].x * b[1].x + b[1].y * b[1].y + b[1].z * b[1].z),
        std::sqrt(b[2].x * b[2].x + b[2].y * b[2].y + b[2].z * b[2].z)
    };
    b[0] = vec3Scaled(b[0], 1.0f / bh[0]);
    b[1] = vec3Scaled(b[1], 1.0f / bh[1]);
    b[2] = vec3Scaled(b[2], 1.0f / bh[2]);
    const Vec3 otherCentre = other.getCentre();
    const Vec3 centre = getCentre();
    const Vec3 delta(otherCentre.x - centre.x, otherCentre.y - centre.y,
                        otherCentre.z - centre.z);
    float r[3][3], absolute[3][3], t[3];
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            r[i][j] = a[i].x * b[j].x + a[i].y * b[j].y + a[i].z * b[j].z;
            absolute[i][j] = std::fabs(r[i][j]);
        }
        t[i] = a[i].x * delta.x + a[i].y * delta.y + a[i].z * delta.z;
        if (std::fabs(t[i]) > bh[0] * absolute[i][0] + bh[1] * absolute[i][1]
                             + bh[2] * absolute[i][2] + ah[i])
            return false;
    }
    for (int j = 0; j < 3; ++j)
    {
        if (std::fabs(b[j].x * delta.x + b[j].y * delta.y + b[j].z * delta.z)
            > ah[0] * absolute[0][j] + ah[1] * absolute[1][j]
            + ah[2] * absolute[2][j] + bh[j])
            return false;
    }
    for (int i = 0; i < 3; ++i)
    {
        const int next = (i + 1) % 3, last = (i + 2) % 3;
        const int firstA = i == 0 ? 1 : 0;
        const int secondA = i == 2 ? 1 : 2;
        for (int j = 0; j < 3; ++j)
        {
            const int firstB = j == 0 ? 1 : 0;
            const int secondB = j == 2 ? 1 : 2;
            const float distance = std::fabs(r[next][j] * t[last] - t[next] * r[last][j]);
            const float radiusA = ah[firstA] * absolute[secondA][j] + ah[secondA] * absolute[firstA][j];
            const float radiusB = bh[firstB] * absolute[i][secondB] + bh[secondB] * absolute[i][firstB];
             
            if (distance > radiusA + radiusB)
                return false;
        }
    }
    return true;
}

}  
}  
