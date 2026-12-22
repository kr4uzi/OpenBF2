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
/* RECON: different 33:12333 */ {
    Vec3 polygon[9] = {};
    unsigned int count = 0;
    const bool intersects = clipTriToAABB(polygon, &count, triangle, bounds.mins, bounds.maxs);
    if (intersects) output->fitPointSet(polygon, count);
    return intersects;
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
    : m_vertices(vertices), m_faces(0), m_root(0),
      m_minFaces(~0u), m_maxFaces(0), m_totalFaces(0), m_nonemptyLeaves(0),
      m_minDepth(~0u), m_deepestDepth(0), m_totalDepth(0), m_depthSamples(0),
      m_leafCount(0), m_emptyLeaves(0), m_numFaceReferences(0)
/* RECON: different 33:14859 33:55972 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    m_minImprovement=mode ? .05f : .1f;
    const float count=static_cast<float>(faces.size());
    const float argument=((float)((((count))/((logf(2))))));  
    const float depth=(((((logf(argument)))*((mode ? 1.7f : 1.2f))))+((mode ? 3 : 2)));  
    m_maxDepth=static_cast<unsigned int>(((long long)(depth)))+1u;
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
#endif
    m_leafThreshold = 6;
    m_smallNodeSize = 16;
    m_maxLeafSize = 255;
    m_epsilon = m_coplanarEpsilon = 0.00001f;
    m_faces = new BspBuilderFace[faces.size()];
    for (unsigned int i = 0; i < faces.size(); ++i)
    {
        BspBuilderFace& face = m_faces[i];
        face.face = &faces[i];
         
        const Vec3 triangle[3] = {vertices[static_cast<unsigned short>(faces[i].v0)],
            vertices[static_cast<unsigned short>(faces[i].v1)],
            vertices[static_cast<unsigned short>(faces[i].v2)]};
        face.bounds.fitPointSet(triangle, 3);
        face.index = i;
#if DEDICATED && !defined(_MSC_VER)
         
         
        float a[3],b[3]; float savedA[3],savedB[3];
        for (int lane=0;lane<3;++lane) {
            a[lane]=((((&triangle[2].x)[lane]))-(((&triangle[1].x)[lane])));
            b[lane]=((((&triangle[1].x)[lane]))-(((&triangle[0].x)[lane])));
            savedA[lane]=((float)(a[lane])); savedB[lane]=((float)(b[lane]));
        }
        face.normal.x=((float)(((((a[1])*(b[2])))-(((a[2])*(b[1]))))));
        face.normal.y=((float)((((((savedB[0]))*((savedA[2]))))-((((savedB[2]))*((savedA[0])))))));
        face.normal.z=((float)((((((savedB[1]))*((savedA[0]))))-((((savedB[0]))*((savedA[1])))))));
        const float nx=(face.normal.x),ny=(face.normal.y),nz=(face.normal.z);
        const float nn=((((((ny)*(ny)))+(((nx)*(nx)))))+(((nz)*(nz))));
        if (!(((FLT_EPSILON))>((std::fabs(((float)(((nn)-((1)))))))))) {
            if ((((FLT_EPSILON))>(fabsf(nn)))) face.normal.x = face.normal.y = face.normal.z = 0.0f;
            else {
                float root=sqrtf(nn);
                if (((root)!=(root))) root=(::sqrtf(((float)(nn))));
                const float inverse=(((1))/(root));
                face.normal.x = nx * inverse;
                face.normal.y = ny * inverse;
                face.normal.z = nz * inverse;
            }
        }
#else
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
    m_root->bounds.fitPointSet(vertices.empty() ? 0 : &vertices[0], static_cast<unsigned int>(vertices.size()));
    m_root->faces.resize(faces.size(), 0);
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
        BspBuilderNode& child = *node.children[side];
        if (child.children[0] || child.children[1])
        {
            result.faceCount[side] = 0;
            result.faceIndices[side] = 0;
            result.children[side] = buildSimpleNode(child);
        }
        else
        {
            result.faceCount[side] = static_cast<unsigned int>(child.faces.size());
            if (result.faceCount[side])
            {
                result.faceIndices[side] = &m_faceReferences[0] + m_faceReferences.size();
                for (unsigned int i = 0; i < result.faceCount[side]; ++i)
                    m_faceReferences.push_back(child.faces[i]->index);
            }
            else result.faceIndices[side] = 0;
            result.children[side] = 0;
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

 
void BspBuilder::build2(BspBuilderNode& node, unsigned int depth)
/* RECON: different 33:39016 */ {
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
    const float targetCost = (1.0f - m_minImprovement) * computeCost(node.bounds, count);
    for (unsigned int i = 0; i < node.faces.size(); ++i)
    {
        BspBuilderFace& face = *node.faces[i];
        const Vec3 triangle[3] = {m_vertices[static_cast<unsigned short>(face.face->v0)],
            m_vertices[static_cast<unsigned short>(face.face->v1)],
            m_vertices[static_cast<unsigned short>(face.face->v2)]};
        face.clippedAway = !getMinimalTriAABBInAABB(&face.clippedBounds, triangle, node.bounds);
    }
    unsigned int bestLeftCount = count, bestRightCount = count;
    for (int axis = 0; axis < 3; ++axis)
        for (unsigned int i = 0; i < node.faces.size(); ++i)
        {
            const BspBuilderFace& candidate = *node.faces[i];
            if (candidate.clippedAway) continue;
            const float planes[2] = {(&candidate.clippedBounds.mins.x)[axis],
                                      (&candidate.clippedBounds.maxs.x)[axis]};
            for (unsigned int plane = 0; plane < 2; ++plane)
            {
                unsigned int leftCount = 0, rightCount = 0;
                for (unsigned int j = 0; j < node.faces.size(); ++j)
                {
                    const unsigned int sides = classifyFace(*node.faces[j], node, planes[plane], axis);
                    leftCount += sides & 1;
                    if (sides & 2) ++rightCount;
                }
                AABB left = node.bounds, right = node.bounds;
                (&left.maxs.x)[axis] = planes[plane];
                (&right.mins.x)[axis] = planes[plane];
                const float leftCost = computeCost(left, leftCount);
                const float cost = leftCost + computeCost(right, rightCount);
                if (cost < bestCost)
                {
                    bestCost = cost; bestAxis = axis; bestSplit = planes[plane];
                    bestLeftCount = leftCount; bestRightCount = rightCount;
                    bestLeft = left; bestRight = right;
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
    node.children[0]->faces.reserve(bestLeftCount);
    node.children[0]->bounds = bestLeft;
    node.children[1] = new BspBuilderNode;
    node.children[1]->faces.reserve(bestRightCount);
    node.children[1]->bounds = bestRight;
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

 
void BspBuilder::partition(const std::vector<BspBuilderFace*>& faces, const AABB&,
    const AABB& left, std::vector<BspBuilderFace*>& leftFaces,
    const AABB& right, std::vector<BspBuilderFace*>& rightFaces,
    int axis, float split, std::vector<BspBuilderFace*>& coplanar)
/* RECON: different 33:13315 */ {
    for (unsigned int i = 0; i < faces.size(); ++i)
    {
        const AABB& bounds = faces[i]->bounds;
#if DEDICATED && !defined(_MSC_VER)
         
         
        
        if ((((m_coplanarEpsilon))>(fabsf(((((&bounds.mins.x)[axis]))-((split))))))
            && (((m_coplanarEpsilon))>((std::fabs(((float)(((((&bounds.maxs.x)[axis]))-((split))))))))))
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
            const float low = (&bounds.mins.x)[a];
#if DEDICATED && !defined(_MSC_VER)
             
             
            if ((((m_epsilon))>(fabsf(((((&bounds.maxs.x)[a]))-((low))))))) {
                if ((((low))>=(((((&left.mins.x)[a]))-((m_epsilon))))) &&
                    ((((((&left.maxs.x)[a]))+((m_epsilon))))>=((low))))
                    { (&testLeft.mins.x)[a]=-1e9f; (&testLeft.maxs.x)[a]=1e9f; }
                if ((((low))>=(((((&right.mins.x)[a]))-((m_epsilon))))) &&
                    ((((((&right.maxs.x)[a]))+((m_epsilon))))>=((low))))
                    { (&testRight.mins.x)[a]=-1e9f; (&testRight.maxs.x)[a]=1e9f; }
            }
#else
            if (fabsf((&bounds.maxs.x)[a] - low) < m_epsilon)
            {
                if (low >= (&left.mins.x)[a] - m_epsilon && (&left.maxs.x)[a] + m_epsilon >= low)
                { (&testLeft.mins.x)[a] = -1e9f; (&testLeft.maxs.x)[a] = 1e9f; }
                if (low >= (&right.mins.x)[a] - m_epsilon && (&right.maxs.x)[a] + m_epsilon >= low)
                { (&testRight.mins.x)[a] = -1e9f; (&testRight.maxs.x)[a] = 1e9f; }
            }
#endif
        }
        const bool intersectsLeft = bounds.maxs.x > testLeft.mins.x && testLeft.maxs.x > bounds.mins.x
            && bounds.maxs.y > testLeft.mins.y && testLeft.maxs.y > bounds.mins.y
            && bounds.maxs.z > testLeft.mins.z && testLeft.maxs.z > bounds.mins.z;
        const bool intersectsRight = bounds.maxs.x > testRight.mins.x && testRight.maxs.x > bounds.mins.x
            && bounds.maxs.y > testRight.mins.y && testRight.maxs.y > bounds.mins.y
            && bounds.maxs.z > testRight.mins.z && testRight.maxs.z > bounds.mins.z;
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
        m_totalFaces += count;
        if (count > m_maxFaces) m_maxFaces = count;
        if (count < m_minFaces) m_minFaces = count;
        ++m_nonemptyLeaves;
        m_totalDepth += depth;
        if (depth > m_deepestDepth) m_deepestDepth = depth;
        if (depth < m_minDepth) m_minDepth = depth;
        ++m_depthSamples;
        m_numFaceReferences += static_cast<unsigned int>(node.faces.size());
    }
    else ++m_emptyLeaves;
}

 
 
void BspBuilder::deleteNode(BspBuilderNode* node)
/* RECON: different 33:54682 */ {
    if (node)
    {
        for (int side = 0; side < 2; ++side) deleteNode(node->children[side]);
        delete node;
    }
}
} } }
