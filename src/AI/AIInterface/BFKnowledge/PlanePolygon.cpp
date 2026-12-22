/* RECON: partial 33:4151 */ #line 1 "AI/AIInterface/BFKnowledge/PlanePolygon.cpp"
 

 
#include <iostream>

#include "PlanePolygon.h"

#include "../../../Math/BoundingBox.h"
#include <new>
#include <utility>

namespace dice {
namespace hfe {

 
PlanePolygon::PlanePolygon()
{
}

 
PlanePolygon::PlanePolygon(const std::list<Vec2>& vertices)
    : m_vertices(vertices)
/* RECON: different 33:19709 33:28939 */ {
}

 
PlanePolygon::PlanePolygon(BoundingBox* box, const Mat4& transformation)
/* RECON: different 33:36508 33:63670 */ {
    Mat4 inverse = {};
    inverse.m[0] = inverse.m[5] = inverse.m[10] = inverse.m[15] = 1.0f;
    inverse.setInverse(transformation);
    Vec2* outline = new Vec2[4]();
    Vec3* corners = new Vec3[8]();
    for (int i = 0; i < 8; ++i)
    {
        const Vec3& p = box->m_corners[i];
        corners[i].x = inverse.m[0] * p.x + inverse.m[4] * p.y + inverse.m[8] * p.z + inverse.m[12];
        corners[i].y = inverse.m[1] * p.x + inverse.m[5] * p.y + inverse.m[9] * p.z + inverse.m[13];
        corners[i].z = p.x * inverse.m[2] + p.y * inverse.m[6] + p.z * inverse.m[10] + inverse.m[14];
    }

    int* indices = new int[4];
    float* heights = new float[4];
    indices[0] = 0;
    heights[0] = corners[0].y;
    for (int i = 1; i < 4; ++i)
    {
        float height = corners[i].y;
        int index = i;
         
        for (int j = 0; j < 3 - i; ++j)
        {
            if (heights[i] > height)
            {
                std::swap(height, heights[j]);
                std::swap(index, indices[j]);
            }
        }
        heights[i] = height;
         
        indices[i] = i;
    }
    for (int i = 4; i < 8; ++i)
    {
        const float height = corners[i].y;
         
        for (int j = 0; j < 3 - i; ++j)
        {
            if (heights[i] > height)
            {
                heights[j] = height;
                indices[j] = i;
            }
        }
    }

    unsigned int mask = 0;
    for (int i = 0; i < 4; ++i)
        mask |= 1U << indices[i];
    switch (mask)
    {
    case 0x0F:
        vec3ToVec2XZ(corners[2], outline[0]);
        vec3ToVec2XZ(corners[3], outline[1]);
        vec3ToVec2XZ(corners[1], outline[2]);
        vec3ToVec2XZ(corners[0], outline[3]);
        break;
    case 0x33:
        vec3ToVec2XZ(corners[0], outline[0]);
        vec3ToVec2XZ(corners[4], outline[1]);
        vec3ToVec2XZ(corners[5], outline[2]);
        vec3ToVec2XZ(corners[1], outline[3]);
        break;
    case 0x55:
        vec3ToVec2XZ(corners[0], outline[0]);
        vec3ToVec2XZ(corners[4], outline[1]);
        vec3ToVec2XZ(corners[6], outline[2]);
        vec3ToVec2XZ(corners[2], outline[3]);
        break;
    case 0xAA:
        vec3ToVec2XZ(corners[7], outline[0]);
        vec3ToVec2XZ(corners[3], outline[1]);
        vec3ToVec2XZ(corners[1], outline[2]);
        vec3ToVec2XZ(corners[5], outline[3]);
        break;
    case 0xCC:
        vec3ToVec2XZ(corners[7], outline[0]);
        vec3ToVec2XZ(corners[3], outline[1]);
        vec3ToVec2XZ(corners[2], outline[2]);
        vec3ToVec2XZ(corners[6], outline[3]);
        break;
    case 0xF0:
        vec3ToVec2XZ(corners[4], outline[0]);
        vec3ToVec2XZ(corners[5], outline[1]);
        vec3ToVec2XZ(corners[7], outline[2]);
        vec3ToVec2XZ(corners[6], outline[3]);
        break;
    }
    for (int i = 0; i < 4; ++i)
        m_vertices.push_back(outline[i]);

     
    ::operator delete(indices);
    ::operator delete(heights);
    ::operator delete(outline);
}

 
PlanePolygon::PlanePolygon(const Vec3& direction, BoundingBox* box)
/* RECON: different 33:45785 33:57008 */ {
    Vec3* highest = new Vec3[4]();
    Vec2* outline = new Vec2[4]();
    highest[0] = box->m_corners[0];
    float lowest = highest[0].y;
    for (int i = 1; i < 8; ++i)
    {
        Vec3 candidate = box->m_corners[i];
        if (i < 4 && lowest > candidate.y)
            lowest = candidate.y;
        for (int j = 0; j < 4; ++j)
        {
            if (i == j)
            {
                highest[i] = candidate;
                break;
            }
            if (highest[j].y < candidate.y)
            {
                 
                const Vec3 displaced = box->m_corners[j];
                highest[j] = candidate;
                candidate = displaced;
            }
        }
    }
    (void)lowest;
    for (int i = 0; i < 4; ++i)
        vec3ToVec2XZ(highest[i], outline[i]);
    const Vec2 normal( -direction.z, direction.x );
    int minIndex = 0;
    int maxIndex = 0;
    float minimum = normal.x * outline[0].x + normal.y * outline[0].y;
    float maximum = minimum;
    for (int i = 1; i < 4; ++i)
    {
        const float projection = normal.x * outline[i].x + normal.y * outline[i].y;
        if (minimum > projection)
        {
            minimum = projection;
            minIndex = i;
        }
        else if (maximum < projection)
        {
            maximum = projection;
            maxIndex = i;
        }
    }
    m_vertices.push_back(outline[maxIndex]);
    m_vertices.push_back(outline[minIndex]);
     
    ::operator delete(highest);
    ::operator delete(outline);
}

 
PlanePolygon::~PlanePolygon()
{
}

 
 
 
 
 
 
 
IPlanePolygon* PlanePolygon::fromTransform(const Mat4& transformation) const
/* RECON: different 33:27408 */ {
    std::list<Vec2> transformed;
    Vec2 flat;
    flat.x = 0.0f;
    flat.y = 0.0f;
    Vec3 point;
    point.x = 0.0f;
    point.y = 0.0f;
    point.z = 0.0f;

    PlanePolygon* const polygon = new PlanePolygon();
    const float* const m = transformation.m;
    for (std::list<Vec2>::const_iterator it = m_vertices.begin(); it != m_vertices.end(); ++it)
    {
        vec2ToVec3XZ(*it, point);
        const double y = static_cast<double>(m[9]) * point.z + static_cast<double>(m[5]) * point.y +
                         static_cast<double>(m[1]) * point.x + m[13];
        const double z = static_cast<double>(point.z) * m[10] + static_cast<double>(point.y) * m[6] +
                         static_cast<double>(point.x) * m[2] + m[14];
        point.x = static_cast<float>(static_cast<double>(m[4]) * point.y +
                                     static_cast<double>(m[0]) * point.x +
                                     static_cast<double>(m[8]) * point.z + m[12]);
        point.y = static_cast<float>(y);
        point.z = static_cast<float>(z);
        vec3ToVec2XZ(point, flat);
        transformed.push_back(flat);
    }
    polygon->setVertices(transformed);                                               
    return polygon;
}

 
void PlanePolygon::setVertices(std::list<Vec2>& vertices)
{
    m_vertices.clear();
    m_vertices.assign(vertices.begin(), vertices.end());
}

 
const std::list<Vec2>& PlanePolygon::getVertices() const
{
    return m_vertices;
}

 
void PlanePolygon::getScaledVertices(std::list<Vec2>& out, const Vec2& scale) const
/* RECON: different 33:18503 */ {
    Vec2 scaled;
    scaled.x = 0.0f;
    scaled.y = 0.0f;
    out.clear();
    for (std::list<Vec2>::const_iterator it = m_vertices.begin(); it != m_vertices.end(); ++it)
    {
        scaled.x = scale.x * it->x;
        scaled.y = it->y * scale.y;
        out.push_back(scaled);
    }
}

 
bool PlanePolygon::intersects(const Vec2& a, const Vec2& b) const
/* RECON: different 33:12572 */ {
    Vec2 normal( 0.0f, 0.0f );
    getNormal(a, normal);
     
    const Vec2& last = *m_vertices.end();
    float previous = (last.x - b.x) * normal.x + (last.y - b.y) * normal.y;
    std::list<Vec2>::const_iterator it = m_vertices.begin();
    float current = (it->x - b.x) * normal.x + (it->y - b.y) * normal.y;
     
    if (previous >= 0.0f ? current <= 0.0f : current >= 0.0f)
        return true;
    previous = current;
    for (++it; it != m_vertices.end(); ++it)
    {
        current = (it->x - b.x) * normal.x + (it->y - b.y) * normal.y;
        if (!(previous >= 0.0f))
        {
             
            if (normal.x * 0.0f + normal.y * 0.0f >= 0.0f)
                return true;
        }
        else if (current <= 0.0f)
            return true;
        previous = current;
    }
    return false;
}

 
bool PlanePolygon::isInside(const Vec2& a, const Vec2& b) const
/* RECON: different 33:17507 */ {
    const Vec2 normal( -a.y, a.x );
    int crossings = 0;
    std::list<Vec2>::const_iterator last = m_vertices.end();
    --last;
    for (std::list<Vec2>::const_iterator it = m_vertices.begin(); it != last; ++it)
    {
        std::list<Vec2>::const_iterator next = it;
        ++next;
         
        const float first = (it->x + b.x) * normal.x + (it->y + b.y) * normal.y;
        const float second = (next->x + b.x) * normal.x + (next->y + b.y) * normal.y;
        if (first > 0.0f)
        {
            if (second <= 0.0f)
                ++crossings;
        }
        else if (first < 0.0f)
        {
            if (second >= 0.0f)
                ++crossings;
        }
        else if (second == 0.0f)
            ++crossings;
    }
    return (crossings & 1) == 0;
}

}  
}  
/* RECON: missing 33:27086 _ZNSt4listIN4dice3hfe4Vec2ESaIS2_EE18_M_assign_dispatchISt14_List_iteratorIS2_RKS2_PS7_EEEvT_SB_12__false_type */
