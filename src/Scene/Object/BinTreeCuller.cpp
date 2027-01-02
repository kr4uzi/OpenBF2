/* RECON: partial 33:2972 */ #line 1 "Scene/Object/BinTreeCuller.cpp"
 
#include <iostream>
#include "BinTreeCuller.h"

#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "../../Core/Ids.h"
#include "../../Game/Objects/IObject.h"
#include "ObjectPredicator.h"

namespace dice {
namespace hfe {
namespace world {

const std::string versionStr = "Ver 0.7";
const std::string endOfFileStr = "END OF FILE";

namespace {

inline float distanceSquared(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    const float x = a.x - b.x;
    const float y = a.y - b.y;
    const float z = a.z - b.z;
    return x * x + y * y + z * z;
}

inline float vec3LengthSquared(const Vec3& v)
/* RECON: unverified */ {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

inline void vec3Set(Vec3& self, float x, float y, float z)
/* RECON: unverified */ {
    self.x = x;
    self.y = y;
    self.z = z;
}

inline void vec3Assign(Vec3& self, const Vec3& rhs)
/* RECON: unverified */ {
    vec3Set(self, rhs.x, rhs.y, rhs.z);
}

inline void vec3SetSum(Vec3& self, const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    vec3Set(self, a.x + b.x, a.y + b.y, a.z + b.z);
}

inline Vec3 vec3Copy(const Vec3& v)
/* RECON: unverified */ {
    return Vec3(v.x, v.y, v.z);
}

inline Vec3 vec3FromFloats(const float* v)
/* RECON: unverified */ {
    return Vec3(v[0], v[1], v[2]);
}

inline Vec3 vec3FromTo(const Vec3& from, const Vec3& to)
/* RECON: unverified */ {
    const Vec3 start = vec3FromFloats(&from.x);
    const Vec3 end = vec3FromFloats(&to.x);
    return Vec3(end.x - start.x, end.y - start.y, end.z - start.z);
}

inline Vec3 vec3Difference(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return Vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

}  

BinTreeCuller::Node::Node(BinTreeCuller* owner)
    : CullerObject(owner)
    , left(0)
    , right(0)
    , parent(0)
    , radius(0.0f)
/* RECON: unverified */ {
    position.x = position.y = position.z = 0.0f;
    payload.object = 0;
}

BinTreeCuller::BinTreeCuller()
    : m_refCount(1)
    , m_root(0)
    , m_locked(false)
    , m_queryOut(0)
    , m_queryPredicator(0)
    , m_queryRadius(0.0f)
    , m_queryAllVisible(0)
    , m_directionOut(0)
/* RECON: different 33:33820 33:36672 */ {
    m_queryOrigin.x = m_queryOrigin.y = m_queryOrigin.z = 0.0f;
    m_directionStart.x = m_directionStart.y = m_directionStart.z = 0.0f;
    m_directionEnd.x = m_directionEnd.y = m_directionEnd.z = 0.0f;
    m_direction.x = m_direction.y = m_direction.z = 0.0f;
    m_directionOverLengthSquared.x = 0.0f;
    m_directionOverLengthSquared.y = 0.0f;
    m_directionOverLengthSquared.z = 0.0f;
}

BinTreeCuller::~BinTreeCuller()
/* RECON: different 33:18822 33:22153 33:38656 */ {
    clear();
}

IBase* BinTreeCuller::create(unsigned int iid, IBase* outer)
{
    if (outer)
        return 0;
    BinTreeCuller* self = new BinTreeCuller;
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

void BinTreeCuller::addRef() { ++m_refCount; }
int BinTreeCuller::getRef() { return m_refCount; }

int BinTreeCuller::release()
{
    int result = m_refCount; --result; m_refCount = result;
    if (result == 0 && this)
        delete this;
    return result;
}

void* BinTreeCuller::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<BinTreeCuller*>(this);
    if (iid == IID_ICuller)
        return const_cast<BinTreeCuller*>(this);
    return 0;
}

unsigned int BinTreeCuller::getClassID() const
{
    return CID_QuadTreeCuller;  
}

CullerObject* BinTreeCuller::createObject(const Vec3& position, float radius, IObject* object)
/* RECON: different 33:28830 */ {
    if (m_locked)
        return 0;

    Node* node = new Node(this);
    node->position = position;
    node->radius = radius;
    node->payload.object = object;
    insertNode(node);
    return node->getCullerObject();
}

void BinTreeCuller::destroyObject(CullerObject* object)
{
    if (m_locked || !object)
        return;
    Node* node = static_cast<Node*>(object);
    removeNode(node);
    delete node;
}

CullerObject* BinTreeCuller::updateObject(CullerObject* object,
                                           const Vec3& position,
                                           float radius)
{
    if (m_locked)
        return 0;
    Node* node = static_cast<Node*>(object);
    Vec3& target = node->position;
    removeNode(node);
    vec3Assign(target, position);
    node->radius = radius;
    insertNode(node);
    return node->getCullerObject();
}

void BinTreeCuller::initQuadTree(const Vec3&, float, float, float)
{
     
}

void BinTreeCuller::clearGetObjects()
{
     
}

void BinTreeCuller::insertNode(Node* start, Node* node)
/* RECON: different 33:47580 */ {
    if (start->isInternal())
    {
        const float leftDistance = distanceSquared(node->position, start->left->position);
        const float rightDistance = distanceSquared(node->position, start->right->position);
        insertNode(rightDistance <= leftDistance ? start->right : start->left, node);
        return;
    }

    Node* branch = new Node(this);
    branch->parent = start->parent;
    if (branch->parent->left == start)
        branch->parent->left = branch;
    else
        branch->parent->right = branch;

    start->parent = branch;
    branch->radius = -1.0f;
    branch->left = start;
    branch->right = node;
    node->parent = branch;
    updateNodePosAndRadius(branch);
}

void BinTreeCuller::insertNode(Node* node)
/* RECON: different 33:29568 */ {
    if (!m_root)
    {
        m_root = node;
        node->parent = 0;
        return;
    }

    if (m_root->isInternal())
    {
        insertNode(m_root, node);
        return;
    }

    Node* oldRoot = m_root;
    Node* branch = new Node(this);
    m_root = branch;
    branch->parent = 0;
    branch->left = oldRoot;
    oldRoot->parent = branch;
    branch->right = node;
    node->parent = branch;
    updateNodePosAndRadius(branch);
}

void BinTreeCuller::removeNode(Node* node)
{
    if (node == m_root)
    {
        m_root = 0;
    }
    else
    {
        Node* parent = node->parent;
        Node* left = parent->left;
        Node* grandParent = parent->parent;
        Node* sibling = left == node ? parent->right : left;
        if (grandParent)
        {
            if (grandParent->left == parent)
                grandParent->left = sibling;
            else
                grandParent->right = sibling;
            sibling->parent = grandParent;
            updateNodePosAndRadius(grandParent);
        }
        else
        {
            m_root = sibling;
            sibling->parent = 0;
        }
        ::operator delete(parent);
    }
    node->parent = 0;
}

static inline bool vec3Different(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] local comparison helper and parameter names
/* RECON: unverified */ { // [CHOSEN, not recovered] chosen vector difference helper
    const int equal = std::fabs(a.x - b.x) <= FLT_EPSILON // [CHOSEN, not recovered] local name and inferred tolerance
                    && std::fabs(a.y - b.y) <= FLT_EPSILON // [CHOSEN, not recovered] comparison spelling and inferred tolerance
                    && std::fabs(a.z - b.z) <= FLT_EPSILON; // [CHOSEN, not recovered] comparison spelling and inferred tolerance
    const bool different = !equal; // [CHOSEN, not recovered] named boolean for negated result
    return different; // [CHOSEN, not recovered] return via named boolean
} // [CHOSEN, not recovered] chosen vector difference helper

bool BinTreeCuller::Node::updateNodePosAndRadius()
/* RECON: different 33:60151 */ {
    const Vec3 delta = vec3Difference(right->position, left->position); // [CHOSEN, not recovered] local name and subtraction helper
    const float distanceSq = vec3LengthSquared(delta); // [CHOSEN, not recovered] local name and length helper
    const float radiusDifference = right->radius - left->radius; // [CHOSEN, not recovered] name for signed radius difference
    const float radiusDifferenceSq = radiusDifference * radiusDifference; // [CHOSEN, not recovered] separate squared difference and name

    Vec3& center = position; // [CHOSEN, not recovered] reference name for position updates
    const Vec3 oldPosition(position.x, position.y, position.z); // [CHOSEN, not recovered] local name and copy syntax
    const float oldRadius = radius; // [CHOSEN, not recovered] name for saved radius

    if (radiusDifferenceSq > distanceSq) // [CHOSEN, not recovered] containment test spelling and names
    {
        if (radiusDifference < 0.0f) // [CHOSEN, not recovered] sign test spelling and name
        {
            center.set(left->position.x, left->position.y, left->position.z); // [CHOSEN, not recovered] three argument vector setter
            radius = left->radius; // [CHOSEN, not recovered] direct member assignment form
        }
        else // [CHOSEN, not recovered] nested branch form chosen
        {
            center.set(right->position.x, right->position.y, right->position.z); // [CHOSEN, not recovered] three argument vector setter
            radius = right->radius; // [CHOSEN, not recovered] direct member assignment form
        }
    }
    else if (distanceSq < FLT_EPSILON * FLT_EPSILON) // [CHOSEN, not recovered] squared tolerance inferred from existing literal
    {
        center.set(left->position.x, left->position.y, left->position.z); // [CHOSEN, not recovered] three argument vector setter
        radius = right->radius < left->radius ? left->radius : right->radius; // [CHOSEN, not recovered] maximum expressed using conditional operator
    }
    else // [CHOSEN, not recovered] final branch form chosen
    {
        const float distance = std::sqrt(distanceSq); // [CHOSEN, not recovered] local name and square root spelling
        const float factor = radiusDifference / distance; // [CHOSEN, not recovered] name for scale factor
        const Vec3 newPosition = vec3Sum(left->position, right->position).plus(delta.scaledBy(factor)).scaledBy(0.5f); // [CHOSEN, not recovered] local name operations and inferred half scale
        position.set(newPosition.x, newPosition.y, newPosition.z); // [CHOSEN, not recovered] three argument vector setter
        radius = (distance + right->radius + left->radius) * 0.5f; // [CHOSEN, not recovered] radius expression and inferred half scale
    }

    return oldRadius != radius || vec3Different(oldPosition, position); // [CHOSEN, not recovered] short circuit and chosen comparison helper
}

void BinTreeCuller::updateNodePosAndRadius(Node* node)
{
    while (node && node->updateNodePosAndRadius())
        node = node->parent;
}

void BinTreeCuller::clear(Node* node)
{
    if (node->isInternal())
    {
        clear(node->left);
        clear(node->right);
    }
    delete node;
}

void BinTreeCuller::clear()
{
    if (m_root)
        clear(m_root);
    m_root = 0;
}

 
 
void BinTreeCuller::getAllObjects(Node* node)
{
    if (node->isInternal())
    {
        getAllObjects(node->left);
        getAllObjects(node->right);
        return;
    }

    IObject* const object = node->payload.object;
    if (m_queryPredicator && !m_queryPredicator->predicate(object))
        return;
    m_queryOut->push_back(object);
}

void BinTreeCuller::getAllObjects(std::vector<IObject*>& out)
{
    m_queryOut = &out;
    if (m_root)
        getAllObjects(m_root);
}

 
void BinTreeCuller::getAllObjects(Node* node, int depth)
/* RECON: different 33:43031 */ {
    int current = depth;
    m_traversalChild[current] = 0;
    m_traversalNode[depth] = node;
    do
    {
        Node* const entry = m_traversalNode[current];
        if (entry && m_traversalChild[current] != 2)
        {
            if (entry->isInternal())
            {
                m_traversalNode[current + 1] = (&entry->left)[m_traversalChild[current]];
                ++current;
                m_traversalChild[current] = 0;
                continue;
            }
            m_queryOut->push_back(entry->payload.object);
        }
        --current;
        ++m_traversalChild[current];
    }
    while (current >= depth);
}

unsigned short BinTreeCuller::nodeWeight(const Node* node)
/* RECON: unverified */ {
    return node->isInternal() ? node->payload.metrics.weight : 1;
}

unsigned short BinTreeCuller::nodeMaxDepth(const Node* node)
/* RECON: unverified */ {
    return node->isInternal() ? node->payload.metrics.maxDepth : 1;
}

void BinTreeCuller::calcWeightsAndMaxDepths(Node* node)
/* RECON: different 33:57187 */ {
    if (!node->isInternal())
        return;
    calcWeightsAndMaxDepths(node->left);
    calcWeightsAndMaxDepths(node->right);
    node->payload.metrics.weight = static_cast<unsigned short>(
        nodeWeight(node->left) + nodeWeight(node->right));
    const unsigned short leftDepth = nodeMaxDepth(node->left);
    const unsigned short rightDepth = nodeMaxDepth(node->right);
    node->payload.metrics.maxDepth = static_cast<unsigned short>(
        (leftDepth < rightDepth ? rightDepth : leftDepth) + 1);
}

void BinTreeCuller::Node::propagateWeightAndMaxDepth()
/* RECON: different 33:46285 */ {
    Node* node = this;
    do
    {
        if (node->isInternal())
        {
            node->payload.metrics.weight = static_cast<unsigned short>(
                BinTreeCuller::nodeWeight(node->left) + BinTreeCuller::nodeWeight(node->right));
            const unsigned short leftDepth = BinTreeCuller::nodeMaxDepth(node->left);
            const unsigned short rightDepth = BinTreeCuller::nodeMaxDepth(node->right);
            node->payload.metrics.maxDepth = static_cast<unsigned short>(
                (leftDepth < rightDepth ? rightDepth : leftDepth) + 1);
        }
        node = node->parent;
    }
    while (node);
}

void BinTreeCuller::balanceTree(Node* node, int depth)
/* RECON: different 33:62753 */ {
    (void)depth;  
    for (;;)
    {
        Node* left = node->left;
        if (!left)
            return;

        int iteration = 0;
        for (;;)
        {
            const int previous = iteration++;
            const int limit = left ? node->payload.metrics.weight : 1;
            if (previous > limit)
                break;

            Node* right = node->right;
            const unsigned short leftWeight = nodeWeight(left);
            const unsigned short rightWeight = nodeWeight(right);
            if (static_cast<unsigned short>(rightWeight & ~leftWeight) > leftWeight)
            {
                removeNode(left);
                insertNode(right, left);
                if (left->isInternal())
                {
                    left->payload.metrics.weight = static_cast<unsigned short>(
                        nodeWeight(left->left) + nodeWeight(left->right));
                    const unsigned short a = nodeMaxDepth(left->left);
                    const unsigned short b = nodeMaxDepth(left->right);
                    left->payload.metrics.maxDepth = static_cast<unsigned short>((a < b ? b : a) + 1);
                }
                if (left->parent)
                    left->parent->propagateWeightAndMaxDepth();
                node = right;
            }
            else
            {
                if (static_cast<unsigned short>(~rightWeight & leftWeight) <= rightWeight)
                    break;
                removeNode(right);
                insertNode(left, right);
                if (right->isInternal())
                {
                    right->payload.metrics.weight = static_cast<unsigned short>(
                        nodeWeight(right->left) + nodeWeight(right->right));
                    const unsigned short a = nodeMaxDepth(right->left);
                    const unsigned short b = nodeMaxDepth(right->right);
                    right->payload.metrics.maxDepth = static_cast<unsigned short>((a < b ? b : a) + 1);
                }
                if (right->parent)
                    right->parent->propagateWeightAndMaxDepth();
                node = left;
            }
            left = node->left;
        }

        balanceTree(node->left, depth + 1);
        node = node->right;
        ++depth;
    }
}

void BinTreeCuller::optimize()
{
    Node* stack[84];
    (void)stack;
    if (!m_root)
        return;
    calcWeightsAndMaxDepths(m_root);
    balanceTree(m_root, 1);
}

void BinTreeCuller::getObjectsByOriginAndRadius(Node* node)
{
    const Vec3 delta = vec3FromTo(node->position, m_queryOrigin);
    const float distanceSq = vec3LengthSquared(delta);
    const float combinedRadius = node->radius + m_queryRadius;
    if (distanceSq > combinedRadius * combinedRadius)
        return;

    if (node->isInternal())
    {
        getObjectsByOriginAndRadius(node->left);
        getObjectsByOriginAndRadius(node->right);
        return;
    }

    if (!m_queryPredicator)
    {
        m_queryOut->push_back(node->payload.object);
        return;
    }
    IObject* object = node->payload.object;
    if (m_queryPredicator->predicate(object))
        m_queryOut->push_back(object);
}

void BinTreeCuller::getObjects(const Vec3& centre, float radius,
                               std::vector<IObject*>& out,
                               ObjectPredicator* predicator)
/* RECON: different 33:22813 */ {
    if (!m_root)
        return;
    m_queryPredicator = predicator;
    directionMidpoint() = vec3Copy(centre);
    m_queryRadius = radius;
    m_queryOut = &out;
    getObjectsByOriginAndRadius(m_root);
}

void BinTreeCuller::appendGetObjects(const Vec3& centre, float radius,
                                     std::vector<IObject*>& out,
                                     ObjectPredicator* predicator)
{
    if (!m_root)
        return;
    m_queryPredicator = predicator;
    vec3Assign(m_queryOrigin, centre);
    m_queryRadius = radius;
    m_queryOut = &out;
    getObjectsByOriginAndRadius(m_root);
}

 
 
 
void BinTreeCuller::getDirectionObjects(Node* node)
/* RECON: different 33:42719 */ {
    const float midpointDistanceSquared = distanceSquared(node->position, m_queryOrigin);
    const float broadRadius = node->radius + m_queryRadius;
    if (midpointDistanceSquared > broadRadius * broadRadius)
        return;

    const float radiusSquared = node->radius * node->radius;
    const Vec3 fromStart(
        node->position.x - m_directionStart.x,
        node->position.y - m_directionStart.y,
        node->position.z - m_directionStart.z
    );
    const Vec3 fromEnd(
        node->position.x - m_directionEnd.x,
        node->position.y - m_directionEnd.y,
        node->position.z - m_directionEnd.z
    );

    bool intersects = radiusSquared >
        fromStart.x * fromStart.x + fromStart.y * fromStart.y + fromStart.z * fromStart.z;
    if (!intersects)
    {
        intersects = radiusSquared >
            fromEnd.x * fromEnd.x + fromEnd.y * fromEnd.y + fromEnd.z * fromEnd.z;
    }

    const float projection = fromStart.x * m_direction.x
                           + fromStart.y * m_direction.y
                           + fromStart.z * m_direction.z;
    if (!intersects && projection >= 0.0f)
    {
        const Vec3 closest(
            m_directionStart.x + m_directionOverLengthSquared.x * projection,
            m_directionStart.y + m_directionOverLengthSquared.y * projection,
            m_directionStart.z + m_directionOverLengthSquared.z * projection
        );
        intersects = distanceSquared(closest, node->position) <= radiusSquared;
    }

    if (!intersects)
        return;

    if (node->isInternal())
    {
        getDirectionObjects(node->left);
        getDirectionObjects(node->right);
        return;
    }

    m_directionOut->push_back(std::make_pair(projection, node->payload.object));
}

void BinTreeCuller::getObjects(const Vec3& from, const Vec3& direction,
                               std::vector<std::pair<float, IObject*> >& out)
/* RECON: different 33:53050 */ {
    if (!m_root)
        return;

    m_directionOut = &out;
    const Vec3 half = vec3Scaled(direction, 0.5f);
    vec3Assign(m_queryOrigin, vec3Sum(half, Vec3(from.x, from.y, from.z)));
    m_queryRadius = std::sqrt(half.x * half.x + half.y * half.y + half.z * half.z);
    if (m_queryRadius < 0.001f)
        return;

    vec3Set(m_directionStart, from.x, from.y, from.z);
    vec3SetSum(m_directionEnd, m_directionStart, direction);
    vec3Set(m_direction, direction.x, direction.y, direction.z);
    const Vec3 dir = vec3Copy(m_direction);

    vec3Assign(m_directionOverLengthSquared,
               vec3Scaled(dir, 1.0f / vec3LengthSquared(m_direction)));
    getDirectionObjects(m_root);
}

 
void BinTreeCuller::getObjects(const Vec3& minimum, const Vec3& maximum,
                               std::vector<IObject*>& out, ObjectPredicator* predicator)
/* RECON: different 33:17377 */ {
    m_queryPredicator = predicator;
    vec3Assign(boxMinimum(), minimum);
    vec3Assign(boxMaximum(), maximum);
    m_queryOut = &out;
    getObjectsInBoxByStartAndEndPos(m_root);
}

 
void BinTreeCuller::getObjectsInBoxByStartAndEndPos(Node* node)
{
    float distance = 0.0f;
    if (m_directionStart.x > node->position.x)
    {
        const float delta = m_directionStart.x - node->position.x;
        distance = delta * delta;
    }
    else if (node->position.x > m_directionEnd.x)
    {
        const float delta = m_directionEnd.x - node->position.x;
        distance = delta * delta;
    }

     
    if (m_directionStart.z > node->position.z)
    {
        const float delta = m_directionStart.z - node->position.z;
        distance = delta * delta;
    }
    else if (node->position.z > m_directionEnd.z)
    {
        const float delta = m_directionEnd.z - node->position.z;
        distance = delta * delta;
    }

    if (distance > node->radius * node->radius)
        return;
    if (node->left)
    {
        getObjectsInBoxByStartAndEndPos(node->left);
        getObjectsInBoxByStartAndEndPos(node->right);
        return;
    }
    if (!m_queryPredicator)
    {
        m_queryOut->push_back(node->payload.object);
        return;
    }
    IObject* object = node->payload.object;
    if (m_queryPredicator->predicate(object))
        m_queryOut->push_back(object);
}

 
 
 
void BinTreeCuller::getObjects(const Frustum& frustum, std::vector<IObject*>& visible,
                               std::vector<IObject*>& allVisible, ObjectPredicator* predicator)
/* RECON: different 33:60079 */ {
     
    if (!m_root)
        return;

    m_queryPredicator = predicator;
    m_queryFrustum = frustum;             

     
     
     
    vec3Assign(directionMidpoint(), m_queryFrustum.getCenter());
    m_queryRadius = m_queryFrustum.getBoundingRadius();

    m_queryOut        = &visible;
    m_queryAllVisible = &allVisible;

    if (predicator)
        getObjectsByFrustum(m_root);
    else
        getObjectsByFrustumNonPred(m_root);
}

 
void BinTreeCuller::getObjectsByFrustum(Node* node)
{
     
     
    bool fullyInside;
    if (!m_queryFrustum.inside(node->position, node->radius, fullyInside))
        return;

    if (!node->isInternal())
    {
        IObject* object = node->payload.object;
        if (m_queryPredicator && !m_queryPredicator->predicate(object))
            return;

        if (fullyInside)
            m_queryOut->push_back(node->payload.object);
        else
            m_queryAllVisible->push_back(node->payload.object);
        return;
    }

    if (fullyInside)
    {
        getAllObjects(node);
        return;
    }
    getObjectsByFrustum(node->left);
    getObjectsByFrustum(node->right);
}

 
void BinTreeCuller::getObjectsByFrustumNonPred(Node* node)
{
    bool fullyInside;
    if (!m_queryFrustum.inside(node->position, node->radius, fullyInside))
        return;

    if (!node->isInternal())
    {
        if (fullyInside)
            m_queryOut->push_back(node->payload.object);
        else
            m_queryAllVisible->push_back(node->payload.object);
        return;
    }

    if (fullyInside)
    {
        getAllObjectsNonPred(node);
        return;
    }
    getObjectsByFrustumNonPred(node->left);
    getObjectsByFrustumNonPred(node->right);
}

 
 
 
 
 
void BinTreeCuller::getAllObjectsNonPred(Node* node)
{
    if (node->isInternal())
    {
        getAllObjectsNonPred(node->left);
        getAllObjectsNonPred(node->right);
        return;
    }
    m_queryOut->push_back(node->payload.object);
}

 
void BinTreeCuller::saveObject(io::INonlinearStream*, IObject*) {}
void BinTreeCuller::saveTree(io::INonlinearStream*, Node*, int&) {}

 
int BinTreeCuller::save(const std::string&)
{
    return 1;
}

 
unsigned int BinTreeCuller::loadObject(io::INonlinearStream*, const IObjectTemplate*)
{
    return 0;
}

 
void BinTreeCuller::loadTree(io::INonlinearStream*, Node*, std::vector<IObject*>*,
                            std::vector<Node*>*) {}

 
int BinTreeCuller::load(const std::string&)
{
    return 1;
}

}  
}  
}  
