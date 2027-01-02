/* RECON: partial 33:3015 */ #line 1 "Scene/Object/ObjectManager.cpp"
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../../Platform/NumericPolicyCheck.h"
#endif

 
 
 
 


 
 
 
 

#include "ObjectManager.h"
#include "../../Game/Objects/GeometryPartAccess.h"    
#include "../../Geom/IScaleable.h"
#if defined(BF2_STATIC_PLUGINS) && !defined(_MSC_VER)
 
#include "../../Geom/NativeGeometrySlots.h"
#endif
#include "../../Geom/GeometryInstanceData.h"
#include "../../Geom/IGeometryTemplate.h"
#include "../../GeomMisc/DebugTextWriter.h"
#include "ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../Core/StringUtil.h"
#include "ICuller.h"
#include "ObjectPredicator.h"
#include "../../Core/ClassManager.h"   
#include "../../Core/Ids.h"            
#include "../../AI/AIInterface/BFKnowledge/IAIObject.h"    
#include <cfloat>
#include <cstdio>
#include <cstdlib>               
#include <cmath>
#include "../../Core/Debug.h"          
#include "../../Core/Random.h"
#include <algorithm>
#include "../../Platform/X87Compat.h"

#include "../../Game/IGameLogic.h"    
#include "../../Core/System.h"          
#include "../../Game/Utility/Vars.h"    
#include "../../IO/Network/INetworkable.h"    
#include "ObjectCache.h"                
#include "../../Game/Objects/ObjectLayoutAccess.h"    
#include "../../Game/Objects/IObjectTemplate.h"        
#include "../../RendMisc/IRenderer.h"      
#include "../../RendMisc/IRenderView.h"    
#include "../../Physics/IPhysicsNode.h"
#include "../../Physics/LatencyCompensation.h"
#include "../../Game/Objects/ObjectTemplate.h"         
#include "../../Core/SettingsRepostitory.h"            
#include "../../Core/EventManager.h"                   
#include "../../Game/IEventListener.h"                 
#include "../../Game/Objects/ISoldier.h"               
#include "../../Game/Objects/Game/Soldier.h"           
#include "../../Animation/BoneAnimation/Skeleton.h"    
#include "../../Physics/ICollisionMesh.h"               
#include "../../Physics/HeightmapCluster.h"             
#include "../../Math/Frustum.h"                         
#include "../../Math/LocalBoundingBox.h"                 
#include "ObjectTypes/Game/IPlayerControlObject.h"

bool globalUseGrid = true;  // [CHOSEN, not recovered] invented global variable, name guessed

namespace {
float* const g_cullHandleUpdateOnClientFactor =
    dice::hfe::Vars::getFloat("objectManager-cullHandleUpdateOnClientFactor", 0.5f);
}

namespace dice {
namespace hfe {

 
 
 
class ClassManager;
extern ClassManager* classManager;

 
 
 
 
 
 
#if !DEDICATED
extern IBase* g_renderer;
#endif

namespace world {

 
float ObjectManager::getObjectIntensity(IObject*)
{
    return 0.0f;
}

static inline Vec3 rotateSamplePoint(const Mat4& rotation, const Vec3& scaled) // [CHOSEN, not recovered] local helper and parameter names inferred
/* RECON: unverified */ {
    return Vec3(rotation.m[0] * scaled.x + rotation.m[4] * scaled.y + rotation.m[8] * scaled.z, // [CHOSEN, not recovered] part of invented helper
                rotation.m[1] * scaled.x + rotation.m[5] * scaled.y + rotation.m[9] * scaled.z, // [CHOSEN, not recovered] part of invented helper
                rotation.m[2] * scaled.x + rotation.m[6] * scaled.y + rotation.m[10] * scaled.z); // [CHOSEN, not recovered] part of invented helper
}

void ObjectManager::getSamplePoints(Vec3& direction, Vec3& origin, float distance, // [CHOSEN, not recovered] parameter names retained from reconstruction
                                     std::vector<Vec3>& out) // [CHOSEN, not recovered] output parameter name retained
{
    float fieldOfView = 45.0f; // [CHOSEN, not recovered] angle span inferred from existing samples
    float step = fieldOfView / 5.0f; // [CHOSEN, not recovered] step and calculation inferred

    Mat4 rotation; // [CHOSEN, not recovered] descriptive matrix name retained
    float* row = rotation.m; // [CHOSEN, not recovered] row pointer follows resetToIdentity
    for (int i = 3; i != -1; --i) // [CHOSEN, not recovered] index name follows resetToIdentity
    {
        row[0] = 0.0f; // [CHOSEN, not recovered] identity matrix written out by hand
        row[1] = 0.0f; // [CHOSEN, not recovered] identity matrix written out by hand
        row[2] = 0.0f; // [CHOSEN, not recovered] identity matrix written out by hand
        row[3] = 0.0f; // [CHOSEN, not recovered] identity matrix written out by hand
        row += 4; // [CHOSEN, not recovered] identity matrix written out by hand
    }
    rotation.m[0] = rotation.m[5] = rotation.m[10] = rotation.m[15] = 1.0f; // [CHOSEN, not recovered] identity matrix written out by hand

    float angle = -22.5f; // [CHOSEN, not recovered] starting angle and name retained
    const Vec3 scaled = direction.scaledBy(distance).scaledBy(1.1f); // [CHOSEN, not recovered] scale factor and local name retained
    const float* base = &origin.x; // [CHOSEN, not recovered] origin access and name inferred
    setRotateYDeg(rotation, angle);
    const Vec3 firstOffset = rotateSamplePoint(rotation, scaled); // [CHOSEN, not recovered] local helper and offset name inferred
    const Vec3 first(firstOffset.x + base[0], firstOffset.y + base[1], firstOffset.z + base[2]); // [CHOSEN, not recovered] point name and component access inferred

    angle += step; // [CHOSEN, not recovered] angular step inferred from existing angles
    setRotateYDeg(rotation, angle);
    const Vec3 secondOffset = rotateSamplePoint(rotation, scaled); // [CHOSEN, not recovered] local helper and offset name inferred
    const Vec3 second(secondOffset.x + base[0], secondOffset.y + base[1], secondOffset.z + base[2]); // [CHOSEN, not recovered] point name and component access inferred

    angle = -4.5f; // [CHOSEN, not recovered] third angle retained from reconstruction
    setRotateYDeg(rotation, angle);
    const Vec3 thirdOffset = rotateSamplePoint(rotation, scaled); // [CHOSEN, not recovered] local helper and offset name inferred
    const Vec3 third(thirdOffset.x + base[0], thirdOffset.y + base[1], thirdOffset.z + base[2]); // [CHOSEN, not recovered] point name and component access inferred

    angle = 4.5f; // [CHOSEN, not recovered] fourth angle retained from reconstruction
    setRotateYDeg(rotation, angle);
    const Vec3 fourthOffset = rotateSamplePoint(rotation, scaled); // [CHOSEN, not recovered] local helper and offset name inferred
    const Vec3 fourth(fourthOffset.x + base[0], fourthOffset.y + base[1], fourthOffset.z + base[2]); // [CHOSEN, not recovered] point name and component access inferred

    angle = 13.5f; // [CHOSEN, not recovered] fifth angle retained from reconstruction
    setRotateYDeg(rotation, angle);
    const Vec3 fifthOffset = rotateSamplePoint(rotation, scaled); // [CHOSEN, not recovered] local helper and offset name inferred
    const Vec3 fifth(fifthOffset.x + base[0], fifthOffset.y + base[1], fifthOffset.z + base[2]); // [CHOSEN, not recovered] point name and component access inferred

    out.push_back(first);
    out.push_back(second);
    out.push_back(third);
    out.push_back(fourth);
    out.push_back(fifth);
}

void setBoundRadiusIsDirty(IObject* object);  
extern IBase* heightmapCluster;               

namespace {

 
inline geom::IGeometryTemplate* geometryTemplate(IBase* geometry)
/* RECON: unverified */ {
#if defined(_MSC_VER)
     
    enum { GetTemplateIndex = 14 };  
    typedef geom::IGeometryTemplate* (__thiscall *GetTemplateFn)(void*);
    void** const vtable = *reinterpret_cast<void***>(geometry);
    return ((GetTemplateFn)(vtable[GetTemplateIndex]))(geometry);
#else
     
    return static_cast<geom::IGeometryTemplate*>(world::geometry_part::getTemplate(geometry));
#endif
}

 
 
 
inline bool geometryTemplateRendFlag(IBase* geometry)
/* RECON: unverified */ {
    return geometryTemplate(geometry)->slot_0x94();
}

 
 
 
struct RendBoundingBox
{
    Vec3 corners[8];
};

inline RendBoundingBox makeRendBoundingBox(const LocalBoundingBox& local,
                                           const Mat4& transform)
/* RECON: unverified */ {
    RendBoundingBox result;
    for (unsigned int i = 0; i != 8; ++i)
    {
        const float x = (i & 4) ? local.m_max.x : local.m_min.x;
        const float y = (i & 2) ? local.m_max.y : local.m_min.y;
        const float z = (i & 1) ? local.m_max.z : local.m_min.z;
        Vec3& corner = result.corners[i];
        corner.x = transform.m[0] * x + transform.m[4] * y
                 + transform.m[8] * z + transform.m[12];
        corner.y = transform.m[1] * x + transform.m[5] * y
                 + transform.m[9] * z + transform.m[13];
        corner.z = transform.m[2] * x + transform.m[6] * y
                 + transform.m[10] * z + transform.m[14];
    }
    return result;
}

inline bool rendBoundingBoxInside(const RendBoundingBox& box, const Frustum& frustum)
/* RECON: unverified */ {
    for (unsigned int planeIndex = 0; planeIndex != 6; ++planeIndex)
    {
        const Plane3& plane = frustum.m_planes[planeIndex];
        unsigned int outsideCount = 0;
        for (unsigned int cornerIndex = 0; cornerIndex != 8; ++cornerIndex)
        {
            const Vec3& corner = box.corners[cornerIndex];
            const float distance = plane.normal.x * corner.x
                                 + plane.normal.y * corner.y
                                 + plane.normal.z * corner.z + plane.d;
            if (distance > 0.0f)
                ++outsideCount;
        }
        if (outsideCount == 8)
            return false;
    }
    return true;
}

inline void expandByRendBoundingBox(LocalBoundingBox& destination,
                                    const RendBoundingBox& source)
/* RECON: unverified */ {
    Vec3 minimum = source.corners[0];
    Vec3 maximum = source.corners[0];
    for (unsigned int i = 1; i != 8; ++i)
    {
        const Vec3& p = source.corners[i];
        if (p.x < minimum.x) minimum.x = p.x;
        if (p.y < minimum.y) minimum.y = p.y;
        if (p.z < minimum.z) minimum.z = p.z;
        if (p.x > maximum.x) maximum.x = p.x;
        if (p.y > maximum.y) maximum.y = p.y;
        if (p.z > maximum.z) maximum.z = p.z;
    }
    destination.expand(minimum);
    destination.expand(maximum);
}

inline void expandByCollisionBox(IObject* object, LocalBoundingBox& destination)
/* RECON: unverified */ {
    ICollisionMesh* const collisionMesh =
        static_cast<ICollisionMesh*>(object_detail::LayoutAccess::collisionMesh(object));
    const LocalBoundingBox* const local = collisionMesh->getBoundingBox(0);
    const RendBoundingBox world =
        makeRendBoundingBox(*local, object->getAbsoluteTransformation());
    expandByRendBoundingBox(destination, world);
}

inline void initialiseRendBounds(LocalBoundingBox& bounds, IObject* firstObject)
/* RECON: unverified */ {
    const Vec3& position = firstObject->getAbsolutePosition();
    bounds.m_min.x = position.x - 0.1f;
    bounds.m_min.y = position.y - 0.1f;
    bounds.m_min.z = position.z - 0.1f;
    bounds.m_max.x = position.x + 0.1f;
    bounds.m_max.y = position.y + 0.1f;
    bounds.m_max.z = position.z + 0.1f;
    bounds.m_derivedDataDirty = true;
    bounds.calcRadius();
}

inline void expandByVisualSphere(IObject* object, LocalBoundingBox& bounds)
/* RECON: unverified */ {
    const Vec3& position = object->getAbsolutePosition();
     
    static const float diagonalFactor = static_cast<float>(std::sqrt(2.0));
    const float radius = object->getVisualBoundingRadius() * diagonalFactor;
    Vec3 point( position.x - radius, position.y - radius, position.z - radius );
    bounds.expand(point);
    point.x = position.x + radius;
    point.y = position.y + radius;
    point.z = position.z + radius;
    bounds.expand(point);
}

 
 
 
unsigned int g_rendWhollyVisibleCount = 0;

inline Vec3 objectPosition(IObject* object)
/* RECON: unverified */ {
    const Mat4& transform = object->getAbsoluteTransformation();
    const Vec3 result( transform.m[12], transform.m[13], transform.m[14] );
    return result;
}

inline const Vec3& objectTranslation(IObject* object)
/* RECON: unverified */ {
    return *reinterpret_cast<const Vec3*>(&object->getAbsoluteTransformation().m[12]);
}
inline float objectSpeed(IObject* object)
/* RECON: unverified */ {
    IPhysicsNode* node = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(object));
    if (!node)
        return 0.0f;
    const Vec3& speed = node->getPositionalSpeed();
    return static_cast<float>(std::sqrt(speed.x * speed.x + speed.y * speed.y + speed.z * speed.z));
}

struct CullerGeometry : public IBase // [CHOSEN, not recovered] local view for geometry virtual dispatch
{ // [CHOSEN, not recovered] begin inferred geometry interface
#if defined(BF2_STATIC_PLUGINS) // [CHOSEN, not recovered] retain native plugin slot mapping
    geom::IGeometryTemplate* getTemplate() // [CHOSEN, not recovered] forward to native slot accessor
    /* RECON: unverified */ { // [CHOSEN, not recovered] begin native geometry accessor
        return geometryTemplate(this); // [CHOSEN, not recovered] reuse plugin aware template lookup
    } // [CHOSEN, not recovered] end native geometry accessor
#else // [CHOSEN, not recovered] virtual interface for dynamic geometry
    virtual void setFov(float) = 0; // [CHOSEN, not recovered] signature taken from GeometryPartAccess
    virtual float getFov() = 0; // [CHOSEN, not recovered] signature taken from GeometryPartAccess
    virtual void slot_0x18() = 0; // [CHOSEN, not recovered] unknown geometry entry before getTemplate
    virtual void slot_0x1C() = 0; // [CHOSEN, not recovered] unknown geometry entry before getTemplate
    virtual void slot_0x20() = 0; // [CHOSEN, not recovered] unknown geometry entry before getTemplate
    virtual void slot_0x24() = 0; // [CHOSEN, not recovered] unknown geometry entry before getTemplate
    virtual void* getShadowRecord() = 0; // [CHOSEN, not recovered] signature taken from GeometryPartAccess
    virtual void slot_0x2C() = 0; // [CHOSEN, not recovered] unknown geometry entry before getTemplate
    virtual void slot_0x30() = 0; // [CHOSEN, not recovered] unknown geometry entry before getTemplate
    virtual ~CullerGeometry() = 0; // [CHOSEN, not recovered] inferred from platform slot difference
    virtual geom::IGeometryTemplate* getTemplate() = 0; // [CHOSEN, not recovered] virtual interface name and signature inferred
#endif // [CHOSEN, not recovered] end geometry dispatch selection
}; // [CHOSEN, not recovered] end inferred geometry interface

inline bool isSameScale(const Vec3& value, const Vec3& identity) // [CHOSEN, not recovered] inferred inline vector equality helper
/* RECON: unverified */ { // [CHOSEN, not recovered] start of inferred comparison helper
    const float* scale = &value.x; // [CHOSEN, not recovered] component access through float pointer
    return std::fabs(scale[0] - identity.x) <= FLT_EPSILON // [CHOSEN, not recovered] component comparison and tolerance inferred
        && std::fabs(scale[1] - identity.y) <= FLT_EPSILON // [CHOSEN, not recovered] component comparison and tolerance inferred
        && std::fabs(scale[2] - identity.z) <= FLT_EPSILON; // [CHOSEN, not recovered] component comparison and tolerance inferred
} // [CHOSEN, not recovered] end of inferred comparison helper

 
 
inline bool& objectPendingGridUpdate(IObject* o)
/* RECON: unverified */ {
    return object_detail::LayoutAccess::gridRefreshQueued(o);
}

 
 
 
 
inline hfe::ai::IAIObject* objectAIObject(IObject* o)
/* RECON: unverified */ {
    return static_cast<hfe::ai::IAIObject*>(object_detail::LayoutAccess::aiObject(o));
}

}  

void addChildObjects(IObject* object, std::vector<IObject*>& out,
                     ObjectPredicator* predicator)
/* RECON: different 33:63576 */ {
    for (; object; object = object_detail::LayoutAccess::sibling(object))
    {
        if (object->isDisabled())
            continue;

        if (!predicator || predicator->predicate(object))
            out.push_back(object);

        IObject* child = object->getChild();
        if (child)
            addChildObjects(child, out, predicator);
    }
}

 
 
 
 
void ObjectManager::updateObjectsInGrid()
/* RECON: different 33:61893 */ {
    for (std::vector<WeakPtr<IObject> >::iterator it = m_objectsToUpdateInGrid.begin();
         it != m_objectsToUpdateInGrid.end();
         ++it)
    {
        IObject* object = it->get();
        if (!object)
            continue;                                    

        if (object->isObjectDestroyed())                 
            continue;

        objectPendingGridUpdate(object) = 0;

        const unsigned int flags = object->getFlags();   

        if ((flags & 0x400) != 0 && !object->isDisabled() && (flags & 0x1000000) != 0)
        {
            CullerObject* cullerObject = object->getGridCullerObject();  

             
             
            if (!cullerObject || (flags & 0x300000) != 0)
            {
                object->updateFlags(0, 0x300000);        

                if (cullerObject)
                    updateObjectInCuller(object);
                else
                    addObjectToCuller(object);

                 
                 
                if (hfe::ai::IAIObject* aiObject = objectAIObject(object))
                    aiObject->positionChanged();         
            }
        }
        else
        {
            removeObjectFromCuller(object);
        }
    }

     
     
     
     
     
    if (!m_gridCullerOptimized)
    {
         
        if (gameLogic->isLevelLoaded())
        {
            m_gridCullerOptimized = true;
            m_gridCuller->optimize();                                         
        }
    }

     
    m_objectsToUpdateInGrid.resize(0);
}

 
 
 
void ObjectManager::handleFrameUpdates(float deltaTime)
/* RECON: different 33:61666 */ {
    if (m_drawStats > 0)                                 
        drawStats();

    m_inFrameUpdate = true;

    for (std::map<unsigned int, IObject*>::iterator it = m_frameUpdateObjects.begin();
         it != m_frameUpdateObjects.end();
         ++it)
    {
        IObject* object = it->second;                    
        if ((object->getFlags() & 1) == 0)               
            object->handleFrameUpdate(deltaTime);        
    }

    m_inFrameUpdate = false;

     
     
     
    for (std::vector<IObject*>::iterator it = m_frameUpdateAddList.begin();
         it != m_frameUpdateAddList.end();
         ++it)
    {
        addObjectToFrameUpdate(*it);                     
    }
    m_frameUpdateAddList.resize(0);                      

     
    for (std::vector<IObject*>::iterator it = m_frameUpdateRemoveList.begin();
         it != m_frameUpdateRemoveList.end();
         ++it)
    {
        removeObjectFromFrameUpdate(*it);                
    }
    m_frameUpdateRemoveList.resize(0);
}

 
 
 
IBase* ObjectManager::create(unsigned int iid, IBase* outer)
/* RECON: different 33:29195 */ {
    if (outer != 0)
        return 0;

    ObjectManager* self = new ObjectManager();           
    void* itf = self->queryInterface(iid);               
    if (itf == 0)
        self->release();                                 
    return static_cast<IBase*>(itf);
}

 
 
 
ObjectManager::ObjectManager()
    : m_refCount(1)                  
    , m_quadTreeCuller(0)            
    , m_gridCullerOptimized(false)   
    , m_gridCuller(0)                
    , m_noCollisionGridCuller(0)     
    , m_noCollisionQuadTreeCuller(0) 
    , m_latencyCompensationCuller(0) 
     
    , m_deletingAllObjects(false)    
    , m_inFrameUpdate(false)         
    , m_drawStats(0)                 
    , m_activeObject(0)              
    , m_distanceCullConst(4.0f)      
    , m_distanceCullConstPCO(5.0f)   
    , m_minCullDistance(100.0f)      
    , m_overrideLineTestLod(-1)      
    , m_newId(0)                     
     
    , m_isUpdatingObjects(false)     
    , m_currentDestroyList(&m_destroyLists[0])    
    , m_destroyListIndex(0)          
    , m_lastMessageCheckTime(0.0)    
    , m_clientUpdateTick(0)          
     
    , m_objectCache(new ObjectCache)    
/* RECON: different 33:10577 33:42092 */ {

     
     
    m_gridCuller = (ICuller*)classManager->createInstance(CID_BinTreeCuller, IID_ICuller, 0);
    if (!m_gridCuller)
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectManager.cpp", 287, __FUNCTION__)
            << "Could not create culler.";

    m_quadTreeCuller = (ICuller*)classManager->createInstance(CID_QuadTreeCuller, IID_ICuller, 0);
    if (!m_quadTreeCuller)
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectManager.cpp", 293, __FUNCTION__)
            << "Could not create culler.";

    m_noCollisionGridCuller =
        (ICuller*)classManager->createInstance(CID_BinTreeCuller, IID_ICuller, 0);
    if (!m_noCollisionGridCuller)
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectManager.cpp", 299, __FUNCTION__)
            << "Could not create culler.";

    m_noCollisionQuadTreeCuller =
        (ICuller*)classManager->createInstance(CID_QuadTreeCuller, IID_ICuller, 0);
    if (!m_noCollisionQuadTreeCuller)
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectManager.cpp", 305, __FUNCTION__)
            << "Could not create culler.";

    m_latencyCompensationCuller =
        (ICuller*)classManager->createInstance(CID_QuadTreeCuller, IID_ICuller, 0);
    if (!m_latencyCompensationCuller)
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectManager.cpp", 311, __FUNCTION__)
            << "Could not create culler.";

     
     
     
    m_frameUpdateAddList.reserve(0x2000);
    m_frameUpdateRemoveList.reserve(0x2000);
}

 

 
void ObjectManager::addRef()  { ++m_refCount; }
int  ObjectManager::getRef()  { return m_refCount; }

 
 
int ObjectManager::release()
{
    int n = m_refCount; --n; m_refCount = n;
    if (n == 0 && this)
        delete this;
    return n;
}

 
 
void* ObjectManager::queryInterface(unsigned int iid) const
/* RECON: different 33:67459 */ {
    if (iid == IID_IBase || iid == IID_IObjectManager)
        return const_cast<ObjectManager*>(this);
    return 0;
}

 
void  ObjectManager::setDrawStats(int level)      { m_drawStats = level; }
int   ObjectManager::getDrawStats() const         { return m_drawStats; }
IObject* ObjectManager::getActiveObject() const   { return m_activeObject; }
void  ObjectManager::setActiveObject(IObject* o)  { m_activeObject = o; }

 
 
void  ObjectManager::setMinCullDistance(float v)      { m_minCullDistance = v; }
float ObjectManager::getMinCullDistance()             { return m_minCullDistance; }
void  ObjectManager::setDistanceCullConst(float v)    { m_distanceCullConst = v; }
float ObjectManager::getDistanceCullConst()           { return m_distanceCullConst; }
void  ObjectManager::setDistanceCullConstPCO(float v) { m_distanceCullConstPCO = v; }
float ObjectManager::getDistanceCullConstPCO()        { return m_distanceCullConstPCO; }

void ObjectManager::setOverrideLineTestLod(int lod) { m_overrideLineTestLod = lod; }
int  ObjectManager::getOverrideLineTestLod()        { return m_overrideLineTestLod; }

 
unsigned int ObjectManager::getNewID() { return ++m_newId; }

const std::map<unsigned int, IObject*>& ObjectManager::getAllRegisteredObjects() const
{ return m_allRegisteredObjects; }

const std::map<unsigned int, IObject*>& ObjectManager::getAllRegisteredGamePlayObjects() const
{ return m_allRegisteredGamePlayObjects; }

 
 
void ObjectManager::registerObject(IObject* object)
{
    m_allRegisteredObjects[object_detail::LayoutAccess::objectId(object)] = object;
}

void ObjectManager::unregisterObject(IObject* object)
{
    removeObjectFromCuller(object);
    m_frameUpdateObjects.erase(object_detail::LayoutAccess::objectId(object));  
    m_allRegisteredObjects.erase(object_detail::LayoutAccess::objectId(object));  
    m_updateObjects.erase(object_detail::LayoutAccess::objectId(object));  
}

 
 
 
ObjectGrid* ObjectManager::getObjectGrid() { return 0; }

 
void ObjectManager::refreshTerrainSampling() {}

 
 
 
 
void ObjectManager::updateObjectInGrid(IObject*) {}

 
void ObjectManager::removeObjectFromGrid(IObject* object) { removeObjectFromCuller(object); }

 
 
void ObjectManager::clearGetObjectsFromGrid()
/* RECON: different 33:47367 */ {
    if (m_quadTreeCuller)
        m_quadTreeCuller->clearGetObjects();
}

 
 
 
 
void ObjectManager::initGrid(const Vec2& minimum2, const Vec2& maximum2,
                             int, const Vec3&)
/* RECON: different 33:60443 */ {
    BF_ASSERT(classManager);

    if (m_gridCuller && m_gridCuller->release() != 0)
    {
#if defined(_MSC_VER)
        __debugbreak();  
#else
        std::abort();
#endif
    }
    if (m_quadTreeCuller && m_quadTreeCuller->release() != 0)
    {
#if defined(_MSC_VER)
        __debugbreak();  
#else
        std::abort();
#endif
    }
    if (m_noCollisionGridCuller && m_noCollisionGridCuller->release() != 0)
    {
#if defined(_MSC_VER)
        __debugbreak();  
#else
        std::abort();
#endif
    }
    if (m_noCollisionQuadTreeCuller && m_noCollisionQuadTreeCuller->release() != 0)
    {
#if defined(_MSC_VER)
        __debugbreak();  
#else
        std::abort();
#endif
    }
    if (m_latencyCompensationCuller && m_latencyCompensationCuller->release() != 0)
    {
#if defined(_MSC_VER)
        __debugbreak();  
#else
        std::abort();
#endif
    }

    m_gridCuller = (ICuller*)classManager->createInstance(CID_BinTreeCuller, IID_ICuller, 0);
    if (!m_gridCuller)
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectManager.cpp", 409, "").getStream()
            << "can't create static culler";

    m_quadTreeCuller =
        (ICuller*)classManager->createInstance(CID_QuadTreeCuller, IID_ICuller, 0);
    if (!m_quadTreeCuller)
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectManager.cpp", 415, "").getStream()
            << "can't create dynamic culler";

    m_noCollisionGridCuller =
        (ICuller*)classManager->createInstance(CID_BinTreeCuller, IID_ICuller, 0);
    if (!m_noCollisionGridCuller)
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectManager.cpp", 421, "").getStream()
            << "can't create noCollisionCuller culler";

    m_noCollisionQuadTreeCuller =
        (ICuller*)classManager->createInstance(CID_QuadTreeCuller, IID_ICuller, 0);
    if (!m_noCollisionQuadTreeCuller)
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectManager.cpp", 427, "").getStream()
            << "can't create dynamic culler";

    m_latencyCompensationCuller =
        (ICuller*)classManager->createInstance(CID_QuadTreeCuller, IID_ICuller, 0);
    if (!m_latencyCompensationCuller)
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectManager.cpp", 433, "").getStream()
            << "can't create latencyCompensationCuller";

    const Vec3 minimum( minimum2.x, 0.0f, minimum2.y );
    const Vec3 maximum( maximum2.x, 0.0f, maximum2.y );
    const Vec3 extent(
        maximum.x - minimum.x,
        maximum.y - minimum.y,
        maximum.z - minimum.z
    );
    float rootWidth = sqrtf(
        extent.x * extent.x + extent.y * extent.y + extent.z * extent.z) * 0.5f;
    const Vec3 centre = vec3Sum(minimum, vec3Scaled(extent, 0.5f));

    float halfScale = 0.5f;
    float quarterScale = 0.25f;

    if (extent.x != extent.z)
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectManager.cpp", 445, "")
            << "grid not sqr";

    float halfWidth = halfScale * extent.x;
    if (halfWidth > 1000.0f)
        halfWidth = 1000.0f;
    rootWidth += halfWidth;

    m_quadTreeCuller->initQuadTree(centre, extent.x * 0.5f, 32.0f, rootWidth);
    m_noCollisionQuadTreeCuller->initQuadTree(centre, extent.x * 0.5f, 32.0f, rootWidth);
    m_latencyCompensationCuller->initQuadTree(centre, quarterScale * extent.x, 32.0f, rootWidth);

    if (gameLogic && gameLogic->isServer())
        LatencyCompensation::m_isEnabled = true;
    else
        LatencyCompensation::m_isEnabled = false;
}
 
IObject* ObjectManager::getObjectFromGrid(unsigned int id)
/* RECON: different 33:45343 */ {
    std::map<unsigned int, IObject*>::iterator it = m_allRegisteredObjects.find(id);
    if (it == m_allRegisteredObjects.end())
        return 0;
    return it->second;
}
 
 
std::map<unsigned int, IObject*>& ObjectManager::getAllObjectsFromGrid()
/* RECON: different 33:38872 */ {
    m_objectsFromGrid.clear();

    std::map<unsigned int, IObject*>::iterator it;
    for (it = m_allRegisteredObjects.begin();
         it != m_allRegisteredObjects.end(); ++it)
    {
        IObject* object = it->second;
        if (object_detail::LayoutAccess::parent(object) == 0
            && (object_detail::LayoutAccess::flags(object) & 0x400u) != 0)
            m_objectsFromGrid.insert(std::make_pair(
                object_detail::LayoutAccess::objectId(object), object));
    }
    return m_objectsFromGrid;
}
void ObjectManager::getObjectsFromGrid(std::vector<IObject*>& out, ObjectPredicator* predicator)
/* RECON: different 33:51155 */ {
    std::map<unsigned int, IObject*>& objects = getAllObjectsFromGrid();
    for (std::map<unsigned int, IObject*>::iterator it = objects.begin();
         it._M_node != objects.end()._M_node; ++it)
    {
        if (predicator)
        {
            if (predicator->predicate(it->second))
                out.push_back(it->second);
        }
        else
        {
            out.push_back(it->second);
        }
    }
}
static int stub_51(int*) /* RECON: stub 33:62805 */ { int a[40]; a[0] = 0; a[1] = 0; stub_51(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_51(a); } return x+y+z; } void ObjectManager::getObjectsFromGrid(const Vec3& centre, float radius,
                                       std::vector<IObject*>& out,
                                       ObjectPredicator* predicator)
{
    getObjectsFromGridByRadiusInternal(true, false, centre, radius, out, predicator);
}

void ObjectManager::getNoCollisionObjectsFromGrid(const Vec3& centre, float radius,
                                                  std::vector<IObject*>& out,
                                                  ObjectPredicator* predicator)
{
    getObjectsFromGridByRadiusInternal(false, false, centre, radius, out, predicator);
}

void ObjectManager::getObjectsFromGridByRadiusInternal(bool collisionObjects,
                                                        bool latencyObjects,
                                                        const Vec3& centre, float radius,
                                                        std::vector<IObject*>& out,
                                                        ObjectPredicator* predicator)
{
    out.resize(0);
    if (collisionObjects)
    {
        m_gridCuller->getObjects(centre, radius, out, predicator);
        if (!latencyObjects)
            m_quadTreeCuller->getObjects(centre, radius, out, predicator);
        else
            m_latencyCompensationCuller->getObjects(centre, radius, out, predicator);
    }
    else
    {
        m_noCollisionGridCuller->getObjects(centre, radius, out, predicator);
        m_noCollisionQuadTreeCuller->getObjects(centre, radius, out, predicator);
    }

    if (!predicator || (predicator->getFlags() & 0x01000000) == 0)
    {
        const std::size_t count = out.size();
        for (std::size_t i = 0; i < count; ++i)
        {
            IObject* object = out[i];
            if ((object->getFlags() & 0x00800000) != 0)
            {
                IObject* child = object->getChild();
                if (child)
                    addChildObjects(child, out, predicator);
            }
        }
    }
}
 
 
void ObjectManager::setObjectCullConsts(IObject* object, CullConsts& consts, CullConsts& subConsts)
{
     
     
     
     
    static float subCullConstScale       = 0.5f;
    static float subMinCullDistanceScale = 0.25f;
    static float subRadiusThreshold      = 0.8f;

    const unsigned int classId = object->getTemplate()->getClassID();      

     
    const float cullConst    = m_distanceCullConst    * m_distanceCullConst    * consts.cullConstScale;
    const float cullConstPCO = m_distanceCullConstPCO * m_distanceCullConstPCO * consts.cullConstScale;

     
    if (classId == CID_PlayerControlObjectTemplate || classId == CID_SoldierTemplate)
        consts.distanceCullConst = cullConstPCO;
    else
        consts.distanceCullConst = cullConst;

    subConsts.distanceCullConst = cullConst * subCullConstScale;
    subConsts.minCullDistance   =
        consts.minCullDistance * subMinCullDistanceScale;

    const float visualRadius   = object->getVisualBoundingRadius();             
    const float cullRadiusScale = object->getTemplate()->getCullRadiusScale();  

    const float threshold =
        cullRadiusScale * visualRadius * subRadiusThreshold;

    subConsts.radiusThreshold = threshold;
    consts.radiusThreshold    = threshold;
}

 
 
 
 
namespace {

 
 
typedef geom::GeometryInstanceData ObjectGeometryFadeView;

}  

void ObjectManager::setCullFade(IObject* object, float radius, const CullConsts& consts)
/* RECON: different 33:42076 */ {
    static float fadeDist = 0.2f;
    static float fadeRate = 4.0f;

#if defined(_MSC_VER)
     
     
     
    const Vec3& position = object->getAbsolutePosition();
    const float dx = consts.camera.x - position.x;
    const float dy = consts.camera.y - position.y;
    const float dz = consts.camera.z - position.z;
    const float radiusSq = radius * radius;
    float distanceSq = dz * dz + dy * dy + dx * dx - radiusSq;
    if (distanceSq < 0.0f)
        distanceSq = 0.0f;
    else
    {
        const Vec3& repeatedPosition = object->getAbsolutePosition();
        const float repeatedDx = consts.camera.x - repeatedPosition.x;
        const float repeatedDy = consts.camera.y - repeatedPosition.y;
        const float repeatedDz = consts.camera.z - repeatedPosition.z;
         
        distanceSq = repeatedDz * repeatedDz + repeatedDy * repeatedDy +
                     repeatedDx * repeatedDx - radiusSq;
    }

    const float areaTerm = radiusSq * 3.1415927f * consts.distanceCullConst;
    const float threshold = areaTerm > consts.minCullDistance
                          ? areaTerm : consts.minCullDistance;
    ObjectGeometryFadeView* const geometry =
        static_cast<ObjectGeometryFadeView*>(object_detail::LayoutAccess::geometry(object));
    const float outer = radius + consts.radiusBias;
    float fade = 0.0f;
    if (!(distanceSq > outer * outer || distanceSq > (fadeDist + 1.0f) * threshold))
    {
        const float inner = (1.0f - fadeDist) * threshold;
         
        if (!(distanceSq > inner))
        {
            const float opacity = geometry->m_float28;
            geometry->m_float2C = 1.0f;
            geometry->setOpacity(opacity);
            return;
        }
        if (!(distanceSq > threshold))
        {
            const float current = geometry->m_float2C;
            if (!(current < 1.0f))
                return;
            const float target = 1.0f - (distanceSq - inner) / (fadeDist * distanceSq);
            const float rateLimited = current + fadeRate * consts.fadeStep;
            const float selected = rateLimited > target ? rateLimited : target;
            fade = selected > 1.0f ? 1.0f : selected;
        }
        else
        {
            const float current = geometry->m_float2C;
            if (!(current > 0.0f))
                return;
            const float target = 1.0f - (distanceSq - threshold) / (fadeDist * distanceSq);
            const float rateLimited = current - fadeRate * consts.fadeStep;
            const float selected = rateLimited < target ? rateLimited : target;
            fade = selected < 0.0f ? 0.0f : selected;
        }
    }
     
     
    const float opacity = fade * geometry->m_float28;
    geometry->m_float2C = fade;
    geometry->setOpacity(opacity);
#else
    Vec3 difference;
    const Vec3& absolutePosition = object->getAbsolutePosition();
    const Vec3 position(absolutePosition.x, absolutePosition.y, absolutePosition.z);

    const Vec3& cameraPosition = *reinterpret_cast<const Vec3*>(&consts.camera.x);
    const Vec3 camera(cameraPosition.x, cameraPosition.y, cameraPosition.z);
    difference.x = camera.x - position.x;
    difference.y = camera.y - position.y;
    difference.z = camera.z - position.z;

    const float radiusSq = radius * radius;

     
    float distanceSq = difference.x * difference.x +
                       difference.y * difference.y +
                       difference.z * difference.z - radiusSq;

    ObjectGeometryFadeView* const geometry =
        static_cast<ObjectGeometryFadeView*>(object_detail::LayoutAccess::geometry(object));

    if (!(distanceSq > 0.0f))
        distanceSq = 0.0f;

     
    const float areaTerm = radiusSq * 3.1415927f * consts.distanceCullConst;
    float threshold = consts.minCullDistance;
    if (!(threshold > areaTerm))
        threshold = areaTerm;

    const float outer   = radius + consts.radiusBias;
    const float outerSq = outer * outer;

    float fade = 0.0f;

    if (distanceSq > outerSq ||
        distanceSq > (fadeDist + 1.0f) * threshold)
    {
        fade = 0.0f;
    }
    else
    {
        const float inner = (1.0f - fadeDist) * threshold;

        if (!(distanceSq > inner))
        {
             
            geometry->m_float2C = 1.0f;
            geometry->setOpacity(geometry->m_float28);
            return;
        }

        if (distanceSq > threshold)
        {
             
            const float current = geometry->m_float2C;
            if (!(current > 0.0f))
                return;

            float target = 1.0f - (distanceSq - threshold) / (fadeDist * distanceSq);
            const float rateLimited = current - fadeRate * consts.fadeStep;
            if (target > rateLimited)
                target = rateLimited;
            fade = target > 0.0f ? target : 0.0f;
        }
        else
        {
             
            const float current = geometry->m_float2C;
            if (!(current < 1.0f))
                return;

            float target = 1.0f - (distanceSq - inner) / (fadeDist * distanceSq);
            const float rateLimited = current + fadeRate * consts.fadeStep;
            if (!(target > rateLimited))
                target = rateLimited;
            fade = target > 1.0f ? 1.0f : target;
        }
    }

     
    geometry->m_float2C = fade;
    geometry->setOpacity(fade * geometry->m_float28);
#endif
}

 
 
 
void ObjectManager::cullAndAddObjectHierarchy(IObject* object, std::vector<IObject*>& out,
                                              ObjectPredicator* predicator,
                                              const CullConsts& consts,
                                              const CullConsts& subConsts)
/* RECON: different 33:32565 */ {
     
    bool enabled = (object->getFlags() & 1u) == 0;
    if (enabled)
    {
    if (predicator && !predicator->predicate(object))
        return;

    const CullConsts* selectedConsts    = &consts;
    const CullConsts* selectedSubConsts = &subConsts;

    const IObjectTemplate* const objectTemplate = object->getTemplate();

    if (objectTemplate->getClassID() == CID_SoldierTemplate ||
        objectTemplate->getClassID() == CID_PlayerControlObjectTemplate)
    {
        CullConsts localConsts(consts);
        CullConsts localSubConsts(subConsts);
        setObjectCullConsts(object, localConsts, localSubConsts);
        selectedConsts    = &localConsts;
        selectedSubConsts = &localSubConsts;
    }

    void* const geometry = object_detail::LayoutAccess::geometry(object);    

    if (geometry)
    {
         
         
        const float visualRadius    = object->getVisualBoundingRadius();
        const float cullRadiusScale = objectTemplate->getCullRadiusScale();
        const float scaledRadius    = cullRadiusScale * visualRadius;

        const CullConsts* fadeConsts = selectedConsts;

        if (selectedConsts->radiusThreshold > scaledRadius)
            fadeConsts = selectedSubConsts;

        setCullFade(object, scaledRadius, *fadeConsts);

         
        if (static_cast<const ObjectGeometryFadeView*>(geometry)->m_float2C <= 0.0f)
            return;
    }

    out.push_back(object);

     
     
    for (IObject* child = object->getChild(); child; child = child->getSibling())
    {
        cullAndAddObjectHierarchy(child, out, predicator, *selectedConsts, *selectedSubConsts);
    }
    }
}

 
 
unsigned int g_rendCulledObjectCount = 0;

 
 
 
 
 
 


void ObjectManager::getObjectsFromGridInternal(bool collisionObjects, const Frustum& frustum,
                                               std::vector<IObject*>& out,
                                               ObjectPredicator* predicator,
                                               bool frustumTestEachObject,
                                               float unused, float fadeStep)
/* RECON: different 33:43961 */ {
    (void)unused;                        

    m_rendAllVisibleObjects.resize(0);   
    m_rendVisibleObjects.resize(0);      

    if (collisionObjects)
    {
        m_gridCuller->getObjects(frustum, m_rendVisibleObjects,
                                 m_rendAllVisibleObjects, predicator);       
        m_quadTreeCuller->getObjects(frustum, m_rendVisibleObjects,
                                     m_rendAllVisibleObjects, predicator);   
    }
    else
    {
        m_noCollisionGridCuller->getObjects(frustum, m_rendVisibleObjects,
                                            m_rendAllVisibleObjects, predicator);       
        m_noCollisionQuadTreeCuller->getObjects(frustum, m_rendVisibleObjects,
                                                m_rendAllVisibleObjects, predicator);   
    }

    g_rendWhollyVisibleCount += static_cast<unsigned int>(m_rendAllVisibleObjects.size());

     
    for (std::vector<IObject*>::const_iterator it = m_rendAllVisibleObjects.begin();
         it != m_rendAllVisibleObjects.end(); ++it)
    {
        IObject* const object = *it;

        if (frustumTestEachObject)
        {
            const float radius = object->getVisualBoundingRadius();           
            if (!frustum.inside(object->getAbsolutePosition(), radius))       
                continue;
        }

        m_rendVisibleObjects.push_back(object);
    }

    if (predicator && (predicator->getFlags() & 0x01000000u) != 0)
    {
         
        out.resize(0);
        for (std::vector<IObject*>::const_iterator it = m_rendVisibleObjects.begin();
             it != m_rendVisibleObjects.end(); ++it)
        {
            out.push_back(*it);
        }
        return;
    }

    CullConsts consts;
    CullConsts subConsts;

     
    const float minCullDistanceSq = m_minCullDistance * m_minCullDistance;

     
     
#if DEDICATED
    consts.minCullDistance =
        static_cast<dx9rend::IRenderer*>(0)->getRenderView()->getZoom()
        * minCullDistanceSq;

    consts.radiusBias =
        static_cast<dx9rend::IRenderer*>(0)->getRenderView()->getFarPlane();

    consts.cullConstScale =
        static_cast<dx9rend::IRenderer*>(0)->getRenderView()->getZoom()
        * 10.0f;
#else
    consts.minCullDistance =
        static_cast<dx9rend::IRenderer*>(::dice::hfe::g_renderer)->getRenderView()->getZoom()
        * minCullDistanceSq;

    consts.radiusBias =
        static_cast<dx9rend::IRenderer*>(::dice::hfe::g_renderer)->getRenderView()->getFarPlane();

    consts.cullConstScale =
        static_cast<dx9rend::IRenderer*>(::dice::hfe::g_renderer)->getRenderView()->getZoom()
        * 10.0f;                                                 
#endif

     
     
    const Mat4& frustumTransform = frustum.m_transformation;
    consts.camera.x = frustumTransform.m[12];
    consts.camera.y = frustumTransform.m[13];
    consts.camera.z = frustumTransform.m[14];

    consts.fadeStep = fadeStep;

    subConsts = consts;      

    out.resize(0);

    for (std::vector<IObject*>::const_iterator it = m_rendVisibleObjects.begin();
         it != m_rendVisibleObjects.end(); ++it)
    {
        IObject* const object = *it;
        setObjectCullConsts(object, consts, subConsts);
        cullAndAddObjectHierarchy(object, out, predicator, consts, subConsts);
    }

    g_rendCulledObjectCount += static_cast<unsigned int>(out.size());
}

void ObjectManager::appendGetObjectsFromGrid(const Vec3&, float, std::vector<IObject*>&, ObjectPredicator*) /* RECON: different 33:45414 */ {}
 
void ObjectManager::getObjectsFromGrid(const Frustum& frustum, std::vector<IObject*>& out,
                                       ObjectPredicator* predicator, bool frustumTestEachObject,
                                       float unused, float fadeStep)
{
    getObjectsFromGridInternal(true, frustum, out, predicator, frustumTestEachObject,
                               unused, fadeStep);
}

void ObjectManager::getNoCollisionObjectsFromGrid(const Frustum& frustum,
                                                  std::vector<IObject*>& out,
                                                  ObjectPredicator* predicator,
                                                  bool frustumTestEachObject,
                                                  float unused, float fadeStep)
{
    getObjectsFromGridInternal(false, frustum, out, predicator, frustumTestEachObject,
                               unused, fadeStep);
}

 
void ObjectManager::getObjectsFromGridNoCullConst(const Frustum& frustum,
                                                 std::vector<IObject*>& out,
                                                 ObjectPredicator* predicator,
                                                 bool frustumTestEachObject,
                                                 float unused, float unusedFadeStep)
{
    getObjectsFromGridNoCullConstInternal(true, frustum, out, predicator,
                                          frustumTestEachObject, unused, unusedFadeStep);
}

 
 
void ObjectManager::getObjectsFromGridNoCullConstInternal(bool collisionObjects,
                                                         const Frustum& frustum,
                                                         std::vector<IObject*>& out,
                                                         ObjectPredicator* predicator,
                                                         bool frustumTestEachObject,
                                                         float, float)
/* RECON: different 33:62805 */ {
    m_rendAllVisibleObjects.resize(0);
    m_rendVisibleObjects.resize(0);

    if (collisionObjects)
    {
        m_gridCuller->getObjects(frustum, m_rendVisibleObjects,
                                 m_rendAllVisibleObjects, predicator);
        m_quadTreeCuller->getObjects(frustum, m_rendVisibleObjects,
                                     m_rendAllVisibleObjects, predicator);
    }
    else
    {
        m_noCollisionGridCuller->getObjects(frustum, m_rendVisibleObjects,
                                            m_rendAllVisibleObjects, predicator);
        m_noCollisionQuadTreeCuller->getObjects(frustum, m_rendVisibleObjects,
                                                m_rendAllVisibleObjects, predicator);
    }

    g_rendWhollyVisibleCount += static_cast<unsigned int>(m_rendAllVisibleObjects.size());

    for (std::vector<IObject*>::const_iterator it = m_rendAllVisibleObjects.begin();
         it != m_rendAllVisibleObjects.end(); ++it)
    {
        IObject* const object = *it;
        if (frustumTestEachObject)
        {
            const float radius = object->getVisualBoundingRadius();
            if (!frustum.inside(object->getAbsolutePosition(), radius))
                continue;
        }
        m_rendVisibleObjects.push_back(object);
    }

    if (predicator && (predicator->getFlags() & 0x01000000u) != 0)
    {
        out.resize(0);
        for (std::vector<IObject*>::const_iterator it = m_rendVisibleObjects.begin();
             it != m_rendVisibleObjects.end(); ++it)
        {
            out.push_back(*it);
        }
    }
    else
    {
        out.assign(m_rendVisibleObjects.begin(), m_rendVisibleObjects.end());
    }
}
 
 
 
void ObjectManager::getObjectsFromGrid(const Vec3& from, const Vec3& direction,
                                       std::vector<IObject*>& out,
                                       ObjectPredicator* predicator,
                                       bool testCollisionMesh,
                                       int collisionLod,
                                       bool firstHit)
{
    m_lineCandidates.resize(0); // [CHOSEN, not recovered] resize inferred from vector calls
    m_gridCuller->getObjects(from, direction, m_lineCandidates);
    m_quadTreeCuller->getObjects(from, direction, m_lineCandidates);

    out.resize(0); // [CHOSEN, not recovered] resize inferred from vector calls
    out.reserve(m_lineCandidates.size());

    for (std::vector<std::pair<float, IObject*> >::const_iterator it = m_lineCandidates.begin(); // [CHOSEN, not recovered] iterator type and name retained
         it != m_lineCandidates.end(); ++it) // [CHOSEN, not recovered] prefix increment form retained
    {
        IObject* const object = it->second; // [CHOSEN, not recovered] local name and constness retained
        if (predicator && !predicator->predicate(object)) // [CHOSEN, not recovered] rejection test form retained
            continue; // [CHOSEN, not recovered] early continue form retained

        if (!testCollisionMesh) // [CHOSEN, not recovered] negative test form retained
        {
            out.push_back(object);
            continue; // [CHOSEN, not recovered] early continue form retained
        }

        if (!object->hasCollisionLod(collisionLod)) // [CHOSEN, not recovered] negative test form retained
            continue; // [CHOSEN, not recovered] early continue form retained

        ICollisionMesh* const collisionMesh = static_cast<ICollisionMesh*>( // [CHOSEN, not recovered] local name and cast form retained
            object_detail::LayoutAccess::collisionMesh(object)); // [CHOSEN, not recovered] existing accessor for offset 0x40
        Vec3 hitNormal( 0.0f, 0.0f, 0.0f ); // [CHOSEN, not recovered] name and explicit zeros retained
        Vec3 hitPosition( 0.0f, 0.0f, 0.0f ); // [CHOSEN, not recovered] name and explicit zeros retained
        float planeDistance; // [CHOSEN, not recovered] local name retained
        float alongRayDistance; // [CHOSEN, not recovered] local name retained
        if (!collisionMesh->getDistance(collisionLod, false,
                                        object->getAbsoluteTransformation(),
                                        object->getInvAbsoluteTransformation(),
                                        from, direction,
                                        hitNormal, hitPosition,
                                        planeDistance, alongRayDistance,
                                        0, 0, true, firstHit))
        {
            continue; // [CHOSEN, not recovered] early continue form retained
        }

        out.push_back(object);
        if (firstHit)
            break;
    }

    m_lineCandidates.resize(0); // [CHOSEN, not recovered] resize inferred from vector calls
}
static int stub_65(int*) /* RECON: stub 33:28064 */ { int a[40]; a[0] = 0; stub_65(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_65(a); } return x+y+z; }  
void ObjectManager::getObjectsFromGridWithLatency(const Vec3& centre, float radius,
                                                  std::vector<IObject*>& out,
                                                  ObjectPredicator* predicator)
{
    getObjectsFromGridByRadiusInternal(true, true, centre, radius, out, predicator);
}
 
void ObjectManager::getObjectsInBoxFromGrid(const Vec3& minimum, const Vec3& maximum,
                                            std::vector<IObject*>& out,
                                            ObjectPredicator* predicator)
{
    m_gridCuller->getObjects(minimum, maximum, out, predicator);
    m_quadTreeCuller->getObjects(minimum, maximum, out, predicator);
    m_noCollisionGridCuller->getObjects(minimum, maximum, out, predicator);
    m_noCollisionQuadTreeCuller->getObjects(minimum, maximum, out, predicator);
}

 
 
 
void ObjectManager::getStaticObjectsFromGridRend(const Frustum& frustum,
                                                 std::vector<IObject*>& out,
                                                 LocalBoundingBox* bounds,
                                                 ObjectPredicator* predicator,
                                                 unsigned int mode,
                                                 bool useCollisionBoundsAndChildren)
{
    getObjectsFromGridRendInternal(frustum, out, bounds, predicator, mode, true,
                                   useCollisionBoundsAndChildren);
}

void ObjectManager::getDynamicObjectsFromGridRend(const Frustum& frustum,
                                                  std::vector<IObject*>& out,
                                                  LocalBoundingBox* bounds,
                                                  ObjectPredicator* predicator,
                                                  unsigned int mode,
                                                  bool useCollisionBoundsAndChildren)
{
    getObjectsFromGridRendInternal(frustum, out, bounds, predicator, mode, false,
                                   useCollisionBoundsAndChildren);
}

void ObjectManager::getStaticObjectsFromGridRend(const Vec3& centre, float radius,
                                                 std::vector<IObject*>& out,
                                                 LocalBoundingBox* bounds,
                                                 ObjectPredicator* predicator,
                                                 unsigned int mode,
                                                 bool useCollisionBoundsAndChildren)
{
    getObjectsFromGridRendInternal(centre, radius, out, bounds, predicator, mode, true,
                                   useCollisionBoundsAndChildren);
}

void ObjectManager::getDynamicObjectsFromGridRend(const Vec3& centre, float radius,
                                                  std::vector<IObject*>& out,
                                                  LocalBoundingBox* bounds,
                                                  ObjectPredicator* predicator,
                                                  unsigned int mode,
                                                  bool useCollisionBoundsAndChildren)
{
    getObjectsFromGridRendInternal(centre, radius, out, bounds, predicator, mode, false,
                                   useCollisionBoundsAndChildren);
}

void _getChildren(IObject* object, unsigned int flags, std::vector<IObject*>& out); // [CHOSEN, not recovered] declaration needed by the chosen place
bool intersectLineWithObject(float* hitDistance, Vec3* hitPoint, Vec3* hitNormal, // [CHOSEN, not recovered] declaration needed by the chosen place
                             int& hitPart, IObject* object, Vec3 rayStart,
                             Vec3 direction, float length, ObjectPredicator* predicator,
                             float nearestDistance, bool firstHit, int overrideLod);

static inline void setVector(Vec3& self, const float* v) // [CHOSEN, not recovered] stands for a Vec3 set from floats
/* RECON: unverified */ {
    self.set(v[0], v[1], v[2]);
}

static inline Vec3 vectorBetween(const Vec3& start, const Vec3& end) // [CHOSEN, not recovered] invented helper, offset kept as Vec3 temporary
/* RECON: unverified */ {
    return Vec3(end.x - start.x, end.y - start.y, end.z - start.z);
}

static inline float squaredLength(const Vec3& v) // [CHOSEN, not recovered] invented helper for the distance compare
/* RECON: unverified */ {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

bool ObjectManager::intersectLine(IObject*& hitObject, Vec3& hitPoint, Vec3& hitNormal, // [CHOSEN, not recovered] place in file chosen by register state
                                  int& hitPart, const Vec3& from, const Vec3& direction,
                                  ObjectPredicator* predicator, bool includeDynamic,
                                  bool firstHit, bool includeTerrain, bool terrainTwoSided,
                                  unsigned int excludedTemplateClass)
{
    if (!predicator)
        return false;

    Vec3 normalizedDirection( direction.x, direction.y, direction.z );
    const float length = std::sqrt(normalizedDirection.x * normalizedDirection.x
                                 + normalizedDirection.y * normalizedDirection.y
                                 + normalizedDirection.z * normalizedDirection.z);
    if (length == 0.0f)
        return false;

    const float inverseLength = 1.0f / length;
    normalizedDirection.x *= inverseLength;
    normalizedDirection.y *= inverseLength;
    normalizedDirection.z *= inverseLength;

    m_lineCandidates.resize(0);
    m_gridCuller->getObjects(from, direction, m_lineCandidates);
    if (includeDynamic)
        m_quadTreeCuller->getObjects(from, direction, m_lineCandidates);

    if (m_lineCandidates.empty() && !includeTerrain && !terrainTwoSided)
        return false;

    IObject* nearestObject = 0;
    Vec3 nearestPoint;
    Vec3 nearestNormal;
    float nearestDistance = FLT_MAX;

    const bool expandChildren = (predicator->getFlags() & 0x01000000u) == 0;
    m_objectTempVector.resize(0);
    std::vector<std::pair<float, IObject*> >::iterator candidate = m_lineCandidates.begin();
    const std::vector<std::pair<float, IObject*> >::iterator candidatesEnd =
        m_lineCandidates.end();
    for (; candidate != candidatesEnd; ++candidate)
    {
        IObject* object = candidate->second;
        if (object)
        {
            m_objectTempVector.push_back(object);
            if (expandChildren)
                _getChildren(object, predicator->getFlags(), m_objectTempVector);
        }
    }

    const std::vector<IObject*>::iterator objectsEnd = m_objectTempVector.end();
    for (std::vector<IObject*>::iterator it = m_objectTempVector.begin();
         it != objectsEnd; ++it)
    {
        if (*it)
        {
            if (!getRootParent(*it) || !getRootParent(*it)->getTemplate())
                return false;
            if (getRootParent(*it)->getTemplate()->getClassID() == excludedTemplateClass)
                continue;
            if (!(*it)->getTemplate())
                return false;
            if ((*it)->getTemplate()->getClassID() == excludedTemplateClass)
                continue;
        }

        float objectDistance;
        Vec3 objectNormal( 0.0f, 0.0f, 0.0f );
        Vec3 objectPoint( 0.0f, 0.0f, 0.0f );
        if (intersectLineWithObject(&objectDistance, &objectPoint, &objectNormal, hitPart,
                                    *it, from, normalizedDirection, length, predicator,
                                    nearestDistance, firstHit, m_overrideLineTestLod))
        {
            nearestObject = *it;
            setVector(nearestPoint, &objectPoint.x);
            setVector(nearestNormal, &objectNormal.x);
            nearestDistance = objectDistance;
        }
    }

    hitObject = nearestObject;
    if (nearestObject)
    {
        setVector(hitPoint, &nearestPoint.x);
        setVector(hitNormal, &nearestNormal.x);
    }

    if (includeTerrain)
    {
        const Vec3 end(
            from.x + direction.x,
            from.y + direction.y,
            from.z + direction.z
        );
        float terrainFraction;
        unsigned char terrainMaterial;
        IHeightmapCluster* cluster = static_cast<IHeightmapCluster*>(heightmapCluster);
        if (cluster->intersectRayInWorldCoords(from, end, nearestPoint, terrainFraction,
                                               nearestNormal, terrainMaterial, terrainTwoSided))
        {
            if (!hitObject
                || squaredLength(vectorBetween(from, nearestPoint))
                   < squaredLength(vectorBetween(from, hitPoint)))
            {
                hitObject = 0;
                setVector(hitPoint, &nearestPoint.x);
                setVector(hitNormal, &nearestNormal.x);
                m_lineCandidates.resize(0);
                return true;
            }
        }
    }

    m_lineCandidates.resize(0);
    return nearestObject != 0;
}

void ObjectManager::getObjectsFromGridRendInternal(const Frustum& frustum,
                                                   std::vector<IObject*>& out,
                                                   LocalBoundingBox* bounds,
                                                   ObjectPredicator* predicator,
                                                   unsigned int mode,
                                                   bool staticObjects,
                                                   bool useCollisionBoundsAndChildren)
/* RECON: different 33:29240 */ {
    m_rendAllVisibleObjects.resize(0);
    m_rendVisibleObjects.resize(0);

    if (staticObjects)
    {
        m_gridCuller->getObjects(frustum, m_rendVisibleObjects,
                                 m_rendAllVisibleObjects, predicator);
        m_noCollisionGridCuller->getObjects(frustum, m_rendVisibleObjects,
                                            m_rendAllVisibleObjects, predicator);
    }
    else
    {
        m_quadTreeCuller->getObjects(frustum, m_rendVisibleObjects,
                                     m_rendAllVisibleObjects, predicator);
        m_noCollisionQuadTreeCuller->getObjects(frustum, m_rendVisibleObjects,
                                                m_rendAllVisibleObjects, predicator);
    }

    g_rendWhollyVisibleCount += static_cast<unsigned int>(m_rendAllVisibleObjects.size());

    if (mode == 0)
    {
        for (std::vector<IObject*>::const_iterator it = m_rendAllVisibleObjects.begin();
             it != m_rendAllVisibleObjects.end(); ++it)
            m_rendVisibleObjects.push_back(*it);
    }
    else
    {
        for (std::vector<IObject*>::const_iterator it = m_rendAllVisibleObjects.begin();
             it != m_rendAllVisibleObjects.end(); ++it)
        {
            IObject* const object = *it;
             
            const float visualRadius = object->getVisualBoundingRadius();
            const Vec3& position = object->getAbsolutePosition();
            if (!frustum.inside(position, visualRadius))
                continue;

            bool append = mode != 2;
            if (!append)
            {
                IBase* const geometry =
                    static_cast<IBase*>(object_detail::LayoutAccess::geometry(object));
                if (geometry && geometryTemplateRendFlag(geometry))
                {
                    append = true;
                }
                else if (object->hasCollisionLod(0))
                {
                    ICollisionMesh* const collisionMesh = static_cast<ICollisionMesh*>(
                        object_detail::LayoutAccess::collisionMesh(object));
                    const LocalBoundingBox* const local = collisionMesh->getBoundingBox(0);
                    const RendBoundingBox world =
                        makeRendBoundingBox(*local, object->getAbsoluteTransformation());
                    append = rendBoundingBoxInside(world, frustum);
                }
            }

            if (append)
                m_rendVisibleObjects.push_back(object);
        }
    }

    getObjectsFromGridRendInternal(out, bounds, predicator, mode, staticObjects,
                                   useCollisionBoundsAndChildren);
}

void ObjectManager::getObjectsFromGridRendInternal(const Vec3& centre, float radius,
                                                   std::vector<IObject*>& out,
                                                   LocalBoundingBox* bounds,
                                                   ObjectPredicator* predicator,
                                                   unsigned int mode,
                                                   bool staticObjects,
                                                   bool useCollisionBoundsAndChildren)
/* RECON: different 33:15084 */ {
    m_rendAllVisibleObjects.resize(0);
    m_rendVisibleObjects.resize(0);

    if (staticObjects)
    {
        m_gridCuller->getObjects(centre, radius, m_rendVisibleObjects, predicator);
        m_noCollisionGridCuller->getObjects(centre, radius, m_rendVisibleObjects, predicator);
    }
    else
    {
        m_quadTreeCuller->getObjects(centre, radius, m_rendVisibleObjects, predicator);
        m_noCollisionQuadTreeCuller->getObjects(centre, radius, m_rendVisibleObjects, predicator);
    }

     
     
    g_rendWhollyVisibleCount += static_cast<unsigned int>(m_rendAllVisibleObjects.size());
    getObjectsFromGridRendInternal(out, bounds, predicator, mode, staticObjects,
                                   useCollisionBoundsAndChildren);
}

void ObjectManager::getObjectsFromGridRendInternal(std::vector<IObject*>& out,
                                                   LocalBoundingBox* bounds,
                                                   ObjectPredicator* predicator,
                                                   unsigned int mode,
                                                   bool staticObjects,
                                                   bool useCollisionBoundsAndChildren)
/* RECON: different 33:57832 */ {
     
     
    (void)mode;
    (void)staticObjects;

    if (bounds && bounds->m_radiusFromOrigin == 0.0f && !m_rendVisibleObjects.empty())
        initialiseRendBounds(*bounds, m_rendVisibleObjects.front());

    if (useCollisionBoundsAndChildren)
    {
        for (std::vector<IObject*>::const_iterator it = m_rendVisibleObjects.begin();
             it != m_rendVisibleObjects.end(); ++it)
        {
            IObject* const object = *it;
            out.push_back(object);

            if (bounds && object->hasCollisionLod(0) == true)
                expandByCollisionBox(object, *bounds);

            if ((object->getFlags() & 0x00800000u) != 0)
            {
                IObject* const child = object->getChild();
                if (child)
                    addChildrenRend(child, out, bounds, predicator);
            }
        }
    }
    else
    {
        for (std::vector<IObject*>::const_iterator it = m_rendVisibleObjects.begin();
             it != m_rendVisibleObjects.end(); ++it)
        {
            IObject* const object = *it;
            out.push_back(object);

            if (!bounds)
                continue;

            IBase* const geometry =
                static_cast<IBase*>(object_detail::LayoutAccess::geometry(object));
            if ((geometry && geometryTemplateRendFlag(geometry))
                || (object->getFlags() & 0x04000000u) != 0)
            {
                expandByVisualSphere(object, *bounds);
            }
            else if (object->hasCollisionLod(0) == true)
            {
                expandByCollisionBox(object, *bounds);
            }
        }
    }
}

 
void ObjectManager::addChildrenRend(const std::vector<IObject*>& in,
                                    std::vector<IObject*>& out,
                                    LocalBoundingBox* bounds,
                                    ObjectPredicator* predicator)
/* RECON: different 33:56674 */ {
    if (bounds && bounds->m_radiusFromOrigin == 0.0f && !in.empty())
        initialiseRendBounds(*bounds, in.front());

     
     
    for (std::vector<IObject*>::const_iterator it = in.begin(); it != in.end(); ++it)
    {
        IObject* const object = *it;
        out.push_back(object);

        if (bounds && object->hasCollisionLod(0) == true)
            expandByCollisionBox(object, *bounds);

        if ((object->getFlags() & 0x00800000u) != 0)
        {
            IObject* const child = object->getChild();
            if (child)
                addChildrenRend(child, out, bounds, predicator);
        }
    }
}

 
void ObjectManager::addChildrenRend(IObject* object,
                                    std::vector<IObject*>& out,
                                    LocalBoundingBox* bounds,
                                    ObjectPredicator* predicator)
/* RECON: different 33:39568 */ {
    while (object)
    {
        const unsigned int flags = object->getFlags();
        if ((flags & 1u) == 0 && (flags & 2u) != 0)
        {
            IBase* const geometry =
                static_cast<IBase*>(object_detail::LayoutAccess::geometry(object));
            if (geometry && (!predicator || predicator->predicate(object)))
                out.push_back(object);

             
             
            if (bounds && object->hasCollisionLod(0))
                expandByCollisionBox(object, *bounds);

            IObject* const child = object->getChild();
            if (child)
                addChildrenRend(child, out, bounds, predicator);
        }

         
        object = object->getSibling();
    }
}

 
 
 
void _getChildren(IObject* object, unsigned int flags, std::vector<IObject*>& out)
{
    IObject* sibling = object->getSibling();
    if (sibling)
    {
        if ((sibling->getFlags() & flags) == flags)
            out.push_back(sibling);
        _getChildren(sibling, flags, out);
    }

    IObject* child = object->getChild();
    if (child)
    {
        if ((child->getFlags() & flags) == flags)
            out.push_back(child);
        _getChildren(child, flags, out);
    }
}

 
 
 
 

 
 
 
static inline Vec3 subtractVectors(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper name guessed, copies shown by listing
/* RECON: unverified */ {
    Vec3 result;
    const Vec3 subtrahend(b); // [CHOSEN, not recovered] stands for a by-value operand
    const Vec3 minuend(a); // [CHOSEN, not recovered] stands for a by-value operand
    result.x = minuend.x - subtrahend.x;
    result.y = minuend.y - subtrahend.y;
    result.z = minuend.z - subtrahend.z;
    return result;
}

static inline void assignVector(Vec3& self, const Vec3& v) // [CHOSEN, not recovered] stands for the Vec3 assignment operator
/* RECON: unverified */ {
    self.set(&v.x);
}

static inline Vec3 addVectors(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] stands for the Vec3 sum operator
/* RECON: unverified */ {
    const float* p = &a.x; // [CHOSEN, not recovered] float pointer keeps the load order
    const float* q = &b.x; // [CHOSEN, not recovered] float pointer keeps the load order
    Vec3 result;
    result.set(p[0] + q[0], p[1] + q[1], p[2] + q[2]);
    return result;
}

static inline Vec3 scaleVector(const Vec3& v, float scale) // [CHOSEN, not recovered] stands for the Vec3 scale operator
/* RECON: unverified */ {
    const float* p = &v.x; // [CHOSEN, not recovered] float pointer keeps the load order
    Vec3 result;
    result.set(p[0] * scale, p[1] * scale, p[2] * scale);
    return result;
}

static inline float dotProduct(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper name guessed
/* RECON: unverified */ {
    const float* p = &a.x; // [CHOSEN, not recovered] float pointer keeps the load order
    const float* q = &b.x; // [CHOSEN, not recovered] float pointer keeps the load order
    return p[0] * q[0] + p[1] * q[1] + p[2] * q[2];
}

static inline bool intersectLineWithSphere(const Vec3& start, const Vec3& direction, float radius, // [CHOSEN, not recovered] helper and its name guessed
                                           float& nearDistance, float& farDistance)
/* RECON: unverified */ {
    const float x = start.x; // [CHOSEN, not recovered] component local guessed from load order
    const float y = start.y; // [CHOSEN, not recovered] component local guessed from load order
    const float z = start.z; // [CHOSEN, not recovered] component local guessed from load order
    const float c = x * x + y * y + z * z - radius * radius;
    const float b = 2.0f * (x * direction.x + y * direction.y + z * direction.z);
    const float discriminant = b * b - 4.0f * c;
    if (discriminant > 0.0f)
    {
        const float root = sqrtf(discriminant);
        farDistance = (root - b) * 0.5f;
        if (farDistance > 0.0f)
        {
            nearDistance = (-b - root) * 0.5f;
            return true;
        }
    }
    return false;
}

bool intersectLineWithObject(float* hitDistance, Vec3* hitPoint, Vec3* hitNormal,
                             int& hitPart, IObject* object, Vec3 rayStart,
                             Vec3 direction, float length, ObjectPredicator* predicator,
                             float nearestDistance, bool firstHit, int overrideLod)
/* RECON: different 33:21198 */ {
    while (false) { Debug(DebugTypeAssert, __FILE__, __LINE__, "") << "object"; } // [CHOSEN, not recovered] compiled-out assert, frame slots only

    const Vec3 startFromObject = subtractVectors(rayStart, object->getAbsolutePosition()); // [CHOSEN, not recovered] call of guessed helper
    const float projectedStart = dotProduct(startFromObject, direction); // [CHOSEN, not recovered] call of guessed helper
    if (projectedStart - object->getPhysicBoundingRadius() > nearestDistance) // [CHOSEN, not recovered] form of the early exit unproven
        return false;
    if (!predicator->predicate(object))
        return false;

    if (overrideLod == -1)
        overrideLod = 0;
    const bool hasCollisionLod = object->hasCollisionLod(overrideLod);
    const bool isSoldier = object->getTemplate()->getClassID() == CID_SoldierTemplate;
    if (!hasCollisionLod && !isSoldier)
        return false;

    float nearDistance;
    float farDistance;
    if (!intersectLineWithSphere(startFromObject, direction, object->getPhysicBoundingRadius(), // [CHOSEN, not recovered] call of guessed helper
                                 nearDistance, farDistance)
        || nearDistance >= length || farDistance <= 0.0f)
        return false;
    if (nearDistance < 0.0f)
        nearDistance = 0.0f;
    if (farDistance > length)
        farDistance = length;
    if (nearDistance == farDistance)
        return false;

    while (false) { Debug(DebugTypeAssert, __FILE__, __LINE__, "") << "nearDistance"; } // [CHOSEN, not recovered] compiled-out assert, frame slots only

    Vec3 clippedStart;
    if (nearDistance > 0.0f)
        assignVector(clippedStart, addVectors(rayStart, scaleVector(direction, nearDistance))); // [CHOSEN, not recovered] helpers stand for Vec3 operators
    else
        assignVector(clippedStart, rayStart); // [CHOSEN, not recovered] helper stands for the assignment operator
    const Vec3 clippedEnd = addVectors(rayStart, scaleVector(direction, farDistance)); // [CHOSEN, not recovered] helpers stand for Vec3 operators
    const Vec3 clippedDelta = subtractVectors(clippedEnd, clippedStart); // [CHOSEN, not recovered] call of guessed helper

    if (isSoldier == true)
    {
        anim::Skeleton* skeleton = static_cast<Soldier*>(object)->getCollisionSkeleton(-1);
        if (skeleton)
        {
            float fraction = 0.0f;
            int localPart = 0;
            int bone = -1;
            if (skeleton->checkRayVsSkeleton(hitPoint, hitNormal, &localPart, &bone,
                                             &fraction, clippedStart, clippedEnd,
                                             object->getAbsoluteTransformation()))
            {
                const Vec3 toHit = subtractVectors(*hitPoint, rayStart); // [CHOSEN, not recovered] call of guessed helper
                const float distance = sqrtf(dotProduct(toHit, toHit)); // [CHOSEN, not recovered] call of guessed helper
                if (distance < nearestDistance && predicator->predicateSurface(hitPart))
                {
                    *hitDistance = distance;
                    return true;
                }
            }
        }
    }
    else
    {
        float planeDistance;
        float along;
        if (static_cast<ICollisionMesh*>(
                object_detail::LayoutAccess::collisionMesh(object))->getDistance(
                    overrideLod, false, object->getAbsoluteTransformation(),
                    object->getInvAbsoluteTransformation(), clippedStart, clippedDelta,
                    *hitNormal, *hitPoint, planeDistance, along, &hitPart, 0, true, firstHit))
        {
            const Vec3 toHit = subtractVectors(*hitPoint, rayStart); // [CHOSEN, not recovered] call of guessed helper
            const float distance = sqrtf(dotProduct(toHit, toHit)); // [CHOSEN, not recovered] call of guessed helper
            if (distance < nearestDistance && predicator->predicateSurface(hitPart))
            {
                *hitDistance = distance;
                return true;
            }
        }
    }
    return false;
}





     
     
void getChilds(IObject* object, std::vector<IObject*>& out, ObjectPredicator* include,
               ObjectPredicator* stop);

namespace {
 
#if defined(_MSC_VER) && defined(_M_IX86)
typedef float QueryReal;
inline QueryReal queryWide(float value) /* RECON: unverified */ { return value; }
inline float queryStore(QueryReal value) /* RECON: unverified */ { return value; }
inline QueryReal querySqrt(QueryReal value) /* RECON: unverified */ { return std::sqrt(value); }
inline QueryReal queryAbs(QueryReal value) /* RECON: unverified */ { return std::fabs(value); }
#elif defined(_MSC_VER) && !defined(BF2X87_CLIENT_FLOAT)
 
 
typedef double QueryReal;
inline QueryReal queryWide(float value) /* RECON: unverified */ { return static_cast<double>(value); }
inline float queryStore(QueryReal value) /* RECON: unverified */ { return static_cast<float>(value); }
inline QueryReal querySqrt(QueryReal value) /* RECON: unverified */ { return std::sqrt(value); }
inline QueryReal queryAbs(QueryReal value) /* RECON: unverified */ { return std::fabs(value); }
#else
 
 
typedef float QueryReal;
inline QueryReal queryWide(float value) /* RECON: unverified */ { return (value); }
inline float queryStore(QueryReal value) /* RECON: unverified */ { return ((float)(value)); }
inline QueryReal querySqrt(QueryReal value) /* RECON: unverified */ { return sqrtf(value); }
inline QueryReal queryAbs(QueryReal value) /* RECON: unverified */ { return fabsf(value); }
#endif

inline QueryReal queryLengthSquared(const Vec3& value)
/* RECON: unverified */ {
    const QueryReal x = queryWide(value.x), y = queryWide(value.y), z = queryWide(value.z);
    return (x * x + y * y) + z * z;
}

 
void normaliseQueryVector(Vec3& value, bool roundedDeviation = true)
/* RECON: unverified */ {
    QueryReal lengthSquared = queryLengthSquared(value);
#if defined(_MSC_VER)
    lengthSquared = queryWide(queryStore(lengthSquared));
    (void)roundedDeviation;
    const QueryReal deviation = lengthSquared - queryWide(1.0f);
#else
     
     
    const QueryReal deviation = roundedDeviation
        ? queryWide(queryStore(lengthSquared - queryWide(1.0f)))
        : lengthSquared - queryWide(1.0f);
#endif
     
    if (!(queryAbs(deviation) < queryWide(FLT_EPSILON)))
    {
        if (!(queryAbs(lengthSquared) < queryWide(FLT_EPSILON)))
        {
            const QueryReal inverseLength = queryWide(1.0f) / querySqrt(lengthSquared);
            value.x = queryStore(queryWide(value.x) * inverseLength);
            value.y = queryStore(queryWide(value.y) * inverseLength);
            value.z = queryStore(queryWide(value.z) * inverseLength);
        }
        else
            value.x = value.y = value.z = 0.0f;
    }
}

 
 
bool querySphereInterval(const Vec3& offset, const Vec3& direction, float radius,
                          QueryReal& nearDistance, QueryReal& farDistance)
/* RECON: unverified */ {
    const QueryReal x = queryWide(offset.x), y = queryWide(offset.y), z = queryWide(offset.z);
#if defined(_MSC_VER)
     
    const float doubled = queryStore(((z * queryWide(direction.z)
        + y * queryWide(direction.y)) + x * queryWide(direction.x)) * queryWide(2.0f));
    const QueryReal projection = queryWide(doubled);
#else
    const QueryReal dot = (y * queryWide(direction.y) + x * queryWide(direction.x))
        + z * queryWide(direction.z);
    const QueryReal projection = dot + dot;
#endif
    const QueryReal r = queryWide(radius);
    const QueryReal discriminant = projection * projection
        - queryWide(4.0f) * (((x * x + y * y) + z * z) - r * r);
    if (!(discriminant > queryWide(0.0f)))
        return false;
    const QueryReal root = querySqrt(discriminant);
    const QueryReal farValue = (root - projection) * queryWide(0.5f);
    farDistance = queryWide(queryStore(farValue));
    if (!(farValue > queryWide(0.0f)))
        return false;
    nearDistance = (-projection - root) * queryWide(0.5f);
#if defined(_MSC_VER)
    nearDistance = queryWide(queryStore(nearDistance));
#endif
    return true;
}

inline Vec3 queryPoint(const Vec3& from, const Vec3& direction, QueryReal distance)
/* RECON: unverified */ {
    const Vec3 result(
        queryStore(queryWide(from.x) + queryWide(direction.x) * distance),
        queryStore(queryWide(from.y) + queryWide(direction.y) * distance),
        queryStore(queryWide(from.z) + queryWide(direction.z) * distance)
    );
    return result;
}

inline Vec3 queryClippedDelta(const Vec3& from, const Vec3& direction,
                              QueryReal distance, const Vec3& clippedStart)
/* RECON: unverified */ {
#if defined(_MSC_VER)
    const Vec3 end = queryPoint(from, direction, distance);
    const Vec3 result( end.x - clippedStart.x, end.y - clippedStart.y, end.z - clippedStart.z );
#else
     
    const Vec3 result(
        queryStore((queryWide(from.x) + queryWide(direction.x) * distance) - queryWide(clippedStart.x)),
        queryStore((queryWide(from.y) + queryWide(direction.y) * distance) - queryWide(clippedStart.y)),
        queryStore((queryWide(from.z) + queryWide(direction.z) * distance) - queryWide(clippedStart.z))
    );
#endif
    return result;
}
}  

 
bool intersectPillWithObject(std::vector<Vec3>& hitPoints, std::vector<Vec3>& hitNormals,
                             IObject* object, Vec3 from, Vec3 direction, float radius,
                             float length, ObjectPredicator* predicator, int collisionLod)
/* RECON: different 33:13673 */ {
    const Vec3& position = object->getAbsolutePosition();
    const Vec3 offset( from.x - position.x, from.y - position.y, from.z - position.z );
    object->getPhysicBoundingRadius();
    if (!predicator->predicate(object))
        return false;
    if (collisionLod == -1)
        collisionLod = 0;
    const bool hasLod = object->hasCollisionLod(collisionLod);
    const bool soldier = object->getTemplate()->getClassID() == CID_SoldierTemplate;
    if (!hasLod && !soldier)
        return false;

    QueryReal nearDistance, farDistance;
    const float objectRadius = object->getPhysicBoundingRadius();
    if (!querySphereInterval(offset, direction, objectRadius, nearDistance, farDistance))
        return false;
    if (!(nearDistance < queryWide(length)) || !(farDistance > queryWide(0.0f)))
        return false;
    if (nearDistance < queryWide(0.0f)) nearDistance = queryWide(0.0f);
    if (farDistance > queryWide(length)) farDistance = queryWide(length);
    if (nearDistance == farDistance)
        return false;
    const Vec3 clippedStart = nearDistance > queryWide(0.0f)
        ? queryPoint(from, direction, nearDistance) : from;
    const Vec3 clippedDelta = queryClippedDelta(from, direction, farDistance, clippedStart);
    std::vector<float> planeDistances;
    std::vector<float> alongDistances;
#if defined(_MSC_VER)
     
    ICollisionMesh* const mesh = static_cast<ICollisionMesh*>(
        object_detail::LayoutAccess::collisionMesh(object));
#endif
    const Mat4& inverse = object->getInvAbsoluteTransformation();
    const Mat4& absolute = object->getAbsoluteTransformation();
#if !defined(_MSC_VER)
    ICollisionMesh* const mesh = static_cast<ICollisionMesh*>(
        object_detail::LayoutAccess::collisionMesh(object));
#endif
    return mesh->getDistanceToSphere(collisionLod, true, absolute, inverse, clippedStart,
        clippedDelta, radius, hitNormals, hitPoints, planeDistances, alongDistances, 0);
}

 
 
bool ObjectManager::intersectPill(std::vector<Vec3>& hitPoints, std::vector<Vec3>& hitNormals,
                                  const Vec3& from, const Vec3& direction, float radius,
                                  ObjectPredicator* predicator, bool includeDynamic)
{
    if (!predicator)
        return false;

    Vec3 normalizedDirection( direction.x, direction.y, direction.z ); // [CHOSEN, not recovered] copy form and name follow intersectLine
    const float length = std::sqrt(normalizedDirection.x * normalizedDirection.x
                                 + normalizedDirection.y * normalizedDirection.y
                                 + normalizedDirection.z * normalizedDirection.z);
    if (length == 0.0f)
        return false;

    const float inverseLength = 1.0f / length;
    normalizedDirection.x *= inverseLength;
    normalizedDirection.y *= inverseLength;
    normalizedDirection.z *= inverseLength;

    m_lineCandidates.resize(0);
    m_gridCuller->getObjects(from, direction, m_lineCandidates);
    if (includeDynamic)
        m_quadTreeCuller->getObjects(from, direction, m_lineCandidates);

    if (m_lineCandidates.empty())
        return false;

    const bool expandChildren = (predicator->getFlags() & 0x01000000u) == 0;
    m_objectTempVector.resize(0);
    std::vector<std::pair<float, IObject*> >::iterator candidate = m_lineCandidates.begin(); // [CHOSEN, not recovered] iterator form follows intersectLine
    const std::vector<std::pair<float, IObject*> >::iterator candidatesEnd = // [CHOSEN, not recovered] end local form follows intersectLine
        m_lineCandidates.end();
    for (; candidate != candidatesEnd; ++candidate)
    {
        IObject* object = candidate->second;
        if (object)
        {
            m_objectTempVector.push_back(object);
            if (expandChildren)
                _getChildren(object, predicator->getFlags(), m_objectTempVector);
        }
    }

    std::vector<IObject*>::iterator it = m_objectTempVector.begin(); // [CHOSEN, not recovered] begin before end by load order
    const std::vector<IObject*>::iterator objectsEnd = m_objectTempVector.end(); // [CHOSEN, not recovered] end local form follows intersectLine
    for (; it != objectsEnd; ++it)
    {
        Vec3 objectNormal( 0.0f, 0.0f, 0.0f ); // [CHOSEN, not recovered] unused zeroed vector, name guessed
        Vec3 objectPoint( 0.0f, 0.0f, 0.0f ); // [CHOSEN, not recovered] unused zeroed vector, name guessed
        intersectPillWithObject(hitPoints, hitNormals, *it, from, normalizedDirection, radius,
                                length, predicator, m_overrideLineTestLod);
    }

    m_lineCandidates.resize(0);
    return true;
}

 
namespace {
struct LineCandidateLess
{
    bool operator()(const std::pair<float, IObject*>& a, const std::pair<float, IObject*>& b) const
    /* RECON: unverified */ {
        return a.first < b.first;
    }
};
}

bool ObjectManager::intersectLineWithSpheres(IObject*& hitObject, Vec3& hitPoint, Vec3& hitNormal,
                                             int& hitPart, const Vec3& from, const Vec3& direction,
                                             ObjectPredicator* include, ObjectPredicator* stop,
                                             float probabilityScale)
/* RECON: different 33:13280 */ {
    (void)hitPart;
    m_objectTempVector.resize(0);
    const Vec3 origin = from;
#if !defined(_MSC_VER)
     
    Vec3 unusedUnit = direction;
    normaliseQueryVector(unusedUnit);
#endif
    m_lineCandidates.resize(0);
    m_gridCuller->getObjects(origin, direction, m_lineCandidates);
    m_quadTreeCuller->getObjects(origin, direction, m_lineCandidates);
    std::sort(m_lineCandidates.begin(), m_lineCandidates.end(), LineCandidateLess());
    if (m_lineCandidates.empty())
        return false;
    hitObject = 0;
    Vec3 unit = direction;
    normaliseQueryVector(unit);
    std::vector<IObject*> objects;
    for (__typeof__(m_lineCandidates.begin()) it = m_lineCandidates.begin(); it != m_lineCandidates.end(); ++it)
    {
        objects.resize(0);
        IObject* const object = it->second;
        if (include && (include->getFlags() & 0x01000000u) != 0)
        {
            if (include->predicate(object)) objects.push_back(object);
        }
        else
            getChilds(object, objects, include, stop);
        for (__typeof__(objects.begin()) child = objects.begin(); child != objects.end(); ++child)
        {
            IObject* const candidate = *child;
            const float radius = candidate->getPhysicBoundingRadius();
            if (radius <= 0.0f)
                continue;
            const Vec3& position = candidate->getAbsolutePosition();
             
             
            QueryReal offsetX = queryWide(position.x) - queryWide(direction.x);
            QueryReal offsetY = queryWide(position.y) - queryWide(direction.y);
            QueryReal offsetZ = queryWide(position.z) - queryWide(direction.z);
            const Vec3 offset( queryStore(offsetX), queryStore(offsetY), queryStore(offsetZ) );
#if defined(_MSC_VER)
             
            offsetX = queryWide(offset.x);
            offsetY = queryWide(offset.y);
            offsetZ = queryWide(offset.z);
#endif
            const QueryReal projection = (offsetY * queryWide(direction.y)
                + offsetZ * queryWide(direction.z)) + offsetX * queryWide(direction.x);
            const QueryReal x = queryWide(unit.x) * projection;
            const QueryReal y = queryWide(unit.y) * projection;
            const QueryReal z = queryWide(unit.z) * projection;
            const QueryReal ratio = ((z * z + y * y) + x * x)
                / (queryWide(radius) * queryWide(radius));
            if (!(ratio < queryWide(1.0f)))
                continue;
            QueryReal threshold = ((queryWide(1.0f) - ratio) * queryWide(0.75f)
                + queryWide(0.25f)) * queryWide(probabilityScale);
#if defined(_MSC_VER)
             
            threshold = queryWide(queryStore(threshold));
#endif
            const unsigned int random = Rand.getRaw();
            const float sample = static_cast<float>(((random >> 7) | 1u) + 1u);
            if (!(queryWide(sample) * queryWide(5.9604644775390625e-8f) > threshold))
                continue;
            hitObject = candidate;
            hitPoint = candidate->getAbsolutePosition();
            hitNormal=Vec3( -offset.x, -offset.y, -offset.z );
            normaliseQueryVector(hitNormal, false);
            const float normalX = hitNormal.x;
            hitNormal.x = -hitNormal.z;
            hitNormal.z = normalX;
            return true;
        }
    }
    return false;
}

 
 
bool ObjectManager::raycast(const Vec3& from, const Vec3& direction, ObjectPredicator* include,
                            ObjectPredicator* stop, unsigned int* outPart)
/* RECON: different 33:67994 */ {
    (void)outPart;
    const Vec3 origin = from;
    const float length = queryStore(querySqrt(queryLengthSquared(direction)));
    if (length == 0.0f)
        return false;
    const QueryReal inverseLength = queryWide(1.0f) / queryWide(length);
    const Vec3 unit( queryStore(queryWide(direction.x) * inverseLength),
                        queryStore(queryWide(direction.y) * inverseLength),
                        queryStore(queryWide(direction.z) * inverseLength) );
    m_lineCandidates.resize(0);
    m_gridCuller->getObjects(origin, direction, m_lineCandidates);
    m_quadTreeCuller->getObjects(origin, direction, m_lineCandidates);
    if (m_lineCandidates.empty())
        return false;
    Vec3 clippedStart( 0.0f, 0.0f, 0.0f );
    Vec3 normal( 0.0f, 0.0f, 0.0f );
    Vec3 point( 0.0f, 0.0f, 0.0f );
    float planeDistance, alongDistance;
    std::vector<IObject*> objects;
    for (__typeof__(m_lineCandidates.begin()) it = m_lineCandidates.begin(); it != m_lineCandidates.end(); ++it)
    {
        objects.resize(0);
        IObject* const object = it->second;
        if (include && (include->getFlags() & 0x01000000u) != 0)
        {
            if (include->predicate(object)) objects.push_back(object);
        }
        else
            getChilds(object, objects, include, stop);
        for (__typeof__(objects.begin()) child = objects.begin(); child != objects.end(); ++child)
        {
            IObject* const candidate = *child;
            if (!candidate->hasCollisionLod(0))
                continue;
            ICollisionMesh* const mesh = static_cast<ICollisionMesh*>(
                object_detail::LayoutAccess::collisionMesh(candidate));
            const Vec3& position = candidate->getAbsolutePosition();
            const Vec3 offset( from.x - position.x, from.y - position.y, from.z - position.z );
            QueryReal nearDistance, farDistance;
            const float radius = candidate->getVisualBoundingRadius();
            if (!querySphereInterval(offset, unit, radius, nearDistance, farDistance)
                || !(nearDistance < queryWide(length)) || !(farDistance > queryWide(0.0f)))
                continue;
            if (nearDistance < queryWide(0.0f)) nearDistance = queryWide(0.0f);
            if (farDistance > queryWide(length)) farDistance = queryWide(length);
            if (nearDistance == farDistance)
                continue;
            clippedStart = nearDistance > queryWide(0.0f) ? queryPoint(from, unit, nearDistance) : from;
            const Vec3 delta = queryClippedDelta(from, unit, farDistance, clippedStart);
            const Mat4& inverse = candidate->getInvAbsoluteTransformation();
            const Mat4& absolute = candidate->getAbsoluteTransformation();
            if (mesh->getDistance(0, false, absolute, inverse, clippedStart, delta,
                                  normal, point, planeDistance, alongDistance, 0, 0, true, false))
            {
                m_lineCandidates.resize(0);
                return true;
            }
        }
    }
    m_lineCandidates.resize(0);
    return false;
}

std::vector<IObject*>& ObjectManager::getObjectTempVector()
{
    m_objectTempVector.resize(0);
    return m_objectTempVector;
}

 
 
static inline IPlayerControlObject* findParentPlayerControlObject(IObject* object)
/* RECON: unverified */ {
    for (IObject* o = object->getParent(); o; o = o->getParent())
    {
        IPlayerControlObject* pco =
            static_cast<IPlayerControlObject*>(o->queryInterface(IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}

void ObjectManager::destroyObject(IObject* object)
/* RECON: different 33:58907 */ {
    typedef object_detail::LayoutAccess L;

    if (!object)
        return;

    if (object->queryInterface(IID_ISoldier))
    {
        IPlayerControlObject* pco = findParentPlayerControlObject(object);
        if (pco)
            pco->removeChildVehicle(object);                                 
    }

    if (!object->getObjectCacheID())
    {
        object->destroy(true);                                               
        return;
    }

    if (object->getParent())
    {
        if (object->getParent()->getObjectCacheID() == object->getObjectCacheID())
            return;
        object->getParent()->removeChild(object);
    }

    if ((L::flags(object) & 0x20u) == 0)
    {
        ISoldier* soldier = static_cast<ISoldier*>(object->queryInterface(IID_ISoldier));
        if (soldier && soldier->getKit())
        {
             
#if defined(_MSC_VER)
            __debugbreak();
#else
            std::abort();
#endif
        }
        removeObjectFromGrid(object);                                        
        if (object->getNetworkable())
            eventManager->postEvent(ECNetwork, 17, object, 0.0f);            
        object->setObjectInDestroyList(true);                                
        m_currentDestroyList->push_back(object);
    }
}
 
IObject* ObjectManager::getObjectFromNameHash(const std::string& name)
/* RECON: different 33:53819 */ {
    IObject* object = 0;
    m_nameHashes.get(name, object);                           
    return object;
}
void ObjectManager::refreshGridObject(IObject* object)
{
    if (!objectPendingGridUpdate(object))
    {
        objectPendingGridUpdate(object) = 1;
        m_objectsToUpdateInGrid.push_back(object->getWeakPtr());
    }
}
 
IObject* ObjectManager::getRegisteredObject(int id)
{
    const __typeof__(m_allRegisteredObjects.find(static_cast<unsigned int>(id))) found = m_allRegisteredObjects.find(static_cast<unsigned int>(id));
    return found == m_allRegisteredObjects.end() ? 0 : found->second;
}
 
 
 
 
 
void ObjectManager::deleteAllRegisteredObjects()
/* RECON: different 33:16418 */ {
    m_clientUpdateTick = 0; // [CHOSEN, not recovered] member name follows updateObjects
    m_deletingAllObjects = true; // [CHOSEN, not recovered] flag name inferred from lifetime

    std::map<unsigned int, IObject*>::const_iterator it; // [CHOSEN, not recovered] iterator name and constness inferred
    for (it = m_allRegisteredObjects.begin(); it != m_allRegisteredObjects.end(); ++it) // [CHOSEN, not recovered] prefix increment avoids iterator copy
    {
        IObject* const object = it->second; // [CHOSEN, not recovered] local name and const retained
        if (object && object->getObjectCacheID()) // [CHOSEN, not recovered] combined null and cache checks
            destroyObject(object);
    }
    destroyObjects();
    m_objectCache->deleteAll();
    destroyObjects();

    for (it = m_allRegisteredObjects.begin(); it != m_allRegisteredObjects.end(); ++it) // [CHOSEN, not recovered] prefix increment avoids iterator copy
    {
        IObject* const object = it->second; // [CHOSEN, not recovered] local name and const retained
        if (object) // [CHOSEN, not recovered] nested null checks retained
        {
            IObject* const parent = object->getParent(); // [CHOSEN, not recovered] parent local and inline accessor inferred
            if (parent) // [CHOSEN, not recovered] nested null checks retained
                parent->removeChild(object);
        }
    }

    for (it = m_allRegisteredObjects.begin(); it != m_allRegisteredObjects.end(); ++it) // [CHOSEN, not recovered] prefix increment avoids iterator copy
    {
        IObject* const object = it->second; // [CHOSEN, not recovered] local name and const retained
        if (object->isObjectDestroyed()) // [CHOSEN, not recovered] skip already destroyed objects first
            continue; // [CHOSEN, not recovered] early continue inferred from branch
        if (object->getParent()) // [CHOSEN, not recovered] inline parent accessor inferred
        {
            const std::string function(""); // [CHOSEN, not recovered] local name and lifetime inferred
            Debug(DEBUGTYPE_6, "Scene/Object/ObjectManager.cpp", 574, function).getStream() // [CHOSEN, not recovered] stream access follows initGrid
                << "hierarchy error: object still has a parent while deleting all registered objects";
        }
        object->forceDestroy();
    }
    destroyObjects();

    if (!m_allRegisteredObjects.empty()) // [CHOSEN, not recovered] emptiness check retained before traversal
        std::abort();

    for (it = m_allRegisteredObjects.begin(); it != m_allRegisteredObjects.end(); ++it) // [CHOSEN, not recovered] prefix increment avoids iterator copy
    {
        // Only the iterator increment survives in the listing.
    }
    m_nameHashes.clear();

    if (!m_updateObjects.empty()) // [CHOSEN, not recovered] separate check before each clear
        std::abort(); // [CHOSEN, not recovered] shared abort target inferred
    m_updateObjects.clear(); // [CHOSEN, not recovered] clear call added, function not exact
    if (!m_frameUpdateObjects.empty()) // [CHOSEN, not recovered] separate check before each clear
        std::abort(); // [CHOSEN, not recovered] shared abort target inferred
    m_frameUpdateObjects.clear(); // [CHOSEN, not recovered] clear call added, function not exact

    m_objectsToUpdateInGrid.resize(0); // [CHOSEN, not recovered] resize inferred from erase and insertion

    if (m_gridCuller)
        m_gridCuller->clear();
    if (m_quadTreeCuller && m_quadTreeCuller->getNumberOfObjects()) // [CHOSEN, not recovered] separate check for each culler
        std::abort(); // [CHOSEN, not recovered] shared abort target inferred
    if (m_noCollisionGridCuller && m_noCollisionGridCuller->getNumberOfObjects()) // [CHOSEN, not recovered] separate check for each culler
        std::abort(); // [CHOSEN, not recovered] shared abort target inferred
    if (m_noCollisionQuadTreeCuller && m_noCollisionQuadTreeCuller->getNumberOfObjects()) // [CHOSEN, not recovered] separate check for each culler
        std::abort(); // [CHOSEN, not recovered] shared abort target inferred
    if (m_latencyCompensationCuller && m_latencyCompensationCuller->getNumberOfObjects()) // [CHOSEN, not recovered] separate check for each culler
        std::abort(); // [CHOSEN, not recovered] shared abort target inferred

    m_deletingAllObjects = false; // [CHOSEN, not recovered] flag name inferred from lifetime
    m_newId = 0; // [CHOSEN, not recovered] ID counter inferred at 0xe4
    m_activeObject = 0; // [CHOSEN, not recovered] active pointer inferred at 0x20
    m_gridCullerOptimized = false; // [CHOSEN, not recovered] existing flag name retained
}
 
 
void ObjectManager::addObjectToNameHash(IObject* object)
/* RECON: different 33:56912 */ {
    const std::string& name = object->getName();                          
    const unsigned int bucket = m_nameHashes.bucketOf(name);
    if (!m_nameHashes.exists(name, bucket))
        m_nameHashes.insert(name, object, bucket);
}

void ObjectManager::removeObjectFromNameHash(IObject* object)
/* RECON: different 33:50927 */ {
    m_nameHashes.remove(object->getName());                               
}
 
 
void ObjectManager::addObjectToFrameUpdate(IObject* object)
{
    if (m_inFrameUpdate)
    {
        m_frameUpdateAddList.push_back(object);
        return;
    }
    m_frameUpdateObjects[object->getObjectId()] = object;
}

void ObjectManager::removeObjectFromFrameUpdate(IObject* object)
{
    if (m_inFrameUpdate)
    {
        m_frameUpdateRemoveList.push_back(object);
        return;
    }
    m_frameUpdateObjects.erase(object->getObjectId());
}
void ObjectManager::addObjectToGrid(IObject* object)
{
    if ((object->getFlags() & 0x01000000) == 0)
    {
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectManager.cpp", 1285, "")
            << "Tried to add a non root parent object to the grid: "
            << object->getTemplate()->getName();
    }
    refreshGridObject(object);
}
 
 
 
struct MatrixRow
{
    float x, y, z, w;

    void set(float x_, float y_, float z_, float w_)
    /* RECON: unverified */ {
        x = x_;
        y = y_;
        z = z_;
        w = w_;
    }
};

inline void copyMatrix(Mat4& destination, const Mat4& source)
/* RECON: unverified */ {
    MatrixRow* to = reinterpret_cast<MatrixRow*>(destination.m);
    const MatrixRow* from = reinterpret_cast<const MatrixRow*>(source.m);
    to[0].set(from[0].x, from[0].y, from[0].z, from[0].w);
    to[1].set(from[1].x, from[1].y, from[1].z, from[1].w);
    to[2].set(from[2].x, from[2].y, from[2].z, from[2].w);
    to[3].set(from[3].x, from[3].y, from[3].z, from[3].w);
}

void ObjectManager::getCameraInfo(Mat4* transform, float* farPlane, float* viewDistance)
/* RECON: different 33:48771 */ {
#if DEDICATED
    if (transform)
        copyMatrix(*transform, Mat4::getIdentity());
    if (farPlane)
        *farPlane = 1.0f;
    if (viewDistance)
        *viewDistance = 1.0f;
#else
    if (transform)
        *transform = *static_cast<dx9rend::IRenderer*>(::dice::hfe::g_renderer)
                          ->getRenderView()->getViewMatrixPtr();                  
    if (farPlane)
        *farPlane = static_cast<dx9rend::IRenderer*>(::dice::hfe::g_renderer)
                        ->getRenderView()->getFarPlane();                          
    if (viewDistance)
    {
        const float fov = static_cast<dx9rend::IRenderer*>(::dice::hfe::g_renderer)
                              ->getRenderView()->getFov();                         
        *viewDistance = static_cast<dx9rend::IRenderer*>(::dice::hfe::g_renderer)
                            ->getRenderView()->getFarPlane() / fov;               
    }
#endif
}

 
 
 
void ObjectManager::addObjectToUpdate(IObject* object)
{
    m_updateObjects[object->getObjectId()] = object;              
}

void ObjectManager::removeObjectFromUpdate(IObject* object)
/* RECON: different 33:57864 */ {
    if (*(bool*)((char*)this + 0x30))
    {
        (*(std::vector<IObject*>*)((char*)this + 0x34)).push_back(object);
        return;
    }
    (*(std::map<unsigned int, IObject*>*)((char*)this + 0x44)).erase(
        *(unsigned int*)((char*)object + 0x10));
}

static inline void resetToIdentity(Mat4& matrix)
/* RECON: unverified */ {
    float* row = matrix.m;
    for (int i = 3; i != -1; --i)
    {
        row[0] = 0.0f;
        row[1] = 0.0f;
        row[2] = 0.0f;
        row[3] = 0.0f;
        row += 4;
    }
    matrix.m[0] = matrix.m[5] = matrix.m[10] = matrix.m[15] = 1.0f;
}

static inline float clampToRange(float value, float low, float high)
/* RECON: unverified */ {
    return value < low ? low : (value > high ? high : value);
}

void ObjectManager::updateObjects(float deltaTime, UpdateFreqencyType type, unsigned int flags)
{
    typedef object_detail::LayoutAccess L;
    typedef std::map<unsigned int, IObject*> ObjectMap;
    typedef std::vector<IObject*> ObjectList;
    *(bool*)((char*)this + 0x30) = true;
    if (gameLogic && gameLogic->isServer())
    {
        ObjectMap::const_iterator it = ((ObjectMap*)((char*)this + 0x44))->begin();
        while (it != ((ObjectMap*)((char*)this + 0x44))->end())
        {
            ObjectMap::const_iterator next = it;
            ++next;
            IObject* object = it->second;
            if (!(L::flags(object) & 1u) && object->getUpdateFrequencyType() == type)
                object->handleUpdate(deltaTime, flags);
            it = next;
        }
    }
    else
    {
        const unsigned int tick = WorldPref::getTickCount();
        Mat4 camera;
        resetToIdentity(camera);
        float viewDistance;
        getCameraInfo(&camera, 0, &viewDistance);                
        viewDistance *= *g_cullHandleUpdateOnClientFactor;
        viewDistance = clampToRange(viewDistance, 200.0f, 2000.0f);
        viewDistance *= viewDistance;
        for (ObjectMap::const_iterator it = ((ObjectMap*)((char*)this + 0x44))->begin();
             it != ((ObjectMap*)((char*)this + 0x44))->end(); ++it)
        {
            IObject* object = it->second;
            if (L::flags(object) & 1u)
                continue;
            if (object->getUpdateFrequencyType() == type)
            {
                const unsigned int cid = object->getTemplate()->getClassID();
                const float* absolutePosition = &object->getAbsolutePosition().x;
                Vec3 difference;
                const Vec3 position(absolutePosition[0], absolutePosition[1],
                                    absolutePosition[2]);
                const Vec3 cameraPosition(camera.m[12], camera.m[13], camera.m[14]);
                difference.x = cameraPosition.x - position.x;
                difference.y = cameraPosition.y - position.y;
                difference.z = cameraPosition.z - position.z;
                if (viewDistance > difference.x * difference.x
                                   + difference.y * difference.y
                                   + difference.z * difference.z
                    || cid == CID_EngineTemplate
                    || cid == CID_GenericFireArmTemplate
                    || cid == CID_EffectBundleTemplate
                    || cid == CID_AirDraftEffectBundleTemplate
                    || cid == CID_WheelEffectBundleTemplate
                    || tick >= *(unsigned int*)((char*)this + 0x10c))
                {
                    object->handleUpdate(deltaTime, flags);
                }
            }
        }
        if (tick >= *(unsigned int*)((char*)this + 0x10c))
            *(unsigned int*)((char*)this + 0x10c) = tick + 15;
    }
    *(bool*)((char*)this + 0x30) = false;
    for (ObjectList::iterator it = ((ObjectList*)((char*)this + 0x34))->begin();
         it != ((ObjectList*)((char*)this + 0x34))->end(); ++it)
        removeObjectFromUpdate(*it);
    ((ObjectList*)((char*)this + 0x34))->resize(0);
    destroyObjects();                                            
    checkMessages(deltaTime);
}

 
 
 
void ObjectManager::addObjectToDestroyList(IObject* object)
/* RECON: different 33:28337 */ {
    if ((object_detail::LayoutAccess::flags(object) & 0x20u) == 0
        && object->getObjectCacheID() == 0
        && object->isObjectDestroyed())
    {
        object->setObjectInDestroyList(true);
        m_currentDestroyList->push_back(object);
    }
    else
    {
        char message[336];
        std::abort();
    }
}

 
 
 
 
 
 
 
void ObjectManager::destroyObjects()
/* RECON: different 33:62020 */ {
    std::vector<IObject*>* list = m_currentDestroyList;
    if (list->empty())
        return;
    m_destroyListIndex = (m_destroyListIndex + 1) % 2;
    m_currentDestroyList = &m_destroyLists[m_destroyListIndex];
    for (unsigned int i = 0; i < list->size(); ++i)
    {
        IObject* object = (*list)[i];
        if ((object_detail::LayoutAccess::flags(object) & 0x200u) != 0)
        {
            if (object->getObjectCacheID())
            {
                unsigned int networkableId = 0;
                if (object->getNetworkable())
                    networkableId = object->getNetworkable()->m_networkableId;    
                m_objectCache->pushObject(object, networkableId);    
            }
            else
            {
                object->destroyObject();                         
            }
            if (m_activeObject == object)
                m_activeObject = 0;
        }
    }
    list->resize(0);
    destroyObjects();                                            
}

 
 
 
void ObjectManager::postMessage(IObject* to, TemplateMessage message, float delay)
/* RECON: different 33:36181 */ {
    if (!to)
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectManager.cpp", 3137, "")
            << "trying to postMessage to NULL object";
    if (to->isObjectDestroyed())
        return;
    const double due = m_lastMessageCheckTime + delay;
    std::list<Message>::iterator pos = m_messages.begin();
    while (pos != m_messages.end() && !(pos->time > due))
        ++pos;
    Message entry;
    entry.time = due;
    entry.target = to->getWeakPtr();
    entry.message = message;
    m_messages.insert(pos, entry);
}

 
void ObjectManager::removeAllMessagesTo(IObject* to)
{
    if (m_messages.empty())
        return;

    for (std::list<Message>::iterator it = m_messages.begin(); it != m_messages.end(); )
    {
        IObject* const target = it->target.get();
        if (!target || target == to)
            m_messages.erase(it++);
        else
            ++it;
    }
}

 
void ObjectManager::checkMessages(float deltaTime)
{
    m_lastMessageCheckTime += deltaTime;
    if (m_messages.empty())
        return;

    std::list<Message>::iterator it = m_messages.begin();
    while (it != m_messages.end())
    {
        Message& entry = *it;
        IObject* target = entry.target.get();
        if (!target)
        {
            m_messages.erase(it);
        }
        else
        {
            if (entry.time > m_lastMessageCheckTime)
                return;
            const TemplateMessage message = entry.message;
            m_messages.erase(it);
            target->handleMessage(message, 0, false);
        }
        it = m_messages.begin();
    }
}

 
 
 
namespace {
bool g_checkObjectCacheDisabledVariable = true;    
bool g_objectCacheDisabled = false;                
}  

 
IObject* ObjectManager::createObject(const IObjectTemplate* objectTemplate, unsigned int id, const Mat4* transform)
/* RECON: different 33:43512 */ {
    if (!objectTemplate)
    {
#if defined(_MSC_VER)
        __debugbreak();  
#else
        std::abort();
#endif
    }
    bool useCache = ObjectTemplate::getIsPreCaching() == false;
    if (g_checkObjectCacheDisabledVariable)
    {
        g_checkObjectCacheDisabledVariable = false;
        const bool defaultTrue = true;
        if (!settings->boolGet(std::string("GSUseObjectCache"), defaultTrue))    
            g_objectCacheDisabled = true;
    }
    if (g_objectCacheDisabled)
        useCache = false;
    if (objectTemplate->getClassID() == CID_OverheadCameraTemplate
        || objectTemplate->getClassID() == CID_ZiplineTemplate
        || objectTemplate->getClassID() == CID_GrapplingHookRopeTemplate)
        useCache = false;

     
    IObject* object = 0;
    if (useCache)
        object = m_objectCache->popObject(objectTemplate, id, transform);
    if (!object)
    {
        object = objectTemplate->createObject();                                
        if (object)
        {
            if (transform)
                object->setAbsoluteTransformation(*transform);                  
            object->init();                                                     
            if (useCache)
                m_objectCache->markObjectAsCreatedInCache(object);
        }
    }
    return object;
}

 
 
 
namespace {
struct StatInfo {
    unsigned int total;
    unsigned int on;
    unsigned int root;
    unsigned int grid;
    unsigned int updating;
    unsigned int frameUpdating;
    unsigned int networked;
    unsigned int physics;
    unsigned int sleeping;
};
}

void ObjectManager::drawStats()
/* RECON: different 33:11972 */ {
    geom::IDebugTextWriter* const writer = static_cast<geom::IDebugTextWriter*>(
        classManager->getSingleton("DebugTextWriterFixed"));
    if (!writer)
        return;
    if (m_drawStats == 1)
    {
        const unsigned int registered = static_cast<unsigned int>(m_allRegisteredObjects.size());
        const unsigned int updating = static_cast<unsigned int>(m_updateObjects.size());
        const unsigned int frameUpdating = static_cast<unsigned int>(m_frameUpdateObjects.size());
        const unsigned int referenced = static_cast<unsigned int>(m_objectsToUpdateInGrid.size());
        const int noCollisionDynamic = m_noCollisionQuadTreeCuller->getNumberOfObjects();
        const int noCollision = m_noCollisionGridCuller->getNumberOfObjects();
        const int dynamic = m_gridCuller->getNumberOfObjects();
        const int quad = m_quadTreeCuller->getNumberOfObjects();
        writer->queueText(10, 20, formatString(
            "ObjManStats. %d Upd:%d FUpd:%d Ref:%d DynC:%d NoColC:%d NoColDynC:%d LatC:%d",
            registered, updating, frameUpdating, referenced, quad, dynamic, noCollision, noCollisionDynamic), 0);

        std::map<unsigned int, StatInfo> stats;
        unsigned int width = 0;
        for (__typeof__((m_allRegisteredObjects).begin()) ir3_7777=(m_allRegisteredObjects).begin(), er3_7777=(m_allRegisteredObjects).end(); ir3_7777!=er3_7777; ++ir3_7777) if (bool fr3_7777=false) {} else for (const __typeof__(*ir3_7777)& entry=*ir3_7777; !fr3_7777; fr3_7777=true)
        {
            IObject* const object = entry.second;
            if ((object->getFlags() & 1u) != 0)
                continue;
            const unsigned int classId = object->getTemplate()->getClassID();
            width = std::max(width, static_cast<unsigned int>(
                objectTemplateManager->getClassNameFromTemplateClassID(classId).size()));
            StatInfo& info = stats[classId];
            ++info.total;
            ++info.on;
            if (object->getFlags() & 0x800u) ++info.updating;
            if (object->getFlags() & 0x2000u) ++info.frameUpdating;
            IPhysicsNode* const physics = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(object));
            if (physics)
            {
                ++info.physics;
                if (physics->getIsSleeping()) ++info.sleeping;
            }
            if (object->getNetworkable()) ++info.networked;
            if (!object->getParent()) ++info.root;
            if (object->getGridCullerObject()) ++info.grid;
        }
        const int padding = -static_cast<int>(width + 2);
        writer->queueText(10, 35, formatString(
            "%*sTot  On   Root Grid Upd  FUpd Net  Phy  Sleep", padding, "Template name"), 0);
        int y = 45;
        for (__typeof__((stats).begin()) ir2_9036=(stats).begin(), er2_9036=(stats).end(); ir2_9036!=er2_9036; ++ir2_9036) if (bool fr2_9036=false) {} else for (const __typeof__(*ir2_9036)& entry=*ir2_9036; !fr2_9036; fr2_9036=true)
        {
            const StatInfo& info = entry.second;
            const std::string& name = objectTemplateManager->getClassNameFromTemplateClassID(entry.first);
            writer->queueText(10, y, formatString("%*s%-5u%-5u%-5u%-5u%-5u%-5u%-5u%-5u%-5u",
                padding, name.c_str(), info.total, info.on, info.root, info.grid, info.updating,
                info.frameUpdating, info.networked, info.physics, info.sleeping), 0);
            y += 10;
        }
    }
    if (m_drawStats == 2)
    {
        unsigned int cached = 0;
        int x = 10, y = 35, row = 0, lastColumnY = 0;
        for (__typeof__((m_objectCache->m_pools).begin()) ir1_9637=(m_objectCache->m_pools).begin(), er1_9637=(m_objectCache->m_pools).end(); ir1_9637!=er1_9637; ++ir1_9637) if (bool fr1_9637=false) {} else for (const __typeof__(*ir1_9637)& pool=*ir1_9637; !fr1_9637; fr1_9637=true)
        {
            std::string name = objectTemplateManager->getTemplate(pool.first)->getName();
            if (name.size() > 15)
                name = name.substr(0, 15);
            const unsigned int count = static_cast<unsigned int>(pool.second.size());
            writer->queueText(x, y, formatString("%-5u %s", count, name.c_str()), 0);
            cached += count;
            y += 10;
            if (row > 50)
            {
                lastColumnY = y;
                row = 0;
                x += 200;
                y = 35;
            }
            ++row;
        }
        unsigned int used = 0;
        for (__typeof__((m_allRegisteredObjects).begin()) ir0_336=(m_allRegisteredObjects).begin(), er0_336=(m_allRegisteredObjects).end(); ir0_336!=er0_336; ++ir0_336) if (bool fr0_336=false) {} else for (const __typeof__(*ir0_336)& entry=*ir0_336; !fr0_336; fr0_336=true)
        {
            IObject* const object = entry.second;
            const unsigned int id = object->getObjectCacheID();
            if (id)
            {
                IObject* const parent = object->getParent();
                if ((!parent || id != parent->getObjectCacheID()) && !(object->getFlags() & 0x20u))
                    ++used;
            }
        }
        writer->queueText(10, lastColumnY + 10,
            formatString("Incache: %-10u Used:%-10u", cached, used), 0);
    }
}
 
void ObjectManager::addObjectToCuller(IObject* object) // [CHOSEN, not recovered] parameter name retained from reconstruction
/* RECON: different 33:21788 */ {
    CullerObject* cullerObject = object->getGridCullerObject(); // [CHOSEN, not recovered] reuse handle as in updateObjectInCuller
    if (cullerObject) // [CHOSEN, not recovered] local for duplicate handle check
    {
#if defined(_MSC_VER)
        __debugbreak(); // [CHOSEN, not recovered] existing Windows behavior retained
#else
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "object already in culler: " << object; // [CHOSEN, not recovered] removed diagnostic, text guessed
        std::abort();
#endif
    }
    if (object->isObjectDestroyed()) // [CHOSEN, not recovered] early return form retained
        return;

    const unsigned int flags = object->getFlags(); // [CHOSEN, not recovered] named flags local retained
    ICuller* culler; // [CHOSEN, not recovered] assigned on all four paths
    CullerGeometry* geometry; // [CHOSEN, not recovered] one geometry local for both grids
    if ((flags & 0x100u) == 0) // [CHOSEN, not recovered] negative collision test form retained
    {
        if (m_gridCullerOptimized || (flags & 8u) != 0) // [CHOSEN, not recovered] quadtree case written first
        {
            culler = m_noCollisionQuadTreeCuller; // [CHOSEN, not recovered] existing name for offset 0x18
        }
        else
        {
            culler = m_noCollisionGridCuller; // [CHOSEN, not recovered] existing name for offset 0x14
            geometry = static_cast<CullerGeometry*>(object_detail::LayoutAccess::geometry(object)); // [CHOSEN, not recovered] access and type for offset 0x38
            if (geometry && geometry->getTemplate()->isLoaded()) // [CHOSEN, not recovered] call through inferred geometry interface
            {
                geom::IScaleable* scaleable = static_cast<geom::IScaleable*>(geometry->queryInterface(geom::IID_IScaleable)); // [CHOSEN, not recovered] interface query on inferred geometry view
                if (scaleable && isSameScale(scaleable->getScale(), Vec3(1.0f, 1.0f, 1.0f)) != true) // [CHOSEN, not recovered] inferred equality helper and temporary
                    object->updateFlags(0x40000u, 0);
            }
        }
    }
    else
    {
        if (m_gridCullerOptimized || (flags & 8u) != 0) // [CHOSEN, not recovered] quadtree case written first
        {
            culler = m_quadTreeCuller; // [CHOSEN, not recovered] existing name for offset 0x08
        }
        else
        {
            culler = m_gridCuller; // [CHOSEN, not recovered] existing name for offset 0x10
            geometry = static_cast<CullerGeometry*>(object_detail::LayoutAccess::geometry(object)); // [CHOSEN, not recovered] access and type for offset 0x38
            if (geometry && geometry->getTemplate()->isLoaded()) // [CHOSEN, not recovered] call through inferred geometry interface
            {
                geom::IScaleable* scaleable = static_cast<geom::IScaleable*>(geometry->queryInterface(geom::IID_IScaleable)); // [CHOSEN, not recovered] interface query on inferred geometry view
                if (scaleable && isSameScale(scaleable->getScale(), Vec3(1.0f, 1.0f, 1.0f)) != true) // [CHOSEN, not recovered] inferred equality helper and temporary
                    setBoundRadiusIsDirty(object);
            }
        }
    }

    const float visualRadius = object->getVisualBoundingRadius(); // [CHOSEN, not recovered] local mirrors updateObjectInCuller
    cullerObject = culler->createObject(object->getAbsoluteTransformation().getTranslation(), visualRadius, object); // [CHOSEN, not recovered] handle reuse and translation accessor inferred
    object->setGridCullerObject(cullerObject); // [CHOSEN, not recovered] separate setter as in updateObjectInCuller

    if (!LatencyCompensation::m_isEnabled) // [CHOSEN, not recovered] early return form retained
        return;

    IPhysicsNode* node = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(object)); // [CHOSEN, not recovered] access and type for offset 0x44
    if (culler == m_quadTreeCuller // [CHOSEN, not recovered] grouped latency eligibility test retained
        && (object->getNetworkable() // [CHOSEN, not recovered] short circuit expression retained
            || object->queryInterface(IID_IPlayerControlObject))) // [CHOSEN, not recovered] short circuit expression retained
    {
        float radius; // [CHOSEN, not recovered] single local mirrors updateObjectInCuller
        if (node) // [CHOSEN, not recovered] explicit speed branches chosen
        {
            const Vec3& velocity = node->getPositionalSpeed(); // [CHOSEN, not recovered] named velocity reference retained
            radius = std::sqrt(velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z); // [CHOSEN, not recovered] vector length expression inferred
        }
        else
            radius = 0.0f; // [CHOSEN, not recovered] explicit zero speed fallback
        radius *= LatencyCompensation::getMaxLatency(); // [CHOSEN, not recovered] compound assignment mirrors updateObjectInCuller
        radius = object->getPhysicBoundingRadius() + radius + 0.5f; // [CHOSEN, not recovered] radius bias follows updateObjectInCuller
        object->setLatencyCullerObject(m_latencyCompensationCuller->createObject( // [CHOSEN, not recovered] nested call and member name retained
            object->getAbsoluteTransformation().getTranslation(), radius, object)); // [CHOSEN, not recovered] translation accessor inferred from offset
    }
}

 
void ObjectManager::updateObjectInCuller(IObject* object)
/* RECON: different 33:45770 */ {
    if (object->isObjectDestroyed())
        return;

    CullerObject* cullerObject = object->getGridCullerObject();
    if (!cullerObject)
    {
#if defined(_MSC_VER)
        __debugbreak();  
#else
        char message[320];
        std::abort();
#endif
    }

    const float visualRadius = object->getVisualBoundingRadius();
    cullerObject = cullerObject->updateObject(objectTranslation(object), visualRadius);
    object->setGridCullerObject(cullerObject);

    CullerObject* latencyObject = object->getLatencyCullerObject();
    if (latencyObject)
    {
        float radius = objectSpeed(object);
        radius *= LatencyCompensation::getMaxLatency();
        radius = object->getPhysicBoundingRadius() + radius + 0.5f;
        latencyObject = latencyObject->updateObject(objectTranslation(object), radius);
        object->setLatencyCullerObject(latencyObject);
    }
}

void ObjectManager::removeObjectFromCuller(IObject* object)
{
    objectPendingGridUpdate(object) = 0;

    CullerObject* cullerObject = object->getLatencyCullerObject();
    if (cullerObject)
    {
        cullerObject->destroyObject();
        object->setLatencyCullerObject(0);
    }

    cullerObject = object->getGridCullerObject();
    if (cullerObject)
    {
        cullerObject->destroyObject();
        object->setGridCullerObject(0);
    }
}

 
 
 
ObjectManager::~ObjectManager()
/* RECON: different 33:43590 */ {
    if (!m_allRegisteredObjects.empty())
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "objects still registered: " << m_allRegisteredObjects.size(); // [CHOSEN, not recovered] removed diagnostic, text guessed
        std::abort();
    }
    if (m_quadTreeCuller->getNumberOfObjects())
        std::abort();
    if (m_noCollisionGridCuller->getNumberOfObjects())
        std::abort();
    if (m_noCollisionQuadTreeCuller->getNumberOfObjects())
        std::abort();
    if (m_latencyCompensationCuller->getNumberOfObjects())
        std::abort();

    if (m_objectCache)
    {
        ObjectCache* objectCache = m_objectCache; // [CHOSEN, not recovered] local stands for an inline cache destructor
        objectCache->deleteAll();
        delete objectCache;
    }

    if (m_gridCuller && m_gridCuller->release() != 0)
        std::abort();
    if (m_quadTreeCuller && m_quadTreeCuller->release() != 0)
        std::abort();
    if (m_noCollisionGridCuller && m_noCollisionGridCuller->release() != 0)
        std::abort();
    if (m_noCollisionQuadTreeCuller && m_noCollisionQuadTreeCuller->release() != 0)
        std::abort();
    if (m_latencyCompensationCuller && m_latencyCompensationCuller->release() != 0)
        std::abort();
}

void ObjectManager::getObjectsFromGridWithLatency(const Vec3& from, const Vec3& direction, // [CHOSEN, not recovered] place in file chosen by register state, vector parameter names retained
                                                  std::vector<IObject*>& out, // [CHOSEN, not recovered] output parameter name retained
                                                  ObjectPredicator* predicator) // [CHOSEN, not recovered] predicator parameter name retained
{
    if (!LatencyCompensation::m_isEnabled) // [CHOSEN, not recovered] negative test form retained
    {
#if defined(_WIN32) // [CHOSEN, not recovered] existing platform split retained
        __debugbreak(); // [CHOSEN, not recovered] existing Windows behavior retained
#else // [CHOSEN, not recovered] existing non-Windows branch retained
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "latency compensation enabled: " << LatencyCompensation::m_isEnabled; // [CHOSEN, not recovered] removed diagnostic, text guessed
        std::abort(); // [CHOSEN, not recovered] existing namespace qualification retained
#endif // [CHOSEN, not recovered] existing platform split retained
    }

    m_lineCandidates.resize(0); // [CHOSEN, not recovered] resize inferred from vector calls
    m_gridCuller->getObjects(from, direction, m_lineCandidates); // [CHOSEN, not recovered] existing names for offsets 0x10 and 0x5c
    m_latencyCompensationCuller->getObjects(from, direction, m_lineCandidates); // [CHOSEN, not recovered] existing names for offsets 0x1c and 0x5c
    out.resize(0); // [CHOSEN, not recovered] resize inferred from vector calls
    for (std::vector<std::pair<float, IObject*> >::const_iterator it = m_lineCandidates.begin(); // [CHOSEN, not recovered] iterator type and name retained
         it != m_lineCandidates.end(); ++it) // [CHOSEN, not recovered] prefix increment form retained
    {
        IObject* const object = it->second; // [CHOSEN, not recovered] local name and constness retained
        if (predicator && !predicator->predicate(object)) // [CHOSEN, not recovered] rejection test follows adjacent overload
            continue; // [CHOSEN, not recovered] early continue follows adjacent overload
        out.push_back(object); // [CHOSEN, not recovered] append inferred from insertion path
    }
    m_lineCandidates.resize(0); // [CHOSEN, not recovered] final resize matches initial cleanup
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:3031 */ { int a[40]; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:15483 std::_Rb_tree::_M_insert */
/* RECON: missing 33:16613 std::__adjust_heap */
/* RECON: missing 33:17250 std::_Rb_tree::_Rb_tree */
/* RECON: missing 33:17860 std::__insertion_sort */
/* RECON: missing 33:18350 std::_Rb_tree::find */
/* RECON: missing 33:21328 std::__unguarded_linear_insert */
/* RECON: missing 33:21340 std::vector::reserve */
/* RECON: missing 33:29696 std::_Rb_tree::find */
/* RECON: missing 33:31049 std::_Rb_tree::insert_unique */
/* RECON: missing 33:36864 std::__introsort_loop */
/* RECON: missing 33:40241 std::_Rb_tree::_M_erase */
/* RECON: missing 33:40402 std::__final_insertion_sort */
/* RECON: missing 33:45087 std::_Rb_tree::_M_insert */
/* RECON: missing 33:45486 std::_Rb_tree::insert_unique */
/* RECON: missing 33:54557 std::__unguarded_partition */
/* RECON: missing 33:62789 std::vector::reserve */
/* RECON: missing 33:64998 std::partial_sort */
/* RECON: missing 33:67227 std::sort_heap */
/* RECON: missing 33:68262 std::__push_heap */
