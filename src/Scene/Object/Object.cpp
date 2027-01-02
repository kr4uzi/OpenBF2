/* RECON: partial 33:3002 */ #line 1 "Scene/Object/Object.cpp"
#include <iostream>
#line 1
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../../Platform/NumericPolicyCheck.h"
#endif

 

#include "../../Game/Objects/Object.h"
#include "../../Game/Objects/GeometryPartAccess.h"    
#include "../../Game/Objects/ObjectLayoutAccess.h"
#include "../../Game/Objects/ActiveObjectArithmetic.h"
#include "../../Game/Objects/IObjectTemplate.h"
#include "../../Game/IGameLogic.h"
#include "../../Geom/IGeometryTemplate.h"
#include "../../AI/AIInterface/AIInstance.h"
#include "../../Core/SettingsRepostitory.h"
#include "../../Core/StringUtil.h"
#include "ObjectManager.h"
#include "GroundContactArithmetic.h"
#include "../../Core/EventManager.h"
#include "../../Core/Debug.h"
#include "../../Core/Ids.h"
#include "../../Physics/PhysicsNodeManager.h"
#include "../../Physics/ResponsePhysicsManager.h"
#include "../../Physics/ICollisionMesh.h"           
#include "../../Physics/IPhysicsNode.h"
#include "../../Physics/MomentArithmetic.h"
#include "../../Physics/IResponsePhysics.h"         
#include "../../Physics/HeightmapCluster.h"         
#include "ObjectPredicator.h"                     
#include "../../IO/Stream/IStream.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdlib>
#include <sstream>
#include <vector>
#if !defined(_MSC_VER) || defined(BF2_NATIVE_X87)
#include "../../Platform/X87Compat.h"
#endif

#if defined(_MSC_VER) && defined(_M_IX86)
#  define BF2_OBJECT_VCALL __thiscall
#else
#  define BF2_OBJECT_VCALL
#endif

namespace dice {
namespace hfe {
namespace world {

extern PhysicsNodeManager* physicsNodeManager;
extern ResponsePhysicsManager* responsePhysicsManager;
extern IBase* heightmapCluster;                  

 
 
 
IObject* getNextChild(IResponsePhysics* response);

 



namespace {

#if defined(_MSC_VER)
template <typename Fn>
Fn objectRawSlot(void* object, unsigned int byteOffset)
/* RECON: unverified */ {
    return ((Fn)((*reinterpret_cast<void***>(object))[byteOffset / 4]));
}
#endif

void setResponseCacheToDirty(IObject* object)
/* RECON: different 33:60261 */ {
    if (object_detail::LayoutAccess::responsePhysics(object))
    {
        IObject* root = getRootParent(object);
        IResponsePhysics* response = static_cast<IResponsePhysics*>(
            object_detail::LayoutAccess::responsePhysics(root));
        if (response)
            response->setDirtyNextToCheck();
    }
}

void setTransformationIsDirty(IObject* object)
{
    if (!object)
        return;

    object_detail::LayoutAccess::flags(object) |= 0x40200000u;
    if ((object_detail::LayoutAccess::flags(object) & 0x00080000u) == 0)
    {
        object_detail::LayoutAccess::flags(object) |= 0x10080000u;
        for (IObject* child = object->getChild(); child;
             child = object_detail::LayoutAccess::sibling(child))
            setTransformationIsDirty(child);
    }
}

 
void transformationWasUpdated(IObject* object)
{
    setTransformationIsDirty(object);
    if (!object_detail::LayoutAccess::parent(object))
        objectManager->refreshGridObject(object);
}

float translationDistanceSquared(const Mat4& lhs, const Mat4& rhs)
/* RECON: unverified */ {
    const float x = lhs.m[12] - rhs.m[12];
    const float y = lhs.m[13] - rhs.m[13];
    const float z = lhs.m[14] - rhs.m[14];
    return x * x + y * y + z * z;
}

float vectorLength(const Vec3& value)
/* RECON: unverified */ {
    return std::sqrt(value.x * value.x + value.y * value.y + value.z * value.z);
}

void objectLifecycleInvariantFailure()
/* RECON: unverified */ {
#if defined(_MSC_VER)
    __debugbreak();
#else
    std::abort();
#endif
}

void resetCachedPhysicsNode(void* physicsNode)
/* RECON: unverified */ {
    IPhysicsNode* node = static_cast<IPhysicsNode*>(physicsNode);
    node->reset(true);
    node->setEnabled(true);
}

Vec3 transformBoundingPoint(const Mat4& transform, const Vec3& point)
/* RECON: unverified */ {
    Vec3 result;
    result.x = transform.m[0] * point.x + transform.m[4] * point.y +
               transform.m[8] * point.z + transform.m[12];
    result.y = transform.m[1] * point.x + transform.m[5] * point.y +
               transform.m[9] * point.z + transform.m[13];
    result.z = transform.m[2] * point.x + transform.m[6] * point.y +
               transform.m[10] * point.z + transform.m[14];
    return result;
}

void setBoundingEndpoints(LocalBoundingBox*& box, const Vec3& minimum, const Vec3& maximum)
/* RECON: unverified */ {
    if (!box)
        box = new LocalBoundingBox;
    box->m_min = minimum;
    box->m_derivedDataDirty = true;
    box->m_max = maximum;
    box->m_derivedDataDirty = true;
}

void mergeBoundingEndpoints(LocalBoundingBox*& box, const Vec3& minimum, const Vec3& maximum,
                            bool alreadyHasBounds)
/* RECON: unverified */ {
    if (!alreadyHasBounds)
    {
        setBoundingEndpoints(box, minimum, maximum);
        return;
    }

    Vec3 mergedMinimum = box->m_min;
    Vec3 mergedMaximum = box->m_max;
    mergedMinimum.x = std::min(mergedMinimum.x, minimum.x);
    mergedMinimum.y = std::min(mergedMinimum.y, minimum.y);
    mergedMinimum.z = std::min(mergedMinimum.z, minimum.z);
    mergedMaximum.x = std::max(mergedMaximum.x, maximum.x);
    mergedMaximum.y = std::max(mergedMaximum.y, maximum.y);
    mergedMaximum.z = std::max(mergedMaximum.z, maximum.z);
    setBoundingEndpoints(box, mergedMinimum, mergedMaximum);
}

 
void findAllChildren(IObject* object, std::vector<IObject*>& children)
{
    if (!object)
        return;
    children.push_back(object);
    findAllChildren(object->getChild(), children);
    findAllChildren(object_detail::LayoutAccess::sibling(object), children);
}

 
void setDisableFlagHasChanged(IObject* object, bool disabled)
{
    if ((object_detail::LayoutAccess::flags(object) & 0x01000000u) != 0)
        objectManager->refreshGridObject(object);
    setBoundRadiusIsDirty(object);
    setResponseCacheToDirty(object);

    IPhysicsNode* physicsNode = reinterpret_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(object));
    if (disabled)
    {
        if (physicsNode)
            physicsNodeManager->removePhysicsNode(physicsNode);
        responsePhysicsManager->removeObject(object);
    }
    else
    {
        if (physicsNode)
            physicsNodeManager->addPhysicsNode(physicsNode);
        responsePhysicsManager->addObject(object);
    }
}

void uf_childrenHelper(IObject* object, unsigned int set, unsigned int clear)
{
    for (IObject* child = object->getChild(); child;
         child = object_detail::LayoutAccess::sibling(child))
        child->updateFlags(set, clear);
}

void uf_recurseHelper(IObject* object, unsigned int set, unsigned int clear)
{
    for (IObject* child = object->getChild(); child;
         child = object_detail::LayoutAccess::sibling(child))
    {
        child->updateFlags(set, clear);
        uf_recurseHelper(child, set, clear);
    }
}

inline void setRow(float* row, float x, float y, float z, float w) // [CHOSEN, not recovered] existing invented helper moved before first use
/* RECON: unverified */ { // [CHOSEN, not recovered] moved with existing helper
    row[0] = x; // [CHOSEN, not recovered] body of an invented helper
    row[1] = y; // [CHOSEN, not recovered] body of an invented helper
    row[2] = z; // [CHOSEN, not recovered] body of an invented helper
    row[3] = w; // [CHOSEN, not recovered] body of an invented helper
} // [CHOSEN, not recovered] moved with existing helper

}  

ObjectManager* Object::mObjectManager = 0;

static inline Mat4 identityTransformation() // [CHOSEN, not recovered] models missing Mat4 copy constructor
/* RECON: unverified */ { // [CHOSEN, not recovered] local matrix helper body
    Mat4 result; // [CHOSEN, not recovered] local result for direct construction
    float* const rows = result.m; // [CHOSEN, not recovered] bind destination before obtaining identity
    const Mat4& source = Mat4::getIdentity(); // [CHOSEN, not recovered] call placed in matrix helper
    float* row = rows; // [CHOSEN, not recovered] cursor follows adjacent matrix code
    int i = 4; // [CHOSEN, not recovered] countdown form for four rows
    while (i--) // [CHOSEN, not recovered] follows getInvAbsoluteTransformation loop form
    { // [CHOSEN, not recovered] local matrix helper loop
        setRow(row, 0.0f, 0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] helper mimics default row construction
        row += 4; // [CHOSEN, not recovered] advance pointer between rows
    } // [CHOSEN, not recovered] local matrix helper loop
    setRow(rows, source.m[0], source.m[1], source.m[2], source.m[3]); // [CHOSEN, not recovered] helper copies first matrix row
    setRow(rows + 4, source.m[4], source.m[5], source.m[6], source.m[7]); // [CHOSEN, not recovered] helper copies second matrix row
    setRow(rows + 8, source.m[8], source.m[9], source.m[10], source.m[11]); // [CHOSEN, not recovered] helper copies third matrix row
    setRow(rows + 12, source.m[12], source.m[13], source.m[14], source.m[15]); // [CHOSEN, not recovered] helper copies fourth matrix row
    return result; // [CHOSEN, not recovered] return by value for construction
} // [CHOSEN, not recovered] local matrix helper body

Object::Object(const IObjectTemplate* objectTemplate) // [CHOSEN, not recovered] parameter name retained, placement tests scratch registers
    : m_refCount(1),
      m_absoluteTransformation(identityTransformation()), // [CHOSEN, not recovered] local helper models rowwise matrix construction
      m_invertedAbsoluteTransformation(0),
      m_relativeTransformation(const_cast<Mat4*>(&Mat4::getIdentity())), // [CHOSEN, not recovered] cast for existing mutable pointer
      m_absolutePositionSecondary(Vec3::getIdentity()),
      m_rotationSecondary(Vec3::getIdentity()),
      m_visualBoundingRadius(0.0f),
      m_physicBoundingRadius(0.0f),
      m_updateFrequency(0), // [CHOSEN, not recovered] zero store suggests member initializer
      m_updateFrequencyType(UpdateFreqencyType_UNRECOVERED), // [CHOSEN, not recovered] enum spelling unknown for zero
      m_cacheFlags(0), // [CHOSEN, not recovered] zero store suggests member initializer
      m_fullBoundingBox(0), // [CHOSEN, not recovered] zero store suggests member initializer
      m_mineBoundingBox(0), // [CHOSEN, not recovered] zero store suggests member initializer
      m_inputId(-1), // [CHOSEN, not recovered] byte store suggests member initializer
      m_childId(-1), // [CHOSEN, not recovered] byte store suggests member initializer
      m_layerId(-1), // [CHOSEN, not recovered] byte store suggests member initializer
      m_layer(0), // [CHOSEN, not recovered] byte store suggests member initializer
      m_group(0), // [CHOSEN, not recovered] byte store suggests member initializer
      m_isObjectDestroyed(false), // [CHOSEN, not recovered] byte store suggests member initializer
      m_isOvergrowth(false), // [CHOSEN, not recovered] byte store suggests member initializer
      m_notInAI(false), // [CHOSEN, not recovered] byte store suggests member initializer
      m_disableChildren(false), // [CHOSEN, not recovered] byte store suggests member initializer
      m_objectInDestroyList(false) // [CHOSEN, not recovered] byte store suggests member initializer
/* RECON: different 33:16400 */ {
    m_createdOnLoad = false;
    m_aiObject = 0;
    m_geometry = 0;
    m_armorComponent = 0;
    m_postProcessComponent = 0;
    m_vehicleHudComponent = 0;
    m_helpHudComponent = 0;
    m_weaponHudComponent = 0;
    m_abilityHudComponent = 0;
    m_abilityGLComponent = 0;
    m_radioGLComponent = 0;
    m_warningHudComponent = 0;
    m_collisionMesh = 0;
    m_physicsNode = 0;
    m_responsePhysics = 0;
    m_networkable = 0;
    m_parent = 0;
    m_sibling = 0;
    m_child = 0;
    m_cachedRootParent = 0;
    m_windAffector = 0;
    m_strategicObjectComponent = 0;
    m_interpolationTransformation = 0;
    m_template = objectTemplate; // [CHOSEN, not recovered] order inferred from scheduled template load
    m_flags = 0x01008200u; // [CHOSEN, not recovered] literal spelling of observed flags

    setTransformationIsDirty(this);
    setBoundRadiusIsDirty(this);

    if (!mObjectManager) // [CHOSEN, not recovered] spelling of manager null test
    {
        mObjectManager = static_cast<ObjectManager*>(objectManager->queryInterface(IID_IObjectManager)); // [CHOSEN, not recovered] cast form for queried manager
        BF_ASSERT(mObjectManager); // [CHOSEN, not recovered] removed diagnostic, text guessed
    }
    m_objectId = mObjectManager->getNewID();
    mObjectManager->registerObject(this);
    const_cast<IObjectTemplate*>(m_template)->objectCreated(this); // [CHOSEN, not recovered] cast form for mutable template call
}

IObject* getRootParent(const IObject* object)
{
    if (!object)
        return 0;

    IObject* current = const_cast<IObject*>(object);
    IObject*& cached = object_detail::LayoutAccess::cachedRootParent(current);
    if ((object_detail::LayoutAccess::flags(current) & 0x01000000u) != 0)
    {
        cached = current;
        return current;
    }
    if (!cached)
        cached = getRootParent(object_detail::LayoutAccess::parent(current));
    return cached;
}

 
 
void getChilds(IObject* object, std::vector<IObject*>& out, ObjectPredicator* include,
               ObjectPredicator* stop)
{
    if (!object)
        return;
    if (stop && stop->predicate(object))                                        
        return;
    if (!include || include->predicate(object))
        out.push_back(object);
    for (IObject* child = object->getChild(); child;                            
         child = object_detail::LayoutAccess::sibling(child))                   
        getChilds(child, out, include, stop);
}

 
 
IObject* findFirstMatchingChild(IObject* object, unsigned int classId)
{
    if (!object)
        return 0;
    for (IObject* child = object->getChild(); child;                            
         child = object_detail::LayoutAccess::sibling(child))                   
    {
        if (child->getClassID() == classId)                                     
            return child;
        if (IObject* found = findFirstMatchingChild(child, classId))
            return found;
    }
    return 0;
}

 
 
 
 
bool checkIfObjectIntersects(ICollisionMesh* mesh, const Mat4& transform, IObject* object)
/* RECON: different 33:24006 */ {
    if (!object_detail::LayoutAccess::responsePhysics(object))           
        return false;
    if (!mesh)
        objectLifecycleInvariantFailure();
    if (!mesh->hasLod(1))                                                 
        return false;
    if (!object->hasCollisionLod(2))                                      
        return false;
    ICollisionMesh* objectMesh = static_cast<ICollisionMesh*>(object_detail::LayoutAccess::collisionMesh(object));    
    getRootParent(object);                                                
    const Mat4& objectToWorld = object->getAbsoluteTransformation();      
    const Mat4& worldToObject = object->getInvAbsoluteTransformation();   
    const int vertexCount = static_cast<int>(mesh->getVertexCount(1));     
    if (vertexCount == 0)
        return false;
    const Vec3& rayStart = *reinterpret_cast<const Vec3*>(&transform.m[12]);
    Vec3 hitNormal = Vec3::getZero();
    Vec3 hitPosition = Vec3::getZero();
    float planeDist, along;
    int material = 1;
     
     
     
     
     
     
    unsigned int faceInfoStorage = 0;
    for (int i = 0; i < vertexCount; ++i)
    {
        const float* v = static_cast<const float*>(mesh->getVertexVector(1)) + 3 * i;    
        Vec3 rayDelta;
#if DEDICATED && !defined(_MSC_VER)
        rayDelta.x=active_object_arithmetic::vertexComponent(transform.m[0],transform.m[4],transform.m[8],v);
        rayDelta.y=active_object_arithmetic::vertexComponent(transform.m[1],transform.m[5],transform.m[9],v);
        rayDelta.z=active_object_arithmetic::vertexComponent(transform.m[2],transform.m[6],transform.m[10],v);
#else
        rayDelta.x = transform.m[4] * v[1] + transform.m[0] * v[0] + transform.m[8] * v[2];
        rayDelta.y = transform.m[5] * v[1] + transform.m[1] * v[0] + transform.m[9] * v[2];
        rayDelta.z = transform.m[6] * v[1] + transform.m[2] * v[0] + transform.m[10] * v[2];
#endif
        if (objectMesh->getDistance(2, false, objectToWorld, worldToObject, rayStart, rayDelta,
                                    hitNormal, hitPosition, planeDist, along, &material,
                                    reinterpret_cast<CollisionFaceInfo*>(&faceInfoStorage), true, false))
            return true;
    }
    return false;
}

 
 
float g_soldierRadius = 0.5f;

 
 
 
 
 
bool _checkIfObjectIntersectsSoldier(IObject* object, IObject* soldier, bool extendToObjectHeight);

bool checkIfObjectIntersectsSoldier(IObject* object, IObject* soldier, bool extendToObjectHeight)
{
    while (object)
    {
        IResponsePhysics* const response = static_cast<IResponsePhysics*>(
            object_detail::LayoutAccess::responsePhysics(object));               
        if (!response)
            return false;
        if (_checkIfObjectIntersectsSoldier(object, soldier, extendToObjectHeight))
            return true;
        object = getNextChild(response);
    }
    return false;
}

namespace {

inline float smallerValue(const float& a, const float& b) /* RECON: unverified */ { return a < b ? a : b; } // [CHOSEN, not recovered] helper name and signature guessed
inline float largerValue(const float& a, const float& b) /* RECON: unverified */ { return a < b ? b : a; } // [CHOSEN, not recovered] helper name and signature guessed

inline Vec3 offsetPosition(const Vec3& position, const Vec3& offset) // [CHOSEN, not recovered] helper name guessed, sum of two vectors
/* RECON: unverified */ {
    const float* a = &position.x; // [CHOSEN, not recovered] element reads keep listing's load order
    const float* b = &offset.x; // [CHOSEN, not recovered] element reads keep listing's load order
    return Vec3(a[0] + b[0], a[1] + b[1], a[2] + b[2]); // [CHOSEN, not recovered] body of an invented helper
}

struct RowMatrix // [CHOSEN, not recovered] stands in for a Mat4 copy constructor
{
    Vec4 rows[4]; // [CHOSEN, not recovered] zeroing loop shows four default-built rows

    explicit RowMatrix(const Mat4& source) // [CHOSEN, not recovered] Mat4 in the header has none
    /* RECON: unverified */ {
        setRow(&rows[0].x, source.m[0], source.m[1], source.m[2], source.m[3]); // [CHOSEN, not recovered] calls an invented helper
        setRow(&rows[1].x, source.m[4], source.m[5], source.m[6], source.m[7]); // [CHOSEN, not recovered] calls an invented helper
        setRow(&rows[2].x, source.m[8], source.m[9], source.m[10], source.m[11]); // [CHOSEN, not recovered] calls an invented helper
        setRow(&rows[3].x, source.m[12], source.m[13], source.m[14], source.m[15]); // [CHOSEN, not recovered] calls an invented helper
    }

    const Mat4& matrix() const /* RECON: unverified */ { return *reinterpret_cast<const Mat4*>(this); } // [CHOSEN, not recovered] bridge to the shared Mat4 type
};

}

bool _checkIfObjectIntersectsSoldier(IObject* object, IObject* soldier, bool extendToObjectHeight)
/* RECON: different 33:42146 */ {
    const Mat4& objectToWorld = object->getAbsoluteTransformation();
    const RowMatrix worldToObject(object->getInvAbsoluteTransformation()); // [CHOSEN, not recovered] invented type for the Mat4 copy
    const Mat4& soldierToWorld = soldier->getAbsoluteTransformation();

    std::vector<Vec3> hitNormals;
    std::vector<Vec3> hitPositions;
    std::vector<float> hitPlaneDists;
    std::vector<float> hitAlongs;

    if (!object->hasCollisionLod(2))                                             
        return false;

    ICollisionMesh* const objectMesh = static_cast<ICollisionMesh*>(
        object_detail::LayoutAccess::collisionMesh(object));                     

    float height = 1.0f; // [CHOSEN, not recovered] name guessed, value and negation from listing
    float top = height; // [CHOSEN, not recovered] separate start value guessed from registers
    const float bottom = extendToObjectHeight
                       ? smallerValue(objectToWorld.m[13] - soldierToWorld.m[13], -height) // [CHOSEN, not recovered] calls an invented helper
                       : height;
    if (extendToObjectHeight) // [CHOSEN, not recovered] if/else or conditional expression not decided
        top = largerValue(objectToWorld.m[13] - soldierToWorld.m[13], top); // [CHOSEN, not recovered] calls an invented helper
    else
        top = -height; // [CHOSEN, not recovered] variable split guessed

    if (objectMesh->getDistanceToSphere(2, true, objectToWorld, worldToObject.matrix(), // [CHOSEN, not recovered] bridge call of invented type
                                        offsetPosition(soldierToWorld.getTranslation(), Vec3(0.0f, bottom, 0.0f)), // [CHOSEN, not recovered] calls an invented helper
                                        Vec3(0.0f, top - bottom, 0.0f),
                                        g_soldierRadius, hitNormals, hitPositions,
                                        hitPlaneDists, hitAlongs, 0))
        return true;
    return false;
}

 
 
 
 
class LineTestPredicator : public ObjectFlagPredicator
{
public:
    LineTestPredicator(unsigned int flags, IObject* root, bool ignoreSoldiers)
        : ObjectFlagPredicator(flags), m_root(root), m_ignoreSoldiers(ignoreSoldiers) /* RECON: unverified */ {}

    virtual bool predicate(IObject* object);

    IObject* m_root;                                 
    bool     m_ignoreSoldiers;                       
};

unsigned int Object::getClassID() const { return CID_Object; }

void Object::addRef() { ++m_refCount; }

 
 
int Object::getRef() { return m_refCount; }

 
int Object::release()
{
    int refs = m_refCount; --refs; m_refCount = refs;
    if (refs == 0)
        delete this;
    return refs;
}

void* Object::queryInterface(unsigned int iid) const
/* RECON: different 33:56356 */ {
    Object* self = const_cast<Object*>(this);
    void* result = self;
    if (iid == IID_IBase)
        return result;
    if (iid == IID_IObject)
        return result;
    if (iid != io::IID_IConsoleSaveable)
        result = 0;
    else
        result = static_cast<io::IConsoleSaveable*>(self);
    return result;
}

 
Object::~Object()
/* RECON: different 33:22752 33:46805 33:60985 */ {
    if ((m_flags & 0x20u) != 0 || m_objectCacheId != 0 || !m_isObjectDestroyed)
        objectLifecycleInvariantFailure();
    updateFlags(0, 0x17C18u);
    mObjectManager->unregisterObject(this);
    const_cast<IObjectTemplate*>(m_template)->objectDestroyed(this);
    delete m_mineBoundingBox;
    delete m_fullBoundingBox;
    ::operator delete(m_invertedAbsoluteTransformation);
}
void Object::init()
{
    m_isObjectDestroyed = false;
    if (!m_template)
        return;

    if ((m_template->getFlags() & 4u) == 0)
        updateFlags(2u, 0);
    if ((m_template->getFlags() & 2u) == 0)
        updateFlags(0x400u, 0);
    const_cast<IObjectTemplate*>(m_template)->updateFlags(0x20u, 0);
    initNetworkableComp();

    if (gameLogic && gameLogic->isServer())
    {
        IPhysicsNode* physicsNode = static_cast<IPhysicsNode*>(m_physicsNode);
        if (getNetworkable() && physicsNode && physicsNode->getIsMobile() && !m_parent)
            physicsNode->initLatencyCompensation();
    }

    bool hasComponentUpdate = false;
    for (ComponentMap::iterator it = m_components.begin(); it != m_components.end(); ++it)
    {
        IObjectComponent* component = it->second.get();
        component->init(this);
        if (component->hasUpdate())
            hasComponentUpdate = true;
    }
    if (hasComponentUpdate)
        updateFlags(0x400800u, 0);
}
void Object::setObjectCacheID(unsigned int id)
/* RECON: different 33:30552 */ {
    m_objectCacheId = id;
    if (!id)
    {
        m_cacheFlags = 0;
        return;
    }
    if (m_cacheFlags != 0) objectLifecycleInvariantFailure();
    m_cacheFlags = (m_flags & 0x8FC3FFDFu) | 0x40000000u;
}

namespace { // [CHOSEN, not recovered] keep moved helper file local

void resetCachedResponsePhysics(void* responsePhysics) // [CHOSEN, not recovered] moved before first caller for register order
/* RECON: unverified */ {
    IResponsePhysics* response = static_cast<IResponsePhysics*>(responsePhysics);
    response->reset();
    response->setEnabled(true);
}

} // [CHOSEN, not recovered] keep moved helper file local

void Object::disableCachedObject()
/* RECON: different 33:51889 */ {
    if ((m_flags & 0x20u) != 0 || getObjectCacheID() == 0)
        objectLifecycleInvariantFailure();

    updateFlags(0x20u, 0);

    IObject* child = getChild();
    while (child)
    {
        if (getObjectCacheID() == child->getObjectCacheID())
        {
            child->disableCachedObject();
            child = object_detail::LayoutAccess::sibling(child);
        }
        else
        {
            IObject* next = object_detail::LayoutAccess::sibling(child);
            objectManager->destroyObject(child);
            child = next;
        }
    }

    while (!m_components.empty())
    {
        ComponentMap::iterator it = m_components.begin();
        IObjectComponent* component = it->second.get();
        if (component)
        {
            component->destroy();
            setComponent(it->first, 0);
        }
        else
            m_components.erase(it);
    }

    SetActiveLod(ObjectLodType_UNRECOVERED);
    m_interpolationTransformation = 0;
    if (!m_parent)
        setAbsoluteTransformation(Mat4::getIdentity());
    if (m_physicsNode)
        resetCachedPhysicsNode(m_physicsNode);
    if (m_responsePhysics)
        resetCachedResponsePhysics(m_responsePhysics);
    if (m_collisionMesh)
        static_cast<ICollisionMesh*>(m_collisionMesh)->reset();
    updateFlags(0x40000001u, 0);
    updateGeometry();
}

void Object::enableCachedObject()
/* RECON: different 33:47489 */ {
    if ((m_flags & 0x20u) == 0 || getObjectCacheID() == 0)
        objectLifecycleInvariantFailure();

    const unsigned int clear = 0x20u | ((m_cacheFlags & 1u) ? 0u : 1u);
    updateFlags(m_cacheFlags, clear);
    const_cast<IObjectTemplate*>(m_template)->objectCreated(this);

    for (ComponentMap::iterator it = m_components.begin(); it != m_components.end(); ++it)
    {
        IObjectComponent* component = it->second.get();
        if (component)
            component->init(this);
    }

    if ((m_flags & 1u) != (m_cacheFlags & 1u))
        objectLifecycleInvariantFailure();

    bool skipChild = false;
    bool skipSibling = false;
    IObject* root = getRootParent(this);
    if (root)
    {
        const std::string rootName(root->getTemplate()->getName());
        bool teamDropVehicle =
            compareIgnoreCase(rootName, gameLogic->getTeamDropVehicle(1)) == 0;
        if (!teamDropVehicle)
            teamDropVehicle =
                compareIgnoreCase(rootName, gameLogic->getTeamDropVehicle(2)) == 0;

        if (teamDropVehicle)
        {
            if (getChild() && getChild()->getTemplate() &&
                getChild()->getTemplate()->getName() == "supply_parachute")
                skipChild = true;
            if (m_sibling && m_sibling->getTemplate() &&
                m_sibling->getTemplate()->getName() == "supply_parachute")
                skipSibling = true;
        }
    }

    if (getChild() && !skipChild)
        getChild()->enableCachedObject();
    if (m_sibling && !skipSibling)
        m_sibling->enableCachedObject();
}

void Object::destroy(bool force)
/* RECON: different 33:66967 */ {
    if (getObjectCacheID() != 0 || (m_flags & 0x20u) != 0)
        objectLifecycleInvariantFailure();
    if (m_isObjectDestroyed)
        return;

    m_isObjectDestroyed = true;
    for (ComponentMap::iterator it = m_components.begin(); it != m_components.end(); ++it)
    {
        IObjectComponent* component = it->second.get();
        if (component)
            component->destroy();
    }
    mObjectManager->removeObjectFromGrid(this);
    if (getNetworkable())
        eventManager->postEvent(static_cast<EventCategory>(6), 17, this, 0.0f);

    if (!force)
        return;
    if (m_parent)
        m_parent->removeChild(this);

    std::vector<IObject*> children;
    findAllChildren(getChild(), children);
    for (std::vector<IObject*>::iterator it = children.begin(); it != children.end(); ++it)
    {
        if (!(*it)->isObjectDestroyed())
            (*it)->destroy(false);
    }
    mObjectManager->addObjectToDestroyList(this);
}

void Object::updateFlags(unsigned int set, unsigned int clear)
/* RECON: different 33:25415 */ {
    if ((set & 0x303C0000u) != 0)
        objectLifecycleInvariantFailure();

    const unsigned int oldFlags = m_flags;
    unsigned int newlySet = ~oldFlags & set;
    unsigned int newlyCleared = oldFlags & clear;
    if (!newlySet && !newlyCleared)
        return;

    if ((newlySet & 1u) != 0)
    {
        if ((m_flags & 0x800u) != 0)
            mObjectManager->removeObjectFromUpdate(this);
        if ((m_flags & 0x2000u) != 0)
            mObjectManager->removeObjectFromFrameUpdate(this);
    }
    else if ((newlyCleared & 1u) != 0)
    {
        if (((m_flags | newlySet) & 0x800u) != 0 &&
            (newlyCleared & 0x800u) == 0)
            mObjectManager->addObjectToUpdate(this);
        if (((m_flags | newlySet) & 0x2000u) != 0 &&
            (newlyCleared & 0x2000u) == 0)
            mObjectManager->addObjectToFrameUpdate(this);
    }
    else if ((m_flags & 1u) == 0)
    {
        if ((newlySet & 0x2000u) != 0)
            mObjectManager->addObjectToFrameUpdate(this);
        else if ((newlyCleared & 0x2000u) != 0)
            mObjectManager->removeObjectFromFrameUpdate(this);

        if ((newlySet & 0x800u) != 0)
            mObjectManager->addObjectToUpdate(this);
        else if ((newlyCleared & 0x800u) != 0)
            mObjectManager->removeObjectFromUpdate(this);
    }

    if (((newlySet | newlyCleared) & 1u) != 0)
        setDisableFlagHasChanged(this, (newlySet & 1u) != 0);

    if ((newlySet & 0x4000u) != 0)
        mObjectManager->addObjectToNameHash(this);
    else if ((newlyCleared & 0x4000u) != 0)
        mObjectManager->removeObjectFromNameHash(this);

    if ((newlyCleared & 0x8000u) != 0)
    {
        setTransformationIsDirty(this);
        if (!m_parent)
            newlyCleared &= ~0x8000u;
    }
    else if ((newlySet & 0x8000u) != 0)
        setTransformationIsDirty(this);

    if ((newlySet & 8u) != 0)
        uf_childrenHelper(this, 0x10u, 0);
    else if ((newlyCleared & 8u) != 0)
        uf_childrenHelper(this, 0, 0x10u);

    if ((newlySet & 0x10u) != 0)
        uf_childrenHelper(this, 0x10u, 0);
    else if ((newlyCleared & 0x10u) != 0 && (m_flags & 8u) == 0)
        uf_childrenHelper(this, 0, 0x10u);

    if (!m_parent)
    {
        if ((newlySet & 0x400u) != 0)
            mObjectManager->addObjectToGrid(this);
        else if ((newlyCleared & 0x400u) != 0)
            mObjectManager->removeObjectFromGrid(this);
    }

    m_flags = (m_flags | newlySet) & ~newlyCleared;
    if ((newlySet & 0x100u) != 0)
    {
        responsePhysicsManager->addObject(this);
        setResponseCacheToDirty(this);
    }
    else if ((newlyCleared & 0x100u) != 0)
    {
        responsePhysicsManager->removeObject(this);
        setResponseCacheToDirty(this);
    }
}

IBase* Object::queryComponent(unsigned int classId, unsigned int interfaceId)
{
    IBase* fast;
    if ((classId == IID_IPhysicsNode && (fast = reinterpret_cast<IBase*>(m_physicsNode))) || // [CHOSEN, not recovered] spelling of this condition is guessed
        (classId == IID_IResponsePhysics && (fast = reinterpret_cast<IBase*>(m_responsePhysics))) ||
        (classId == geom::IID_IGeometry && (fast = reinterpret_cast<IBase*>(m_geometry))) ||
        (classId == IID_ICollisionMesh && (fast = reinterpret_cast<IBase*>(m_collisionMesh))) ||
        (classId == io::IID_INetworkable && (fast = reinterpret_cast<IBase*>(m_networkable))) ||
        (classId == ai::IID_IAIObject && (fast = reinterpret_cast<IBase*>(m_aiObject))) ||
        (classId == IID_IArmorGLComp && (fast = m_armorComponent)) ||
        (classId == IID_IPostProcessComp && (fast = m_postProcessComponent)) ||
        (classId == IID_IVehicleHudComp && (fast = m_vehicleHudComponent)) ||
        (classId == IID_IHelpHudComp && (fast = m_helpHudComponent)) ||
        (classId == IID_IWeaponHudComp && (fast = m_weaponHudComponent)) ||
        (classId == IID_IAbilityHudComp && (fast = m_abilityHudComponent)) ||
        (classId == IID_IAbilityGLComp && (fast = m_abilityGLComponent)) ||
        (classId == IID_IRadioGLComp && (fast = m_radioGLComponent)) ||
        (classId == IID_IWarningHudComp && (fast = m_warningHudComponent)) ||
        (classId == IID_IWindAffector && (fast = m_windAffector)) ||
        (classId == IID_IStrategicObjectComp && (fast = m_strategicObjectComponent)))
    {
        if (interfaceId == classId)
            return fast;
        return static_cast<IBase*>(fast->queryInterface(interfaceId));
    }

    BaseMap::iterator base = m_bases.find(classId);
    if (base != m_bases.end())
        return static_cast<IBase*>(base->second->queryInterface(interfaceId));

    ComponentMap::iterator objectComp = m_components.find(classId);
    if (objectComp != m_components.end())
        return static_cast<IBase*>(objectComp->second->queryInterface(interfaceId));
    return 0;
}

 
bool Object::setComponent(unsigned int classId, IBase* component)
{
    IObjectComponent* objectComponent = 0;
    if (component)
    {
        objectComponent = static_cast<IObjectComponent*>(
            component->queryInterface(IID_IObjectComponent));
        if (objectComponent)
            objectComponent->setObject(this);
    }

    if (classId == IID_IPhysicsNode)
    {
        if (component)
            m_physicsNode = component->queryInterface(classId);
        else
            m_physicsNode = 0;
    }
    else if (classId == ai::IID_IAIObject)
    {
        if (component)
            m_aiObject = component->queryInterface(classId);
        else
            m_aiObject = 0;
    }
    else if (classId == io::IID_INetworkable)
    {
        if (component)
            m_networkable = static_cast<io::INetworkable*>(component->queryInterface(classId));
        else
            m_networkable = 0;
    }
    else if (classId == IID_IResponsePhysics)
    {
        if (component)
        {
            m_responsePhysics = component->queryInterface(classId);
            setResponseCacheToDirty(this);
        }
        else
        {
            setResponseCacheToDirty(this);
            m_responsePhysics = 0;
        }
    }
    else if (classId == IID_ICollisionMesh)
    {
        if (component)
            m_collisionMesh = component->queryInterface(classId);
        else
            m_collisionMesh = 0;
        setBoundRadiusIsDirty(this);
    }
    else if (classId == IID_IArmorGLComp)
    {
        if (component)
            m_armorComponent = static_cast<IObjectComponent*>(component->queryInterface(classId));
        else
            m_armorComponent = 0;
    }
    else if (classId == IID_IPostProcessComp)
    {
        if (component)
            m_postProcessComponent = static_cast<IObjectComponent*>(component->queryInterface(classId));
        else
            m_postProcessComponent = 0;
    }
    else if (classId == IID_IVehicleHudComp)
    {
        if (component)
            m_vehicleHudComponent = static_cast<IObjectComponent*>(component->queryInterface(classId));
        else
            m_vehicleHudComponent = 0;
    }
    else if (classId == IID_IHelpHudComp)
    {
        if (component)
            m_helpHudComponent = static_cast<IObjectComponent*>(component->queryInterface(classId));
        else
            m_helpHudComponent = 0;
    }
    else if (classId == IID_IWeaponHudComp)
    {
        if (component)
            m_weaponHudComponent = static_cast<IObjectComponent*>(component->queryInterface(classId));
        else
            m_weaponHudComponent = 0;
    }
    else if (classId == IID_IAbilityHudComp)
    {
        if (component)
            m_abilityHudComponent = static_cast<IObjectComponent*>(component->queryInterface(classId));
        else
            m_abilityHudComponent = 0;
    }
    else if (classId == IID_IAbilityGLComp)
    {
        if (component)
            m_abilityGLComponent = static_cast<IObjectComponent*>(component->queryInterface(classId));
        else
            m_abilityGLComponent = 0;
    }
    else if (classId == IID_IRadioGLComp)
    {
        if (component)
            m_radioGLComponent = static_cast<IObjectComponent*>(component->queryInterface(classId));
        else
            m_radioGLComponent = 0;
    }
    else if (classId == IID_IWarningHudComp)
    {
        if (component)
            m_warningHudComponent = static_cast<IObjectComponent*>(component->queryInterface(classId));
        else
            m_warningHudComponent = 0;
    }
    else if (classId == geom::IID_IGeometry)
    {
        if (component)
            m_geometry = component->queryInterface(classId);
        else
            m_geometry = 0;
        setBoundRadiusIsDirty(this);
    }
    else if (classId == IID_IWindAffector)
    {
        if (component)
            m_windAffector = static_cast<IObjectComponent*>(component->queryInterface(classId));
        else
            m_windAffector = 0;
    }
    else if (classId == IID_IStrategicObjectComp)
    {
        if (component)
            m_strategicObjectComponent = static_cast<IObjectComponent*>(component->queryInterface(classId));
        else
            m_strategicObjectComponent = 0;
    }

    if (component)
    {
        if (objectComponent)
            m_components[classId].replaceQueriedInterface(objectComponent, static_cast<IBase*>(0));
        else
            m_bases[classId].replaceQueriedInterface(component, static_cast<IBase*>(0));
        component->addRef();
    }
    else
    {
        m_bases.erase(classId);
        m_components.erase(classId);
    }
    return true;
}

 
IObject* checkIfRayHitAnyObject(Vec3 from, Vec3 to, IObject* object, bool ignoreSoldiers)
/* RECON: different 33:46816 */ {
    LineTestPredicator predicator(0x100, getRootParent(object), ignoreSoldiers);

    Vec3 delta;
    delta.x = to.x - from.x;
    delta.y = to.y - from.y;
    delta.z = to.z - from.z;

    IObject* hitObject = 0;
    Vec3 hitPoint;   hitPoint.x  = 0.0f; hitPoint.y  = 0.0f; hitPoint.z  = 0.0f;
    Vec3 hitNormal;  hitNormal.x = 0.0f; hitNormal.y = 0.0f; hitNormal.z = 0.0f;
    int  hitPart = 0;

     
     
    objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart, from, delta,
                                 &predicator, true, false, false, true, 0);    

    if (!hitObject)
        return 0;
     
    if (ignoreSoldiers &&
        object_detail::LayoutAccess::objectTemplate(hitObject)->getClassID()
            == CID_SoldierTemplate)
        return 0;
    return hitObject;
}

 
bool isObjectCloseToGround(IObject* object, Vec3& outNormal, float margin) // [CHOSEN, not recovered] placement chosen to keep neighbouring matches
/* RECON: different 33:19412 */ {
    const Vec3  pos    = object->getAbsolutePosition();           
    const float radius = object->getPhysicBoundingRadius();       

    unsigned char material = 0;
#if DEDICATED && !defined(_MSC_VER)
    const float height = static_cast<IHeightmapCluster*>(heightmapCluster)
                                  ->getHeightAndNormalInWorldCoords(pos.x, pos.z, outNormal, material);
    if (ground_contact_arithmetic::close(height, pos.y, radius, margin))
#else
    const float height = static_cast<IHeightmapCluster*>(heightmapCluster)
                             ->getHeightAndNormalInWorldCoords(pos.x, pos.z, outNormal, material);
    if (height > pos.y - radius + margin)
#endif
        return true;                     

     
     
     
    Vec3 offset;
    offset.x = 0.0f;
#if DEDICATED && !defined(_MSC_VER)
    const __typeof__(ground_contact_arithmetic::rayHeight(pos.y, radius, margin)) rayHeight = ground_contact_arithmetic::rayHeight(pos.y, radius, margin);
    offset.y = rayHeight.offset;
#else
    offset.y = radius - margin;
#endif
    offset.z = 0.0f;

    Vec3 to;
    to.x = pos.x - offset.x;
#if DEDICATED && !defined(_MSC_VER)
    to.y = rayHeight.end;
#else
    to.y = pos.y - offset.y;
#endif
    to.z = pos.z - offset.z;

    if (!checkIfRayHitAnyObject(pos, to, object, true))
        return false;

     
    outNormal.x = 0.0f;
    outNormal.y = 1.0f;
    outNormal.z = 0.0f;
    return true;
}

bool checkIfRayHitAnyObjectOrGround(const Vec3& from, const Vec3& to, const IObject* object,
                                    IObject*& hitObject, bool includeTerrain,
                                    bool terrainTwoSided, bool ignoreSoldiers,
                                    Vec3* hitPoint)
/* RECON: different 33:49087 */ {
    LineTestPredicator predicator(0x100, getRootParent(object), ignoreSoldiers);
    Vec3 localHitPoint;
    Vec3 hitNormal;
    Vec3 delta(to.x - from.x, to.y - from.y, to.z - from.z);
    int hitPart;
    IObject* found = 0;

    Vec3& point = hitPoint ? *hitPoint : localHitPoint;
    bool hit = objectManager->intersectLine(found, point, hitNormal, hitPart, from, delta,
                                             &predicator, true, false, includeTerrain,
                                             terrainTwoSided, 0);

    if (found && ignoreSoldiers
        && object_detail::LayoutAccess::objectTemplate(found)->getClassID()
               == CID_SoldierTemplate)
    {
        found = 0;
        hit = false;
    }

    hitObject = found;
    return hit;
}

 
 
 
IObject* findObjectWithName(IObject* object, const std::string& name)
/* RECON: different 33:25119 */ {
    if (object->getTemplate()->getName() == name)
        return object;

    IObject* found;
    IObject* sibling = object_detail::LayoutAccess::sibling(object);
    if (sibling)
    {
        found = findObjectWithName(sibling, name);
        if (found)
            return found;
    }

    if (!object->getChild())
        return 0;

    found = findObjectWithName(object->getChild(), name);
    if (found)
        return found;
    return 0;
}

 
 
 
bool LineTestPredicator::predicate(IObject* object)
{
    typedef object_detail::LayoutAccess L;

    if (m_ignoreSoldiers &&
        L::objectTemplate(object)->getClassID() == CID_SoldierTemplate)       
        return false;

     
    if (getRootParent(object) == m_root)
        return false;
    if (object == m_root)
        return false;

    if (L::objectTemplate(object)->getClassID() == CID_SimpleObjectTemplate)
    {
         
        if ((L::objectTemplate(object)->getSpecialMaterials() & 2) != 0)      
            return false;
    }

    return ObjectFlagPredicator::predicate(object);
}

 
 
IBase* Object::create(unsigned int iid, IBase* outer)
{
    if (outer) return 0;
    Object* object = new Object(0);
    IBase* result = static_cast<IBase*>(object->queryInterface(iid));
    if (!result) object->release();
    return result;
}

 
 
 
 
bool Object::isObjectDestroyed() { return m_isObjectDestroyed; }
void Object::setObjectInDestroyList(bool value) { m_objectInDestroyList = value; }
bool Object::getObjectInDestroyList() const { return m_objectInDestroyList; }

const std::string& Object::getName() const { return m_name; }
void Object::setName(const std::string& name)
{
    if (!m_name.empty()) updateFlags(0, 0x4000u);
    m_name = name;
    updateFlags(0x4000u, 0);
}

const Vec3& Object::getAbsolutePosition() const
{
    Object* self = const_cast<Object*>(this);
    unsigned int flags = self->m_flags;
    if ((flags & 0x00088000u) == 0x00080000u)
    {
        self->m_absoluteTransformation.mult(
            *self->m_relativeTransformation,
            self->m_parent->getAbsoluteTransformation());
        flags = self->m_flags;
    }
    self->m_flags = flags & ~0x00080000u;
    return *reinterpret_cast<const Vec3*>(&self->m_absoluteTransformation.m[12]);
}
void Object::setAbsolutePosition(const Vec3& p)
/* RECON: different 33:39601 */ {
    if (m_parent)
    {
        const Mat4& inverse = m_parent->getInvAbsoluteTransformation();
#if !DEDICATED || defined(_WIN32)
         
         
         
        Vec3 relative;
        inverse.transformPoint(p, relative);
        m_relativeTransformation->m[12] = relative.x;
        m_relativeTransformation->m[13] = relative.y;
        m_relativeTransformation->m[14] = relative.z;
#else
         
         
        Vec3& relative = *reinterpret_cast<Vec3*>(&m_relativeTransformation->m[12]);
        relative.set(
            inverse.m[0] * p.x + inverse.m[4] * p.y + inverse.m[8] * p.z + inverse.m[12],
            inverse.m[1] * p.x + inverse.m[5] * p.y + inverse.m[9] * p.z + inverse.m[13],
            inverse.m[2] * p.x + inverse.m[6] * p.y + inverse.m[10] * p.z + inverse.m[14]);
#endif
        setBoundRadiusIsDirty(this);
    }
    else
    {
        const Vec3 position = p;
        *reinterpret_cast<Vec3*>(&m_absoluteTransformation.m[12]) = position;
    }
    transformationWasUpdated(this);
}
const Vec3& Object::getRotationSecondary() { return m_rotationSecondary; }
void Object::setRotationSecondary(const Vec3& p)
{
    m_rotationSecondary.set(p.x, p.y, p.z);
}
void Object::setAbsolutePositionSecondary(const Vec3& p)
{
    m_absolutePositionSecondary.set(p.x, p.y, p.z);
}
void Object::setAbsoluteTransformation(const Mat4& transform)
/* RECON: different 33:41888 */ {
    if (m_parent)
    {
        const Mat4 oldRelative = *m_relativeTransformation;
        m_relativeTransformation->mult(transform, m_parent->getInvAbsoluteTransformation());
        if (translationDistanceSquared(oldRelative, *m_relativeTransformation) > 0.0001f)
            setBoundRadiusIsDirty(this);
    }
    else
        m_absoluteTransformation = transform;
    transformationWasUpdated(this);
}
static int stub_54(int*) /* RECON: stub 33:37292 */ { int a[40]; a[0] = 0; a[1] = 0; stub_54(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_54(a); } return x+y+z; } const Vec3& Object::getAbsolutePositionSecondary() const { return m_absolutePositionSecondary; }
const Mat4& Object::getAbsoluteTransformation() const
{
    Object* self = const_cast<Object*>(this);
    unsigned int flags = self->m_flags;
    if ((flags & 0x00088000u) == 0x00080000u)
    {
        self->m_absoluteTransformation.mult(
            *self->m_relativeTransformation,
            self->m_parent->getAbsoluteTransformation());
        flags = self->m_flags;
    }
    self->m_flags = flags & ~0x00080000u;
    return self->m_absoluteTransformation;
}
const Mat4& Object::getInvAbsoluteTransformation() const
{
    Object* self = const_cast<Object*>(this);
    if (!self->m_invertedAbsoluteTransformation)
    {
        Mat4* inv = new Mat4;
        float* row = inv->m;
        int i = 4;
        while (i--)
        {
            row[0] = 0.0f;
            row[1] = 0.0f;
            row[2] = 0.0f;
            row[3] = 0.0f;
            row += 4;
        }
        inv->m[0] = inv->m[5] = inv->m[10] = inv->m[15] = 1.0f;
        self->m_invertedAbsoluteTransformation = inv;
    }
    if ((self->m_flags & 0x10000000u) != 0)
    {
        self->m_invertedAbsoluteTransformation->setInverse(getAbsoluteTransformation());
        self->m_flags &= ~0x10000000u;
    }
    return *self->m_invertedAbsoluteTransformation;
}
const Mat4& Object::getVisualAbsoluteTransformation() const
{
    return getAbsoluteTransformation();
}

 
float Object::getVisualBoundingRadius() const
/* RECON: different 33:32889 */ {
    Object* self = const_cast<Object*>(this);
    if ((self->m_flags & 1u) != 0)
    {
        self->m_visualBoundingRadius = 0.0f;
        self->m_flags |= 0x00040000u;
        return 0.0f;
    }
    if ((self->m_flags & 0x00040000u) == 0)
        return self->m_visualBoundingRadius;

    float candidate = 0.0f;
    if (self->m_collisionMesh)
        candidate = static_cast<ICollisionMesh*>(self->m_collisionMesh)->getMaxBoundingRadius();
    else if (self->m_geometry)
    {
#if defined(_MSC_VER)
        const unsigned int getTemplateSlot = 0x38;
        const unsigned int getRadiusSlot = 0x44;
        typedef geom::IGeometryTemplate* (BF2_OBJECT_VCALL *GetGeometryTemplateFn)(void*);
        typedef float (BF2_OBJECT_VCALL *GetGeometryRadiusFn)(void*);
         
        geom::IGeometryTemplate* geometryTemplate = objectRawSlot<GetGeometryTemplateFn>(
            self->m_geometry, getTemplateSlot)(self->m_geometry);
        if (!geometryTemplate->isLoaded())
            return 0.0f;
        candidate = objectRawSlot<GetGeometryRadiusFn>(
            self->m_geometry, getRadiusSlot)(self->m_geometry);
#else
         
        geom::IGeometryTemplate* geometryTemplate =
            static_cast<geom::IGeometryTemplate*>(world::geometry_part::getTemplate(self->m_geometry));
        if (!geometryTemplate->isLoaded())
            return 0.0f;
        candidate = world::geometry_part::getBoundingRadius(self->m_geometry);
#endif
        if (!(candidate > 0.0f))
        {
             
             
             
#if defined(_MSC_VER)
            __debugbreak();
#else
            std::abort();
#endif
        }
    }

    candidate += getBoundingRadiusModifier();
    for (IObject* child = getChild(); child;
         child = object_detail::LayoutAccess::sibling(child))
    {
        if (child->getClassID() == CID_LightSource)
            continue;
        const float childRadius = child->getVisualBoundingRadius();
        if (childRadius > 0.0f)
        {
#if defined(_MSC_VER)
            candidate = std::max(candidate,
                                 vectorLength(child->getRelativePosition()) + childRadius);
#else
             
             
            candidate = std::max(candidate,
                                 vectorLength(child->getRelativePosition()) + childRadius);
#endif
        }
    }

    if (std::fabs(candidate - self->m_visualBoundingRadius) > 0.0001f)
    {
        self->m_flags |= 0x00100000u;
        self->m_visualBoundingRadius = candidate;
    }
    self->m_flags &= ~0x00040000u;
    return self->m_visualBoundingRadius;
}

float Object::getPhysicBoundingRadius() const
{
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace world::moment_arithmetic;
    Object* self=const_cast<Object*>(this);
    if (self->m_flags&1u) {
        self->m_physicBoundingRadius=0;
        self->m_flags|=0x20000000u;
        return 0;
    }
    if (!(self->m_flags&0x20000000u)) return self->m_physicBoundingRadius;
    float candidate = 0.0f;
    ICollisionMesh* mesh = static_cast<ICollisionMesh*>(self->m_collisionMesh);
    if (mesh != 0)
        candidate = mesh->getMaxBoundingRadius();
    candidate += getBoundingRadiusModifier();
    for (IObject* child=getChild();child;child=object_detail::LayoutAccess::sibling(child)) {
        const float radius=child->getPhysicBoundingRadius();
        if (radius>0) {
            const Vec3& pos = child->getRelativePosition();
            const float extent = std::sqrt(pos.x * pos.x + pos.y * pos.y + pos.z * pos.z) + radius;
            candidate=((float)(((extent)>((candidate))) ? extent : (candidate)));
        }
    }
    const float delta=((float)((((candidate))-((self->m_physicBoundingRadius)))));
    if (std::fabs(delta)>0.0001f) {
        self->m_physicBoundingRadius=candidate;
        self->m_flags|=0x00100000u;
    }
    self->m_flags&=~0x20000000u;
    return self->m_physicBoundingRadius;
#else
    Object* self = const_cast<Object*>(this);
    if ((self->m_flags & 1u) != 0)
    {
        self->m_physicBoundingRadius = 0.0f;
        self->m_flags |= 0x20000000u;
        return 0.0f;
    }
    if ((self->m_flags & 0x20000000u) == 0)
        return self->m_physicBoundingRadius;

    float candidate = self->m_collisionMesh
        ? static_cast<ICollisionMesh*>(self->m_collisionMesh)->getMaxBoundingRadius() : 0.0f;
    candidate += getBoundingRadiusModifier();
    for (IObject* child = getChild(); child;
         child = object_detail::LayoutAccess::sibling(child))
    {
        const float childRadius = child->getPhysicBoundingRadius();
        if (childRadius > 0.0f)
            candidate = std::max(candidate,
                                 vectorLength(child->getRelativePosition()) + childRadius);
    }

    if (std::fabs(candidate - self->m_physicBoundingRadius) > 0.0001f)
    {
        self->m_flags |= 0x00100000u;
        self->m_physicBoundingRadius = candidate;
    }
    self->m_flags &= ~0x20000000u;
    return self->m_physicBoundingRadius;
#endif
}

float Object::getBoundingRadiusModifier() const { return 0.0f; }

void Object::handleVisualUpdate(float, float) {}

void Object::handleFrameUpdate(float) {}

void Object::handleUpdate(float, unsigned int) {}

bool Object::handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&, int, int,
                             CollisionFaceInfo*, CollisionFaceInfo*) { return true; }

UpdateFreqencyType Object::getUpdateFrequencyType() const { return m_updateFrequencyType; }
void Object::setUpdateFrequencyType(UpdateFreqencyType type) { m_updateFrequencyType = type; }
int Object::getMaterial() const { return 0; }
void Object::handlePlayerInput(IPlayer*, const io::PlayerInput&, float, unsigned int) {}
void Object::handleMessage(TemplateMessage, IPlayer*, bool) {}
LocalBoundingBox* Object::getFullBoundingBox()
/* RECON: different 33:28564 */ {
    if (!m_fullBoundingBox)
    {
        m_fullBoundingBox = new LocalBoundingBox;
        buildFullBoundingBox();
    }
    return m_fullBoundingBox;
}

LocalBoundingBox* Object::getMineBoundingBox()
/* RECON: different 33:45002 */ {
    if (!m_mineBoundingBox)
    {
        m_mineBoundingBox = new LocalBoundingBox;
        buildMineBoundingBox();
    }
    return m_mineBoundingBox;
}
bool Object::buildFullBoundingBox()
/* RECON: different 33:63488 */ {
    bool found = false;
    if (m_collisionMesh)
    {
        Vec3 minimum = Vec3::getZero();
        Vec3 maximum = Vec3::getZero();
        if (static_cast<ICollisionMesh*>(m_collisionMesh)->getBoundingBoxMinMax(minimum, maximum))
        {
            setBoundingEndpoints(m_fullBoundingBox, minimum, maximum);
            found = true;
        }
    }

    for (IObject* child = getChild(); child;
         child = object_detail::LayoutAccess::sibling(child))
    {
        Object* childObject = static_cast<Object*>(child);
        if (!childObject->buildFullBoundingBox())
            continue;

        const Mat4& relative = child->getRelativeTransformation();
        const Vec3 minimum = transformBoundingPoint(
            relative, child->getFullBoundingBox()->m_min);
        const Vec3 maximum = transformBoundingPoint(
            relative, child->getFullBoundingBox()->m_max);
        mergeBoundingEndpoints(m_fullBoundingBox, minimum, maximum, found);
        found = true;
    }
    return found;
}
bool Object::buildMineBoundingBox()
/* RECON: different 33:29610 */ {
    bool found = false;
    if (m_collisionMesh &&
        (m_template->getClassID() == CID_SpringTemplate || (m_flags & 0x01000000u) != 0))
    {
        Vec3 minimum = Vec3::getZero();
        Vec3 maximum = Vec3::getZero();
        if (static_cast<ICollisionMesh*>(m_collisionMesh)->getBoundingBoxMinMax(minimum, maximum))
        {
            setBoundingEndpoints(m_mineBoundingBox, minimum, maximum);
            found = true;
        }
    }

    for (IObject* child = getChild(); child;
         child = object_detail::LayoutAccess::sibling(child))
    {
        Object* childObject = static_cast<Object*>(child);
        if (!childObject->buildMineBoundingBox())
            continue;

        const Mat4& relative = child->getRelativeTransformation();
        const Vec3 minimum = transformBoundingPoint(
            relative, child->getMineBoundingBox()->m_min);
        const Vec3 maximum = transformBoundingPoint(
            relative, child->getMineBoundingBox()->m_max);
        mergeBoundingEndpoints(m_mineBoundingBox, minimum, maximum, found);
        found = true;
    }
    return found;
}
int Object::getUpdateFrequency() const { return m_updateFrequency; }

void Object::SetActiveLod(ObjectLodType lod)
/* RECON: different 33:50653 */ {
    void* geometry = m_geometry;
    if (geometry)
    {
#if defined(_MSC_VER)
        const unsigned int setSlot = 0x6C;
        const unsigned int countSlot = 0x74;
        typedef int (BF2_OBJECT_VCALL *GetLodCountFn)(void*);
        typedef void (BF2_OBJECT_VCALL *SetGeometryLodFn)(void*, int);
        const int count = objectRawSlot<GetLodCountFn>(geometry, countSlot)(geometry);
        if (count <= 1)
            updateFlags(lod == static_cast<ObjectLodType>(1) ? 1u : 0u,
                        lod == static_cast<ObjectLodType>(1) ? 0u : 1u);
        else
        {
            const int refreshedCount =
                objectRawSlot<GetLodCountFn>(geometry, countSlot)(geometry);
            objectRawSlot<SetGeometryLodFn>(geometry, setSlot)(
                geometry, refreshedCount -
                    (lod == static_cast<ObjectLodType>(1) ? 1 : 2));
        }
#else

        if (lod == static_cast<ObjectLodType>(1))
        {
            if (world::geometry_part::getSubgeomCount(geometry) > 1)
                world::geometry_part::setSubgeom(
                    geometry, world::geometry_part::getSubgeomCount(geometry) - 1);
            else
                updateFlags(1u, 0u);
        }
        else
        {
            if (world::geometry_part::getSubgeomCount(geometry) > 1)
                world::geometry_part::setSubgeom(
                    geometry, world::geometry_part::getSubgeomCount(geometry) - 2);
            else
                updateFlags(0u, 1u);
        }
#endif
    }
    setBoundRadiusIsDirty(this);
}

void Object::updateGeometry()
{
    if (!m_geometry || (m_flags & 0x40000000u) == 0)
        return;

#if defined(_MSC_VER)
    typedef void (BF2_OBJECT_VCALL *SetGeometryTransformationFn)(void*, const Mat4&);
    objectRawSlot<SetGeometryTransformationFn>(m_geometry, 0x50)(
        m_geometry, getVisualAbsoluteTransformation());
    m_flags &= ~0x40000000u;

    const unsigned int nextSlot = 0xCC;
    typedef void* (BF2_OBJECT_VCALL *GetNextGeometryFn)(void*);
    for (void* geometry = objectRawSlot<GetNextGeometryFn>(m_geometry, nextSlot)(m_geometry);
         geometry;
         geometry = objectRawSlot<GetNextGeometryFn>(geometry, nextSlot)(geometry))
    {
        objectRawSlot<SetGeometryTransformationFn>(geometry, 0x50)(
            geometry, getVisualAbsoluteTransformation());
    }
#else
     
    typedef void (*SetGeometryTransformationFn)(void*, const Mat4&);
    typedef void* (*GetNextGeometryFn)(void*);
    (*reinterpret_cast<SetGeometryTransformationFn* const*>(m_geometry))[0x50 / 4](
        m_geometry, getVisualAbsoluteTransformation());
    m_flags &= ~0x40000000u;
    for (void* geometry = (*reinterpret_cast<GetNextGeometryFn* const*>(m_geometry))[0xD0 / 4](m_geometry);
         geometry;
         geometry = (*reinterpret_cast<GetNextGeometryFn* const*>(geometry))[0xD0 / 4](geometry))
    {
        (*reinterpret_cast<SetGeometryTransformationFn* const*>(geometry))[0x50 / 4](
            geometry, getVisualAbsoluteTransformation());
    }
#endif
}

IObject* Object::getChild() const { return m_child; }
void Object::addChild(IObject* object)
/* RECON: different 33:30597 */ {
    for (IObject* ancestor = this; ancestor; ancestor = ancestor->getParent())
    {
        if (ancestor->getTemplate() == object->getTemplate())
            objectLifecycleInvariantFailure();
    }
    if (isObjectDestroyed())
        objectLifecycleInvariantFailure();

    void* parentPhysicsNode = m_physicsNode;
    void* childPhysicsNode = object_detail::LayoutAccess::physicsNode(object);
    if (parentPhysicsNode && childPhysicsNode)
        static_cast<IPhysicsNode*>(childPhysicsNode)->setParent(
            static_cast<IPhysicsNode*>(parentPhysicsNode));

    responsePhysicsManager->removeObject(object);
    object->setParent(this);
    IObject* firstChild = m_child;
    if (firstChild)
        firstChild->addSibling(object);
    else
    {
        m_flags |= 0x00800000u;
        m_child = object;
    }

    if ((m_flags & 8u) != 0)
        object->updateFlags(0x10u, 0);
    if ((object_detail::LayoutAccess::flags(object) & 0x400u) != 0)
        objectManager->removeObjectFromGrid(object);
    object->updateFlags(0, 0x8000u);
    object->setRelativeTransformation(Mat4::getIdentity());
    setBoundRadiusIsDirty(this);
    setResponseCacheToDirty(this);

    childPhysicsNode = object_detail::LayoutAccess::physicsNode(object);
    if (childPhysicsNode)
        static_cast<IPhysicsNode*>(childPhysicsNode)->reset(true);
    void* childResponsePhysics = object_detail::LayoutAccess::responsePhysics(object);
    if (childResponsePhysics)
        static_cast<IResponsePhysics*>(childResponsePhysics)->reset();
}
void Object::removeChild(IObject* object)
/* RECON: different 33:24843 */ {
    if (!object || !object_detail::LayoutAccess::parent(object))
        return;

    setResponseCacheToDirty(object);
    void* childPhysicsNode = object_detail::LayoutAccess::physicsNode(object);
    if (childPhysicsNode)
        static_cast<IPhysicsNode*>(childPhysicsNode)->setParent(0);

    IObject* firstChild = m_child;
    if (firstChild == object)
    {
        m_child = object_detail::LayoutAccess::sibling(object);
        object->setParent(0);
        if (!m_child)
            m_flags &= ~0x00800000u;
    }
    else if (firstChild)
        firstChild->removeSibling(object);

    responsePhysicsManager->addObject(object);
    childPhysicsNode = object_detail::LayoutAccess::physicsNode(object);
    if (childPhysicsNode)
        static_cast<IPhysicsNode*>(childPhysicsNode)->reset(true);
    void* childResponsePhysics = object_detail::LayoutAccess::responsePhysics(object);
    if (childResponsePhysics)
        static_cast<IResponsePhysics*>(childResponsePhysics)->reset();
}
void Object::addSibling(IObject* object)
{
    if (m_sibling) m_sibling->addSibling(object);
    else m_sibling = object;
}

namespace {

inline std::ostream& writeVector(std::ostream& out, const Vec3& v)
/* RECON: unverified */ {
    out << v.x << '/';
    out << v.y << '/';
    return out << v.z;
}

inline bool vectorsEqual(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return std::fabs(a.x - b.x) <= FLT_EPSILON && std::fabs(a.y - b.y) <= FLT_EPSILON &&
           std::fabs(a.z - b.z) <= FLT_EPSILON;
}

inline bool vectorsDiffer(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return !vectorsEqual(a, b);
}

}

bool Object::makeScript(io::IStream* stream)
{
    std::ostringstream script;

    script << "Object.create " << m_template->getName() << " " << std::endl;

    if (!getName().empty())
        script << "Object.name " << getName() << std::endl;

    writeVector(script << "Object.absolutePosition ", getAbsolutePosition()) << std::endl;

    float zDegrees;
    float xDegrees;
    float yDegrees;
    getRotationZXY(getAbsoluteTransformation(), zDegrees, xDegrees, yDegrees);

    const Vec3 rotation(-yDegrees, -xDegrees, -zDegrees);
    if (vectorsDiffer(rotation, Vec3()))
        writeVector(script << "Object.rotation ", rotation) << std::endl;


    const std::string text = script.str();
    stream->write(text.c_str(), static_cast<unsigned int>(text.length()));


    if (m_geometry)
    {
        void* saveable =
            reinterpret_cast<IBase*>(m_geometry)->queryInterface(io::IID_IConsoleSaveable);
        if (saveable)
            static_cast<io::IConsoleSaveable*>(saveable)->makeScript(stream);
    }

    return true;
}

void Object::setDisableChildren(bool disable)
{
    m_disableChildren = disable;
    for (IObject* child = getChild(); child; child = child->getSibling())
    {
        if (disable)
            child->updateFlags(1, 0);
        else
            child->updateFlags(0, 1);
    }
}

void Object::setRelativePosition(const Vec3& position)
/* RECON: different 33:40988 */ {
    if (!m_parent)
        return;
    Mat4 replacement = *m_relativeTransformation;
    replacement.m[12] = position.x;
    replacement.m[13] = position.y;
    replacement.m[14] = position.z;
    if (translationDistanceSquared(*m_relativeTransformation, replacement) > 0.0001f)
        setBoundRadiusIsDirty(this);
    *m_relativeTransformation = replacement;
    transformationWasUpdated(this);
}
void Object::setRelativeTransformation(const Mat4& transform)
/* RECON: different 33:67982 */ {
    if (!m_parent)
        return;
    if (translationDistanceSquared(*m_relativeTransformation, transform) > 0.0001f)
        setBoundRadiusIsDirty(this);
    *m_relativeTransformation = transform;
    transformationWasUpdated(this);
}
static int stub_83(int*) /* RECON: stub 33:67982 */ { int a[40]; a[0] = 0; a[1] = 0; stub_83(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_83(a); } return x+y+z; }
const Vec3& Object::getRelativePosition() const
{
    if (m_parent)
        return *reinterpret_cast<const Vec3*>(&m_relativeTransformation->m[12]);
    return *reinterpret_cast<const Vec3*>(&m_absoluteTransformation.m[12]);
}

const Mat4& Object::getRelativeTransformation() const
{
    return m_parent ? *m_relativeTransformation : m_absoluteTransformation;
}
static int stub_85(int*) /* RECON: stub 33:22646 */ { int a[40]; a[0] = 0; stub_85(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_85(a); } return x+y+z; }  
void Object::removeSibling(IObject* object)
{
    if (m_sibling == object)
    {
        m_sibling = object_detail::LayoutAccess::sibling(object);
        object->setParent(0);
    }
    else if (m_sibling)
        m_sibling->removeSibling(object);
    else
    {
#if defined(_MSC_VER)
         
        const IObjectTemplate* const objectTemplate = object->getTemplate();
        Debug diagnostic(DEBUGTYPE_7, "Scene/Object/Object.cpp", 1136);
        diagnostic << "RemoveChild/Sibling: The child or sibling can not be find:"
                   << objectTemplate->getName();
#else
        const std::string& name = object->getTemplate()->getName();
        Debug(DEBUGTYPE_7, "Scene/Object/Object.cpp", 1136)
            << "RemoveChild/Sibling: The child or sibling can not be find:"
            << name;
#endif
    }
}
 
unsigned char Object::getAlpha() { return 0xFFu; }
unsigned char Object::getLayer() { return m_layer; }

void Object::setLayer(unsigned char value) { m_layer = value; }
unsigned char Object::getGroup() { return m_group; }
void Object::setGroup(unsigned char value) { m_group = value; }
static int stub_91(int*) /* RECON: stub 33:57727 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; stub_91(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_91(a); } return x+y+z; } void Object::resetCachedRootParents()
{
    if (m_sibling) m_sibling->resetCachedRootParents();
    if (m_cachedRootParent)
    {
        m_cachedRootParent = 0;
        if (m_child) m_child->resetCachedRootParents();
    }
}
void Object::setParent(IObject* parent)
/* RECON: different 33:10757 */ {
    if (parent == m_parent)
        return;
    if (m_parent && parent)
        m_parent->removeChild(this);

    m_parent = parent;
    m_sibling = 0;
    if (parent)
    {
        Mat4* relative = new Mat4;
        float* p = relative->m;
        for (int i = 3; i >= 0; --i)
        {
            p[0] = 0.0f;
            p[1] = 0.0f;
            p[2] = 0.0f;
            p[3] = 0.0f;
            p += 4;
        }
        relative->m[0] = relative->m[5] = relative->m[10] = relative->m[15] = 1.0f;
        m_flags &= ~0x01000000u;
        m_relativeTransformation = relative;
    }
    else
    {
        if (m_relativeTransformation == &Mat4::getIdentity())
            Debug(DEBUGTYPE_7, "Scene/Object/Object.cpp", 1158) << "Should not free &identyTrans";
        delete m_relativeTransformation;
        m_relativeTransformation = const_cast<Mat4*>(&Mat4::getIdentity());
        m_flags |= 0x01000000u;
    }

    resetCachedRootParents();
    m_interpolationTransformation = 0;
    if (!parent)
        updateFlags(0x8000u, 0x10u);
    transformationWasUpdated(this);
    if (!parent && (m_flags & 0x400u) != 0)
        mObjectManager->addObjectToGrid(this);
    setBoundRadiusIsDirty(this);
}
void Object::setInputId(char id) { m_inputId = id; }
char Object::getInputId() const { return m_inputId; }
char Object::getChildId() const { return m_childId; }
void Object::setChildId(char id) { m_childId = id; }
char Object::getLayerId() const { return m_layerId; }
void Object::setLayerId(char value) { m_layerId = value; }
void Object::setIsOvergrowth(bool value) { m_isOvergrowth = value; }
bool Object::getIsOvergrowth() { return m_isOvergrowth; }

void Object::setNotInAI(bool notInAI)
/* RECON: different 33:46767 */ {
    std::string gameMode("gpm_cq");
    if (settings)
        gameMode = settings->stringGet(std::string("GSGameMode"), std::string("gpm_cq"));

    const bool coop = compareIgnoreCase(gameMode, std::string("gpm_coop")) == 0;
    m_notInAI = notInAI;
    if (notInAI && (ai::g_aiInstance || coop))
        destroy(true);
}

 
 
bool Object::getNotInAI() const { return m_notInAI; }

struct ILightSourceGeometry
{
    virtual void slot00() = 0; virtual void slot01() = 0; virtual void slot02() = 0;
    virtual void slot03() = 0; virtual void slot04() = 0; virtual void slot05() = 0;
    virtual void slot06() = 0; virtual void slot07() = 0; virtual void slot08() = 0;
    virtual void slot09() = 0; virtual void slot10() = 0; virtual void slot11() = 0;
    virtual void slot12() = 0; virtual void slot13() = 0; virtual void slot14() = 0;
    virtual void slot15() = 0; virtual void slot16() = 0; virtual void slot17() = 0;
    virtual void slot18() = 0; virtual void slot19() = 0; virtual void slot20() = 0;
    virtual void slot21() = 0; virtual void slot22() = 0; virtual void slot23() = 0;
    virtual void slot24() = 0; virtual void slot25() = 0; virtual void slot26() = 0;
    virtual void slot27() = 0; virtual void slot28() = 0; virtual void slot29() = 0;
    virtual void slot30() = 0; virtual void slot31() = 0; virtual void slot32() = 0;
    virtual void slot33() = 0; virtual void slot34() = 0; virtual void slot35() = 0;
    virtual void slot36() = 0; virtual void slot37() = 0; virtual void slot38() = 0;
    virtual void slot39() = 0; virtual void slot40() = 0; virtual void slot41() = 0;
    virtual void slot42() = 0; virtual void slot43() = 0; virtual void slot44() = 0;
    virtual void slot45() = 0; virtual void slot46() = 0; virtual void slot47() = 0;
    virtual void slot48() = 0; virtual void slot49() = 0; virtual void slot50() = 0;
    virtual void slot51() = 0; virtual void slot52() = 0; virtual void slot53() = 0;
    virtual void slot54() = 0; virtual void slot55() = 0; virtual void slot56() = 0;
    virtual void setLightSourceMask(int mask) = 0;
};

void Object::setLightSourceMask(int mask)
{
    ILightSourceGeometry* geometry = static_cast<ILightSourceGeometry*>(m_geometry);
    if (geometry)
        geometry->setLightSourceMask(mask);
}

int Object::getLightSourceMask() const
{
    if (!m_geometry)
        return 7;
#if defined(_MSC_VER)
    const unsigned int slot = 0xE4;
    typedef int (BF2_OBJECT_VCALL *GetLightSourceMaskFn)(void*);
    return objectRawSlot<GetLightSourceMaskFn>(m_geometry, slot)(m_geometry);
#else
    typedef int (*GetLightSourceMaskFn)(void*);
    return (*reinterpret_cast<GetLightSourceMaskFn* const*>(m_geometry))[0xE8 / 4](m_geometry);
#endif
}

bool Object::getDisableChildren() { return m_disableChildren; }

void Object::initNetworkableComp() {}

 
 
 
 
void Object::analyseNetworkableObject() {}

void Object::internalDestroyObject(IObject* object)
/* RECON: different 33:44922 */ {
    if (object_detail::LayoutAccess::parent(object))
        object_detail::LayoutAccess::parent(object)->removeChild(object);
    while (object->getChild()) internalDestroyObject(object->getChild());
    if ((object->getFlags() & 0x200u) == 0) objectLifecycleInvariantFailure();
    object->updateFlags(1u, 0x17E18u);
    object->release();
}

void Object::updateFlagsRecursive(unsigned int set, unsigned int clear)
{
    uf_recurseHelper(this, set, clear);
}

void setBoundRadiusIsDirty(IObject* object)
/* RECON: different 33:56844 */ {
    object_detail::LayoutAccess::flags(object) |= 0x20140000u;

    IObject* target = object_detail::LayoutAccess::parent(object);
    if (!target)
        target = object;

    objectManager->refreshGridObject(target);
}

}  
}  
}  
