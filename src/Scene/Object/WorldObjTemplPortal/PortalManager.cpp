/* RECON: partial 33:3099 */ #line 1 "Scene/Object/WorldObjTemplPortal/PortalManager.cpp"
#include <iostream>
#line 1
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../../../Platform/NumericPolicyCheck.h"
#endif

 

#include "PortalManager.h"
#include "PortalPassing.h"
#include "Sector.h"
#include "PortalEvent.h"
#include "../ObjectUtil.h"
#include "../ObjectManager.h"
#include "../ObjectPredicator.h"
#include "../../../Platform/X87Compat.h"
#include <cfloat>
#include <cmath>

#include "../../../Core/Ids.h"        
                                      
                                      
#include "../../../Game/Objects/IObject.h"

#include <new>

namespace dice {
namespace hfe {
namespace world {

#if !DEDICATED
namespace {
void collectPortalStats(IObject* object, bool registeredSector);
}
#endif

 
PortalManager::PortalManager()
    : m_refCount(1)                                  
    , m_passingObjects()                             
    , m_sectorObjects()                              
    , m_globalCallbacks()                            
    , m_showStats(false)                             
    , m_debugLevel(0)                                
{
     
     
    for (int type = 0; type < NUM_PORTAL_EVENT_TYPES; ++type)
        m_globalCallbacks.push_back(new std::set<IPortalEventCallback*>());
}

 
 
PortalManager::~PortalManager()
{
     
     
     
    for (std::map<IObject*, PassingObjectData*>::iterator it = m_passingObjects.begin();
         it != m_passingObjects.end(); ++it)
    {
        if (it->second)
            delete it->second;
    }

     
    for (std::vector<std::set<IPortalEventCallback*>*>::iterator it = m_globalCallbacks.begin();
         it != m_globalCallbacks.end(); ++it)
    {
        delete *it;                                  
    }

     
     
}

 

 
 
 
void PortalManager::subscribeGlobalEvents(PortalEventType type, IPortalEventCallback* callback)
{
    m_globalCallbacks[type]->insert(callback);       
}

void PortalManager::unSubscribeGlobalEvents(PortalEventType type, IPortalEventCallback* callback)
{
    m_globalCallbacks[type]->erase(callback);        
}

void PortalManager::addRef()
{
    ++m_refCount;
}

 
 
int PortalManager::getRef()
{
    return m_refCount;
}

 
 
int PortalManager::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        delete this;                                 
    return remaining;
}

 
 
void* PortalManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<PortalManager*>(this);
    if (iid == IID_IPortalManager)
        return const_cast<PortalManager*>(this);
    return 0;
}

 
void PortalManager::renderStats()
{
#if !DEDICATED
     
     
    if (!m_showStats)
        return;

    for (std::set<IObject*>::const_iterator it = m_sectorObjects.begin();
         it != m_sectorObjects.end(); ++it)
        collectPortalStats(*it, true);

    std::map<unsigned int, IObject*>& objects = objectManager->getAllObjectsFromGrid();
    for (std::map<unsigned int, IObject*>::const_iterator it = objects.begin();
         it != objects.end(); ++it)
        collectPortalStats(it->second, false);
#endif
}

 
void PortalManager::setShowStats(bool on)
{
    m_showStats = on;
}

bool PortalManager::getShowStats() const
{
    return m_showStats;                              
}

void PortalManager::setDebugLevel(int level)
{
    m_debugLevel = level;
}

int PortalManager::getDebugLevel() const
{
    return m_debugLevel;
}

 
void PortalManager::registerPortalPassingObject(IObject* object, const Vec3& portalPassingCoordinate)
{
#if defined(_WIN32)
     
    PortalPassing* passing = new (std::nothrow) PortalPassing(portalPassingCoordinate, 0);
#else
    PortalPassing* passing = new PortalPassing(portalPassingCoordinate, 0);
#endif
    object->setComponent(IID_IPortalPassing, passing);
#if defined(_WIN32)
    PassingObjectData* data = new (std::nothrow) PassingObjectData;
#else
    PassingObjectData* data = new PassingObjectData;
#endif
    const Vec3& position = object->getAbsolutePosition();
    const float x = position.x;
    const float y = position.y;
    const float z = position.z;
    data->lastPosition.x = x;
    data->lastPosition.y = y;
    data->lastPosition.z = z;
    data->portalPassing = passing;
     
    m_passingObjects[object] = data;
}

 
 
void PortalManager::unRegisterPortalPassingObject(IObject* object)
{
    std::map<IObject*, PassingObjectData*>::iterator it =
        m_passingObjects.find(object);
    std::map<IObject*, PassingObjectData*>::iterator end =
        m_passingObjects.end();
    if (it == end)
        return;

    object->setComponent(IID_IPortalPassing, 0);
    it->second->portalPassing->release();
    delete it->second;
    m_passingObjects.erase(it);
}

 
void PortalManager::registerSectorObject(IObject* object)
/* RECON: different 33:59396 */ {
#if defined(_WIN32)
     
    Sector* sector = new (std::nothrow) Sector;
#else
    Sector* sector = new Sector;
#endif
    object->setComponent(IID_ISector, sector);
    m_sectorObjects.insert(object);
}

 
 
void PortalManager::unRegisterSectorObject(IObject* object)
/* RECON: different 33:18660 */ {
    IBase* sector = object->queryComponent(IID_ISector, IID_ISector);
    if (!sector)
        return;

    object->setComponent(IID_ISector, 0);
    sector->release();
    m_sectorObjects.erase(object);
}

 
void PortalManager::broadcastEvent(PortalEvent* event) const
{
    std::set<IPortalEventCallback*>* callbacks = m_globalCallbacks[event->getType()];
    for (std::set<IPortalEventCallback*>::iterator it = callbacks->begin();
         it != callbacks->end(); ++it)
        (*it)->handleEvent(event);
}

 
bool PortalManager::subscribePortalPassingObjectEvents(PortalEventType type,
                                                       IObject* object,
                                                       IPortalEventCallback* callback)
{
    PassingObjectData* data = m_passingObjects[object];
    if (!data)
        return false;
    data->portalPassing->subscribeEvents(type, callback);
    return true;
}

 
bool PortalManager::unSubscribePortalPassingObjectEvents(PortalEventType type,
                                                         IObject* object,
                                                         IPortalEventCallback* callback)
{
    PassingObjectData* data = m_passingObjects[object];
    if (!data)
        return false;
    data->portalPassing->unSubscribeEvents(type, callback);
    return true;
}

 
bool PortalManager::subscribeSectorEvents(PortalEventType type,
                                          IObject* object,
                                          IPortalEventCallback* callback)
{
    Sector* sector = static_cast<Sector*>(object->queryComponent(IID_ISector, IID_ISector));
    if (!sector)
        return false;
    sector->subscribeEvents(type, callback);
    return true;
}

 
 
bool PortalManager::unSubscribeSectorEvents(PortalEventType type,
                                            IObject* object,
                                            IPortalEventCallback* callback)
{
    Sector* sector = static_cast<Sector*>(object->queryComponent(IID_ISector, IID_ISector));
    if (!sector)
        return false;
    sector->unSubscribeEvents(type, callback);
    return true;
}

namespace {

 
class PortalObjectsPred : public ObjectPredicator
{
public:
    bool predicate(IObject* object) 
    {
        return object->queryComponent(IID_ISector, IID_ISector) != 0;
    }
     
    unsigned int getFlags() const  { return 0x01000000u; }
     
    bool performCulling(IObject*)  { return true; }
};

 
struct PortalCollisionPred
{
    bool operator()(const PortalManager::PortalCollision* left,
                     const PortalManager::PortalCollision* right) const
    /* RECON: unverified */ {
        return left->distance > right->distance;
    }
};

 
#if defined(_MSC_VER) && defined(_M_IX86)
typedef float PortalReal;
inline PortalReal portalWide(float value) /* RECON: unverified */ { return value; }
inline float portalStore(PortalReal value) /* RECON: unverified */ { return value; }
inline PortalReal portalAbs(PortalReal value) /* RECON: unverified */ { return std::fabs(value); }
inline PortalReal portalSqrt(PortalReal value) /* RECON: unverified */ { return std::sqrt(value); }
#elif defined(_MSC_VER) && !defined(BF2X87_CLIENT_FLOAT)
 
typedef double PortalReal;
inline PortalReal portalWide(float value) /* RECON: unverified */ { return value; }
inline float portalStore(PortalReal value) /* RECON: unverified */ { return static_cast<float>(value); }
inline PortalReal portalAbs(PortalReal value) /* RECON: unverified */ { return std::fabs(value); }
inline PortalReal portalSqrt(PortalReal value) /* RECON: unverified */ { return std::sqrt(value); }
#else
 
typedef float PortalReal;
inline PortalReal portalWide(float value) /* RECON: unverified */ { return (value); }
inline float portalStore(PortalReal value) /* RECON: unverified */ { return ((float)(value)); }
inline PortalReal portalAbs(PortalReal value) /* RECON: unverified */ { return fabsf(value); }
inline PortalReal portalSqrt(PortalReal value) /* RECON: unverified */ { return sqrtf(value); }
#endif

 
void normalisePortalDirection(Vec3& direction, PortalReal squaredLength)
/* RECON: unverified */ {
#if defined(_MSC_VER)
    squaredLength = portalWide(portalStore(squaredLength));
    const PortalReal deviation = squaredLength - portalWide(1.0f);
#else
    const PortalReal deviation = portalWide(portalStore(squaredLength - portalWide(1.0f)));
#endif
    if (!(portalAbs(deviation) < portalWide(FLT_EPSILON)))
    {
        if (!(portalAbs(squaredLength) < portalWide(FLT_EPSILON)))
        {
            PortalReal root = portalSqrt(squaredLength);
#if !defined(_MSC_VER)
             
            if (!(root == root))
                root = portalWide(std::sqrt(portalStore(squaredLength)));
#endif
            const PortalReal inverseLength = portalWide(1.0f) / root;
            direction.x = portalStore(portalWide(direction.x) * inverseLength);
            direction.y = portalStore(portalWide(direction.y) * inverseLength);
            direction.z = portalStore(portalWide(direction.z) * inverseLength);
        }
        else
            direction.x = direction.y = direction.z = 0.0f;
    }
}

#if !DEDICATED
 
 
void collectPortalStats(IObject* object, bool registeredSector)
/* RECON: unverified */ {
    geom::IPortalMesh* mesh = static_cast<geom::IPortalMesh*>(getPortalMesh(object, 0));
    if (!mesh)
        return;

    for (unsigned int portal = 0; portal < mesh->getPortalCount(); ++portal)
    {
        std::vector<Vec3> points;
        Vec3 sum(0.0f, 0.0f, 0.0f);
        for (unsigned int vertex = 0; vertex < mesh->getPortalVertexCount(portal); ++vertex)
        {
            const Vec3& point = mesh->getPortalVertex(portal, vertex);
            const Mat4& transform = object->getAbsoluteTransformation();
            const float* m = transform.m;
            Vec3 transformed;
            if (registeredSector)
            {
                transformed.x = ((m[4] * point.y + m[8] * point.z) + point.x * m[0]) + m[12];
                transformed.y = ((m[5] * point.y + m[9] * point.z) + point.x * m[1]) + m[13];
                transformed.z = ((m[6] * point.y + m[10] * point.z) + point.x * m[2]) + m[14];
            }
            else
            {
                transformed.x = ((m[8] * point.z + m[4] * point.y) + point.x * m[0]) + m[12];
                transformed.y = ((m[9] * point.z + m[1] * point.x) + point.y * m[5]) + m[13];
                transformed.z = ((m[10] * point.z + m[2] * point.x) + point.y * m[6]) + m[14];
            }
            points.push_back(transformed);
            sum.x += points[vertex].x;
            sum.y += points[vertex].y;
            sum.z += points[vertex].z;
        }

         
         
        (void)mesh->getPortalVertexCount(portal);
        if (!points.empty())
        {
            const Vec3 first = points.front();
            points.push_back(first);
        }
        if (mesh->getPortalVertexCount(portal) > 2)
        {
            const Vec3 a(points[1].x - points[0].x,
                            points[1].y - points[0].y,
                            points[1].z - points[0].z);
            const Vec3 b(points[2].x - points[0].x,
                            points[2].y - points[0].y,
                            points[2].z - points[0].z);
            Vec3 normal(a.z * b.y - a.y * b.z,
                           a.x * b.z - a.z * b.x,
                           a.y * b.x - a.x * b.y);
             
            const float squaredLength = (normal.x * normal.x + normal.y * normal.y)
                                      + normal.z * normal.z;
            if (!(std::fabs(squaredLength - 1.0f) < FLT_EPSILON))
            {
                if (!(std::fabs(squaredLength) < FLT_EPSILON))
                {
                    const float inverseLength = 1.0f / std::sqrt(squaredLength);
                    normal.x *= inverseLength;
                    normal.y *= inverseLength;
                    normal.z *= inverseLength;
                }
                else
                    normal.x = normal.y = normal.z = 0.0f;
            }
        }
        (void)sum;
    }
}
#endif

 
void portalMotion(IObject* object, PortalManager::PassingObjectData* data,
                   Vec3& position, Vec3& from, Vec3& direction)
/* RECON: unverified */ {
#if defined(_MSC_VER)
    const Vec3& coordinate = data->portalPassing->getPortalPassingCoordinate();
    const Mat4& transform = object->getAbsoluteTransformation();
    const float* m = transform.m;
    position.x = m[4] * coordinate.y + m[8] * coordinate.z + m[0] * coordinate.x + m[12];
    position.y = m[1] * coordinate.x + m[5] * coordinate.y + m[9] * coordinate.z + m[13];
    position.z = m[2] * coordinate.x + m[6] * coordinate.y + m[10] * coordinate.z + m[14];
    from = data->lastPosition;
    direction = Vec3(position.x - from.x, position.y - from.y, position.z - from.z);
    normalisePortalDirection(direction,
        (direction.x * direction.x + direction.y * direction.y) + direction.z * direction.z);
#else
     
     
    const Mat4& transform = object->getAbsoluteTransformation();
    const Vec3& coordinate = data->portalPassing->getPortalPassingCoordinate();
    const float* m = transform.m;
    const PortalReal x = portalWide(coordinate.x), y = portalWide(coordinate.y),
                     z = portalWide(coordinate.z);
    const PortalReal px = ((portalWide(m[0]) * x + portalWide(m[4]) * y)
                         + portalWide(m[8]) * z) + portalWide(m[12]);
    const PortalReal py = ((portalWide(m[1]) * x + portalWide(m[5]) * y)
                         + portalWide(m[9]) * z) + portalWide(m[13]);
    const PortalReal pz = ((portalWide(m[2]) * x + portalWide(m[6]) * y)
                         + portalWide(m[10]) * z) + portalWide(m[14]);
    position = Vec3(portalStore(px), portalStore(py), portalStore(pz));
    from = data->lastPosition;
    const PortalReal dx = px - portalWide(from.x), dy = py - portalWide(from.y),
                     dz = pz - portalWide(from.z);
    direction = Vec3(portalStore(dx), portalStore(dy), portalStore(dz));
    normalisePortalDirection(direction, (dy * dy + dx * dx) + dz * dz);
#endif
}

#if !defined(_MSC_VER)
 
Vec3 advancePortalPoint(const Vec3& point, const Vec3& direction)
/* RECON: unverified */ {
    return Vec3(portalStore(portalWide(direction.x) * portalWide(0.01f) + portalWide(point.x)),
                portalStore(portalWide(direction.y) * portalWide(0.01f) + portalWide(point.y)),
                portalStore(portalWide(direction.z) * portalWide(0.01f) + portalWide(point.z)));
}
#endif

 
 
 
 
 
 
 
 
void** portalColliderTable(IBase* collider)
/* RECON: unverified */ {
    return *reinterpret_cast<void***>(collider);
}

#if defined(_MSC_VER) && defined(_M_IX86)
#define BF2_PORTAL_COLLIDER_CALL __thiscall
#else
#define BF2_PORTAL_COLLIDER_CALL
#endif
bool intersectPortal(IBase* collider, void** table, int& portalId, Vec3& normal, Vec3& position, float& distance,
                     const Mat4& transform, const Vec3& from, const Vec3& to, bool twoSided)
/* RECON: unverified */ {
    typedef bool (BF2_PORTAL_COLLIDER_CALL* Intersect)(IBase*, int*, Vec3*, Vec3*, float*, const Mat4*,
                                        const Vec3*, const Vec3*, bool);
    Intersect* functions = reinterpret_cast<Intersect*>(table);
    return functions[4](collider, &portalId, &normal, &position, &distance,
                        &transform, &from, &to, twoSided);
}
#undef BF2_PORTAL_COLLIDER_CALL

}  

 
PortalManager::PortalCollision* PortalManager::checkAddPortalCollision(
        std::list<PortalCollision*>& collisions,
        IObject* object,
        const Vec3& from,
        const Vec3& to,
        bool twoSided) const
/* RECON: different 33:25507 */ {
    static int portalId;
    static Vec3 intersectionNormal(0.0f, 0.0f, 0.0f);
    static Vec3 intersectionPosition(0.0f, 0.0f, 0.0f);
    static float distance;

    IBase* mesh = getPortalMesh(object, 0);
    if (!mesh)
        return 0;
    IBase* collider = static_cast<IBase*>(mesh->queryInterface(geom::IID_IPortalCollider));
    Sector* sector = static_cast<Sector*>(object->queryComponent(IID_ISector, IID_ISector));
#if defined(_MSC_VER)
     
    void** table = portalColliderTable(collider);
    const Mat4& transform = object->getAbsoluteTransformation();
#else
    const Mat4& transform = object->getAbsoluteTransformation();
    void** table = portalColliderTable(collider);
#endif
    const bool hit = intersectPortal(collider, table, portalId, intersectionNormal, intersectionPosition,
                                     distance, transform, from, to, twoSided);
    if (!hit)
        return 0;
#if defined(_WIN32)
     
    PortalCollision* collision = new (std::nothrow) PortalCollision;
#else
    PortalCollision* collision = new PortalCollision;
#endif
    collision->portalId = portalId;
    collision->intersectionNormal = intersectionNormal;
    collision->intersectionPosition = intersectionPosition;
    collision->distance = distance;
    collision->portalObject = object;
    collision->sector = sector;
     
    collisions.push_back(collision);
    return collision;
}

 
void PortalManager::update(float deltaTime)
/* RECON: different 33:39048 */ {
    (void)deltaTime;
    std::vector<IObject*> objects;
    PortalObjectsPred predicator;
    std::list<PortalCollision*> collisions;
    for (std::map<IObject*, PassingObjectData*>::iterator it = m_passingObjects.begin();
         it != m_passingObjects.end(); ++it)
    {
        IObject* object = it->first;
        PassingObjectData* data = it->second;
        if (!data)
            continue;

        Vec3 position(0.0f, 0.0f, 0.0f);
        Vec3 from, direction;
        portalMotion(object, data, position, from, direction);
        IObject* sectorObject = data->portalPassing->getSector();
        bool queryGrid = true;
        if (sectorObject)
        {
            PortalCollision* collision = checkAddPortalCollision(collisions, sectorObject,
                                                                from, position, false);
            if (!collision)
                queryGrid = false;
            else
            {
#if defined(_MSC_VER)
                const Vec3 offset(direction.x * 0.01f, direction.y * 0.01f, direction.z * 0.01f);
                from = Vec3(offset.x + collision->intersectionPosition.x,
                            offset.y + collision->intersectionPosition.y,
                            offset.z + collision->intersectionPosition.z);
#else
                from = advancePortalPoint(collision->intersectionPosition, direction);
#endif
            }
        }

        if (queryGrid)
        {
            const Vec3 delta(position.x - from.x, position.y - from.y, position.z - from.z);
            objects.resize(0, 0);
             
            objectManager->getObjectsFromGrid(data->lastPosition, delta, objects, &predicator,
                                              false, 0, false);
            for (std::vector<IObject*>::iterator objectIt = objects.begin();
                 objectIt != objects.end(); ++objectIt)
            {
                IObject* candidate = *objectIt;
                PortalCollision* collision = checkAddPortalCollision(collisions, candidate,
                                                                    from, position, true);
                Vec3 nextFrom(0.0f, 0.0f, 0.0f);
                if (!collision)
                    continue;
#if defined(_MSC_VER)
                const Vec3 offset(direction.x * 0.01f, direction.y * 0.01f, direction.z * 0.01f);
#endif
                while (collision)
                {
#if defined(_MSC_VER)
                    nextFrom = Vec3(offset.x + collision->intersectionPosition.x,
                                    offset.y + collision->intersectionPosition.y,
                                    offset.z + collision->intersectionPosition.z);
#else
                    nextFrom = advancePortalPoint(collision->intersectionPosition, direction);
#endif
                    collision = checkAddPortalCollision(collisions, candidate, nextFrom, position, true);
                }
            }
        }

        collisions.sort(PortalCollisionPred());
        for (std::list<PortalCollision*>::iterator collisionIt = collisions.begin();
             collisionIt != collisions.end(); ++collisionIt)
        {
            PortalCollision* collision = *collisionIt;
            const Vec3& normal = collision->intersectionNormal;
#if defined(_MSC_VER)
            const PortalReal dot = (direction.z * normal.z + direction.y * normal.y)
                                 + direction.x * normal.x;
#else
            const PortalReal dot = (portalWide(direction.y) * portalWide(normal.y)
                                  + portalWide(direction.x) * portalWide(normal.x))
                                  + portalWide(direction.z) * portalWide(normal.z);
#endif
            const bool entering = !(dot >= portalWide(0.0f));  
            const PortalEventType type = entering ? PORTAL_EVENT_ENTER_SECTOR : PORTAL_EVENT_LEAVE_SECTOR;
#if defined(_WIN32)
             
            PortalEvent* event = new (std::nothrow) PortalEvent(type, object, collision->portalObject,
                                                              collision->portalId);
#else
            PortalEvent* event = new PortalEvent(type, object, collision->portalObject, collision->portalId);
#endif
            if (entering)
            {
                collision->sector->addObject(object);
                data->portalPassing->setSector(collision->portalObject);
            }
            else
            {
                collision->sector->removeObject(object);
                data->portalPassing->setSector(0);
            }
            broadcastEvent(event);
            collision->sector->broadcastEvent(event);
            data->portalPassing->broadcastEvent(event);
             
            delete collision;
        }
        collisions.resize(0, 0);
        data->lastPosition = position;
    }
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:3111 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
