/* RECON: partial 33:1832 */ #line 1 "Game/Objects/Base/SimpleObject.cpp"
 
 
#include <iostream>
#include "SimpleObject.h"
#include "../../../Platform/X87Compat.h"
#include "../GeometryPartAccess.h"    
#include "SimpleObjectTemplate.h"
#include "../../../Math/PortableX87.h"

#include "../../../AI/AIInterface/AIInstance.h"
#include "../../../AI/AIInterface/BFKnowledge/AITemplate.h"            
#include "../../../AI/AIInterface/BFKnowledge/IAIObject.h"             
#include "../../../AI/AIInterface/BFKnowledge/AITemplateManager.h"     
#include "../../../AI/AIInterface/BFKnowledge/KitTemplateManager.h"    
#include "../../../Core/ClassManager.h"
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Core/StringUtil.h"
#include "../../../Game/IGameLogic.h"
#include "../../../Geom/DecalSystem/DecalObjectAccess.h"   
#include "../../../Geom/DecalSystem/IDecalManager.h"       
#include "../../../Geom/IGeometryTemplate.h"
#if !DEDICATED && (defined(_MSC_VER) || defined(BF2_STATIC_PLUGINS))
#include "../../../Geom/GeometryTemplateManager.h"
#endif
#include "../../../Physics/CollisionManager.h"
#include "../../../Physics/ICollisionMesh.h"
#include "../../../Physics/IPhysicsNode.h"
#include "../../../Physics/IResponsePhysics.h"
#include "../../../Physics/Material.h"
#include "../../../Physics/MaterialManager.h"
#include "../GameLogicComp/IArmorGLComp.h"
#if !DEDICATED
#include "../GameLogicComp/IRadioGLComp.h"
#include "../IPlayer.h"
#include "../../../Scene/Object/ObjectPredicator.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#endif
#include "../../../Scene/Object/ObjectUtil.h"
#include "../../../Scene/Object/PlayerManager.h"
#include "../../../Scene/Object/WorldObjTemplPortal/PortalManager.h"
#include "../../Main/Game.h"                         

#include <cfloat>
#include <cmath>

namespace dice {
namespace hfe {

#if !DEDICATED
 
 
 
extern IBase* g_geometryTemplateManager;
#endif
extern ClassManager* classManager;
namespace world {

extern IBase* materialManager;       

namespace {

inline IObjectComponent* findSimpleObjectArmor(IObject* object)
/* RECON: unverified */ {
    while (object)
    {
        IObjectComponent* armor = object->getArmorComponent();
        if (armor)
            return armor;
        object = object->getParent();
    }
    return 0;
}

// The single flags of SimpleObjectTemplate::m_physicsFlags.
struct PhysicsFlagBits
{
    bool m_flag0               : 1;
    bool m_flag1               : 1;
    bool m_hasCollisionPhysics : 1;
};

inline bool getHasCollisionPhysics(const SimpleObjectTemplate* objectTemplate)
/* RECON: unverified */ {
    return reinterpret_cast<const PhysicsFlagBits*>(
        &objectTemplate->m_physicsFlags)->m_hasCollisionPhysics;
}

// Owns the reference which the collision manager hands out with a mesh.
class CollisionMeshRef
{
public:
    explicit CollisionMeshRef(ICollisionMesh* mesh) : m_mesh(mesh) /* RECON: unverified */ {}
    ~CollisionMeshRef() /* RECON: unverified */ { if (m_mesh) m_mesh->release(); }

    ICollisionMesh* operator->() const /* RECON: unverified */ { return m_mesh; }
    operator ICollisionMesh*() const /* RECON: unverified */ { return m_mesh; }

private:
    ICollisionMesh* m_mesh;
};

#if !DEDICATED


class PlayerControlTemplatePredicator : public ObjectPredicator
{
public:
    bool predicate(IObject* object) 
    /* RECON: unverified */ {
        if (!object || !object->getTemplate())
            return false;
        return const_cast<IObjectTemplate*>(object->getTemplate())
                   ->queryImplementation(CID_PlayerControlObjectTemplate) != 0;
    }
    unsigned int getFlags() const  /* RECON: unverified */ { return 0; }
    bool performCulling(IObject*)  /* RECON: unverified */ { return true; }
};
#endif

#if defined(_MSC_VER)
#  define BF2_SIMPLE_VCALL __thiscall
#else
#  define BF2_SIMPLE_VCALL
#endif

#if defined(_MSC_VER)
template <class Fn>
inline Fn simpleVslot(void* object, unsigned int byteOffset)
/* RECON: unverified */ {
    return ((Fn)((*reinterpret_cast<void***>(object))[byteOffset / 4]));
}
#endif

 
 
 
void setGeometryAnimatedUVTranslation(void* geometry, int index, float first, float second)
/* RECON: unverified */ {
#if defined(_MSC_VER)
    const unsigned int slot = 0x90;
    typedef void (BF2_SIMPLE_VCALL* Fn)(void*, int, float, float);
    simpleVslot<Fn>(geometry, slot)(geometry, index, first, second);
#else
    geometry_part::setUvTranslation(geometry, index, first, second);              
#endif
}

void setGeometryAnimatedUVRotation(void* geometry, int index, const Mat4& transform)
/* RECON: unverified */ {
#if defined(_MSC_VER)
    const unsigned int slot = 0x98;
    typedef void (BF2_SIMPLE_VCALL* Fn)(void*, int, const Mat4&);
    simpleVslot<Fn>(geometry, slot)(geometry, index, transform);
#else
    geometry_part::setUvTransformation(geometry, index, &transform);              
#endif
}

 
 
void normalizeInPlace(Vec3& value)
/* RECON: unverified */ {
    const float squaredLength = value.x * value.x + value.y * value.y + value.z * value.z;
    if (std::fabs(squaredLength - 1.0f) < FLT_EPSILON)
        return;

    if (std::fabs(squaredLength) >= FLT_EPSILON)
    {
        const float inverse = 1.0f / std::sqrt(squaredLength);
        value.x *= inverse;
        value.y *= inverse;
        value.z *= inverse;
    }
    else
    {
        value.x = 0.0f;
        value.y = 0.0f;
        value.z = 0.0f;
    }
}

 
 
void wrapAnimatedUVValue(float& value, float max)
/* RECON: unverified */ {
    if (max > 0.001f)
    {
        while (value > max) value -= max;
        while (value < 0.0f) value += max;
    }
    else if (max < 0.001f)
    {
        while (max > value) value += std::fabs(max);
        while (value > 0.0f) value -= std::fabs(max);
    }
}

#undef BF2_SIMPLE_VCALL

}  

#if !DEDICATED
 
 
bool setGeometry(IObject* object, geom::IGeometryTemplate* geometryTemplate)
/* RECON: unverified */ {
    if (!object || !geometryTemplate)
        return false;

    IBase* const instance = static_cast<IBase*>(geometryTemplate->createInstance());
    if (!instance)
        return false;

    if (!object->setComponent(geom::IID_IGeometry, instance))
    {
        instance->release();
        return false;
    }

    geometry_part::setOwnerObject(instance, object);
    instance->release();
    return true;
}
#endif

 
 
bool setGeometry(IObject* object, const std::string& geometry)
/* RECON: different 33:42512 */ {
#if DEDICATED
    Vec3 scratch[2];
    (void)scratch;
    (void)object;
    (void)geometry;
    return false;
#else
    if (!::dice::hfe::g_geometryTemplateManager)
        return false;

#if !DEDICATED && (defined(_MSC_VER) || defined(BF2_STATIC_PLUGINS))
     
    geom::IGeometryTemplate* const geometryTemplate =
        static_cast<geom::IGeometryTemplateManager*>(
            ::dice::hfe::g_geometryTemplateManager)->getTemplate(geometry);
#else
     
    typedef IBase* (__thiscall* GetTemplateFn)(void*, const std::string&);
    void* const manager = ::dice::hfe::g_geometryTemplateManager;
    geom::IGeometryTemplate* const geometryTemplate =
        static_cast<geom::IGeometryTemplate*>(((GetTemplateFn)(
            (*reinterpret_cast<void***>(manager))[0x18 / 4]))(manager, geometry));
#endif
    if (!geometryTemplate)
        return false;

    IBase* const instance = static_cast<IBase*>(geometryTemplate->createInstance());
    if (!instance)
        return false;

     
    if (!object->setComponent(geom::IID_IGeometry, instance))
    {
        instance->release();
        return false;
    }

     
     
     
#if defined(_MSC_VER)
    typedef void (__thiscall* SetGeometryOwnerFn)(void*, IObject*);
    ((SetGeometryOwnerFn)(
        (*reinterpret_cast<void***>(instance))[0x9C / 4]))(instance, object);
#else
    geometry_part::setOwnerObject(instance, object);                              
#endif

    instance->release();
    return true;
#endif
}

 
 
SimpleObject::AnimatedUV::AnimatedUV()
{
    Vec3& lastPosition = m_lastPosition;
    m_translation[0] = 0.0f;
    m_translation[1] = 0.0f;
    m_rotation = 0.0f;
    m_lastPosition.x = 0.0f;
    lastPosition.y = 0.0f;
    lastPosition.z = 0.0f;
    m_rotateSource = 0;
    m_firstSample = true;
}

SimpleObject::SimpleObject(const SimpleObjectTemplate* objectTemplate)
    : Object(objectTemplate),
      m_animatedUV(0),
      m_decalObject(0),
      m_replicationState(0)
{
    BF_ASSERT(objectTemplate);

    objectTemplate->setPhysicsNodeComponent(this);
    m_updateFrequency = objectTemplate->m_physicsFrequency;
    if (getHasCollisionPhysics(objectTemplate))
        Object::updateFlags(0x100u, 0);
    objectTemplate->setResponsePhysicsComponent(this);

    if (objectTemplate->m_animatedUVTranslation ||
        objectTemplate->m_animatedUVRotation ||
        objectTemplate->m_rotateAsAnimatedUV)
        m_animatedUV = new AnimatedUV;

    if (!objectTemplate->m_geometry.empty())
        setGeometry(this, objectTemplate->m_geometry);

    if (!objectTemplate->m_collisionMesh.empty())
    {
        ICollisionManager* manager = reinterpret_cast<ICollisionManager*>(
            classManager->getSingleton(std::string("CollisionManager")));
        const int collisionPart = objectTemplate->m_collisionPart;
        CollisionMeshRef mesh(manager->getCollisionMeshPart(
            objectTemplate->getCollisionMesh(), collisionPart));
        if (mesh)
            mesh->createMaterialMapping(objectTemplate);

        if (mesh && !Object::setComponent(IID_ICollisionMesh, mesh))
        {
            Debug(DEBUGTYPE_6, "Game/Objects/Base/SimpleObject.cpp", 160).getStream()
                << "Couldn't create collision mesh \""
                << objectTemplate->m_collisionMesh
                << "\" when creating object of template \""
                << objectTemplate->getName();
        }
    }

     
     
    const unsigned char physicsFlags = objectTemplate->m_physicsFlags;
    if (!(physicsFlags & 0x18u) && (physicsFlags & 0x04u) && !isDedicated())
    {
        geom::IDecalManager* const decalManager = static_cast<geom::IDecalManager*>(
            classManager->getSingleton(std::string("DecalManager")));
        m_decalObject = decalManager->createClient(this);
    }

    if (objectTemplate->m_animatedUVTranslation ||
        objectTemplate->m_animatedUVRotation ||
        objectTemplate->m_rotateAsAnimatedUV)
        Object::updateFlags(0x1000u, 0);
}

 
SimpleObject::~SimpleObject()
/* RECON: different 33:21964 33:39044 33:56979 */ {
    const SimpleObjectTemplate* objectTemplate =
        static_cast<const SimpleObjectTemplate*>(m_template);
    ::operator delete(m_animatedUV);
    if (m_decalObject)
    {
         
        geom::decal_object::release(m_decalObject);
        m_decalObject = 0;
    }

    if (m_aiObject)
    {
        if (Object::queryComponent(IID_IPortalPassing, IID_IPortalPassing))
            reinterpret_cast<IPortalManager*>(portalManager)
                ->unRegisterPortalPassingObject(this);
        else if (Object::queryComponent(IID_ISector, IID_ISector))
            reinterpret_cast<IPortalManager*>(portalManager)
                ->unRegisterSectorObject(this);
    }

    objectTemplate->removeResponsePhysicsComponent(this);
    objectTemplate->removePhysicsNodeComponent(this);
}

void SimpleObject::destroy(bool force) { Object::destroy(force); }

void SimpleObject::disableCachedObject()
/* RECON: different 33:24760 */ {
    char buffer[336];  // [CHOSEN, not recovered] unused buffer for stack size
    (void)buffer;

    if (m_aiObject)
    {
        setComponent(ai::IID_IAIObject, 0);
        if (queryComponent(IID_IPortalPassing, IID_IPortalPassing))
            reinterpret_cast<IPortalManager*>(portalManager)
                ->unRegisterPortalPassingObject(this);
        else if (queryComponent(IID_ISector, IID_ISector))
            reinterpret_cast<IPortalManager*>(portalManager)
                ->unRegisterSectorObject(this);
    }
    Object::disableCachedObject();
}

 
void SimpleObject::enableCachedObject()
/* RECON: different 33:30022 */ {
    if (!m_aiObject && !queryComponent(ai::IID_IWeapon, ai::IID_IWeapon))
    {
        aiObjectCreate();                         
        if (hfe::ai::g_aiInstance &&
            hfe::ai::aiInstance()->isBotsGame())
        {
            if (m_aiObject)
                static_cast<hfe::ai::IAIObject*>(m_aiObject)->init();

            if (!m_parent)
            {
                IBase* const portalMesh = getPortalMesh(this, 0);
                if (portalMesh && static_cast<geom::IPortalMesh*>(portalMesh)->getPortalCount())
                    reinterpret_cast<IPortalManager*>(portalManager)->registerSectorObject(this);
            }
        }
    }
    Object::enableCachedObject();
}

 
 
void SimpleObject::handleVisualUpdate(float, float)
/* RECON: different 33:54103 */ {
    const SimpleObjectTemplate* objectTemplate =
        static_cast<const SimpleObjectTemplate*>(m_template);

    if (objectTemplate->m_rotateAsAnimatedUV)
    {
        AnimatedUV* animated = m_animatedUV;
        if (!animated->m_rotateSource)
            animated->m_rotateSource = findObjectWithName(
                getRootParent(this), objectTemplate->m_rotateAsAnimatedUVObject);

        if (m_animatedUV->m_rotateSource)
        {
            Mat4 rotation = Mat4::getIdentity();
            const Vec3& position = getRelativePosition();

            float phase = 0.0f;
            const AnimatedUV* source = static_cast<SimpleObject*>(
                m_animatedUV->m_rotateSource)->m_animatedUV;
            if (source)
                phase = source->m_rotation;

            float degrees = phase / 6.2831855f * 360.0f;
            if (objectTemplate->m_rotateAsAnimatedUVReverse)
                degrees = -degrees;
            setRotateXDeg(rotation, degrees);

            rotation.m[12] = position.x;
            rotation.m[13] = position.y;
            rotation.m[14] = position.z;
            setRelativeTransformation(rotation);
        }
    }

    if (!objectTemplate->m_animatedUVTranslation && !objectTemplate->m_animatedUVRotation)
        return;

    IObject* root = getRootParent(this);
    if (!root)
        return;

    void* geometry = root->m_geometry;
    if (!geometry)
        return;

    const Vec3& position = getAbsolutePosition();
    AnimatedUV* animated = m_animatedUV;

    Vec3 delta(position.x - animated->m_lastPosition.x,
                  position.y - animated->m_lastPosition.y,
                  position.z - animated->m_lastPosition.z);
    const float negatedDistance =
        -std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    normalizeInPlace(delta);

    const Mat4& transform = getAbsoluteTransformation();
    float travel = negatedDistance *
                   (transform.m[8] * delta.x + transform.m[9] * delta.y +
                    transform.m[10] * delta.z);

    if (animated->m_firstSample)
    {
        animated->m_firstSample = false;
        travel = 0.0f;
    }

    if (objectTemplate->m_animatedUVTranslation)
    {
         
        if (objectTemplate->m_animatedUVTranslationSize.y != 0.0f)
        {
            const float step = travel / objectTemplate->m_animatedUVTranslationSize.y;
            animated->m_translation[1] = objectTemplate->m_animatedUVTranslationReverse
                                             ? animated->m_translation[1] - step
                                             : animated->m_translation[1] + step;
            animated->m_translation[1] += objectTemplate->m_animatedUVTranslationSpeed.y;
            wrapAnimatedUVValue(animated->m_translation[1],
                                objectTemplate->m_animatedUVTranslationMax.y);
        }

        if (objectTemplate->m_animatedUVTranslationSize.x != 0.0f)
        {
            const float step = travel / objectTemplate->m_animatedUVTranslationSize.x;
            animated->m_translation[0] = objectTemplate->m_animatedUVTranslationReverse
                                             ? animated->m_translation[0] - step
                                             : animated->m_translation[0] + step;
            animated->m_translation[0] += objectTemplate->m_animatedUVTranslationSpeed.x;
            wrapAnimatedUVValue(animated->m_translation[0],
                                objectTemplate->m_animatedUVTranslationMax.x);
        }

        setGeometryAnimatedUVTranslation(geometry,
                                         objectTemplate->m_animatedUVTranslationIndex,
                                         animated->m_translation[0],
                                         animated->m_translation[1]);
    }

    if (objectTemplate->m_animatedUVRotation)
    {
        const float step = travel /
                           (objectTemplate->m_animatedUVRotationRadius * 6.2831855f) * 6.2831855f;
        animated->m_rotation = objectTemplate->m_animatedUVRotationReverse
                                   ? animated->m_rotation - step
                                   : animated->m_rotation + step;

        while (animated->m_rotation > 6.2831855f) animated->m_rotation -= 6.2831855f;
        while (animated->m_rotation < 0.0f) animated->m_rotation += 6.2831855f;

        const float phase = animated->m_rotation;
        Mat4 rotation = Mat4::getIdentity();
#if DEDICATED && !defined(_MSC_VER)
        
         
        rotation.m[0] = ((float)(((cosf(phase))*((objectTemplate->m_animatedUVRotationScale.x)))));  
        rotation.m[1] = ((float)(((-sinf(phase))*((objectTemplate->m_animatedUVRotationScale.y)))));  
        rotation.m[4] = ((float)(((sinf(phase))*((objectTemplate->m_animatedUVRotationScale.x)))));  
        rotation.m[5] = ((float)(((cosf(phase))*((objectTemplate->m_animatedUVRotationScale.y)))));  
#elif !DEDICATED
         
        const float cosine = ((phase));
        const float sine = ((phase));
        rotation.m[0] = ((float)(((cosine)*(objectTemplate->m_animatedUVRotationScale.x))));
        rotation.m[1] = -((float)(((sine)*(objectTemplate->m_animatedUVRotationScale.y))));
        rotation.m[4] = ((float)(((sine)*(objectTemplate->m_animatedUVRotationScale.x))));
        rotation.m[5] = ((float)(((cosine)*(objectTemplate->m_animatedUVRotationScale.y))));
#else
        rotation.m[0] = std::cos(phase) * objectTemplate->m_animatedUVRotationScale.x;
        rotation.m[1] = -std::sin(phase) * objectTemplate->m_animatedUVRotationScale.y;
        rotation.m[4] = std::sin(phase) * objectTemplate->m_animatedUVRotationScale.x;
        rotation.m[5] = std::cos(phase) * objectTemplate->m_animatedUVRotationScale.y;
#endif

        setGeometryAnimatedUVRotation(geometry, objectTemplate->m_animatedUVRotationIndex,
                                      rotation);
    }

    const Vec3& updated = getAbsolutePosition();
    animated->m_lastPosition = updated;
}

void SimpleObject::handleUpdate(float deltaTime, unsigned int)
{
    const unsigned int flags = m_flags;
    if ((flags & 0x00400000u) != 0)
    {
        for (ComponentMap::iterator it = m_components.begin(); it != m_components.end(); ++it)
        {
            IObjectComponent* component = it->second.get();
            if (component)
                component->handleUpdate(deltaTime);
        }
    }
    if ((flags & 0x01000000u) != 0)
    {
        IResponsePhysics* const physics = static_cast<IResponsePhysics*>(m_responsePhysics);
        if (physics)
            physics->updateEffect(deltaTime);
    }
}

 
 
void SimpleObject::handleMessage(TemplateMessage message, IPlayer* player, bool flag)
/* RECON: different 33:22500 */ {
    if (m_radioGLComponent)
    {
#if !DEDICATED
         
         
        IRadioGLComp* const radio = static_cast<IRadioGLComp*>(m_radioGLComponent);
        IPlayer* const localPlayer = playerManager->getLocalHumanPlayer();
        if (!isDedicated() && localPlayer && gameLogic->getGameStatus() == GameStatus_Playing)
        {
            std::vector<IObject*> objects;
            PlayerControlTemplatePredicator predicator;
            getChilds(this, objects, &predicator, 0);                  
             
            if (!objects.empty() && objects.front())
            {
                const int localTeam = localPlayer->getTeam();
                IObject* const root = getRootParent(objects.front());
                IPlayerControlObject* const pco = static_cast<IPlayerControlObject*>(
                    root->queryInterface(IID_IPlayerControlObject));  
                if ((pco ? pco->getTeam() : 0) != localTeam)
                    return;
            }

            if (message == static_cast<TemplateMessage>(24) ||
                message == static_cast<TemplateMessage>(25))
            {
                IArmorGLComp* armor = 0;
                for (IObject* object = this; object; object = object->getParent())
                {
                    if (IObjectComponent* component = object->getArmorComponent())
                    {
                        armor = static_cast<IArmorGLComp*>(component);  
                        break;
                    }
                }
                if (armor)
                {
                    if (message == static_cast<TemplateMessage>(24) && armor->getStatus() == 1)
                        radio->playDestroyedMessage();                
                    else if (message == static_cast<TemplateMessage>(25) && armor->getStatus() == 0)
                        radio->playRepairedMessage();                 
                }
            }
        }
#else
        playerManager->getLocalHumanPlayer();
#endif
    }

    if (message == static_cast<TemplateMessage>(39) ||
        message == static_cast<TemplateMessage>(40))
    {
        for (ComponentMap::iterator it = m_components.begin();
             it != m_components.end(); ++it)
        {
            IObjectComponent* component = it->second.get();
            if (component)
                component->handleMessage(message, player, flag);
        }
    }
}

 
 
 
std::string SimpleObject::getArmorInfo()
/* RECON: different 33:24517 */ {
    IObjectComponent* armor = findSimpleObjectArmor(this);
    if (armor)
        return formatString("%.2f%s", static_cast<IArmorGLComp*>(armor)->getHitPoints(),
                            m_physicsNode
                                ? (static_cast<IPhysicsNode*>(m_physicsNode)->getIsSleeping()
                                       ? "*" : "")
                                : "");
    return std::string("");
}

int SimpleObject::getGeometryPart() const
{
    const SimpleObjectTemplate* objectTemplate =
        static_cast<const SimpleObjectTemplate*>(m_template);
    return objectTemplate->m_geometryPart;
}

int SimpleObject::getMaterial() const
{
    const SimpleObjectTemplate* objectTemplate =
        static_cast<const SimpleObjectTemplate*>(m_template);
    return objectTemplate->getMaterial();
}

void* SimpleObject::getDecalObject() const { return m_decalObject; }

 
 
void SimpleObject::aiObjectCreate()
/* RECON: different 33:54990 */ {
    if (hfe::ai::g_aiInstance &&
        hfe::ai::aiInstance()->isBotsGame())
    {
        aiObjectCreateWithInstance();             
    }
}

void SimpleObject::init()
/* RECON: different 33:47440 */ {
     
     
    Object::init();

    if (hfe::ai::g_aiInstance &&
        hfe::ai::aiInstance()->isBotsGame())
    {
        initAiObjectAndPortal();                  
    }
}

 

 
 

void SimpleObject::aiObjectCreateWithInstance()
/* RECON: unverified */ {
    const SimpleObjectTemplate* objectTemplate =
        static_cast<const SimpleObjectTemplate*>(m_template);

     
    if (!objectTemplate->m_aiTemplate.empty())
    {
         
         
        hfe::ai::AITemplate* const aiTemplate =
            hfe::ai::AITemplateManager::m_instance->getTemplate(objectTemplate->m_aiTemplate);
        if (aiTemplate)
        {
            hfe::ai::IAIObject* const aiObject = aiTemplate->createObject(0, this);
            setComponent(hfe::ai::IID_IAIObject, aiObject);                            
            aiObject->release();                                                       
        }
        else
        {
             
             
            hfe::ai::KitTemplateManager::m_instance->getTemplate(objectTemplate->m_aiTemplate);
        }
    }

    if (objectTemplate->m_isPortalPassing)
    {
        reinterpret_cast<IPortalManager*>(portalManager)
            ->registerPortalPassingObject(this, objectTemplate->m_portalPassingPosition);
    }
}



void SimpleObject::initAiObjectAndPortal()
/* RECON: unverified */ {
    if (!m_aiObject)
    {
        aiObjectCreate();

        if (m_aiObject)
            static_cast<hfe::ai::IAIObject*>(m_aiObject)->init();
    }


    if (!m_parent)
    {
        IBase* const portalMesh = getPortalMesh(this, 0);
        if (portalMesh && static_cast<geom::IPortalMesh*>(portalMesh)->getPortalCount())
        {
            reinterpret_cast<IPortalManager*>(portalManager)->registerSectorObject(this);
        }
    }
}


void SimpleObject::enableAiObjectAndPortal()
/* RECON: unverified */ {
    if (m_aiObject)
        static_cast<hfe::ai::IAIObject*>(m_aiObject)->init();

    if (!m_parent)
    {
        IBase* const portalMesh = getPortalMesh(this, 0);
        if (portalMesh && static_cast<geom::IPortalMesh*>(portalMesh)->getPortalCount())
        {
            reinterpret_cast<IPortalManager*>(portalManager)->registerSectorObject(this);
        }
    }
}

void SimpleObject::initNetworkableComp()
/* RECON: different 33:18206 */ {
    const SimpleObjectTemplate* objectTemplate =
        static_cast<const SimpleObjectTemplate*>(m_template);
    if (!objectTemplate)
        return;

    const std::string& networkableInfo = objectTemplate->getNetworkableInfo();
    if (networkableInfo.compare("") != 0)
        setNetworkableComp(this, CID_SimpleObjectNetworkable);
}

bool SimpleObject::handleCollision(IObject* other, const Vec3& first, const Vec3& second,
                                   const Vec3& third, int firstInt, int materialId,
                                   CollisionFaceInfo* firstFace, CollisionFaceInfo* secondFace)
{
    getRootParent(this);

    bool result = true;
    if (other)
    {
        Material* material = reinterpret_cast<MaterialManager*>(materialManager)
                                 ->getMaterialPtr(static_cast<unsigned int>(materialId));
        if (material && material->getIsBarbwire())
        {
            other->handleMessage(static_cast<TemplateMessage>(0), 0, false);
            result = false;
        }
    }

    IObjectComponent* armor = findSimpleObjectArmor(this);
    if (armor)
    {
        if (static_cast<IArmorGLComp*>(armor)->collision(firstInt, materialId, other))
        {
            if (queryInterface(IID_IProjectileObject))
            {
                gameLogic->handleCollisionForProjectile(this, other, first, second, third,
                                                        firstInt, materialId, firstFace, secondFace);
            }
            else
            {
                const Vec3 negated(-first.x, -first.y, -first.z);
                float scratch[76];
                (void)scratch;
                gameLogic->handleCollision(other, this, negated, second, third,
                                           materialId, firstInt, secondFace, firstFace);
            }
        }

        const Vec3& position = getAbsolutePosition();
        static_cast<IArmorGLComp*>(armor)->setLastCollisionHeight(position.y);
    }
    else if (queryInterface(IID_IProjectileObject))
    {
        gameLogic->handleCollisionForProjectile(this, other, first, second, third,
                                                firstInt, materialId, firstFace, secondFace);
    }

    return result;
}

 
void SimpleObject::purgePortalPassingObject()
{
    reinterpret_cast<IPortalManager*>(portalManager)->unRegisterPortalPassingObject(this);    
}

}  
}  
}  
