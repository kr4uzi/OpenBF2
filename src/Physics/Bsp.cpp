/* RECON: partial 33:3694 */ #line 1 "Physics/Bsp.cpp"
 
 
 

#include "Bsp.h"

#include <string>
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
const Vec3* Bsp::m_argPositionAndDirection = 0;
float Bsp::m_argRadius = 0.0f;
int globalCheckCounter = 0;

namespace {
 
}  

 
 
BspNode::BspNode()
/* RECON: different 33:11486 33:36989 */ {
    faceCount = 0; faces = 0;
    planePoint.x = planePoint.y = planePoint.z = 0.0f;
    planeNormal.x = planeNormal.y = planeNormal.z = 0.0f;
    childNode1 = 0; childNode2 = 0;
}


void BspNode::destroy()
{
    if (faces)      { delete[] faces; faces = 0; }
    if (childNode1) { childNode1->destroy(); delete childNode1; childNode1 = 0; }
    if (childNode2) { childNode2->destroy(); delete childNode2; childNode2 = 0; }
}


void BspNode::addFace(Face* face)
{
    faces[faceCount++] = face;
}

 
bool BspNode::load(io::IStream* stream, Face**& faceLists, Face*& faceRecords, BspNode*& nodes)
/* RECON: different 33:24740 */ {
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
    unsigned char hasLeft;
    stream->read(&hasLeft, 1);
    if (hasLeft)
    {
        childNode1 = nodes++;
        childNode1->load(stream, faceLists, faceRecords, nodes);
    }
    unsigned char hasRight;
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
    stream->write(&planePoint, 24);
    const int count = faceCount;
    stream->write(&count, 4);
    for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
    {
        const unsigned int index = bsp.findFaceIndex(faces[i]);
        stream->write(&index, 4);
    }
    const bool hasLeft = childNode1 != 0;
    stream->write(&hasLeft, 1);
    if (hasLeft) childNode1->save(stream, bsp);
    const bool hasRight = childNode2 != 0;
    stream->write(&hasRight, 1);
    if (hasRight) childNode2->save(stream, bsp);
    return true;
}

namespace {
 
unsigned int legacyFaceSides(const BspNode::Face& face, const std::vector<Vec3>& vertices,
                              const Vec3& point, const Vec3& normal)
/* RECON: unverified */ {
    const unsigned short indices[3] = {face.v0, face.v1, face.v2};
    unsigned int previous = 0;
    for (int i = 0; i < 3; ++i)
    {
        const Vec3& vertex = vertices[indices[i]];
        const float distance = (vertex.x - point.x) * normal.x
                             + (vertex.y - point.y) * normal.y
                             + (vertex.z - point.z) * normal.z;
        const unsigned int side = 1 + !(distance < 0.0f);
        if (i > 0 && side != previous) return 3;
        previous = side;
    }
    return previous;
}
}

 
void BspNode::autoSplit(const LocalBoundingBox& bounds, Bsp& bsp)
/* RECON: different 33:55062 */ {
    if (findSplitPlane(bounds, bsp))
    {
        createChildNodesFromSplitPlane(bsp);
        LocalBoundingBox left, right;
        const SplitPlane plane = {planePoint, planeNormal};
        splitBoundingBox(&left, &right, bounds, plane);
        if (childNode1) childNode1->autoSplit(left, bsp);
        if (childNode2) childNode2->autoSplit(right, bsp);
    }
}

 
bool BspNode::findSplitPlane(const LocalBoundingBox& bounds, Bsp& bsp)
/* RECON: different 33:67860 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    using namespace response_arithmetic;
    if (faceCount && static_cast<unsigned int>(faceCount)<static_cast<unsigned int>(bsp.m_minSplitFaces)) return false;
    const int axis=bounds.getMajorAxis();
    const Vec3& size=const_cast<LocalBoundingBox&>(bounds).getSize();
    float step=(&size.x)[axis];
    if (step<bsp.m_minSplitSize) return false;
    const Vec3 axes[]={Vec3(1.0f,0.0f,0.0f),Vec3(0.0f,1.0f,0.0f),Vec3(0.0f,0.0f,1.0f)};
    const float minimum=(&bounds.m_min.x)[axis];
    planePoint=Vec3(((float)((((axes[axis].x))*((minimum))))),
                ((float)((((axes[axis].y))*((minimum))))),
                ((float)((((axes[axis].z))*((minimum))))));
    planeNormal=axes[axis];
    const float half=(((.5f))*((step)));
    step=((float)(half));
    float& split=(&planePoint.x)[axis];
    split=((float)(((half)+((split)))));
    const float tolerance=((float)((((bsp.m_minSplitSize))/((25)))));
    int leftCount=-1,previous;
    do {
        previous=leftCount; leftCount=0;
        for (unsigned int i=0;i<static_cast<unsigned int>(faceCount);++i) {
            const Face& face=*faces[i];
            const unsigned short indices[]={face.v0,face.v1,face.v2};
            unsigned int sides=0;
            for (int vertex=0;vertex<3;++vertex) {
                const Vector delta=difference((*bsp.m_buildVertices)[indices[vertex]],planePoint);
                stored(delta);
                const float distance=dot(delta,response_arithmetic::load(planeNormal));
                const unsigned int side=1+!(((0))>(distance));
                if (vertex && sides!=side) { sides=3; break; }
                sides=side;
            }
            leftCount+=sides&1;
        }
        const float next=(((.5f))*((step)));
        step=((float)(next));
        if (step<tolerance) break;
        const int halfCount=static_cast<unsigned int>(faceCount)>>1;
        if (leftCount<halfCount) split=((float)(((next)+((split)))));
        else {
            if (leftCount<=halfCount) break;
            split=((float)((((split))-((step)))));
        }
    } while (leftCount!=previous);
     
    if (!(((split))>=((((tolerance))+(((&bounds.m_min.x)[axis])))))) return false;
    if (!(((((tolerance))+(((&bounds.m_max.x)[axis]))))>=((split)))) return false;
    return bsp.m_minSplitFaces/2<leftCount &&
        leftCount<static_cast<int>(static_cast<unsigned int>(faceCount)-(static_cast<unsigned int>(bsp.m_minSplitFaces)>>1));
#else
    if (faceCount != 0 && static_cast<unsigned int>(faceCount) < static_cast<unsigned int>(bsp.m_minSplitFaces))
        return false;
    const int axis = bounds.getMajorAxis();
    const Vec3& size = const_cast<LocalBoundingBox&>(bounds).getSize();
    float step = (&size.x)[axis];
    if (step < bsp.m_minSplitSize) return false;
    const Vec3 axes[3] = {Vec3(1.0f, 0.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f), Vec3(0.0f, 0.0f, 1.0f)};
    const float minimum = (&bounds.m_min.x)[axis];
    planePoint = Vec3(axes[axis].x * minimum, axes[axis].y * minimum, axes[axis].z * minimum);
    planeNormal = axes[axis];
    step *= 0.5f;
    float& split = (&planePoint.x)[axis];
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
    if (!(split >= tolerance + (&bounds.m_min.x)[axis])) return false;
    if (!(tolerance + (&bounds.m_max.x)[axis] >= split)) return false;
    return bsp.m_minSplitFaces / 2 < leftCount
        && leftCount < static_cast<int>(static_cast<unsigned int>(faceCount)
                       - (static_cast<unsigned int>(bsp.m_minSplitFaces) >> 1));
#endif
}

 
void BspNode::createChildNodesFromSplitPlane(Bsp& bsp)
/* RECON: different 33:61700 */ {
    std::vector<Face*> left, right;
    for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
    {
#if DEDICATED && !defined(_MSC_VER)
         
        using namespace response_arithmetic;
        const Face& face=*faces[i];
        const unsigned short indices[]={face.v0,face.v1,face.v2};
        unsigned int sides=0;
        for (int vertex=0;vertex<3;++vertex) {
            const Vector delta=difference((*bsp.m_buildVertices)[indices[vertex]],planePoint);
            stored(delta);
            const float distance=dot(delta,response_arithmetic::load(planeNormal));
            const unsigned int side=1+!(((0))>(distance));
            if (vertex && sides!=side) { sides=3; break; }
            sides=side;
        }
#else
        const unsigned int sides = legacyFaceSides(*faces[i], *bsp.m_buildVertices, planePoint, planeNormal);
#endif
        if (sides & 1) left.push_back(faces[i]);
        if (sides & 2) right.push_back(faces[i]);
    }
    if (!left.empty()) childNode1 = bsp.allocateNewBspNode(left);
    if (!right.empty()) childNode2 = bsp.allocateNewBspNode(right);
    if (faces) delete[] faces;
    faces = 0;
    bsp.m_totalFaceRefs -= faceCount;
    faceCount = 0;
}

 
void BspNode::splitBoundingBox(LocalBoundingBox* left, LocalBoundingBox* right,
    const LocalBoundingBox& bounds, const SplitPlane& plane)
/* RECON: different 33:21307 */ {
    left->m_min = bounds.m_min;
    left->m_max = bounds.m_max;
    left->m_derivedDataDirty = true;
    right->m_min = bounds.m_min;
    right->m_max = bounds.m_max;
    right->m_derivedDataDirty = true;
    const int axis = bounds.getMajorAxis();
    (&left->m_max.x)[axis] = (&plane.point.x)[axis];
    (&right->m_min.x)[axis] = (&plane.point.x)[axis];
}

 
void BspNode::autoAddSplitPlane(const std::vector<Vec3>& vertices, const Vec3& minimum,
    const Vec3& maximum, const Vec3& normal, float step, Bsp& bsp)
/* RECON: different 33:14211 */ {
    const unsigned int count = static_cast<unsigned int>(faceCount);
    if (count - 1 <= 8) return;
    if (count)
    {
        Vec3 point = minimum;
        for (int axis = 0; axis < 3; ++axis)
            if ((&normal.x)[axis] == 0.0f) (&point.x)[axis] = 0.0f;
        SplitPlane best = {};
        Vec3 candidateNormal = normal;
        const Vec3 increment(normal.x * step, normal.y * step, step * normal.z);
        float bestCost = 10.0f;
        for (;;)
        {
            planePoint = point;
            planeNormal = candidateNormal;
            int leftCount = 0, rightCount = 0;
            for (unsigned int i = 0; i < count; ++i)
            {
#if DEDICATED && !defined(_MSC_VER)
                 
                using namespace response_arithmetic;
                const Face& face=*faces[i];
                const unsigned short indices[]={face.v0,face.v1,face.v2};
                unsigned int sides=0;
                for (int vertex=0;vertex<3;++vertex) {
                    const Vector delta=difference(vertices[indices[vertex]],point);
                    stored(delta);
                    const unsigned int side=1+!(((0))>(dot(delta,response_arithmetic::load(candidateNormal))));
                    if (vertex && sides!=side) { sides=3; break; }
                    sides=side;
                }
#else
                const unsigned int sides = legacyFaceSides(*faces[i], vertices, point, candidateNormal);
#endif
                leftCount += sides & 1;
                if (sides & 2) ++rightCount;
            }
#if DEDICATED && !defined(_MSC_VER)
             
             
            
            float cost=fabsf(static_cast<float>(leftCount)/static_cast<unsigned int>(faceCount)-.5f);
            if (cost<bestCost) { best.point=point; best.normal=candidateNormal; bestCost=cost; }
            cost=fabsf(static_cast<float>(rightCount)/static_cast<unsigned int>(faceCount)-.5f);
            if (cost<bestCost) { best.point=point; best.normal=candidateNormal; bestCost=cost; }
             
            const float px=(((point.x))+((increment.x))),py=(((point.y))+((increment.y))),
                       pz=(((point.z))+((increment.z)));
            point=Vec3(((float)(px)),((float)(py)),((float)(pz)));
            if (((px)>((maximum.x))) || ((py)>((maximum.y))) || ((pz)>((maximum.z))))
#else
            float cost = std::fabs(static_cast<float>(leftCount) / static_cast<float>(faceCount) - 0.5f);
            if (cost < bestCost) { best.point = point; best.normal = candidateNormal; bestCost = cost; }
            cost = std::fabs(static_cast<float>(rightCount) / static_cast<float>(faceCount) - 0.5f);
            if (cost < bestCost) { best.point = point; best.normal = candidateNormal; bestCost = cost; }
            point.x += increment.x; point.y += increment.y; point.z += increment.z;
            if (maximum.x < point.x || maximum.y < point.y || maximum.z < point.z)
#endif
            {
                if (bestCost == 10.0f)
                    Debug(DebugTypeError, "Physics/Bsp.cpp", 0x304, "") << "no splitplane found";
                planePoint = best.point;
                planeNormal = best.normal;
                createChildNodesFromSplitPlane(bsp);
                return;
            }
            candidateNormal = normal;
        }
    }
    if (childNode1) childNode1->autoAddSplitPlane(vertices, minimum, maximum, normal, step, bsp);
    if (childNode2) childNode2->autoAddSplitPlane(vertices, minimum, maximum, normal, step, bsp);
}

 
 
 
 
 
bool BspNode::getCollidingFaces(bool frontFaces) const
/* RECON: different 33:35443 */ {
    if (faceCount)
    {
        for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
        {
            Face* f = faces[i];
            if (f->lastQueryStamp == globalCheckCounter)
                continue;
            f->lastQueryStamp = globalCheckCounter;
#if DEDICATED && !defined(_MSC_VER)
             
            
            const float dot=(((((((Bsp::m_argDirection.y))*((f->normal.y))))+((((Bsp::m_argDirection.x))*((f->normal.x))))))+((((Bsp::m_argDirection.z))*((f->normal.z)))));
            if (!((dot)<=((0))) || !((dot)>=((0)))) {
                if (frontFaces!=((dot)>((0)))) Bsp::m_argFaces->push_back(f);
            }
#else
            const float dot = Bsp::m_argDirection.y * f->normal.y + Bsp::m_argDirection.x * f->normal.x
                            + Bsp::m_argDirection.z * f->normal.z;
            if (dot != 0.0f && frontFaces != (dot > 0.0f))
                Bsp::m_argFaces->push_back(f);
#endif
        }
        return true;
    }

     
#if DEDICATED && !defined(_MSC_VER)
     
    
    const Vec3* p0=Bsp::m_argPosition;
    const Vec3* p1=Bsp::m_argPositionAndDirection;
    const float x0=p0->x-planePoint.x,y0=p0->y-planePoint.y,z0=p0->z-planePoint.z;
    const float x1=p1->x-planePoint.x,y1=p1->y-planePoint.y,z1=p1->z-planePoint.z;
    const int first=!(0>y0*planeNormal.y+x0*planeNormal.x+z0*planeNormal.z)+1;
    const int second=!(0>y1*planeNormal.y+x1*planeNormal.x+z1*planeNormal.z)+1;
    int sides=first==second ? first : 3;
#else
    const Vec3* p0 = Bsp::m_argPosition;
    const Vec3* p1 = Bsp::m_argPositionAndDirection;
    const float s0 = (p0->y - planePoint.y) * planeNormal.y
                   + (p0->x - planePoint.x) * planeNormal.x
                   + (p0->z - planePoint.z) * planeNormal.z;
    const float s1 = (p1->y - planePoint.y) * planeNormal.y
                   + (p1->x - planePoint.x) * planeNormal.x
                   + (p1->z - planePoint.z) * planeNormal.z;
    int sides = 3;
    if ((s0 >= 0.0f) + 1 == (s1 >= 0.0f) + 1)
        sides = (s0 >= 0.0f) + 1;
#endif
    bool found = false;
    if ((sides & 1) && childNode1)
        found = childNode1->getCollidingFaces(frontFaces);
    if ((sides & 2) && childNode2)
        return childNode2->getCollidingFaces(frontFaces) | found;
    return found;
}

 
 
bool BspNode::getCollidingFacesInsideCapsule() const
/* RECON: different 33:17209 */ {
    if (faceCount)
    {
        for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
        {
            Face* face = faces[i];
            if (face->lastQueryStamp == globalCheckCounter)
                continue;
            face->lastQueryStamp = globalCheckCounter;
#if DEDICATED && !defined(_MSC_VER)
             
            using namespace response_arithmetic;
            if (!((dot(response_arithmetic::load(Bsp::m_argDirection),response_arithmetic::load(face->normal)))>=((0))))
                Bsp::m_argFaces->push_back(face);
#else
            const float dot = Bsp::m_argDirection.y * face->normal.y + Bsp::m_argDirection.x * face->normal.x
                            + Bsp::m_argDirection.z * face->normal.z;
            if (dot < 0.0f)
                Bsp::m_argFaces->push_back(face);
#endif
        }
        return true;  
    }

#if DEDICATED && !defined(_MSC_VER)
     
    using namespace response_arithmetic;
    const Vector first=difference(*Bsp::m_argPosition,planePoint),second=difference(*Bsp::m_argPositionAndDirection,planePoint);
    stored(first); stored(second);
    const float s0=dot(first,response_arithmetic::load(planeNormal)),s1=dot(second,response_arithmetic::load(planeNormal));
    const bool overlaps=(((Bsp::m_argRadius))>=((std::fabs(((float)(s0)))))) ||
        (((Bsp::m_argRadius))>=(fabsf(s1)));
    if (overlaps)
#else
    const Vec3* p0 = Bsp::m_argPosition;
    const Vec3* p1 = Bsp::m_argPositionAndDirection;
    const float s0 = (p0->y - planePoint.y) * planeNormal.y
                   + (p0->x - planePoint.x) * planeNormal.x
                   + (p0->z - planePoint.z) * planeNormal.z;
    const float s1 = (p1->y - planePoint.y) * planeNormal.y
                   + (p1->x - planePoint.x) * planeNormal.x
                   + (p1->z - planePoint.z) * planeNormal.z;
    if (std::fabs(s0) <= Bsp::m_argRadius || std::fabs(s1) <= Bsp::m_argRadius)
#endif
    {
        bool found = false;
        if (childNode1)
            found = childNode1->getCollidingFacesInsideCapsule();
        if (childNode2)
            return childNode2->getCollidingFacesInsideCapsule() | found;
        return found;
    }
     
     
#if DEDICATED && !defined(_MSC_VER)
    const BspNode* child=((((0))>(s0)) || (((0))>(s1))) ? childNode1 : childNode2;
#else
    const BspNode* child = (s0 < 0.0f || s1 < 0.0f) ? childNode1 : childNode2;
#endif
    return child ? child->getCollidingFacesInsideCapsule() : false;
}

 
 
bool BspNode::getCollidingFacesInsideSphere() const
/* RECON: different 33:28104 */ {
    if (faceCount)
    {
        for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
        {
            Face* face = faces[i];
            if (face->lastQueryStamp == globalCheckCounter)
                continue;
            face->lastQueryStamp = globalCheckCounter;
#if DEDICATED && !defined(_MSC_VER)
             
            using namespace response_arithmetic;
            if (!((dot(response_arithmetic::load(Bsp::m_argDirection),response_arithmetic::load(face->normal)))>=((0))))
                Bsp::m_argFaces->push_back(face);
#else
            const float dot = Bsp::m_argDirection.y * face->normal.y + Bsp::m_argDirection.x * face->normal.x
                            + Bsp::m_argDirection.z * face->normal.z;
            if (!(dot >= 0.0f))
                Bsp::m_argFaces->push_back(face);
#endif
        }
        return true;
    }

#if DEDICATED && !defined(_MSC_VER)
     
    using namespace response_arithmetic;
    const Vector delta=difference(*Bsp::m_argPosition,planePoint);
    stored(delta);
    const float distance=dot(delta,response_arithmetic::load(planeNormal));
    if (!(((Bsp::m_argRadius))>=((std::fabs(((float)(distance)))))))
#else
    const Vec3* p0 = Bsp::m_argPosition;
    const float distance = (p0->y - planePoint.y) * planeNormal.y
                         + (p0->x - planePoint.x) * planeNormal.x
                         + (p0->z - planePoint.z) * planeNormal.z;
    if (!(Bsp::m_argRadius >= std::fabs(distance)))
#endif
    {
#if DEDICATED && !defined(_MSC_VER)
        const BspNode* child=(((0))>(distance)) ? childNode1 : childNode2;
#else
        const BspNode* child = distance < 0.0f ? childNode1 : childNode2;
#endif
        return child ? child->getCollidingFacesInsideSphere() : false;
    }
    bool found = false;
    if (childNode1)
        found = childNode1->getCollidingFacesInsideSphere();
    if (childNode2)
        return childNode2->getCollidingFacesInsideSphere() | found;
    return found;
}

 
 
bool BspNode::getAllFaces(bool frontFaces) const
/* RECON: different 33:50707 */ {
    if (faceCount)
    {
        for (unsigned int i = 0; i < static_cast<unsigned int>(faceCount); ++i)
        {
            Face* face = faces[i];
            if (face->lastQueryStamp == globalCheckCounter)
                continue;
            face->lastQueryStamp = globalCheckCounter;
#if DEDICATED && !defined(_MSC_VER)
             
            using namespace response_arithmetic;
            if (!((dot(response_arithmetic::load(Bsp::m_argDirection),response_arithmetic::load(face->normal)))>=((0))))
                Bsp::m_argFaces->push_back(face);
#else
            const float dot = Bsp::m_argDirection.y * face->normal.y + Bsp::m_argDirection.x * face->normal.x
                            + Bsp::m_argDirection.z * face->normal.z;
            if (!(dot >= 0.0f))
                Bsp::m_argFaces->push_back(face);
#endif
        }
        return true;
    }
    bool found = false;
    if (childNode1)
        found = childNode1->getCollidingFaces(frontFaces);
    if (childNode2)
        return childNode2->getCollidingFaces(frontFaces) | found;
    return found;
}

 
 
void BspNode::printInfo(int depth)
/* RECON: different 33:61224 */ {
    static char str[2048];
    if (faceCount)
    {
        std::sprintf(str, "%*d leafSz ", 2 * depth, faceCount);
        return;
    }
    std::sprintf(str, "%*d splitPlane", 2 * depth, depth);
    if (childNode1)
        childNode1->printInfo(depth + 1);
    if (childNode2)
        childNode2->printInfo(depth + 1);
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
/* RECON: different 33:67053 */ {
    BspV8* tree = new BspV8();
    bspV8 = tree;
    return tree->load(stream, vertices, faces);
}

 
bool Bsp::save(io::IStream* stream) const
/* RECON: different 33:19572 */ {
    return bspV8 ? bspV8->save(stream) : false;
}

 
 
bool Bsp::build(const std::vector<Vec3>* vertices, const std::vector<CollisionFace>* faces, int a4)
/* RECON: different 33:39611 */ {
    if (bspV8)
        return true;
    bspV8 = new BspV8();
    return bspV8->build(vertices, faces, a4);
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
    m_argDirection = Vec3(p1.x - p0.x, p1.y - p0.y, p1.z - p0.z);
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
    m_argDirection.x = p1.x - p0.x;
    m_argDirection.y = p1.y - p0.y;
    m_argDirection.z = p1.z - p0.z;
    m_argRadius = radius;
    bspNode.getCollidingFacesInsideCapsule();
    m_totalCheckedFaces += static_cast<int>(out.size());
    return true;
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
    context.inverseDirection = Vec3(0.0f, 0.0f, 0.0f);
    context.closestPoint = Vec3(0.0f, 0.0f, 0.0f);
    context.origin = p0;
    context.end = Vec3(p0.x + dir.x, p0.y + dir.y, p0.z + dir.z);
    for (int axis = 0; axis < 3; ++axis)
        (&context.inverseDirection.x)[axis] = 1.0f / (&dir.x)[axis];
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float square=(((((dir.z))*((dir.z))))+((((((dir.x))*((dir.x))))+((((dir.y))*((dir.y)))))));
    float length=sqrtf(square);
    if (((length)!=(length))) length=(::sqrtf(((float)(square))));
    if (!((length)>((FLT_EPSILON)))) return 0;
#else
    const float length = sqrtf(dir.z * dir.z + dir.x * dir.x + dir.y * dir.y);
    if (!(length > FLT_EPSILON)) return 0;
#endif
    context.vertices = &verts;
    context.backFaces = backFaces;
    context.noFacingFilter = noFacingFilter;
    context.firstHit = firstHit;
    const BspNode::Face* face = bspNode.getClosestFace(context, box);
    if (face)
    {
        if (outPoint) *outPoint = context.closestPoint;
        if (outT) *outT = context.closestAlong;
        if (outPlaneDist) *outPlaneDist = context.closestPlaneDistance;
    }
    return face;
}

 
bool rayIntersectsBoundingBox(const Vec3& origin, const Vec3& inverseDirection,
                               const LocalBoundingBox& bounds)
/* RECON: different 33:36240 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    float minimum=(0),maximum=(0);
    for (int axis=0;axis<3;++axis) {
        const float inverse=((&inverseDirection.x)[axis]);
        const bool negative=!((inverse)>=((0)));
        const float base=((&origin.x)[axis]);
        const float low=((((((negative ? &bounds.m_max.x : &bounds.m_min.x)[axis]))-(base)))*(inverse));
        const float high=((((((negative ? &bounds.m_min.x : &bounds.m_max.x)[axis]))-(base)))*(inverse));
        if (!axis) { minimum=low; maximum=high; }
        else {
            if (((minimum)>(high)) || ((low)>(maximum))) return false;
            if (((low)>(minimum))) minimum=low;
            if (((maximum)>(high))) maximum=high;
        }
    }
    return (((1))>=(minimum)) && ((maximum)>=((0)));
#else
    float minimum, maximum;
    if (!(inverseDirection.x >= 0.0f))
    {
        minimum = (bounds.m_max.x - origin.x) * inverseDirection.x;
        maximum = (bounds.m_min.x - origin.x) * inverseDirection.x;
    }
    else
    {
        minimum = (bounds.m_min.x - origin.x) * inverseDirection.x;
        maximum = (bounds.m_max.x - origin.x) * inverseDirection.x;
    }
    float low, high;
    if (!(inverseDirection.y >= 0.0f))
    {
        low = (bounds.m_max.y - origin.y) * inverseDirection.y;
        high = (bounds.m_min.y - origin.y) * inverseDirection.y;
    }
    else
    {
        low = (bounds.m_min.y - origin.y) * inverseDirection.y;
        high = (bounds.m_max.y - origin.y) * inverseDirection.y;
    }
    if (minimum > high || low > maximum) return false;
    if (!(low > minimum)) low = minimum;
    if (high < maximum) maximum = high;
    minimum = low;
    if (!(inverseDirection.z >= 0.0f))
    {
        low = (bounds.m_max.z - origin.z) * inverseDirection.z;
        high = (bounds.m_min.z - origin.z) * inverseDirection.z;
    }
    else
    {
        low = (bounds.m_min.z - origin.z) * inverseDirection.z;
        high = (bounds.m_max.z - origin.z) * inverseDirection.z;
    }
    if (minimum > high || low > maximum) return false;
    if (!(low > minimum)) low = minimum;
    if (high < maximum) maximum = high;
    if (!(low <= 1.0f)) return false;
    return maximum >= 0.0f;
#endif
}

 
const BspNode::Face* BspNode::getClosestFace(Context& context, const LocalBoundingBox& bounds) const
/* RECON: different 33:39385 */ {
    if (!rayIntersectsBoundingBox(context.origin, context.inverseDirection, bounds)) return 0;
    if (!faceCount)
    {
        LocalBoundingBox boxes[2];
#if DEDICATED && !defined(_MSC_VER)
         
        
        const float side=(((((((((context.origin.x))-((planePoint.x))))*((planeNormal.x))))+((((((context.origin.y))-((planePoint.y))))*((planeNormal.y))))))+((((((context.origin.z))-((planePoint.z))))*((planeNormal.z)))));
#else
        const Vec3 offset(context.origin.x - planePoint.x, context.origin.y - planePoint.y,
                              context.origin.z - planePoint.z);
        const float side = offset.z * planeNormal.z + offset.x * planeNormal.x + offset.y * planeNormal.y;
#endif
        const BspNode* children[2];
        const SplitPlane plane = {planePoint, planeNormal};
        if (!(side >= 0.0f))
        {
            children[0] = childNode1; children[1] = childNode2;
            splitBoundingBox(&boxes[0], &boxes[1], bounds, plane);
        }
        else
        {
            children[0] = childNode2; children[1] = childNode1;
            splitBoundingBox(&boxes[1], &boxes[0], bounds, plane);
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
        Vec3 hit(0.0f, 0.0f, 0.0f);
        const Vec3 normal = context.backFaces
            ? Vec3(-face->normal.x, -face->normal.y, -face->normal.z) : face->normal;
        float planeDistance, along;
        const std::vector<Vec3>& vertices = *context.vertices;
        if (checkFaceAndEdgeCollision(vertices[face->v0], vertices[face->v1], vertices[face->v2],
            normal, context.origin, context.end, hit, planeDistance, along, context.noFacingFilter, 0.0f)
            && along < context.closestAlong
            && hit.x >= bounds.m_min.x && hit.y >= bounds.m_min.y && hit.z >= bounds.m_min.z
            && hit.x <= bounds.m_max.x && hit.y <= bounds.m_max.y && hit.z <= bounds.m_max.z)
        {
            context.closestAlong = along;
            context.closestPoint = hit;
            context.closestPlaneDistance = planeDistance;
            closest = face;
            if (context.firstHit) return face;
        }
    }
    return closest;
}


int Bsp::getFaceIndex(const BspNode::Face* face) const
/* RECON: different 33:20956 */ {
    const std::vector<BspNode::Face>& faces = bspV8->getFaceVector();
    return static_cast<int>(face - (faces.empty() ? static_cast<const BspNode::Face*>(0) : &faces[0]));
}


unsigned int Bsp::findFaceIndex(const BspNode::Face* face) const
/* RECON: different 33:21840 */ {
    if (m_numFaces)
    {
        const std::vector<BspNode::Face>& faces = bspV8->getFaceVector();
        const BspNode::Face* base = faces.empty() ? 0 : &faces[0];
        for (unsigned int i = 0; i < static_cast<unsigned int>(m_numFaces); ++i)
            if (base + i == face)
                return i;
    }
    Debug(DEBUGTYPE_6, "Physics/Bsp.cpp", 289) << "notfound";
    return 0;
}


int Bsp::getApproxBspSize() const
{
    return 4 * (m_totalFaceRefs + 10 * m_numNodes + 6 * m_numFaces) + 84;
}

 
void Bsp::printInfo()
/* RECON: different 33:52442 */ {
    bspNode.printInfo(0);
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

}  
}  
}  
