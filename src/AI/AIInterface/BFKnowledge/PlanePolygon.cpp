/* RECON: partial 33:4151 */ #line 1 "AI/AIInterface/BFKnowledge/PlanePolygon.cpp"
 

 
#include <iostream>

#include "PlanePolygon.h"

#include "../../../Math/BoundingBox.h"
#include <new>
#include <utility>

namespace dice {
namespace hfe {

static inline Vec2 subtractVec2(const Vec2& lhs, const Vec2& rhs)
/* RECON: unverified */ {
    Vec2 result;
    result.x = lhs.x - rhs.x;
    result.y = lhs.y - rhs.y;
    return result;
}

static inline float dotVec2(const Vec2& lhs, const Vec2& rhs)
/* RECON: unverified */ {
    return lhs.x * rhs.x + lhs.y * rhs.y;
}

 
PlanePolygon::PlanePolygon()
{
}

 
PlanePolygon::PlanePolygon(const std::list<Vec2>& vertices)
{
    m_vertices.assign(vertices.begin(), vertices.end());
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
    Vec3 candidate;
    Vec3 displaced;
    Vec2 normal;
    int i;
    int j;
    int minIndex = 0;
    int maxIndex = 0;
    Vec3* highest = new Vec3[4]();
    Vec2* outline = new Vec2[4]();
    candidate.x = box->m_corners[0].x;
    candidate.y = box->m_corners[0].y;
    candidate.z = box->m_corners[0].z;
    highest[0].x = candidate.x;
    highest[0].y = candidate.y;
    highest[0].z = candidate.z;
    float lowest = highest[0].y;
    for (i = 1; i < 4; ++i)
    {
        if (lowest > box->m_corners[i].y)
        {
            lowest = box->m_corners[i].y;
            candidate.x = box->m_corners[i].x;
            candidate.y = box->m_corners[i].y;
            candidate.z = box->m_corners[i].z;
            for (j = 0; j < 4; ++j)
            {
                if (i == j)
                {
                    highest[i].x = candidate.x;
                    highest[i].y = candidate.y;
                    highest[i].z = candidate.z;
                    break;
                }
                if (highest[j].y < candidate.y)
                {
                    displaced.x = box->m_corners[j].x;
                    displaced.y = box->m_corners[j].y;
                    displaced.z = box->m_corners[j].z;
                    highest[j].x = candidate.x;
                    highest[j].y = candidate.y;
                    highest[j].z = candidate.z;
                    candidate.x = displaced.x;
                    candidate.y = displaced.y;
                    candidate.z = displaced.z;
                }
            }
        }
    }
    for (i = 4; i < 8; ++i)
    {
        candidate.x = box->m_corners[i].x;
        candidate.y = box->m_corners[i].y;
        candidate.z = box->m_corners[i].z;
        for (j = 0; j < 4; ++j)
        {
            if (highest[j].y < candidate.y)
            {
                displaced.x = box->m_corners[j].x;
                displaced.y = box->m_corners[j].y;
                displaced.z = box->m_corners[j].z;
                highest[j].x = candidate.x;
                highest[j].y = candidate.y;
                highest[j].z = candidate.z;
                candidate.x = displaced.x;
                candidate.y = displaced.y;
                candidate.z = displaced.z;
            }
        }
    }
    Vec3* highestVertex = highest;
    Vec2* outlineVertex = outline;
    for (i = 3; i >= 0; --i)
    {
        outlineVertex->x = highestVertex->x;
        outlineVertex->y = highestVertex->z;
        ++highestVertex;
        ++outlineVertex;
    }
    normal.x = -direction.z;
    normal.y = direction.x;
    float minimum = normal.x * outline[0].x + normal.y * outline[0].y;
    float maximum = minimum;
    Vec2* vertex = outline + 1;
    for (i = 1; i < 4; ++i, ++vertex)
    {
        const float projection = normal.x * vertex->x + normal.y * vertex->y;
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
    Vec2 flat(0.0f, 0.0f);
    Vec3 point(0.0f, 0.0f, 0.0f);

    PlanePolygon* const polygon = new PlanePolygon();
    const float* const m = transformation.m;
    for (std::list<Vec2>::const_iterator it = m_vertices.begin(); it != m_vertices.end(); it++)
    {
        vec2ToVec3XZ(*it, point);
        const float x = m[0] * point.x + m[4] * point.y + m[8] * point.z + m[12];
        const float y = m[1] * point.x + m[5] * point.y + m[9] * point.z + m[13];
        const float z = m[2] * point.x + m[6] * point.y + m[10] * point.z + m[14];
        point.x = x;
        point.y = y;
        point.z = z;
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
    Vec2 scaled(0.0f, 0.0f);
    out.clear();
    for (std::list<Vec2>::const_iterator it = m_vertices.begin(); it != m_vertices.end(); it++)
    {
        scaled.x = it->x * scale.x;
        scaled.y = scale.y * it->y;
        out.push_back(scaled);
    }
}

 
bool PlanePolygon::intersects(const Vec2& a, const Vec2& b) const
/* RECON: different 33:12572 */ {
    Vec2 normal( 0.0f, 0.0f );
    Vec2 diff( 0.0f, 0.0f );
    Vec2 other( 0.0f, 0.0f );
    getNormal(a, normal);
     
    diff = subtractVec2(*m_vertices.end(), b);
    float previous = dotVec2(diff, normal);
    diff = subtractVec2(*m_vertices.begin(), b);

    if (previous >= 0.0f)
    {
        if (dotVec2(diff, normal) <= 0.0f)
            return true;
    }
    else if (dotVec2(diff, normal) >= 0.0f)
        return true;

    std::list<Vec2>::const_iterator it = m_vertices.begin();
    diff = subtractVec2(*it, b);
    previous = dotVec2(diff, normal);
    for (it++; it != m_vertices.end(); it++)
    {
        diff = subtractVec2(*it, b);
        if (previous >= 0.0f)
        {
            if (dotVec2(diff, normal) <= 0.0f)
                return true;
        }
        else if (dotVec2(other, normal) >= 0.0f)
            return true;
        previous = dotVec2(diff, normal);
    }
    return false;
}

 
bool PlanePolygon::isInside(const Vec2& a, const Vec2& b) const
/* RECON: different 33:17507 */ {
    const Vec2 normal( -a.y, a.x );
    int crossings = 0;
    Vec2 point;
    std::list<Vec2>::const_iterator it = m_vertices.begin();
    std::list<Vec2>::const_iterator next = it;
    while (it != --m_vertices.end())
    {
        ++next;
        point.x = it->x + b.x;
        point.y = it->y + b.y;
        const float first = dotVec2(point, normal);
        if (first > 0.0f)
        {
            point.x = next->x + b.x;
            point.y = next->y + b.y;
            if (dotVec2(point, normal) <= 0.0f)
                ++crossings;
        }
        else if (first < 0.0f)
        {
            point.x = next->x + b.x;
            point.y = next->y + b.y;
            if (dotVec2(point, normal) >= 0.0f)
                ++crossings;
        }
        else
        {
            point.x = next->x + b.x;
            point.y = next->y + b.y;
            if (dotVec2(point, normal) == 0.0f)
                ++crossings;
        }
        ++it;
    }
    return crossings % 2 == 0;
}

}  
}  
