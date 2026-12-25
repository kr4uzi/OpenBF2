/* RECON: partial 33:1391 */ #line 1 "Game/Objects/Game/ObjectSpawner.cpp"
 

#include "ObjectSpawner.h"
#include "SpawnerDisplacementArithmetic.h"
#include "../../ObjectPhaseArithmetic.h"
#include "../ActiveObjectArithmetic.h"
#include "../../../IO/Stream/IStream.h"
#include <sstream>

#include "../../../Core/Ids.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"  
#include "../../../Core/SettingsRepostitory.h"       
#include "../../IGame.h"                             
#include "../../IGameLogic.h"                        
#include "../ObjectSpawnerTemplate.h"
#include "../ObjectLayoutAccess.h"                   
#include "../ObjectTemplate.h"                       
#include "../Base/SimpleObjectTemplate.h"
#include "../../../Physics/CollisionManager.h"       
#include "../../../Physics/ICollisionMesh.h"
#include "../../../Physics/IPhysicsNode.h"           
#include "../../../Scene/Object/ObjectManager.h"     
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Scene/Object/PlayerManager.h"     
#include "../../../Scene/Object/ObjectPredicator.h"   
#include "../../../Physics/HeightmapCluster.h"        
#include "../../../Math/LocalBoundingBox.h"           
#include "../../../Core/System.h"                     
#include "../../Utility/Vars.h"                       
#include "../Base/SimpleObject.h"                     
#include "../GameLogicComp/IArmorGLComp.h"            
#include "../IPlayer.h"                              
#include "../GameLogicComp/ArmorGLComp.h"             
#include "../GameLogicComp/ArmorGLCompTemplate.h"
#include "EngineBase.h"                               
#include <cmath>                                      

#include <cstdlib>
#include <string>

namespace dice {
namespace hfe {

extern IGameLogic* gameLogic;                        

namespace world {


 
 
ObjectSpawner::ObjectSpawner(const ObjectSpawnerTemplate* objectTemplate)
    : SimpleObject(objectTemplate)
/* RECON: different 33:43429 33:62104 */ {
    m_refCount = 1;                                   
    for (int i = 0; i < 3; ++i)                       
    {
        m_collisionMeshes[i].mesh  = 0;
        m_collisionMeshes[i].valid = true;
    }
    m_template = objectTemplate;                      
    m_controlPointId = objectTemplate->m_controlPointId;    
     
    m_lastSpawnedId = -1;                             
     
     
     
    m_spawnDelay = 0.0f;
     
    m_active = objectTemplate->m_activeOnStart;       
    m_team = static_cast<int>(objectTemplate->m_team);           
    m_teamOnStart = static_cast<int>(objectTemplate->m_team);    
     
    m_nrOfObjectToSpawn = objectTemplate->m_nrOfObjectToSpawn;   
    m_useButtonPressed = false;                       
    m_spawnOffset = objectTemplate->m_spawnOffset;    
    m_holdObject = objectTemplate->m_holdObject;      
    _bool1B1 = false;                                 
    m_visibleTeam = 1;                                
    m_blockedSpawnCount = 0;                                    

    if (!game->queryInterface(IID_IGameServer))
        return;

    Object::updateFlags(0x800u, 2u);
    m_effectOnSpawnTemplate =
        objectTemplateManager->getTemplate(objectTemplate->m_effectOnSpawn);    
    const unsigned int slots = objectTemplate->m_maxNrOfObjectSpawned;          
    m_spawnedObjectIds.resize(slots, 0);              
    m_timeToLive.resize(slots, 0.0f);
    for (unsigned int i = 0; i < slots; ++i)
    {
        m_spawnedObjectIds[i] = -1;
        m_timeToLive[i] = objectTemplate->m_timeToLive;                         
    }
    if (m_active)
    {
        if (objectTemplate->m_spawnDelayAtStart)                                
            calcSpawnDelay();
        else
            m_spawnDelay = -1.0f;                                               
    }
}

 
 
 
ObjectSpawner::~ObjectSpawner()
/* RECON: different 33:15809 33:21420 33:25461 */ {
    for (int i = 2; i >= 0; --i)
    {
        if (m_collisionMeshes[i].mesh)
            delete m_collisionMeshes[i].mesh;
    }
}

 
void ObjectSpawner::init()
/* RECON: unverified 33:32455 */ {
    SimpleObject::init();
    object_detail::LayoutAccess::createdOnLoad(this) = true;
    gameLogic->addObjectSpawner(this);
}
void ObjectSpawner::addRef()  { ++m_refCount; }
int  ObjectSpawner::getRef()  { return m_refCount; }

 
 
int  ObjectSpawner::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

 
 
void* ObjectSpawner::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)   return static_cast<IObject*>(const_cast<ObjectSpawner*>(this));
    if (iid == IID_IObject) return static_cast<IObject*>(const_cast<ObjectSpawner*>(this));
    if (iid == IID_ITeamObject || iid == IID_IObjectSpawner)
        return static_cast<IObjectSpawner*>(const_cast<ObjectSpawner*>(this));       
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<ObjectSpawner*>(this));  
    return 0;
}

namespace {
inline IPlayerControlObject* pcoOf(IObject* object)
/* RECON: unverified */ {
    for (IObject* o = object; o; o = o->getParent())
    {
        if (void* pco = o->queryInterface(IID_IPlayerControlObject))
            return static_cast<IPlayerControlObject*>(pco);
    }
    return 0;
}
}

 
 
 
 
 
void ObjectSpawner::destroy(bool force)
/* RECON: unverified 33:67109 */ {
    gameLogic->removeObjectSpawner(this);
    for (unsigned int i = 0; i < m_spawnedObjectIds.size(); ++i)    
    {
        const int id = m_spawnedObjectIds[i];
        if (id != -1)
        {
            IObject* spawned = objectManager->getObjectFromGrid(static_cast<unsigned int>(id));    
            if (spawned)
            {
                IPhysicsNode* node = static_cast<IPhysicsNode*>(
                    object_detail::LayoutAccess::physicsNode(spawned));
                if (node)
                    node->setIsAwake();
            }
        }
    }
    IObject* held = objectManager->getObjectFromGrid(static_cast<unsigned int>(m_lastSpawnedId));
    if (held)
    {
        IPlayerControlObject* pco = pcoOf(held);
        if (pco)
            pco->setObjectSpawnerHolding(false);    
    }
    SimpleObject::destroy(force);
}

 
 
void ObjectSpawner::setTeam(int team)
/* RECON: unverified 33:39791 */ {
    m_team = team;
    if (gameLogic->getGameStatus() == 3)              
    {
        m_teamOnStart = team;
        m_spawnDelay = -1.0f;
    }
}
void ObjectSpawner::setActive(bool active)
{
    const float pending = m_spawnDelay;
    m_active = active;
    if (pending != -1.0f)
        calcSpawnDelay();
}

 
void ObjectSpawner::reset()
{
    m_active = m_template->m_activeOnStart;           
    m_lastSpawnedId = -1;
    m_nrOfObjectToSpawn = m_template->m_nrOfObjectToSpawn;    
    m_holdObject = m_template->m_holdObject;          
    m_team = m_teamOnStart;
    updateFlags(0x800u, 2u);                          
    for (unsigned int i = 0; i < m_spawnedObjectIds.size(); ++i)    
    {
        m_spawnedObjectIds[i] = -1;
        m_timeToLive[i] = m_template->m_timeToLive;   
    }
    if (m_active == true)
    {
        if (m_template->m_spawnDelayAtStart)          
            calcSpawnDelay();
        else
            m_spawnDelay = -1.0f;
    }
}
void ObjectSpawner::setControledById(int id)
{
    if (m_controlPointId != id)
        m_controlPointId = id;
}

 
int ObjectSpawner::getTeam() { return m_team; }
bool ObjectSpawner::getActive() { return m_active; }
 
int  ObjectSpawner::getControledById()  { return m_controlPointId; }
void ObjectSpawner::setTeamOnStart(unsigned int team)
{
    m_teamOnStart = static_cast<int>(team);
    m_team = static_cast<int>(team);
}
 
int  ObjectSpawner::getTeamOnStart()    { return m_teamOnStart; }
void ObjectSpawner::setControlPointId(int id) { setControledById(id); }
int  ObjectSpawner::getControlPointId() { return m_controlPointId; }
void ObjectSpawner::setVisibleTeam(int team) { m_visibleTeam = team; }
int  ObjectSpawner::getVisibleTeam()    { return m_visibleTeam; }
void ObjectSpawner::setSpawnOffset(Vec3 offset) /* RECON: different 33:59829 */ { m_spawnOffset = offset; }

 
 
 
 
Vec3 ObjectSpawner::getSpawnOffset()    /* RECON: different 33:39564 */ { return m_spawnOffset; }

 
void ObjectSpawner::calcSpawnDelay()
/* RECON: different 33:66318 */ {
    playerManager->getNumberOfPlayers();              
    {
        std::string key("GSMaxNrOfPlayers");
        int maxPlayers = 16;
        settings->intGet(key, maxPlayers);    
    }
#if DEDICATED && !defined(_MSC_VER)
    m_spawnDelay = tick_arithmetic::spawnDelay(m_template->m_minSpawnDelay, m_template->m_maxSpawnDelay);
#else
    m_spawnDelay = m_template->m_minSpawnDelay
                 + (m_template->m_maxSpawnDelay - m_template->m_minSpawnDelay) * 0.0f;
#endif
}

 
 
 
 
 
 
ICollisionMesh* ObjectSpawner::getCollisionMesh(int  )
/* RECON: different 33:59626 */ {
    const int team = m_team;
    if (m_collisionMeshes[team].valid)
    {
        if (!collisionManager)
            std::abort();
        if (!m_collisionMeshes[team].mesh)
        {
            const IObjectTemplate* spawnTemplate = m_template->m_objectTemplates[team].resolved;
            std::string meshName;
            if (spawnTemplate)
                meshName = static_cast<const SimpleObjectTemplate*>(spawnTemplate)->getCollisionMesh();    
            m_collisionMeshes[m_team].mesh = collisionManager->getCollisionMeshPart(meshName, 0);    
            if (!m_collisionMeshes[m_team].mesh)
                m_collisionMeshes[m_team].valid = false;
        }
    }
    return m_collisionMeshes[m_team].mesh;
}

 
bool  ObjectSpawner::getHasUseButton()    /* RECON: different 33:19702 */ { return m_template->m_useButtonRadius > 0.0f; }
float ObjectSpawner::getUseButtonRadius()
{
    return static_cast<const ObjectSpawnerTemplate*>(getTemplate())->m_useButtonRadius;
}
int   ObjectSpawner::getLastSpawned() const { return m_lastSpawnedId; }
void  ObjectSpawner::dropSpawnedObject()  { m_holdObject = false; }
int   ObjectSpawner::getHoldObjectId()    { return m_holdObject ? m_lastSpawnedId : -1; }

 
namespace {
int*   const g_objectSpawnerDrawLines   = Vars::getInt("objectspawner-draw-lines", 0);         
int*   const g_objectSpawnerNumTries    = Vars::getInt("objectspawner-num-tries", 7);          
float* const g_objectSpawnerInnerCircle = Vars::getFloat("objectspawner-inner-circle", 0.3f);  

 
bool armorTemplateCanBeDestroyed(IArmorGLComp* armor)
/* RECON: unverified */ {
    return static_cast<ArmorGLComp*>(armor)->getTemplateForSpawner()->getCanBeDestroyed();
}

 
 
inline IArmorGLComp* armorOf(IObject* object)
/* RECON: unverified */ {
    for (IObject* o = object; o; o = o->getParent())
        if (IObjectComponent* comp = object_detail::LayoutAccess::armorComponent(o))
            return static_cast<IArmorGLComp*>(comp);
    return 0;
}

 

inline Vec3 V3(float x, float y, float z) /* RECON: unverified */ { Vec3 v; v.x = x; v.y = y; v.z = z; return v; }    

inline float distanceBetween(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return sqrtf(dz * dz + dy * dy + dx * dx);
}
}  

extern IBase* heightmapCluster;                    

 
int count = 0;

 
 
void getEngineFromChildsAndSiblings(IObject* object, IObject*& out)
{
    while (object)
    {
        if (object->getTemplate()->getClassID() == CID_EngineTemplate)
        {
            out = object;
            return;
        }
        getEngineFromChildsAndSiblings(object->getSibling(), out);    
        if (out)
            return;
        object = object->getChild();                              
    }
}

 
 
void ObjectSpawner::handleUpdate(float dt, unsigned int)
/* RECON: different 33:16270 */ {
    if (!game->queryInterface(IID_IGameServer))
        return;
    if (!m_active)                                        
        return;
    if (!m_nrOfObjectToSpawn)                             
        return;

    bool firstEmptySlot = true;
    for (unsigned int i = 0; i < m_spawnedObjectIds.size(); ++i)
    {
        const ObjectSpawnerTemplate* t = m_template;
        if (t->m_byte1C2)                                 
            continue;
        if (t->m_objectTemplates[m_team].name.empty() || !t->m_objectTemplates[m_team].resolved)
            continue;

        if (m_spawnedObjectIds[i] != -1)
        {
             
            if (t->m_maxSpawnDelay == -1.0f || t->m_minSpawnDelay == -1.0f)    
                return;                                   
            IObject* object = objectManager->getObjectFromGrid(m_spawnedObjectIds[i]);
            if (!object)
            {
                m_spawnedObjectIds[i] = -1;
            }
            else
            {
                IArmorGLComp* armor = armorOf(object);
                if (armor && armor->isDestroyed())
                    m_spawnedObjectIds[i] = -1;
            }
            continue;
        }

         
        if (!firstEmptySlot)
            continue;
        if (m_spawnDelay <= 0.0f)                         
        {
            if (m_lastSpawnedId != -1)
            {
                IObject* last = objectManager->getObjectFromGrid(m_lastSpawnedId);
                if (last)
                {
                    IArmorGLComp* armor = armorOf(last);
                    if (armor && armor->isDestroyed())
                    {
                        const float distance = fabsf(distanceBetween(last->getAbsolutePosition(),
                                                                     getAbsolutePosition()));
                        if (t->m_radius > distance)       
                            game->destroyObject(last);    
                    }
                }
            }
            if (!getHasUseButton() || (getHasUseButton() && m_useButtonPressed))
            {
                const int id = spawnObject();
                m_spawnedObjectIds[i] = id;
                m_lastSpawnedId = id;
                if (id == -1)
                    m_spawnDelay = 1.0f;
            }
        }
        else if (m_lastSpawnedId == -1)
        {
            m_spawnDelay -= dt;
        }
        else
        {
            IObject* last = objectManager->getObjectFromGrid(m_lastSpawnedId);
            if (!last)
            {
                m_lastSpawnedId = -1;
                m_spawnDelay -= dt;
            }
            else
            {
                IArmorGLComp* armor = armorOf(last);
                if (armor && armor->isDestroyed())
                {
                    m_spawnDelay -= dt;
                }
                else
                {
                    const float distance = fabsf(distanceBetween(last->getAbsolutePosition(),
                                                                 getAbsolutePosition()));
                    if (distance > m_template->m_radius)      
                        m_spawnDelay -= dt;
                }
            }
        }
        firstEmptySlot = false;
    }

     
    if (m_holdObject)                                     
    {
        IObject* held = objectManager->getObjectFromGrid(m_lastSpawnedId);
        if (held)
        {
            IArmorGLComp* armor = armorOf(held);
            bool release = false;
            if (armor && armor->isDestroyed())
                release = true;
            else
            {
                IObject* engine = 0;
                getEngineFromChildsAndSiblings(held, engine);
                 
                 
                 
                if (!engine || fabsf(static_cast<EngineBase*>(engine)->m_input) >= 0.1f)
                    release = true;
            }
            if (release)
                m_holdObject = false;
            else
            {
                IObject* root = getRootParent(this);
                Vec3 speed = V3(0.0f, 0.0f, 0.0f);
                if (root)
                {
                    IPhysicsNode* rootNode = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(root));
                    if (rootNode)
                        speed = rootNode->getTangentSpeed(held->getAbsolutePosition());    
                }
                if (IPhysicsNode* node = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(held)))
                {
                    node->reset(true);                    
                    node->setPositionalSpeed(speed);      
                }
                Mat4 transform = getAbsoluteTransformation();           
                transform.m[12] += m_spawnOffset.x;                     
                transform.m[13] += m_spawnOffset.y;
                transform.m[14] += m_spawnOffset.z;
                held->setAbsoluteTransformation(transform);             
                if (root)
                {
                    if (IPlayerControlObject* rootPco = pcoOf(root))
                        static_cast<SimpleObject*>(held)->m_replicationState =
                            static_cast<unsigned char>(rootPco->getTeam());    
                }
            }
            if (!m_holdObject)
            {
                 
                IObject* root = getRootParent(this);
                Vec3 speed = V3(0.0f, 0.0f, 0.0f);
                if (root)
                {
                    IPhysicsNode* rootNode = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(root));
                    if (rootNode)
                        speed = rootNode->getTangentSpeed(held->getAbsolutePosition());
                }
                if (IPhysicsNode* node = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(held)))
                {
                    node->setSleepiness(0);               
                    node->setPositionalSpeed(speed);      
                }
                if (IPlayerControlObject* heldPco = pcoOf(held))
                {
                    heldPco->setObjectSpawnerHolding(false);    
                    static_cast<SimpleObject*>(held)->m_replicationState = 0;    
                }
            }
        }
    }
    m_useButtonPressed = false;                           
}

 
 
 
int ObjectSpawner::spawnObject()
/* RECON: different 33:35493 */ {
    const int team = m_team;                                      
    const ObjectSpawnerTemplate* t = m_template;                  
    if (t->m_objectTemplates[team].name.empty())
        return -1;
    const IObjectTemplate* spawnTemplate = t->m_objectTemplates[team].resolved;
    const int vehicleTeam = t->m_teamOnVehicle ? team : 0;        
    int spawnedId = -1;

    std::vector<IObject*> blocking;
    ICollisionMesh* mesh = getCollisionMesh(team);
    if (mesh)
    {
        Mat4 transform = getAbsoluteTransformation();             
#if DEDICATED && !defined(_MSC_VER)
        transform.m[12] = ((float)((((m_spawnOffset.x))+((transform.m[12])))));
        transform.m[13] = ((float)((((m_spawnOffset.y))+((transform.m[13])))));
        transform.m[14] = ((float)((((m_spawnOffset.z))+((transform.m[14])))));
        Vec3 position = V3(transform.m[12],transform.m[13],transform.m[14]);
#else
        Vec3 position = V3(transform.m[12] + m_spawnOffset.x,
                      transform.m[13] + m_spawnOffset.y,
                      transform.m[14] + m_spawnOffset.z);
#endif
        Vec3 snapped = V3(0.0f, 0.0f, 0.0f);
        if (getSnappedPosition(snapped))
        {
            position = snapped;
#if DEDICATED && !defined(_MSC_VER)
            transform.m[12]=snapped.x; transform.m[13]=snapped.y; transform.m[14]=snapped.z;
#endif
        }

        ObjectInterfacePredicator pcoPredicator(0x100u, IID_IPlayerControlObject);
        std::vector<IObject*> found;
        objectManager->getObjectsFromGrid(position, 10.0f, found, &pcoPredicator);    
        for (unsigned int i = 0; i < found.size(); ++i)
        {
            if (!checkIfObjectIntersects(mesh, transform, found[i]))
                continue;
            IPlayerControlObject* pco = static_cast<IPlayerControlObject*>(
                found[i]->queryInterface(IID_IPlayerControlObject));
            if (!pco)
                continue;
            if (pco->isOccupied())                                
                return -1;
            blocking.push_back(found[i]);
        }
    }

    if (!blocking.empty())
    {
        if (m_blockedSpawnCount <= 4)
        {
            ++m_blockedSpawnCount;                                          
        }
        else
        {
            ObjectInterfacePredicator soldierPredicator(0x100u, IID_ISoldier);
            std::vector<IObject*> soldiers;
            objectManager->getObjectsFromGrid(getAbsolutePosition(), 7.0f, soldiers, &soldierPredicator);
            if (soldiers.empty())
            {
                for (unsigned int i = 0; i < blocking.size(); ++i)
                    game->destroyObject(blocking[i]);             
            }
        }
        return -1;
    }

    m_blockedSpawnCount = 0;
    float rz = 0.0f, rx = 0.0f, ry = 0.0f;
    getRotationZXY(getAbsoluteTransformation(), rz, rx, ry);
    const Vec3 rotation = V3(-ry, -rx, -rz);
    const Vec3& here = getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
    const Vec3 position = active_object_arithmetic::offset(m_spawnOffset,here);
#else
    const Vec3 position = V3(m_spawnOffset.x + here.x, m_spawnOffset.y + here.y, m_spawnOffset.z + here.z);
#endif
    IObject* object = gameLogic->spawnObject(spawnTemplate, position, rotation, vehicleTeam);    
    if (object)
    {
        playEffectOnObjectSpawner();
        if (object->getFlags() & 8u)
            snapSpawnedObject(object);
        IArmorGLComp* armor = armorOf(object);
        if (!armor || armorTemplateCanBeDestroyed(armor))
            moveIntersectingSoldiers(object);
        if (m_nrOfObjectToSpawn > 0)                              
        {
            if (--m_nrOfObjectToSpawn == 0)
                updateFlags(0, 0x800);                            
        }
        spawnedId = static_cast<int>(object->getObjectId());      
        calcSpawnDelay();
        if (IPlayerControlObject* pco = pcoOf(object))
        {
            pco->setObjectSpawnerId(static_cast<int>(getObjectId()));    
            pco->setTimeToLiveUnused(t->m_timeToLive);            
#if DEDICATED && !defined(_MSC_VER)
            pco->setTimeSpawned(((float)((g_system->getExactTime()))));
#else
            pco->setTimeSpawned(static_cast<float>(g_system->getExactTime()));  
#endif
            if (t->m_holdObject)                                  
            {
                pco->setObjectSpawnerHolding(true);               
                if (IObject* root = getRootParent(this))
                {
                    if (IPlayerControlObject* rootPco = pcoOf(root))
                        static_cast<SimpleObject*>(object)->m_replicationState =
                            static_cast<unsigned char>(rootPco->getTeam());    
                }
            }
        }
    }
    m_holdObject = t->m_holdObject;                               
    return spawnedId;
}

 
 
void ObjectSpawner::playEffectOnObjectSpawner()
/* RECON: different 33:58511 */ {
    if (!m_effectOnSpawnTemplate)                                 
        return;
    const Vec3 up = V3(0.0f, 1.0f, 0.0f);
    gameLogic->playEffect(getAbsolutePosition(), m_effectOnSpawnTemplate, up);    
}

 
 
 
 
 
 
bool ObjectSpawner::getSnappedPosition(Vec3& out)
/* RECON: different 33:56072 */ {
    Mat4 transform = getAbsoluteTransformation();                 
#if DEDICATED && !defined(_MSC_VER)
    transform.m[12]=((float)((((m_spawnOffset.x))+((transform.m[12])))));
    transform.m[13]=((float)((((m_spawnOffset.y))+((transform.m[13])))));
    transform.m[14]=((float)((((m_spawnOffset.z))+((transform.m[14])))));
    ICollisionMesh* mesh = getCollisionMesh(m_team);
#else
    transform.m[12] += m_spawnOffset.x;
    transform.m[13] += m_spawnOffset.y;
    transform.m[14] += m_spawnOffset.z;
    ICollisionMesh* mesh = getCollisionMesh(0);
#endif
    if (!mesh)
        return false;

    const LocalBoundingBox* box = static_cast<const LocalBoundingBox*>(mesh->getBoundingBox(1));    
    const Vec3 up = V3(transform.m[4], transform.m[5], transform.m[6]);
#if DEDICATED && !defined(_MSC_VER)
    const Vec3 top=active_object_arithmetic::scale(up,box->m_max.y);
    const Vec3 bottom=active_object_arithmetic::scale(up,box->m_min.y);
#else
    const Vec3 top = V3(up.x * box->m_max.y, up.y * box->m_max.y, up.z * box->m_max.y);
    const Vec3 bottom = V3(up.x * box->m_min.y, up.y * box->m_min.y, up.z * box->m_min.y);
#endif

    ObjectFlagPredicatorEx predicator(0x1000100u, 8u);
    IObject* hitObject = 0;
    Vec3 hitPoint = V3(0.0f, 0.0f, 0.0f);
    Vec3 hitNormal = V3(0.0f, 0.0f, 0.0f);
    int hitPart = 0;
#if DEDICATED && !defined(_MSC_VER)
    const Vec3 start=active_object_arithmetic::offset(top,V3(transform.m[12],transform.m[13],transform.m[14]));
    const Vec3 direction=active_object_arithmetic::difference(bottom,top);
#else
    const Vec3 start = V3(top.x + transform.m[12], top.y + transform.m[13], top.z + transform.m[14]);
    const Vec3 direction = V3(bottom.x - top.x, bottom.y - top.y, bottom.z - top.z);
#endif
    objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart, start, direction,
                                 &predicator, true, false, false, true, 0);    
    if (hitObject)
    {
#if DEDICATED && !defined(_MSC_VER)
        out=active_object_arithmetic::difference(hitPoint,bottom);
#else
        out.x = hitPoint.x - bottom.x;
        out.y = hitPoint.y - bottom.y;
        out.z = hitPoint.z - bottom.z;
#endif
        return true;
    }
#if DEDICATED && !defined(_MSC_VER)
     
    const float height = reinterpret_cast<IHeightmapCluster*>(heightmapCluster)
                             ->getHeightInWorldCoords(transform.m[12], transform.m[14]);
    if (!(((-bottom.y))>((((transform.m[13]))-(height)))))
#else
    const float height = reinterpret_cast<IHeightmapCluster*>(heightmapCluster)
                             ->getHeightInWorldCoords(transform.m[12], transform.m[14]);    
    if (-bottom.y <= transform.m[13] - height)
#endif
        return false;
    out.x = transform.m[12];
#if DEDICATED && !defined(_MSC_VER)
    out.y = ((float)(((height)-((bottom.y)))));  
#else
    out.y = height - bottom.y;
#endif
    out.z = transform.m[14];
    return true;
}

 
 
 
 
void ObjectSpawner::snapSpawnedObject(IObject* object)
/* RECON: different 33:62449 */ {
    if (!object)
        return;
    if (!object_detail::LayoutAccess::collisionMesh(object))      
        return;
#if DEDICATED && !defined(_MSC_VER)
    const Mat4 transform = object->getAbsoluteTransformation();
#else
    const Mat4& transform = object->getAbsoluteTransformation();
#endif
    const LocalBoundingBox* box = object->getFullBoundingBox();   
    const Vec3 up = V3(transform.m[4], transform.m[5], transform.m[6]);
#if DEDICATED && !defined(_MSC_VER)
    const Vec3 top=active_object_arithmetic::scale(up,box->m_max.y);
    box=object->getFullBoundingBox();
    const Vec3 bottom=active_object_arithmetic::scale(up,box->m_min.y);
#else
    const Vec3 top = V3(up.x * box->m_max.y, up.y * box->m_max.y, up.z * box->m_max.y);
    const Vec3 bottom = V3(up.x * box->m_min.y, up.y * box->m_min.y, up.z * box->m_min.y);
#endif

    ObjectIgnorePredicator predicator(0x100u, object);
    IObject* hitObject = 0;
    Vec3 hitPoint = V3(0.0f, 0.0f, 0.0f);
    Vec3 hitNormal = V3(0.0f, 0.0f, 0.0f);
    int hitPart = 0;
#if DEDICATED && !defined(_MSC_VER)
    const Vec3 start=active_object_arithmetic::offset(top,V3(transform.m[12],transform.m[13],transform.m[14]));
    const Vec3 direction=active_object_arithmetic::difference(bottom,top);
#else
    const Vec3 start = V3(top.x + transform.m[12], top.y + transform.m[13], top.z + transform.m[14]);
    const Vec3 direction = V3(bottom.x - top.x, bottom.y - top.y, bottom.z - top.z);
#endif
    objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart, start, direction,
                                 &predicator, true, false, false, true, 0);    
    if (hitObject)
    {
#if DEDICATED && !defined(_MSC_VER)
        object->setAbsolutePosition(active_object_arithmetic::difference(hitPoint,bottom));
#else
        object->setAbsolutePosition(V3(hitPoint.x - bottom.x, hitPoint.y - bottom.y, hitPoint.z - bottom.z));
#endif
        return;
    }
#if DEDICATED && !defined(_MSC_VER)
     
    const float height = reinterpret_cast<IHeightmapCluster*>(heightmapCluster)
                             ->getHeightInWorldCoords(transform.m[12], transform.m[14]);
    if (!(((-bottom.y))>((((transform.m[13]))-(height)))))
#else
    const float height = reinterpret_cast<IHeightmapCluster*>(heightmapCluster)
                             ->getHeightInWorldCoords(transform.m[12], transform.m[14]);
    if (-bottom.y <= transform.m[13] - height)
#endif
        return;
#if DEDICATED && !defined(_MSC_VER)
    object->setAbsolutePosition(V3(transform.m[12],
        ((float)(((height)-((bottom.y))))), transform.m[14]));
#else
    object->setAbsolutePosition(V3(transform.m[12], height - bottom.y, transform.m[14]));
#endif
}

 
 
void ObjectSpawner::moveIntersectingSoldiers(IObject* object)
/* RECON: different 33:53092 */ {
#if DEDICATED && !defined(_MSC_VER)
#include "SpawnerDisplacement.inl"
#else
    IPlayerControlObject* objectPco = pcoOf(object);
    ObjectInterfacePredicator soldierPredicator(0x100u, IID_ISoldier);
    std::vector<IObject*> soldiers;
    const float radius = object->getPhysicBoundingRadius();       
    objectManager->getObjectsFromGrid(object->getAbsolutePosition(), radius, soldiers, &soldierPredicator);

    for (unsigned int i = 0; i < soldiers.size(); ++i)
    {
        IObject* soldier = soldiers[i];
        const float innerRadius = object->getPhysicBoundingRadius() * *g_objectSpawnerInnerCircle;
        Vec3 objectPos = object->getAbsolutePosition();
        Vec3 soldierPos = soldier->getAbsolutePosition();
        Vec3 delta = V3(soldierPos.x - objectPos.x, soldierPos.y - objectPos.y, soldierPos.z - objectPos.z);
        const float distance = sqrtf(delta.z * delta.z + delta.y * delta.y + delta.x * delta.x);
        if (innerRadius > distance)
        {
            delta.y = 0.0f;
            const float lengthSq = delta.z * delta.z + delta.x * delta.x;
            if (fabsf(lengthSq - 1.0f) >= 1.1920929e-7f)       
            {
                if (fabsf(lengthSq) >= 1.1920929e-7f)
                {
                    const float inv = 1.0f / sqrtf(lengthSq);
                    delta.x *= inv; delta.y *= inv; delta.z *= inv;
                }
                else
                {
                    delta.x = 0.0f; delta.z = 0.0f;
                }
            }
            const float push = innerRadius - distance;
            const Vec3& p = soldier->getAbsolutePosition();
            soldier->setAbsolutePosition(V3(delta.x * push + p.x, delta.y * push + p.y, delta.z * push + p.z));
            if (*g_objectSpawnerDrawLines)
            {
                soldier->getAbsolutePosition();
                ++count;
            }
        }

         
        soldierPos = soldier->getAbsolutePosition();
        objectPos = object->getAbsolutePosition();
        Vec3 direction = V3(soldierPos.x - objectPos.x, 0.0f, soldierPos.z - objectPos.z);
        const float remaining = (object->getPhysicBoundingRadius() + 0.5f)
                              - sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
        {
            const float lengthSq = direction.z * direction.z + direction.y * direction.y + direction.x * direction.x;
            if (fabsf(lengthSq - 1.0f) >= 1.1920929e-7f)
            {
                if (fabsf(lengthSq) >= 1.1920929e-7f)
                {
                    const float inv = 1.0f / sqrtf(lengthSq);
                    direction.x *= inv; direction.y *= inv; direction.z *= inv;
                }
                else
                {
                    direction.x = direction.y = direction.z = 0.0f;
                }
            }
        }
        const Vec3 startPos = soldierPos;                         
        Vec3 stepped = startPos;
        bool intersects = checkIfObjectIntersectsSoldier(object, soldier, true);
        for (int attempt = 1; attempt <= *g_objectSpawnerNumTries && intersects; ++attempt)
        {
            const float along = remaining / (float)*g_objectSpawnerNumTries * (float)attempt;
            stepped = V3(direction.x * along + startPos.x, direction.y * along + startPos.y,
                           direction.z * along + startPos.z);
            if (*g_objectSpawnerDrawLines)
            {
                soldier->getAbsolutePosition();
                ++count;
            }
            soldier->setAbsolutePosition(stepped);
            intersects = checkIfObjectIntersectsSoldier(object, soldier, true);
        }

        const Vec3& now = soldier->getAbsolutePosition();
        const bool unmoved = fabsf(startPos.x - now.x) <= 1.1920929e-7f
                          && fabsf(startPos.y - now.y) <= 1.1920929e-7f
                          && fabsf(startPos.z - now.z) <= 1.1920929e-7f;
        bool rayHit = false;
        if (!unmoved)
        {
            rayHit = checkIfRayHitAnyObject(object->getAbsolutePosition(), soldier->getAbsolutePosition(),
                                            object, true) != 0;
        }
        if (objectPco && (intersects || rayHit))
        {
            IPlayerControlObject* soldierPco = pcoOf(soldier);
            IPlayer* occupant = soldierPco ? soldierPco->getOccupingPlayer() : 0;    
            IObject* occupantVehicle = occupant ? occupant->getVehicle() : 0;          
            if (!occupant || occupantVehicle == occupant->getVehicle())     
            {
                Vec3 exitPosition = V3(0.0f, 0.0f, 0.0f);
                if (objectPco->isAllowedToExit())                 
                    objectPco->getAltExitPosition(exitPosition);  
                else
                    objectPco->getExitPosition(exitPosition);     
                soldier->setAbsolutePosition(exitPosition);
            }
        }
        if (IPhysicsNode* node = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(soldier)))
            node->reset(true);                                    
    }
#endif
}

 
static int stub_42(int*) /* RECON: stub 33:66318 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; stub_42(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_42(a); } return x+y+z; }  
bool ObjectSpawner::makeScript(io::IStream* stream)
{
    if (!Object::makeScript(stream)) return false;
    std::ostringstream out;
    if (m_controlPointId != -1) out << "Object.setControlPointId " << m_controlPointId << std::endl;
    if (m_team) out << "Object.setTeam " << static_cast<unsigned int>(m_teamOnStart) << std::endl;
    const std::string text = out.str();
    stream->write(text.c_str(), static_cast<unsigned int>(text.size()));
    return true;
}

}  
}  
}  
/* RECON: missing 33:10485 dice::hfe::world::ObjectSpawnerTemplate::setRadius */
/* RECON: missing 33:10899 dice::hfe::world::ObjectSpawnerTemplate::release */
/* RECON: missing 33:11156 dice::hfe::world::ObjectSpawnerTemplate::~ObjectSpawnerTemplate */
/* RECON: missing 33:12457 dice::hfe::world::ObjectSpawnerTemplate::getDistance */
/* RECON: missing 33:14588 dice::hfe::world::ObjectSpawnerTemplate::getNrOfObjectToSpawn */
/* RECON: missing 33:15323 dice::hfe::world::ObjectSpawnerTemplate::addRef */
/* RECON: missing 33:16924 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate13setTimeToLiveEf */
/* RECON: missing 33:18230 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate14setSpawnOffsetENS0_4Vec3E */
/* RECON: missing 33:19285 _ZThn8_N4dice3hfe5world21ObjectSpawnerTemplate7releaseEv */
/* RECON: missing 33:19557 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate20getNrOfObjectToSpawnEv */
/* RECON: missing 33:20215 _ZThn48_NK4dice3hfe5world21ObjectSpawnerTemplate14queryInterfaceEj */
/* RECON: missing 33:21359 _ZThn356_NK4dice3hfe5world21ObjectSpawnerTemplate14queryInterfaceEj */
/* RECON: missing 33:22220 dice::hfe::world::ObjectSpawnerTemplate::setDistance */
/* RECON: missing 33:24319 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate6addRefEv */
/* RECON: missing 33:25378 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate16setMinSpawnDelayEf */
/* RECON: missing 33:25564 dice::hfe::world::ObjectSpawnerTemplate::setUseButtonRadius */
/* RECON: missing 33:26232 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate23setMaxNrOfObjectSpawnedEj */
/* RECON: missing 33:26352 dice::hfe::world::ObjectSpawnerTemplate::setMaxSpawnDelay */
/* RECON: missing 33:27382 dice::hfe::world::ObjectSpawnerTemplate::setTeamOnVehicle */
/* RECON: missing 33:27857 dice::hfe::world::ObjectSpawnerTemplate::getSpawnDelayAtStart */
/* RECON: missing 33:28200 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate20getSpawnDelayAtStartEv */
/* RECON: missing 33:28612 dice::hfe::world::ObjectSpawnerTemplate::getTeam */
/* RECON: missing 33:28968 dice::hfe::world::ObjectSpawnerTemplate::~ObjectSpawnerTemplate */
/* RECON: missing 33:31425 dice::hfe::world::ObjectSpawnerTemplate::setDamageWhenLost */
/* RECON: missing 33:31544 dice::hfe::world::ObjectSpawnerTemplate::getRadius */
/* RECON: missing 33:32812 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate10spawnDelayEf */
/* RECON: missing 33:32874 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate17setDamageWhenLostEf */
/* RECON: missing 33:33747 _ZThn48_N4dice3hfe5world21ObjectSpawnerTemplate6addRefEv */
/* RECON: missing 33:33779 dice::hfe::world::ObjectSpawnerTemplate::getRef */
/* RECON: missing 33:34057 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate13setHoldObjectEb */
/* RECON: missing 33:35310 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate7setTeamEj */
/* RECON: missing 33:35332 dice::hfe::world::ObjectSpawnerTemplate::getTeamOnVehicle */
/* RECON: missing 33:37078 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate20setNrOfObjectToSpawnEi */
/* RECON: missing 33:37458 dice::hfe::world::ObjectSpawnerTemplate::queryInterface */
/* RECON: missing 33:37513 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate18getUseButtonRadiusEv */
/* RECON: missing 33:37527 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate20setSpawnDelayAtStartEb */
/* RECON: missing 33:37683 dice::hfe::world::ObjectSpawnerTemplate::setMinSpawnDelay */
/* RECON: missing 33:37763 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate23getMaxNrOfObjectSpawnedEv */
/* RECON: missing 33:38273 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate13getHoldObjectEv */
/* RECON: missing 33:39085 _ZThn8_NK4dice3hfe5world21ObjectSpawnerTemplate14queryInterfaceEj */
/* RECON: missing 33:39355 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate16getMaxSpawnDelayEv */
/* RECON: missing 33:39680 dice::hfe::world::ObjectSpawnerTemplate::createObject */
/* RECON: missing 33:39881 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate16setMaxSpawnDelayEf */
/* RECON: missing 33:40253 dice::hfe::world::ObjectSpawnerTemplate::setObjectTemplate */
/* RECON: missing 33:41444 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate17setObjectTemplateEjSs */
/* RECON: missing 33:43205 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate17getDamageWhenLostEv */
/* RECON: missing 33:44938 dice::hfe::world::ObjectSpawnerTemplate::getDamageWhenLost */
/* RECON: missing 33:45050 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate11getDistanceEv */
/* RECON: missing 33:45942 _ZThn48_N4dice3hfe5world21ObjectSpawnerTemplate6getRefEv */
/* RECON: missing 33:46158 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate7getTeamEv */
/* RECON: missing 33:46573 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate13setSpawnDelayEf */
/* RECON: missing 33:46676 dice::hfe::world::ObjectSpawnerTemplate::setHoldObject */
/* RECON: missing 33:46940 _ZThn356_NK4dice3hfe5world21ObjectSpawnerTemplate17getObjectTemplateEj */
/* RECON: missing 33:46948 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate16getActiveOnStartEv */
/* RECON: missing 33:47201 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate9getRadiusEv */
/* RECON: missing 33:49392 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate13getTimeToLiveEv */
/* RECON: missing 33:49598 dice::hfe::world::ObjectSpawnerTemplate::setMaxNrOfObjectSpawned */
/* RECON: missing 33:50359 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate7releaseEv */
/* RECON: missing 33:50360 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate9setRadiusEf */
/* RECON: missing 33:50868 dice::hfe::world::ObjectSpawnerTemplate::setSpawnOffset */
/* RECON: missing 33:51384 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate16getMinSpawnDelayEv */
/* RECON: missing 33:51387 dice::hfe::world::ObjectSpawnerTemplate::getMaxNrOfObjectSpawned */
/* RECON: missing 33:51462 dice::hfe::world::ObjectSpawnerTemplate::getMinSpawnDelay */
/* RECON: missing 33:51963 dice::hfe::world::ObjectSpawnerTemplate::setTeam */
/* RECON: missing 33:52412 dice::hfe::world::ObjectSpawnerTemplate::getTimeToLive */
/* RECON: missing 33:52452 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate17setObjectTemplateESs */
/* RECON: missing 33:54908 _ZThn8_N4dice3hfe5world21ObjectSpawnerTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:55522 dice::hfe::world::ObjectSpawnerTemplate::spawnDelay */
/* RECON: missing 33:55759 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate18setUseButtonRadiusEf */
/* RECON: missing 33:55815 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate16getTeamOnVehicleEv */
/* RECON: missing 33:55841 dice::hfe::world::ObjectSpawnerTemplate::getEffectOnSpawn */
/* RECON: missing 33:58044 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate16setTeamOnVehicleEb */
/* RECON: missing 33:59692 dice::hfe::world::ObjectSpawnerTemplate::getHoldObject */
/* RECON: missing 33:59960 _ZThn8_N4dice3hfe5world21ObjectSpawnerTemplate6addRefEv */
/* RECON: missing 33:60434 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate6getRefEv */
/* RECON: missing 33:60809 _ZThn48_N4dice3hfe5world21ObjectSpawnerTemplate7releaseEv */
/* RECON: missing 33:61097 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate16getEffectOnSpawnEv */
/* RECON: missing 33:61338 _ZThn356_NK4dice3hfe5world21ObjectSpawnerTemplate17getObjectTemplateEv */
/* RECON: missing 33:61488 dice::hfe::world::ObjectSpawnerTemplate::setEffectOnSpawn */
/* RECON: missing 33:63014 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate14getSpawnOffsetEv */
/* RECON: missing 33:63163 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate11setDistanceEf */
/* RECON: missing 33:63249 dice::hfe::world::ObjectSpawnerTemplate::getUseButtonRadius */
/* RECON: missing 33:63345 dice::hfe::world::ObjectSpawnerTemplate::getMaxSpawnDelay */
/* RECON: missing 33:63500 dice::hfe::world::ObjectSpawnerTemplate::setSpawnDelay */
/* RECON: missing 33:63723 dice::hfe::world::ObjectSpawnerTemplate::setTimeToLive */
/* RECON: missing 33:63908 _ZThn8_N4dice3hfe5world21ObjectSpawnerTemplate6getRefEv */
/* RECON: missing 33:64128 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate16setEffectOnSpawnESs */
/* RECON: missing 33:64457 dice::hfe::world::ObjectSpawnerTemplate::setNrOfObjectToSpawn */
/* RECON: missing 33:64711 dice::hfe::world::ObjectSpawnerTemplate::getClassID */
/* RECON: missing 33:64713 _ZThn356_N4dice3hfe5world21ObjectSpawnerTemplate16setActiveOnStartEb */
/* RECON: missing 33:64942 dice::hfe::world::ObjectSpawnerTemplate::queryImplementation */
/* RECON: missing 33:65440 dice::hfe::world::ObjectSpawnerTemplate::getSpawnOffset */
/* RECON: missing 33:67106 dice::hfe::world::ObjectSpawnerTemplate::setSpawnDelayAtStart */
/* RECON: missing 33:67122 dice::hfe::world::ObjectSpawnerTemplate::getActiveOnStart */
/* RECON: missing 33:68363 dice::hfe::world::ObjectSpawnerTemplate::setActiveOnStart */
