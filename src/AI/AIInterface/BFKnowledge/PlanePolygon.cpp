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

static inline void copyVector(float* out, const float* in) // [CHOSEN, not recovered] invented helper, name and signature guessed
/* RECON: unverified */ { // [CHOSEN, not recovered] invented helper body
    const float x = in[0]; // [CHOSEN, not recovered] invented helper, loads before stores
    const float y = in[1]; // [CHOSEN, not recovered] invented helper, loads before stores
    const float z = in[2]; // [CHOSEN, not recovered] invented helper, loads before stores
    out[0] = x; // [CHOSEN, not recovered] invented helper, stores in order
    out[1] = y; // [CHOSEN, not recovered] invented helper, stores in order
    out[2] = z; // [CHOSEN, not recovered] invented helper, stores in order
} // [CHOSEN, not recovered] invented helper body

struct IdentityMatrix
{
    Vec4 row[4];

    IdentityMatrix()
    /* RECON: unverified */ {
        row[0].x = row[1].y = row[2].z = row[3].w = 1.0f;
    }

    Mat4& asMat4()
    /* RECON: unverified */ {
        return *reinterpret_cast<Mat4*>(row);
    }
};

 
PlanePolygon::PlanePolygon()
{
}

 
PlanePolygon::PlanePolygon(const std::list<Vec2>& vertices)
{
    m_vertices.assign(vertices.begin(), vertices.end());
}

 
PlanePolygon::PlanePolygon(BoundingBox* box, const Mat4& transformation)
{
    Vec3 point;
    Vec3 transformed;
    IdentityMatrix inverse;
    int i;
    int j;
    int index;
    int* indices;
    float* heights;
    inverse.asMat4().setInverse(transformation);
    Vec2* outline = new Vec2[4]();
    Vec3* corners = new Vec3[8]();
    for (i = 0; i < 8; ++i)
    {
        const Vec3& p = box->m_corners[i];
        corners[i].set(inverse.row[0].x * p.x + inverse.row[1].x * p.y + inverse.row[2].x * p.z + inverse.row[3].x,
                       inverse.row[0].y * p.x + inverse.row[1].y * p.y + inverse.row[2].y * p.z + inverse.row[3].y,
                       inverse.row[0].z * p.x + inverse.row[1].z * p.y + inverse.row[2].z * p.z + inverse.row[3].z);
    }

    indices = new int[4];
    heights = new float[4];
    indices[0] = 0;
    heights[0] = corners[0].y;
    for (i = 1; i < 4; ++i)
    {
        float height = corners[i].y;
        index = i;

        for (j = 0; j < 3 - i; ++j)
        {
            if (heights[i] > height)
            {
                const float lowerHeight = heights[j];
                const int lowerIndex = indices[j];
                heights[j] = height;
                indices[j] = index;
                height = lowerHeight;
                index = lowerIndex;
            }
        }
        heights[i] = height;
         
        indices[i] = i;
    }
    for (i = 4; i < 8; ++i)
    {
        const float height = corners[i].y;

        for (j = 0; j < 3 - i; ++j)
        {
            if (heights[i] > height)
            {
                heights[j] = height;
                indices[j] = i;
            }
        }
    }

    index = 0;
    for (i = 0; i < 4; ++i)
        index |= 1 << indices[i];
    switch (index)
    {
    case 0xF0:
        vec3ToVec2XZ(corners[4], outline[0]);
        vec3ToVec2XZ(corners[5], outline[1]);
        vec3ToVec2XZ(corners[7], outline[2]);
        vec3ToVec2XZ(corners[6], outline[3]);
        break;
    case 0x0F:
        vec3ToVec2XZ(corners[2], outline[0]);
        vec3ToVec2XZ(corners[3], outline[1]);
        vec3ToVec2XZ(corners[1], outline[2]);
        vec3ToVec2XZ(corners[0], outline[3]);
        break;
    case 0xCC:
        vec3ToVec2XZ(corners[7], outline[0]);
        vec3ToVec2XZ(corners[3], outline[1]);
        vec3ToVec2XZ(corners[2], outline[2]);
        vec3ToVec2XZ(corners[6], outline[3]);
        break;
    case 0xAA:
        vec3ToVec2XZ(corners[7], outline[0]);
        vec3ToVec2XZ(corners[3], outline[1]);
        vec3ToVec2XZ(corners[1], outline[2]);
        vec3ToVec2XZ(corners[5], outline[3]);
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
    }
    for (i = 0; i < 4; ++i)
        m_vertices.push_back(outline[i]);

     
    ::operator delete(indices);
    ::operator delete(heights);
    ::operator delete(outline);
}

 
PlanePolygon::PlanePolygon(const Vec3& direction, BoundingBox* box)
/* RECON: different 33:45785 33:57008 */ {
    Vec3 candidate;
    Vec3 displaced;
    int i;
    int j;
    int minIndex = 0;
    int maxIndex = 0;
    Vec2 normal;
    Vec3* highest = new Vec3[4]();
    Vec2* outline = new Vec2[4]();
    candidate.set(&box->m_corners[0].x); // [CHOSEN, not recovered] pointer set() form chosen by trial
    copyVector(&highest[0].x, &candidate.x); // [CHOSEN, not recovered] invented helper gives original store order
    double lowest = highest[0].y; // [CHOSEN, not recovered] double type inferred, source value guessed
    const Vec3* corner; // [CHOSEN, not recovered] pointer walk chosen by trial
    Vec3* slot; // [CHOSEN, not recovered] pointer walk chosen by trial
    for (i = 1, corner = box->m_corners + 1, slot = highest + 1; i < 4; ++i, ++corner, ++slot) // [CHOSEN, not recovered] pointer walk chosen by trial
    {
        if (lowest > corner->y) // [CHOSEN, not recovered] pointer walk chosen by trial
        {
            lowest = corner->y; // [CHOSEN, not recovered] pointer walk chosen by trial
            candidate.set(&corner->x); // [CHOSEN, not recovered] pointer set() form chosen by trial
            for (j = 0; j < 4; ++j)
            {
                if (i == j)
                {
                    slot->set(&candidate.x); // [CHOSEN, not recovered] pointer set() form chosen by trial
                    break;
                }
                if (highest[j].y < candidate.y)
                {
                    displaced.set(box->m_corners[j].x, box->m_corners[j].y, box->m_corners[j].z); // [CHOSEN, not recovered] set() form chosen by trial
                    copyVector(&highest[j].x, &candidate.x); // [CHOSEN, not recovered] invented helper gives original store order
                    candidate = displaced; // [CHOSEN, not recovered] statement form chosen, unproven
                }
            }
        }
    }
    for (i = 4; i < 8; ++i)
    {
        candidate.set(&box->m_corners[i].x); // [CHOSEN, not recovered] pointer set() form chosen by trial
        for (j = 0; j < 4; ++j)
        {
            if (highest[j].y < candidate.y)
            {
                displaced.set(box->m_corners[j].x, box->m_corners[j].y, box->m_corners[j].z); // [CHOSEN, not recovered] set() form chosen by trial
                copyVector(&highest[j].x, &candidate.x); // [CHOSEN, not recovered] invented helper gives original store order
                candidate = displaced; // [CHOSEN, not recovered] statement form chosen, unproven
            }
        }
    }
    Vec3* highestVertex = highest; // [CHOSEN, not recovered] pointer walk may be indexed originally
    Vec2* outlineVertex = outline; // [CHOSEN, not recovered] pointer walk may be indexed originally
    for (i = 3; i >= 0; --i) // [CHOSEN, not recovered] counting direction may be the compiler's
    {
        outlineVertex->x = highestVertex->x;
        outlineVertex->y = highestVertex->z;
        ++highestVertex;
        ++outlineVertex;
    }
    float* normalValues = &normal.x; // [CHOSEN, not recovered] float pointer gives original store order
    normalValues[0] = -direction.z; // [CHOSEN, not recovered] float pointer gives original store order
    normalValues[1] = direction.x; // [CHOSEN, not recovered] float pointer gives original store order
    float minimum = normal.x * outline[0].x + normal.y * outline[0].y;
    float maximum = minimum;
    Vec2* vertex = outline + 1; // [CHOSEN, not recovered] pointer walk chosen by trial
    for (i = 1; i < 4; ++i, ++vertex) // [CHOSEN, not recovered] pointer walk chosen by trial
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
