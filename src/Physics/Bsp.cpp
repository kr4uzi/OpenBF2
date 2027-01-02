/* RECON: partial 33:3694 */ #line 1 "Physics/Bsp.cpp"
 
 
 

#include "Bsp.h"

#include <string>
#include <iostream>
#include <cmath>
#include <cstdio>
#include <cfloat>
#include <cstddef>

#include "../Core/Debug.h"
#include "../IO/Stream/IStream.h"
#include "CollisionGeometry.h"
#include "GeomUtil.h"
#include "../Platform/X87Compat.h"
#include "ResponseArithmetic.h"

namespace dice {
namespace hfe {
namespace world {

#if defined(_M_IX86)






#endif


int Bsp::m_totalCheckedFaces = 0;
std::vector<const BspNode::Face*>* Bsp::m_argFaces = 0;
const Vec3* Bsp::m_argPosition = 0;
Vec3 Bsp::m_argDirection(0.0f, 0.0f, 0.0f);
const Vec3 BspNode::axis[3] = {
    Vec3(1.0f, 0.0f, 0.0f),
    Vec3(0.0f, 1.0f, 0.0f),
    Vec3(0.0f, 0.0f, 1.0f)
};
const Vec3* Bsp::m_argPositionAndDirection = 0;
float Bsp::m_argRadius = 0.0f;
int globalCheckCounter = 0;

namespace {
inline float dotProduct(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 vectorDifference(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    Vec3 result(a.x - b.x, a.y - b.y, a.z - b.z);
    return result;
}

inline Vec3 offsetFrom(const Vec3& a, float x, float y, float z)
/* RECON: unverified */ {
    return Vec3(a.x - x, a.y - y, a.z - z);
}

inline void setVector(Vec3& v, float x, float y, float z)
/* RECON: unverified */ {
    v.x = x;
    v.y = y;
    v.z = z;
}

inline float& component(Vec3& v, int axis)
/* RECON: unverified */ {
    return (&v.x)[axis];
}

inline const float& component(const Vec3& v, int axis)
/* RECON: unverified */ {
    return (&v.x)[axis];
}
}  

 
 
BspNode::BspNode()
/* RECON: different 33:11486 33:36989 */ {
    faceCount = 0; faces = 0;
    planePoint.x = 0.0f;
    planePoint.y = 0.0f;
    planePoint.z = 0.0f;
    planeNormal.x = 0.0f;
    planeNormal.y = 0.0f;
    planeNormal.z = 0.0f;
    childNode1 = 0; childNode2 = 0;
}


void BspNode::destroy()
{
    if (faces)      { delete[] faces; faces = 0; }
    if (childNode1) { childNode1->destroy(); delete childNode1; childNode1 = 0; }
    if (childNode2) { childNode2->destroy(); delete childNode2; childNode2 = 0; }
}


bool BspNode::load(io::IStream* stream, Face**& faceLists, Face*& faceRecords, BspNode*& nodes)
/* RECON: different 33:24740 */ {
    char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
    stream->read(&planePoint, 24);
    stream->read(&faceCount, 4);
    if (faceCount)
    {
        faces = faceLists;
        faceLists += faceCount;
    }
    else faces = 0;
    for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
    {
        int index;
        stream->read(&index, 4);
        faces[i] = faceRecords + index;
    }
    bool hasLeft;
    stream->read(&hasLeft, 1);
    if (hasLeft)
    {
        childNode1 = nodes++;
        childNode1->load(stream, faceLists, faceRecords, nodes);
    }
    bool hasRight;
    stream->read(&hasRight, 1);
    if (hasRight)
    {
        childNode2 = nodes++;
        childNode2->load(stream, faceLists, faceRecords, nodes);
    }
    return true;
}

 
bool BspNode::save(io::IStream* stream, const Bsp& bsp) const
/* RECON: different 33:22940 */ {
    char buffer[332];  // [CHOSEN, not recovered] unused buffer for stack size
    stream->write(&planePoint, 24);
    const int count = faceCount;
    stream->write(&count, 4);
    for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
    {
        const unsigned int index = bsp.findFaceIndex(faces[i]);
        stream->write(&index, 4);
    }
    const bool hasLeft = childNode1 != 0;
    unsigned char leftFlag = hasLeft;
    stream->write(&leftFlag, 1);
    if (hasLeft) childNode1->save(stream, bsp);
    const bool hasRight = childNode2 != 0;
    unsigned char rightFlag = hasRight;
    stream->write(&rightFlag, 1);
    if (hasRight) childNode2->save(stream, bsp);
    return true;
}

 
void BspNode::addFace(Face* face)
{
    faces[faceCount++] = face;
}

namespace {
 
inline unsigned int legacyFaceSides(const BspNode::Face& face, const std::vector<Vec3>& vertices,
                                     const Vec3& point, const Vec3& normal)
/* RECON: unverified */ {
    const unsigned short* indices = &face.v0;
    unsigned int previous = 0;
    for (int i = 0; i < 3; ++i)
    {
        const Vec3& vertex = vertices[indices[i]];
        const Vec3 delta(vertex.x - point.x, vertex.y - point.y, vertex.z - point.z);
        const float distance = dotProduct(delta, normal);
        const unsigned int side = 1 + !(distance < 0.0f);
        if (i > 0 && side != previous) return 3;
        previous = side;
    }
    return previous;
}
}

 
void BspNode::autoSplit(const LocalBoundingBox& bounds, Bsp& bsp)
{
    if (findSplitPlane(bounds, bsp))
    {
        createChildNodesFromSplitPlane(bsp);
        LocalBoundingBox left, right;
        splitBoundingBox(&left, &right, bounds, *reinterpret_cast<const SplitPlane*>(&planePoint));
        if (childNode1) childNode1->autoSplit(left, bsp);
        if (childNode2) childNode2->autoSplit(right, bsp);
    }
}

 
bool BspNode::findSplitPlane(const LocalBoundingBox& bounds, Bsp& bsp)
/* RECON: different 33:67860 */ {
    if (faceCount != 0 && static_cast<unsigned int>(faceCount) < static_cast<unsigned int>(bsp.m_minSplitFaces))
        return false;
    const int majorAxis = bounds.getMajorAxis();
    const Vec3& size = const_cast<LocalBoundingBox&>(bounds).getSize();
    float step = (&size.x)[majorAxis];
    if (step < bsp.m_minSplitSize) return false;
    const float minimum = (&bounds.m_min.x)[majorAxis];
    planePoint = vec3Scaled(axis[majorAxis], minimum);
    planeNormal = axis[majorAxis];
    step *= 0.5f;
    float& split = (&planePoint.x)[majorAxis];
    split += step;
    int leftCount = -1;
    const float tolerance = bsp.m_minSplitSize / 25.0f;
    int previous;
    do
    {
        previous = leftCount;
        leftCount = 0;
        for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
            leftCount += legacyFaceSides(*faces[i], *bsp.m_buildVertices, planePoint, planeNormal) & 1;
        step *= 0.5f;
        if (step < tolerance) break;
        const int half = static_cast<int>(static_cast<unsigned int>(faceCount) >> 1);
        if (leftCount < half) split += step;
        else
        {
            if (leftCount <= half) break;
            split -= step;
        }
    } while (leftCount != previous);
    if (!(split >= tolerance + (&bounds.m_min.x)[majorAxis])) return false;
    if (!(tolerance + (&bounds.m_max.x)[majorAxis] >= split)) return false;
    return bsp.m_minSplitFaces / 2 < leftCount
        && leftCount < static_cast<int>(static_cast<unsigned int>(faceCount)
                       - (static_cast<unsigned int>(bsp.m_minSplitFaces) >> 1));
}

 
void BspNode::createChildNodesFromSplitPlane(Bsp& bsp)
/* RECON: different 33:61700 */ {
    std::vector<Face*> left, right;
    for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
    {
        const unsigned int sides = legacyFaceSides(*faces[i], *bsp.m_buildVertices, planePoint, planeNormal);
        if (sides & 1) left.push_back(faces[i]);
        if (sides & 2) right.push_back(faces[i]);
    }
    if (left.size()) childNode1 = bsp.allocateNewBspNode(left);
    if (right.size()) childNode2 = bsp.allocateNewBspNode(right);
    if (faces) delete[] faces;
    faces = 0;
    bsp.m_totalFaceRefs -= faceCount;
    faceCount = 0;
}

 
void BspNode::splitBoundingBox(LocalBoundingBox* left, LocalBoundingBox* right,
    const LocalBoundingBox& bounds, const SplitPlane& plane)
{
    setVector(left->m_min, component(bounds.m_min, 0), component(bounds.m_min, 1),
              component(bounds.m_min, 2));
    setVector(left->m_max, component(bounds.m_max, 0), component(bounds.m_max, 1),
              component(bounds.m_max, 2));
    left->m_derivedDataDirty = true;
    setVector(right->m_min, component(bounds.m_min, 0), component(bounds.m_min, 1),
              component(bounds.m_min, 2));
    setVector(right->m_max, component(bounds.m_max, 0), component(bounds.m_max, 1),
              component(bounds.m_max, 2));
    right->m_derivedDataDirty = true;
    const int axis = bounds.getMajorAxis();
    component(left->m_max, axis) = component(plane.point, axis);
    component(right->m_min, axis) = component(plane.point, axis);
}

 
void BspNode::autoAddSplitPlane(const std::vector<Vec3>& vertices, const Vec3& minimum,
    const Vec3& maximum, const Vec3& normal, float step, Bsp& bsp)
/* RECON: different 33:14211 */ {
    const unsigned int count = static_cast<unsigned int>(faceCount);
    if (count != 0 && count < 10) return;
    if (!count)
    {
        if (childNode1) childNode1->autoAddSplitPlane(vertices, minimum, maximum, normal, step, bsp);
        if (childNode2) childNode2->autoAddSplitPlane(vertices, minimum, maximum, normal, step, bsp);
        return;
    }

    Vec3 point = minimum;
    for (int i = 0; i < 3; ++i)
        if (component(normal, i) == 0.0f) component(point, i) = 0.0f;
    SplitPlane best;
    const Vec3 increment(normal.x * step, normal.y * step, normal.z * step);
    float bestCost = 10.0f;
    for (;;)
    {
        const Vec3 currentPoint(point.x, point.y, point.z);
        const Vec3 currentNormal(normal.x, normal.y, normal.z);
        planePoint.set(currentPoint.x, currentPoint.y, currentPoint.z);
        planeNormal.set(currentNormal.x, currentNormal.y, currentNormal.z);
        int leftCount = 0, rightCount = 0;
        for (unsigned int i = 0; i < count; ++i)
        {
            const unsigned int sides = legacyFaceSides(*faces[i], vertices, currentPoint, currentNormal);
            leftCount += sides & 1;
            if (sides & 2) ++rightCount;
        }
        float cost = fabsf(static_cast<float>(leftCount) / count - 0.5f);
        if (cost < bestCost)
        {
            best.point = currentPoint;
            best.normal = currentNormal;
            bestCost = cost;
        }
        cost = fabsf(static_cast<float>(rightCount) / count - 0.5f);
        if (cost < bestCost)
        {
            best.point = currentPoint;
            best.normal = currentNormal;
            bestCost = cost;
        }
        point.x += increment.x;
        point.y += increment.y;
        point.z += increment.z;
        if (point.x > maximum.x || point.y > maximum.y || point.z > maximum.z)
            break;
    }
    if (bestCost == 10.0f)
        Debug(DebugTypeError, "Physics/Bsp.cpp", 0x304, "") << "no splitplane found";
    planePoint = best.point;
    planeNormal = best.normal;
    createChildNodesFromSplitPlane(bsp);
}

 
 
 
 
 
bool BspNode::getCollidingFaces(bool frontFaces) const
/* RECON: different 33:35443 */ {
    if (!faceCount)
    {
        bool found = false;
        const Vec3* p0 = Bsp::m_argPosition;
        const float s0 = dotProduct(vectorDifference(*p0, planePoint), planeNormal);
        const int first = s0 < 0.0f ? 1 : 2;
        const Vec3* p1 = Bsp::m_argPositionAndDirection;
        const float s1 = dotProduct(vectorDifference(*p1, planePoint), planeNormal);
        const int second = s1 < 0.0f ? 1 : 2;
        const int sides = first == second ? first : 3;
        if ((sides & 1) && childNode1)
            found |= childNode1->getCollidingFaces(frontFaces);
        if ((sides & 2) && childNode2)
            found |= childNode2->getCollidingFaces(frontFaces);
        return found;
    }

    for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
    {
        Face* f = faces[i];
        if (f->lastQueryStamp == globalCheckCounter)
            continue;
        f->lastQueryStamp = globalCheckCounter;
        const float dot = dotProduct(f->normal, Bsp::m_argDirection);
        if (dot == 0.0f)
            continue;
        const bool facing = dot > 0.0f;
        if (frontFaces != facing)
            Bsp::m_argFaces->push_back(f);
    }
    return true;
}

 
 
bool BspNode::getCollidingFacesInsideCapsule() const
/* RECON: different 33:17209 */ {
    if (!faceCount)
    {
        bool found = false;
        const Vec3* p0 = Bsp::m_argPosition;
        const float s0 = dotProduct(vectorDifference(*p0, planePoint), planeNormal);
        const Vec3* p1 = Bsp::m_argPositionAndDirection;
        const float s1 = dotProduct(vectorDifference(*p1, planePoint), planeNormal);
        if (Bsp::m_argRadius >= std::fabs(s0) || Bsp::m_argRadius >= fabsf(s1))
        {
            if (childNode1)
                found |= childNode1->getCollidingFacesInsideCapsule();
            if (childNode2)
                found |= childNode2->getCollidingFacesInsideCapsule();
            return found;
        }
        const BspNode* child = (s0 < 0.0f || s1 < 0.0f) ? childNode1 : childNode2;
        if (child)
            found |= child->getCollidingFacesInsideCapsule();
        return found;
    }

    for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
    {
        Face* face = faces[i];
        if (face->lastQueryStamp == globalCheckCounter)
            continue;
        face->lastQueryStamp = globalCheckCounter;
        const float dot = dotProduct(face->normal, Bsp::m_argDirection);
        if (dot >= 0.0f)
            continue;
        Bsp::m_argFaces->push_back(face);
    }
    return true;
}

 
 
bool BspNode::getCollidingFacesInsideSphere() const
/* RECON: different 33:28104 */ {
    if (!faceCount)
    {
        bool found = false;
        const Vec3& point = planePoint;
        const Vec3 d = offsetFrom(*Bsp::m_argPosition, point.x, point.y, point.z);
        const float distance = dotProduct(d, planeNormal);
        if (Bsp::m_argRadius >= std::fabs(distance))
        {
            if (childNode1)
                found |= childNode1->getCollidingFacesInsideSphere();
            if (childNode2)
                found |= childNode2->getCollidingFacesInsideSphere();
            return found;
        }
        const BspNode* child = distance < 0.0f ? childNode1 : childNode2;
        if (child)
            found |= child->getCollidingFacesInsideSphere();
        return found;
    }

    for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
    {
        Face* face = faces[i];
        if (face->lastQueryStamp == globalCheckCounter)
            continue;
        face->lastQueryStamp = globalCheckCounter;
        const float dot = dotProduct(face->normal, Bsp::m_argDirection);
        if (dot >= 0.0f)
            continue;
        Bsp::m_argFaces->push_back(face);
    }
    return true;
}

 
 
bool BspNode::getAllFaces(bool frontFaces) const
/* RECON: different 33:50707 */ {
    if (!faceCount)
    {
        bool found = false;
        if (childNode1)
            found |= childNode1->getCollidingFaces(frontFaces);
        if (childNode2)
            found |= childNode2->getCollidingFaces(frontFaces);
        return found;
    }

    for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
    {
        Face* face = faces[i];
        if (face->lastQueryStamp == globalCheckCounter)
            continue;
        face->lastQueryStamp = globalCheckCounter;
        const float dot = dotProduct(face->normal, Bsp::m_argDirection);
        if (dot >= 0.0f)
            continue;
        Bsp::m_argFaces->push_back(face);
    }
    return true;
}

 
 
Bsp::Bsp()
    : m_flag0(0)
{
    m_numFaces = 0; m_numNodes = 0;
    m_pool34 = 0; m_pool38 = 0;
    m_faceListSlots = 0;
    m_totalFaceRefs = 0;
    bspV8 = 0;
}

 

Bsp::~Bsp()
{
    destroy();
}

 
void Bsp::destroy()
{
    if (bspV8)
    {
        delete bspV8;
    }
    if (!m_flag0)
        bspNode.destroy();
    bspNode.faceCount = 0;
    bspNode.faces = 0;
    bspNode.childNode1 = 0;
    bspNode.childNode2 = 0;
    if (m_pool38) { delete[] static_cast<char*>(m_pool38); m_pool38 = 0; }
    if (m_pool34) { delete[] static_cast<char*>(m_pool34); m_pool34 = 0; }
    m_flag0 = 0;
    m_faceListSlots = 0;
    m_numFaces = 0;
    m_numNodes = 0;
     
}


bool Bsp::load(io::IStream* stream, const std::vector<Vec3>* vertices,
               const std::vector<CollisionFace>* faces)
{
    char buffer[332];  // [CHOSEN, not recovered] unused buffer for stack size
    bspV8 = new BspV8();
    return bspV8->load(stream, vertices, faces);
}


bool Bsp::save(io::IStream* stream) const
{
    char buffer[332];  // [CHOSEN, not recovered] unused buffer for stack size
    return bspV8 ? bspV8->save(stream) : false;
}

 
bool Bsp::getCollidingFaces(std::vector<const BspNode::Face*>& out, const Vec3& p0, const Vec3& p1,
                            bool frontFaces) const
/* RECON: different 33:51672 */ {
    if (bspV8)
        return bspV8->getCollidingFaces(out, p0, p1, 0.0f, !frontFaces);

    ++globalCheckCounter;
    m_argFaces = &out;
    m_argPosition = &p0;
    m_argPositionAndDirection = &p1;
    const Vec3 direction(p1.x - p0.x, p1.y - p0.y, p1.z - p0.z);
    m_argDirection.x = direction.x;
    m_argDirection.y = direction.y;
    m_argDirection.z = direction.z;
    bspNode.getCollidingFaces(frontFaces);
    m_totalCheckedFaces += static_cast<int>(out.size());
    return true;                                  
}

 
 
bool Bsp::getCollidingFacesInsideCapsule(std::vector<const BspNode::Face*>& out, const Vec3& p0,
                                         const Vec3& p1, float radius) const
/* RECON: different 33:33202 */ {
    if (bspV8)
        return bspV8->getCollidingFaces(out, p0, p1, radius, false);

    ++globalCheckCounter;
    m_argPosition = &p0;
    m_argPositionAndDirection = &p1;
    m_argFaces = &out;
    const Vec3 direction(p1.x - p0.x, p1.y - p0.y, p1.z - p0.z);
    m_argDirection.x = direction.x;
    m_argDirection.y = direction.y;
    m_argDirection.z = direction.z;
    m_argRadius = radius;
    bspNode.getCollidingFacesInsideCapsule();
    m_totalCheckedFaces += static_cast<int>(out.size());
    return true;
}

static int stub_22(int*) /* RECON: stub 33:60575 */ { int a[40]; a[0] = 0; a[1] = 0; stub_22(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_22(a); } return x+y+z; }
bool Bsp::build(const std::vector<Vec3>* vertices, const std::vector<CollisionFace>* faces, int a4)
{
    if (bspV8)
        return true;
    bspV8 = new BspV8();
    return bspV8->build(vertices, faces, a4);
}


namespace {
inline Vec3 vectorNegated(const Vec3& v) // [CHOSEN, not recovered] invented helper, name and signature guessed
/* RECON: unverified */ {
    return Vec3(-v.x, -v.y, -v.z); // [CHOSEN, not recovered] body of the invented helper
}

inline void assignVector(Vec3& self, const Vec3& rhs) // [CHOSEN, not recovered] invented helper, mirrors vec4Assign
/* RECON: unverified */ {
    self.x = rhs.x; // [CHOSEN, not recovered] body of the invented helper
    self.y = rhs.y; // [CHOSEN, not recovered] body of the invented helper
    self.z = rhs.z; // [CHOSEN, not recovered] body of the invented helper
}

inline bool isInsideBounds(const LocalBoundingBox& bounds, const Vec3& point) // [CHOSEN, not recovered] invented helper, name and signature guessed
/* RECON: unverified */ {
    return point.x >= bounds.m_min.x && point.y >= bounds.m_min.y && point.z >= bounds.m_min.z // [CHOSEN, not recovered] body of the invented helper
        && point.x <= bounds.m_max.x && point.y <= bounds.m_max.y && point.z <= bounds.m_max.z; // [CHOSEN, not recovered] body of the invented helper
}
}


const BspNode::Face* BspNode::getClosestFace(Context& context, const LocalBoundingBox& bounds) const // [CHOSEN, not recovered] place in file chosen for register state
/* RECON: different 33:39385 */ {
    if (!rayIntersectsBoundingBox(context.origin, context.inverseDirection, bounds)) return 0;
    if (!faceCount)
    {
        LocalBoundingBox boxes[2];
#if DEDICATED && !defined(_MSC_VER)


        const Vec3 offset = vectorDifference(context.origin, planePoint);
        const float* normal = &planeNormal.x; // [CHOSEN, not recovered] pointer access form chosen by trial
        const float side = offset.x * normal[0] + offset.y * normal[1] + offset.z * normal[2]; // [CHOSEN, not recovered] pointer access form chosen by trial
#else
        const Vec3 offset(context.origin.x - planePoint.x, context.origin.y - planePoint.y,
                              context.origin.z - planePoint.z);
        const float side = offset.z * planeNormal.z + offset.x * planeNormal.x + offset.y * planeNormal.y;
#endif
        const BspNode* children[2];
        if (side >= 0.0f)
        {
            children[0] = childNode2; children[1] = childNode1;
            splitBoundingBox(&boxes[1], &boxes[0], bounds, *reinterpret_cast<const SplitPlane*>(&planePoint));
        }
        else
        {
            children[0] = childNode1; children[1] = childNode2;
            splitBoundingBox(&boxes[0], &boxes[1], bounds, *reinterpret_cast<const SplitPlane*>(&planePoint));
        }
        for (int i = 0; i < 2; ++i)
            if (children[i])
            {
                const Face* face = children[i]->getClosestFace(context, boxes[i]);
                if (face) return face;
            }
        return 0;
    }
    context.closestAlong = FLT_MAX;
    const Face* closest = 0;
    for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
    {
        const Face* face = faces[i];
        BF_ASSERT(face); // [CHOSEN, not recovered] removed diagnostic, text guessed
        Vec3 hit(0.0f, 0.0f, 0.0f);
        const Vec3 normal = context.backFaces
            ? vectorNegated(face->normal) // [CHOSEN, not recovered] call of an invented helper
            : Vec3(face->normal.x, face->normal.y, face->normal.z); // [CHOSEN, not recovered] statement form chosen by trial
        float planeDistance, along;
        const std::vector<Vec3>& vertices = *context.vertices;
        if (checkFaceAndEdgeCollision(vertices[face->v0], vertices[face->v1], vertices[face->v2],
            normal, context.origin, context.end, hit, planeDistance, along, context.noFacingFilter, 0.0f)
            && along < context.closestAlong
            && isInsideBounds(bounds, hit)) // [CHOSEN, not recovered] call of an invented helper
        {
            closest = face;
            context.closestAlong = along;
            context.closestPlaneDistance = planeDistance;
            assignVector(context.closestPoint, hit); // [CHOSEN, not recovered] call of an invented helper
            if (context.firstHit) break; // [CHOSEN, not recovered] break instead of return closest guessed
        }
    }
    return closest;
}


void BspNode::printInfo(int depth)
/* RECON: different 33:61224 */ {
    static char str[2048];
    char buffer[332];  // [CHOSEN, not recovered] unused buffer for stack size
    if (!faceCount)
    {
        std::sprintf(str, "%*d splitPlane", 2 * depth, depth);
    }
    else
    {
        std::sprintf(str, "%*d leafSz ", 2 * depth, faceCount);
    }
    if (childNode1)
        childNode1->printInfo(depth + 1);
    if (childNode2)
        childNode2->printInfo(depth + 1);
}

 
const BspNode::Face* Bsp::getClosestFace(Vec3* outPoint, float* outT, float* outPlaneDist,
                                         const Vec3& p0, const Vec3& dir,
                                         const LocalBoundingBox& box,
                                         const std::vector<Vec3>& verts,
                                         bool noFacingFilter, bool backFaces, bool firstHit) const
/* RECON: different 33:56539 */ {
    if (bspV8)
        return bspV8->getClosestFace(outPoint, outT, outPlaneDist, p0, dir,
                                     noFacingFilter, backFaces, firstHit);
    BspNode::Context context;
    context.origin = p0;
    context.end = Vec3(p0.x + dir.x, p0.y + dir.y, p0.z + dir.z);
    float* inverse = &context.inverseDirection.x;
    const float* direction = &dir.x;
    for (int i = 0; i < 3; ++i)
        inverse[i] = 1.0f / direction[i];
    const BspNode::Face* face = 0;
    const float length = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    if (length > FLT_EPSILON)
    {
        context.vertices = &verts;
        context.noFacingFilter = noFacingFilter;
        context.backFaces = backFaces;
        context.firstHit = firstHit;
        face = bspNode.getClosestFace(context, box);
        if (face)
        {
            if (outPoint) *outPoint = context.closestPoint;
            if (outT) *outT = context.closestAlong;
            if (outPlaneDist) *outPlaneDist = context.closestPlaneDistance;
        }
    }
    return face;
}

 
bool rayIntersectsBoundingBox(const Vec3& origin, const Vec3& inverseDirection,
                               const LocalBoundingBox& bounds)
{
    const Vec3& boxMinimum = bounds.m_min;
    const Vec3& boxMaximum = bounds.m_max;
    float minimum, maximum;
    if (inverseDirection.x >= 0.0f)
    {
        minimum = (boxMinimum.x - origin.x) * inverseDirection.x;
        maximum = (boxMaximum.x - origin.x) * inverseDirection.x;
    }
    else
    {
        minimum = (boxMaximum.x - origin.x) * inverseDirection.x;
        maximum = (boxMinimum.x - origin.x) * inverseDirection.x;
    }
    float low, high;
    if (inverseDirection.y >= 0.0f)
    {
        low = (boxMinimum.y - origin.y) * inverseDirection.y;
        high = (boxMaximum.y - origin.y) * inverseDirection.y;
    }
    else
    {
        low = (boxMaximum.y - origin.y) * inverseDirection.y;
        high = (boxMinimum.y - origin.y) * inverseDirection.y;
    }
    if (minimum > high || low > maximum) return false;
    if (low > minimum) minimum = low;
    if (high < maximum) maximum = high;
    if (inverseDirection.z >= 0.0f)
    {
        low = (boxMinimum.z - origin.z) * inverseDirection.z;
        high = (boxMaximum.z - origin.z) * inverseDirection.z;
    }
    else
    {
        low = (boxMaximum.z - origin.z) * inverseDirection.z;
        high = (boxMinimum.z - origin.z) * inverseDirection.z;
    }
    if (minimum > high || low > maximum) return false;
    if (low > minimum) minimum = low;
    if (high < maximum) maximum = high;
    return minimum <= 1.0f && maximum >= 0.0f;
}


int Bsp::getFaceIndex(const BspNode::Face* face) const
{
    return static_cast<int>(face - bspV8->getFaceVector());
}


int Bsp::getApproxBspSize() const
{
    return 4 * (m_totalFaceRefs + 10 * m_numNodes + 6 * m_numFaces) + 84;
}

static int stub_29(int*) /* RECON: stub 33:39611 */ { int a[40]; stub_29(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_29(a); } return x+y+z; }
void Bsp::printInfo()
{
    bspNode.printInfo(0);
}

 
unsigned int Bsp::findFaceIndex(const BspNode::Face* face) const
{
    for (unsigned int i = 0; i < static_cast<unsigned int>(m_numFaces); ++i)
        if (bspV8->getFaceVector() + i == face)
            return i;
    Debug(DEBUGTYPE_6, "Physics/Bsp.cpp", 289) << "notfound";
    return 0;
}

 
BspNode* Bsp::allocateNewBspNode(std::vector<BspNode::Face*>& faces)
{
    ++m_numNodes;
    m_totalFaceRefs += static_cast<int>(faces.size());
    BspNode* node = new BspNode();
    node->faces = allocateNewFaceList(static_cast<int>(faces.size()));
    for (std::vector<BspNode::Face*>::iterator it = faces.begin(); it != faces.end(); ++it)
        node->addFace(*it);
    return node;
}


BspNode::Face** Bsp::allocateNewFaceList(int count)
{
    m_faceListSlots += count;
    return new BspNode::Face*[count];
}


const BspNode::Face* BspV8::getFaceVector() const
{
    return &m_faces[0];
}

}  
}  
}  
