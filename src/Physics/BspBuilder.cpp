/* RECON: partial 33:3702 */ #line 1 "Physics/BspBuilder.cpp"
 
#include "BspBuilder.h"
#include "CollisionGeometry.h"
#include "../Math/TriangleToAABBIntersection.h"
#include "../Platform/X87Compat.h"
#include <algorithm>
#include <cstddef>
#include <cmath>
#include <float.h>
#include <iostream>
#include <limits>
#include <new>
#include <set>

namespace dice { namespace hfe {
namespace world {

#if DEDICATED && !defined(_MSC_VER)
namespace {
 
inline Vec3 bspSubtract(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return Vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

inline void bspCross(Vec3& result, const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    float* r = &result.x;
    r[0] = a.y * b.z - a.z * b.y;
    r[1] = a.z * b.x - a.x * b.z;
    r[2] = a.x * b.y - a.y * b.x;
}

float bspCost(const AABB& bounds,unsigned int count)
/* RECON: unverified */ {
    
    const float x=(((bounds.maxs.x))-((bounds.mins.x)));
    const float y=(((bounds.maxs.y))-((bounds.mins.y)));
    const float z=(((bounds.maxs.z))-((bounds.mins.z)));
    return ((((((((x)*(z)))+(((x)*(y)))))+(((z)*(y)))))*((count)));
}
}
#endif

#if defined(_M_IX86)





#endif


 
bool clipPolyToPlane(Vec3* output, unsigned int* count, const Vec3* input,
                     unsigned int inputCount, float plane, int axis, bool positiveSide)
/* RECON: different 33:65211 */ {
    unsigned int size = 0;
    const Vec3* previous = inputCount ? input + inputCount - 1 : input;
    for (unsigned int i = 0; i < inputCount; ++i)
    {
        const Vec3* current = input + i;
#if DEDICATED && !defined(_MSC_VER)
         
        
        const float a=((((&previous->x)[axis]))-((plane)));
        const float b=((((&current->x)[axis]))-((plane)));
        const bool previousInside=positiveSide ? ((a)>=((0))) : (((0))>=(a));
        const bool currentInside=positiveSide ? ((b)>=((0))) : (((0))>=(b));
#else
        const float a = (&previous->x)[axis] - plane;
        const float b = (&current->x)[axis] - plane;
        const bool previousInside = positiveSide ? a >= 0.0f : a <= 0.0f;
        const bool currentInside = positiveSide ? b >= 0.0f : b <= 0.0f;
#endif
        if (previousInside)
        {
            if (output) output[size] = *previous;
            ++size;
        }
        if (currentInside != previousInside)
        {
            if (output)
            {
#if DEDICATED && !defined(_MSC_VER)
                 
                const float fraction=((a)/(((a)-(b))));
                const float px = (current->x - previous->x) * fraction + previous->x;
                const float py = (current->y - previous->y) * fraction + previous->y;
                const float pz = (current->z - previous->z) * fraction + previous->z;
                output[size].x = px;
                output[size].y = py;
                output[size].z = pz;
#else
                const float fraction = a / (a - b);
                output[size].x = (current->x - previous->x) * fraction + previous->x;
                output[size].y = (current->y - previous->y) * fraction + previous->y;
                output[size].z = (current->z - previous->z) * fraction + previous->z;
#endif
                (&output[size].x)[axis] = plane;
            }
            ++size;
        }
        previous = current;
    }
    if (count) *count = size;
    return size != 0;
}

 
bool clipTriToAABB(Vec3* output, unsigned int* count, const Vec3* triangle,
                   const Vec3& minimum, const Vec3& maximum)
/* RECON: different 33:48988 */ {
    Vec3 temporary[9] = {};
    unsigned int temporaryCount = 0;
    unsigned int inputCount = 3;
    const Vec3* input = triangle;
    for (int axis = 0; axis < 3; ++axis)
    {
        clipPolyToPlane(temporary, &temporaryCount, input, inputCount,
                        (&minimum.x)[axis], axis, true);
        clipPolyToPlane(output, count, temporary, temporaryCount, (&maximum.x)[axis], axis, false);
        inputCount = *count;
        input = output;
    }
    for (unsigned int i = 0; i < *count; ++i)
        for (int axis = 0; axis < 3; ++axis)
        {
            float& value = (&output[i].x)[axis];
            if (value > (&maximum.x)[axis]) value = (&maximum.x)[axis];
            if (value < (&minimum.x)[axis]) value = (&minimum.x)[axis];
        }
    return *count != 0;
}

 
bool getMinimalTriAABBInAABB(AABB* output, const Vec3* triangle, const AABB& bounds)
{
    Vec3 polygon[9] = {};
    unsigned int count = 0;
    if (!clipTriToAABB(polygon, &count, triangle, bounds.mins, bounds.maxs))
        return false;
    output->fitPointSet(polygon, count);
    return true;
}

 
void AABB::fitPointSet(const Vec3* points, unsigned int count)
/* RECON: different 33:58892 */ {
    mins.x = mins.y = mins.z = FLT_MAX;
    maxs.x = maxs.y = maxs.z = -FLT_MAX;
    for (unsigned int i = 0; i < count; ++i)
        for (int axis = 0; axis < 3; ++axis)
        {
            const float value = (&points[i].x)[axis];
            if (value < (&mins.x)[axis]) (&mins.x)[axis] = value;
            if (value > (&maxs.x)[axis]) (&maxs.x)[axis] = value;
        }
}

 
BspBuilder::BspBuilder(const std::vector<Vec3>& vertices,
                       const std::vector<CollisionFace>& faces, int mode)
    : m_vertices(vertices), m_faces(0), m_root(0)
/* RECON: different 33:14859 33:55972 */ {
    m_faceStatistics.minimum = ~0u;
    m_depthStatistics.minimum = ~0u;
    m_leafCount = 0;
    m_emptyLeaves = 0;
    m_numFaceReferences = 0;
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    if (!mode)
    {
        m_minImprovement = 0.1f;
        m_maxDepth = static_cast<unsigned int>(
            logf(static_cast<float>(faces.size()) / logf(2.0f)) * 1.2f + 2.0f) + 1u;
        m_leafThreshold = 6;
        m_smallNodeSize = 16;
    }
    else
    {
        m_minImprovement = 0.05f;
        m_maxDepth = static_cast<unsigned int>(
            logf(static_cast<float>(faces.size()) / logf(2.0f)) * 1.7f + 3.0f) + 1u;
        m_leafThreshold = 6;
        m_smallNodeSize = 16;
    }
#else
    if (mode)
    {
        m_minImprovement = 0.05f;
        m_maxDepth = static_cast<unsigned int>(static_cast<int>(
            logf(static_cast<float>(faces.size()) / logf(2.0f)) * 1.7f + 3.0f) + 1);
    }
    else
    {
        m_minImprovement = 0.1f;
        m_maxDepth = static_cast<unsigned int>(static_cast<int>(
            logf(static_cast<float>(faces.size()) / logf(2.0f)) * 1.2f + 2.0f) + 1);
    }
    m_leafThreshold = 6;
    m_smallNodeSize = 16;
#endif
    m_maxLeafSize = 255;
    m_epsilon = 0.00001f;
    m_coplanarEpsilon = 0.00001f;
    m_faces = new BspBuilderFace[faces.size()];
    for (unsigned int i = 0; i < faces.size(); ++i)
    {
        m_faces[i].face = &faces[i];
         
        Vec3 triangle[3];
        for (unsigned int j = 0; j < 3; ++j)
        {
            const Vec3& vertex = vertices[static_cast<unsigned short>((&faces[i].v0)[j])];
            triangle[j].set(vertex.x, vertex.y, vertex.z);
        }
        m_faces[i].bounds.fitPointSet(triangle, 3);
        m_faces[i].index = i;
#if DEDICATED && !defined(_MSC_VER)
         
         
        bspCross(m_faces[i].normal,
                 bspSubtract(triangle[2], triangle[1]),
                 bspSubtract(triangle[1], triangle[0]));
        Vec3& normal = m_faces[i].normal;
        const float lengthSquared = normal.x * normal.x + normal.y * normal.y
                                  + normal.z * normal.z;
        if (!(FLT_EPSILON > std::fabs(lengthSquared - 1.0f)))
        {
            if (FLT_EPSILON > fabsf(lengthSquared))
            {
                normal.x = 0.0f;
                normal.y = 0.0f;
                normal.z = 0.0f;
            }
            else
            {
                const float inverse = 1.0f / sqrtf(lengthSquared);
                normal.x *= inverse;
                normal.y *= inverse;
                normal.z *= inverse;
            }
        }
#else
        BspBuilderFace& face = m_faces[i];
        const Vec3 a(triangle[2].x - triangle[1].x, triangle[2].y - triangle[1].y,
                        triangle[2].z - triangle[1].z);
        const Vec3 b(triangle[1].x - triangle[0].x, triangle[1].y - triangle[0].y,
                        triangle[1].z - triangle[0].z);
        face.normal.x = a.y * b.z - a.z * b.y;
        face.normal.y = a.z * b.x - a.x * b.z;
        face.normal.z = a.x * b.y - a.y * b.x;
        const float lengthSquared = face.normal.x * face.normal.x + face.normal.y * face.normal.y
                                  + face.normal.z * face.normal.z;
         
        if (fabsf(lengthSquared - 1.0f) >= FLT_EPSILON)
        {
            if (fabsf(lengthSquared) < FLT_EPSILON)
                face.normal.x = face.normal.y = face.normal.z = 0.0f;
            else
            {
                const float inverse = 1.0f / sqrtf(lengthSquared);
                face.normal.x *= inverse;
                face.normal.y *= inverse;
                face.normal.z *= inverse;
            }
        }
#endif
    }
    m_root = new BspBuilderNode;
    m_root->bounds.fitPointSet(&vertices[0], static_cast<unsigned int>(vertices.size()));
    m_root->faces.resize(faces.size(), 0);
    char text[240];  // [CHOSEN, not recovered] unused buffer for stack size
    for (unsigned int i = 0; i < faces.size(); ++i)
        m_root->faces[i] = &m_faces[i];
    build(*m_root, 1);
    if (!m_root->children[0] && !m_root->children[1])
    {
        BspBuilderNode* root = new BspBuilderNode;
        root->bounds = m_root->bounds;
        root->axis = 0;
        root->split = root->bounds.maxs.x;
        root->children[0] = m_root;
        m_root = root;
        BspBuilderNode* right = new BspBuilderNode;
        right->bounds = m_root->bounds;
        right->bounds.mins.x = right->bounds.maxs.x;
        m_root->children[1] = right;
    }
    m_nodes.reserve(m_leafCount);
    m_faceReferences.reserve(m_numFaceReferences);
    buildSimpleNode(*m_root);
}

 
 
 
BspBuilder::~BspBuilder()
{
    ::operator delete(m_faces);
    deleteNode(m_root);
}

const Vec3& BspBuilder::getMins() const { return m_root->bounds.mins; }
const Vec3& BspBuilder::getMaxs() const { return m_root->bounds.maxs; }
const std::vector<BspSimpleNode>& BspBuilder::getNodes() const { return m_nodes; }
unsigned int BspBuilder::getNumFaceReferences() const { return m_numFaceReferences; }

 
 
unsigned int BspBuilder::buildSimpleNode(BspBuilderNode& node)
/* RECON: different 33:62717 */ {
    const BspSimpleNode blank = {};
    m_nodes.push_back(blank);
    const unsigned int index = static_cast<unsigned int>(m_nodes.size()) - 1;
    BspSimpleNode& result = m_nodes.back();
    result.split = node.split;
    result.axis = node.axis;
    for (unsigned int side = 0; side < 2; ++side)
    {
        if (!node.children[side]->children[0] && !node.children[side]->children[1])
        {
            result.faceCount[side] = static_cast<unsigned int>(node.children[side]->faces.size());
            if (result.faceCount[side])
            {
                result.faceIndices[side] = &m_faceReferences[0] + m_faceReferences.size();
                for (unsigned int i = 0; i < result.faceCount[side]; ++i)
                    m_faceReferences.push_back(node.children[side]->faces[i]->index);
            }
            else result.faceIndices[side] = 0;
            result.children[side] = 0;
        }
        else
        {
            result.faceCount[side] = 0;
            result.faceIndices[side] = 0;
            result.children[side] = buildSimpleNode(*node.children[side]);
        }
    }
    return index;
}

 
 
struct AxisSort
{
    int axis;
    bool operator()(const BspBuilderFace* a, const BspBuilderFace* b) const
    /* RECON: unverified */ { return (&a->bounds.mins.x)[axis] < (&b->bounds.mins.x)[axis]; }
};

 
 
void BspBuilder::build(BspBuilderNode& node, unsigned int depth)
/* RECON: different 33:37361 */ {
    const unsigned int count = static_cast<unsigned int>(node.faces.size());
    if (count <= m_leafThreshold) { createLeaf(node, depth); return; }
    if (depth >= m_maxDepth)
    {
        if (count <= m_maxLeafSize) { createLeaf(node, depth); return; }
        std::cout << "Attempting to terminate recursion but leaf can't hold all the elements. "
                  << "Recursing again, current depth: " << depth << std::endl;
    }
    int bestAxis = -1;
    float bestSplit = 0.0f;
    int coplanarSide = 0;
    AABB bestLeft, bestRight;
#if DEDICATED && !defined(_MSC_VER)
    
     
    const float targetCost=((float)((((((1))-((m_minImprovement))))*((((float)(bspCost(node.bounds,count))))))));
#else
    const float targetCost = (1.0f - m_minImprovement) * computeCost(node.bounds, count);
#endif
    float bestCost = std::numeric_limits<float>::infinity();
    unsigned int bestLeftCount = count, bestRightCount = count;
    for (int axis = 0; axis < 3; ++axis)
    {
        AxisSort sorter;
        sorter.axis = axis;
        std::sort(node.faces.begin(), node.faces.end(), sorter);
        std::vector<float> planes;
        planes.reserve(2 * node.faces.size());
        for (unsigned int i = 0; i < node.faces.size(); ++i)
        {
            planes.push_back((&node.faces[i]->bounds.mins.x)[axis]);
            planes.push_back((&node.faces[i]->bounds.maxs.x)[axis]);
        }
        std::sort(planes.begin(), planes.end());
        std::set<BspBuilderFace*> active;
        unsigned int scanned = 0;
        float split = planes[0] - 1.0f;
        for (unsigned int i = 0; i < planes.size(); ++i)
        {
            while (i < planes.size() && planes[i] == split) ++i;
            if (i == planes.size()) break;
            split = planes[i];
            if (split < (&node.bounds.mins.x)[axis] || split > (&node.bounds.maxs.x)[axis]) continue;
            AABB left = node.bounds, right = node.bounds;
            (&left.maxs.x)[axis] = split;
            (&right.mins.x)[axis] = split;
#if DEDICATED && !defined(_MSC_VER)
             
            while (scanned<count && (((split))>(((((&node.faces[scanned]->bounds.mins.x)[axis]))-((m_epsilon))))))
#else
            while (scanned < count && split > (&node.faces[scanned]->bounds.mins.x)[axis] - m_epsilon)
#endif
                active.insert(node.faces[scanned++]);
            std::vector<BspBuilderFace*> candidates;
            candidates.reserve(count);
            for (std::set<BspBuilderFace*>::iterator it = active.begin(); it != active.end(); )
            {
                BspBuilderFace* face = *it;
#if DEDICATED && !defined(_MSC_VER)
                if ((((split))>((((m_epsilon))+(((&face->bounds.maxs.x)[axis])))))) active.erase(it++);
#else
                if (split > (&face->bounds.maxs.x)[axis] + m_epsilon) active.erase(it++);
#endif
                else { candidates.push_back(face); ++it; }
            }
            const unsigned int outsideRight = count - scanned;
            const unsigned int outsideLeft = scanned - static_cast<unsigned int>(candidates.size());
            std::vector<BspBuilderFace*> leftFaces, rightFaces, coplanar;
            leftFaces.reserve(count); rightFaces.reserve(count); coplanar.reserve(count);
            partition(candidates, node.bounds, left, leftFaces, right, rightFaces, axis, split, coplanar);
            const int sideCount = coplanar.empty() ? 1 : 2;
            for (int side = 0; side < sideCount; ++side)
            {
                const unsigned int leftCount = outsideLeft + static_cast<unsigned int>(leftFaces.size())
                    + (side == 0 ? static_cast<unsigned int>(coplanar.size()) : 0);
                const unsigned int rightCount = outsideRight + static_cast<unsigned int>(rightFaces.size())
                    + (side == 1 ? static_cast<unsigned int>(coplanar.size()) : 0);
#if DEDICATED && !defined(_MSC_VER)
                 
                 
                const float leftCost=((float)(bspCost(left,leftCount)));
                const float cost=((bspCost(right,rightCount))+((leftCost)));
                const bool improves=(((bestCost))>(cost));
#else
                const float leftCost = computeCost(left, leftCount);
                const float cost = leftCost + computeCost(right, rightCount);
                const bool improves=cost<bestCost;
#endif
                if (improves)
                {
#if DEDICATED && !defined(_MSC_VER)
                    bestCost=((float)(cost));
#else
                    bestCost=cost;
#endif
                    bestLeft=left; bestRight=right;
                    bestAxis = axis; bestSplit = split; coplanarSide = side;
                    bestLeftCount = leftCount; bestRightCount = rightCount;
                }
            }
        }
    }
    const bool improved = targetCost > bestCost;
    const bool bothReduced = bestLeftCount < count && bestRightCount < count;
     
    const bool interior = bestSplit > (&node.bounds.mins.x)[bestAxis]
                       && (&node.bounds.maxs.x)[bestAxis] > bestSplit;
    if (count <= m_smallNodeSize && !improved) bestAxis = -1;
    if (count <= m_maxLeafSize && !improved && !bothReduced && !interior) bestAxis = -1;
    if (bestAxis == -1) { createLeaf(node, depth); return; }
    node.axis = bestAxis;
    node.split = bestSplit;
    node.children[0] = new BspBuilderNode;
    node.children[1] = new BspBuilderNode;
    std::vector<BspBuilderFace*> coplanar;
    node.children[0]->faces.reserve(count);
    node.children[1]->faces.reserve(count);
    coplanar.reserve(count);
    partition(node.faces, node.bounds, bestLeft, node.children[0]->faces,
              bestRight, node.children[1]->faces, node.axis, node.split, coplanar);
    for (unsigned int i = 0; i < coplanar.size(); ++i)
        node.children[coplanarSide]->faces.push_back(coplanar[i]);
    node.children[0]->bounds = bestLeft;
    node.children[1]->bounds = bestRight;
    build(*node.children[0], depth + 1);
    build(*node.children[1], depth + 1);
}

 
namespace {

inline const float& component(const Vec3& v, int axis)
/* RECON: unverified */ {
    return (&v.x)[axis];
}

inline float& component(Vec3& v, int axis)
/* RECON: unverified */ {
    return (&v.x)[axis];
}

inline void setVector(Vec3& v, float x, float y, float z)
/* RECON: unverified */ {
    float* p = &v.x;
    p[0] = x;
    p[1] = y;
    p[2] = z;
}

inline Vec3 copyVector(const Vec3& v)
/* RECON: unverified */ {
    return Vec3(v.x, v.y, v.z);
}

inline void copyBounds(AABB& result, const AABB& bounds)
/* RECON: unverified */ {
    setVector(result.mins, bounds.mins.x, bounds.mins.y, bounds.mins.z);
    setVector(result.maxs, bounds.maxs.x, bounds.maxs.y, bounds.maxs.z);
}

inline void splitBounds(const AABB& bounds, int axis, float split, AABB& left, AABB& right)
/* RECON: unverified */ {
    copyBounds(left, bounds);
    component(left.maxs, axis) = split;
    copyBounds(right, bounds);
    component(right.mins, axis) = split;
}

}

void BspBuilder::build2(BspBuilderNode& node, unsigned int depth)
{
    const unsigned int count = static_cast<unsigned int>(node.faces.size());
    if (count <= m_leafThreshold) { createLeaf(node, depth); return; }
    if (depth >= m_maxDepth)
    {
        if (count <= m_maxLeafSize) { createLeaf(node, depth); return; }
        std::cout << "Attempting to terminate recursion but leaf can't hold all the elements. "
                  << "Recursing again, current depth: " << depth << std::endl;
    }
    int bestAxis = -1;
    float bestCost = std::numeric_limits<float>::infinity();
    float bestSplit = 0.0f;
    AABB bestLeft, bestRight;
    float targetCost = computeCost(node.bounds, count);
    targetCost *= 1.0f - m_minImprovement;
    unsigned int bestLeftCount = count, bestRightCount = count;
    for (unsigned int i = 0; i < node.faces.size(); ++i)
    {
        BspBuilderFace& face = *node.faces[i];
        const Vec3 triangle[3] = {copyVector(m_vertices[static_cast<unsigned short>(face.face->v0)]),
            copyVector(m_vertices[static_cast<unsigned short>(face.face->v1)]),
            copyVector(m_vertices[static_cast<unsigned short>(face.face->v2)])};
        // Stands for a compiled-out debug statement: only its stack space is known.
        char text[336];  // [CHOSEN, not recovered] unused buffer for stack size
        face.clippedAway = !getMinimalTriAABBInAABB(&face.clippedBounds, triangle, node.bounds);
    }
    for (int axis = 0; axis < 3; ++axis)
        for (unsigned int i = 0; i < node.faces.size(); ++i)
        {
            if (node.faces[i]->clippedAway) continue;
            const float planes[2] = {component(node.faces[i]->clippedBounds.mins, axis),
                                      component(node.faces[i]->clippedBounds.maxs, axis)};
            for (unsigned int plane = 0; plane < 2; ++plane)
            {
                unsigned int leftCount = 0, rightCount = 0;
                for (unsigned int j = 0; j < node.faces.size(); ++j)
                {
                    const unsigned int sides = classifyFace(*node.faces[j], node, planes[plane], axis);
                    if (sides & 1) ++leftCount;
                    if (sides & 2) ++rightCount;
                }
                // Stands for a compiled-out debug statement: only its stack space is known.
                char text[64];  // [CHOSEN, not recovered] unused buffer for stack size
                AABB left, right;
                splitBounds(node.bounds, axis, planes[plane], left, right);
                const float leftCost = computeCost(left, leftCount);
                const float cost = leftCost + computeCost(right, rightCount);
                if (cost < bestCost)
                {
                    bestCost = cost; bestAxis = axis;
                    bestLeftCount = leftCount; bestRightCount = rightCount;
                    bestSplit = planes[plane];
                    copyBounds(bestLeft, left); copyBounds(bestRight, right);
                }
            }
        }
    const bool fitsInLeaf = count <= m_maxLeafSize;
    const bool smallNode = count <= m_smallNodeSize;
    const bool improved = targetCost > bestCost;
    const bool bothReduced = bestLeftCount < count && bestRightCount < count;

    const bool interior = bestSplit > component(node.bounds.mins, bestAxis)
                       && component(node.bounds.maxs, bestAxis) > bestSplit;
    if (smallNode && !improved) bestAxis = -1;
    if (fitsInLeaf && !improved && !bothReduced && !interior) bestAxis = -1;
    if (bestAxis == -1) { createLeaf(node, depth); return; }
    node.axis = bestAxis;
    node.split = bestSplit;
    node.children[0] = new BspBuilderNode;
    node.children[0]->faces.reserve(bestLeftCount);
    copyBounds(node.children[0]->bounds, bestLeft);
    node.children[1] = new BspBuilderNode;
    node.children[1]->faces.reserve(bestRightCount);
    copyBounds(node.children[1]->bounds, bestRight);
    for (unsigned int i = 0; i < node.faces.size(); ++i)
    {
        const unsigned int sides = classifyFace(*node.faces[i], node, bestSplit, bestAxis);
        if (sides & 1) node.children[0]->faces.push_back(node.faces[i]);
        if (sides & 2) node.children[1]->faces.push_back(node.faces[i]);
    }
    build2(*node.children[0], depth + 1);
    build2(*node.children[1], depth + 1);
}

 
unsigned int BspBuilder::classifyFace(const BspBuilderFace& face, const BspBuilderNode& node,
                                      float split, int axis)
/* RECON: different 33:22430 */ {
    const float maximum = (&face.clippedBounds.maxs.x)[axis];
    const float minimum = (&face.clippedBounds.mins.x)[axis];
    unsigned int sides = split < maximum ? 2 : 0;
    if (minimum < split) sides |= 1;
    if (minimum == split && minimum == maximum)
    {
#if DEDICATED && !defined(_MSC_VER)
         
        
        if (!((((((&node.bounds.maxs.x)[axis]))-((split))))>((((split))-(((&node.bounds.mins.x)[axis])))))) sides|=2;
        else sides|=1;
#else
        if (!((&node.bounds.maxs.x)[axis] - split > split - (&node.bounds.mins.x)[axis]))
            sides |= 2;
        else sides |= 1;
#endif
    }
    return sides;
}

namespace {

inline bool boundsOverlap(const AABB& a, const AABB& b)  // [CHOSEN, not recovered] inline bool function proven, name guessed
/* RECON: unverified */ {  // [CHOSEN, not recovered] body of helper with guessed name
    return a.maxs.x > b.mins.x && b.maxs.x > a.mins.x  // [CHOSEN, not recovered] body of helper with guessed name
        && a.maxs.y > b.mins.y && b.maxs.y > a.mins.y  // [CHOSEN, not recovered] body of helper with guessed name
        && a.maxs.z > b.mins.z && b.maxs.z > a.mins.z;  // [CHOSEN, not recovered] body of helper with guessed name
}  // [CHOSEN, not recovered] body of helper with guessed name

}


void BspBuilder::partition(const std::vector<BspBuilderFace*>& faces, const AABB&,
    const AABB& left, std::vector<BspBuilderFace*>& leftFaces,
    const AABB& right, std::vector<BspBuilderFace*>& rightFaces,
    int axis, float split, std::vector<BspBuilderFace*>& coplanar)
{
    for (unsigned int i = 0; i < faces.size(); ++i)
    {
        const AABB& bounds = faces[i]->bounds;
#if DEDICATED && !defined(_MSC_VER)
         
         
        
        const float minDistance = fabsf(component(bounds.mins, axis) - split);  // [CHOSEN, not recovered] local name guessed, early computation proven
        const float maxDistance = fabsf(component(bounds.maxs, axis) - split);  // [CHOSEN, not recovered] local name guessed, early computation proven
        if (m_coplanarEpsilon > minDistance && m_coplanarEpsilon > maxDistance)
#else
        if (fabsf((&bounds.mins.x)[axis] - split) < m_coplanarEpsilon
            && fabsf((&bounds.maxs.x)[axis] - split) < m_coplanarEpsilon)
#endif
        {
            coplanar.push_back(faces[i]);
            continue;
        }
        AABB testLeft = left, testRight = right;
        for (int a = 0; a < 3; ++a)
        {
#if DEDICATED && !defined(_MSC_VER)
            if (m_epsilon > fabsf(component(bounds.maxs, a) - component(bounds.mins, a)))  // [CHOSEN, not recovered] form of epsilon test chosen
            {
                if (component(bounds.mins, a) >= component(left.mins, a) - m_epsilon  // [CHOSEN, not recovered] form of epsilon test chosen
                    && component(left.maxs, a) + m_epsilon >= component(bounds.mins, a))  // [CHOSEN, not recovered] form of epsilon test chosen
                {
                    component(testLeft.mins, a) = -1e9f;
                    component(testLeft.maxs, a) = 1e9f;
                }
                if (component(bounds.mins, a) >= component(right.mins, a) - m_epsilon  // [CHOSEN, not recovered] form of epsilon test chosen
                    && component(right.maxs, a) + m_epsilon >= component(bounds.mins, a))  // [CHOSEN, not recovered] form of epsilon test chosen
                {
                    component(testRight.mins, a) = -1e9f;
                    component(testRight.maxs, a) = 1e9f;
                }
            }
#else
            const float low = (&bounds.mins.x)[a];
            if (fabsf((&bounds.maxs.x)[a] - low) < m_epsilon)
            {
                if (low >= (&left.mins.x)[a] - m_epsilon && (&left.maxs.x)[a] + m_epsilon >= low)
                { (&testLeft.mins.x)[a] = -1e9f; (&testLeft.maxs.x)[a] = 1e9f; }
                if (low >= (&right.mins.x)[a] - m_epsilon && (&right.maxs.x)[a] + m_epsilon >= low)
                { (&testRight.mins.x)[a] = -1e9f; (&testRight.maxs.x)[a] = 1e9f; }
            }
#endif
        }
        const bool intersectsLeft = boundsOverlap(bounds, testLeft);  // [CHOSEN, not recovered] call of helper with guessed name
        const bool intersectsRight = boundsOverlap(bounds, testRight);  // [CHOSEN, not recovered] call of helper with guessed name
        if (intersectsLeft && triangleToAABBIntersection(testLeft.mins, testLeft.maxs,
            m_vertices[static_cast<unsigned short>(faces[i]->face->v0)],
            m_vertices[static_cast<unsigned short>(faces[i]->face->v1)],
            m_vertices[static_cast<unsigned short>(faces[i]->face->v2)]))
            leftFaces.push_back(faces[i]);
        if (intersectsRight && triangleToAABBIntersection(testRight.mins, testRight.maxs,
            m_vertices[static_cast<unsigned short>(faces[i]->face->v0)],
            m_vertices[static_cast<unsigned short>(faces[i]->face->v1)],
            m_vertices[static_cast<unsigned short>(faces[i]->face->v2)]))
            rightFaces.push_back(faces[i]);
    }
}

 
float BspBuilder::computeCost(const AABB& bounds, unsigned int count)
/* RECON: different 33:12609 */ {
#if DEDICATED && !defined(_MSC_VER)
    return ((float)(bspCost(bounds,count)));
#else
    const float x = bounds.maxs.x - bounds.mins.x;
    const float y = bounds.maxs.y - bounds.mins.y;
    const float z = bounds.maxs.z - bounds.mins.z;
     
     
    return (x * z + x * y + z * y) * static_cast<float>(count);
#endif
}


void BspBuilder::createLeaf(const BspBuilderNode& node, unsigned int depth)
/* RECON: different 33:28911 */ {
    ++m_leafCount;
    if (!node.faces.empty())
    {
        const unsigned int count = static_cast<unsigned int>(node.faces.size());
        m_faceStatistics.total += count;
        if (count > m_faceStatistics.maximum) m_faceStatistics.maximum = count;
        if (count < m_faceStatistics.minimum) m_faceStatistics.minimum = count;
        ++m_faceStatistics.count;
        m_depthStatistics.total += depth;
        if (depth > m_depthStatistics.maximum) m_depthStatistics.maximum = depth;
        if (depth < m_depthStatistics.minimum) m_depthStatistics.minimum = depth;
        ++m_depthStatistics.count;
        m_numFaceReferences += static_cast<unsigned int>(node.faces.size());
    }
    else ++m_emptyLeaves;
}

 
 
void BspBuilder::deleteNode(BspBuilderNode* node)
{
    if (node)
    {
        for (unsigned int side = 0; side < 2; ++side) deleteNode(node->children[side]);
        delete node;
    }
}
} } }
