/* RECON: partial 33:1391 */ #line 1 "Game/Objects/Game/ObjectSpawner.cpp"
 
#include <iostream>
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


 
 
Vec3 zeroVec(0.0f, 0.0f, 0.0f);

Vec3 debugMeshMaterialColors[] = {
    Vec3(0.66f, 0.66f, 0.185f),
    Vec3(0.185f, 0.66f, 0.185f),
    Vec3(0.185f, 0.185f, 0.66f),
    Vec3(0.185f, 0.66f, 0.66f),
    Vec3(0.66f, 0.185f, 0.185f),
    Vec3(0.66f, 0.66f, 0.66f),
    Vec3(0.66f, 0.185f, 0.66f),
    Vec3(0.185f, 0.185f, 0.185f),
    Vec3(1.0f, 1.0f, 1.0f),
    Vec3(0.0f, 0.0f, 0.0f)
};

namespace {
inline Vec3 V3(float x, float y, float z) /* RECON: unverified */ { Vec3 v; v.x = x; v.y = y; v.z = z; return v; }    // [CHOSEN, not recovered] helper name and form are guessed

inline void copySpawnerRow(float* dest, const float* source)
/* RECON: unverified */ {
    *reinterpret_cast<Vec3*>(dest) = *reinterpret_cast<const Vec3*>(source);
    dest[3] = source[3];
}

struct SpawnRow : public Vec3    // [CHOSEN, not recovered] stands for the matrix row type
{
    SpawnRow() : w(0.0f) /* RECON: unverified */ {}
    float w;
};

struct SpawnMatrix
{
    SpawnRow row[4];
};
}

ObjectSpawner::ObjectSpawner(const ObjectSpawnerTemplate* objectTemplate)
    : SimpleObject(objectTemplate),
      m_refCount(1),
      m_template(objectTemplate),
      m_controlPointId(objectTemplate->m_controlPointId),
      m_lastSpawnedId(-1),
      m_active(objectTemplate->m_activeOnStart),
      m_team(static_cast<int>(objectTemplate->m_team)),
      m_teamOnStart(static_cast<int>(objectTemplate->m_team)),
      m_nrOfObjectToSpawn(objectTemplate->m_nrOfObjectToSpawn),
      m_useButtonPressed(false),
      m_spawnOffset(objectTemplate->m_spawnOffset.x,
                    objectTemplate->m_spawnOffset.y,
                    objectTemplate->m_spawnOffset.z),
      m_holdObject(objectTemplate->m_holdObject),
      _bool1B1(false),
      m_visibleTeam(1),
      m_blockedSpawnCount(0)
{

    if (!game->queryInterface(IID_IGameServer))
        return;

    Object::updateFlags(0x800u, 2u);
    m_effectOnSpawnTemplate =
        objectTemplateManager->getTemplate(objectTemplate->m_effectOnSpawn);    
    m_spawnedObjectIds.resize(objectTemplate->m_maxNrOfObjectSpawned, 0);
    m_timeToLive.resize(objectTemplate->m_maxNrOfObjectSpawned, 0.0f);
    for (unsigned int i = 0; i < objectTemplate->m_maxNrOfObjectSpawned; ++i)
    {
        m_spawnedObjectIds[i] = -1;
        m_timeToLive[i] = objectTemplate->m_timeToLive;
    }
    if (m_active == true)
    {
        if (objectTemplate->m_spawnDelayAtStart)                                
            calcSpawnDelay();
        else
            m_spawnDelay = -1.0f;                                               
    }
}

 
 
 
ObjectSpawner::~ObjectSpawner()
{
}

 
void ObjectSpawner::init()
{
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
inline IPlayerControlObject* pcoOf(IObject* object)    // [CHOSEN, not recovered] helper name is guessed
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
{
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
{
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
{
    playerManager->getNumberOfPlayers();              
    int maxPlayers;
    settings->intGet(std::string("GSMaxNrOfPlayers"), maxPlayers = 16);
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

 
float ObjectSpawner::getUseButtonRadius()
{
    return static_cast<const ObjectSpawnerTemplate*>(getTemplate())->m_useButtonRadius;
}
int   ObjectSpawner::getLastSpawned() const { return m_lastSpawnedId; }
void  ObjectSpawner::dropSpawnedObject()  { m_holdObject = false; }
int   ObjectSpawner::getHoldObjectId()    { return m_holdObject ? m_lastSpawnedId : -1; }

 
int* g_debugDraw = Vars::getInt("objectspawner-draw-lines", 0);
int* g_numTries = Vars::getInt("objectspawner-num-tries", 7);
float* g_innerCirlce = Vars::getFloat("objectspawner-inner-circle", 0.3f);

namespace {
int* const& g_objectSpawnerDrawLines = g_debugDraw;
int* const& g_objectSpawnerNumTries = g_numTries;
float* const& g_objectSpawnerInnerCircle = g_innerCirlce;

 
bool armorTemplateCanBeDestroyed(IArmorGLComp* armor)
/* RECON: unverified */ {
    return static_cast<ArmorGLComp*>(armor)->getTemplateForSpawner()->getCanBeDestroyed();
}

 
 
inline IArmorGLComp* armorOf(IObject* object)    // [CHOSEN, not recovered] helper name is guessed
/* RECON: unverified */ {
    for (IObject* o = object; o; o = o->getParent())
        if (IObjectComponent* comp = object_detail::LayoutAccess::armorComponent(o))
            return static_cast<IArmorGLComp*>(comp);
    return 0;
}

 

inline float distanceBetween(const Vec3& a, const Vec3& b)    // [CHOSEN, not recovered] helper name and split are guessed
/* RECON: unverified */ {
    const float* p = &a.x;    // [CHOSEN, not recovered] float pointer form gives load order
    const float* q = &b.x;    // [CHOSEN, not recovered] float pointer form gives load order
    Vec3 delta;
    const Vec3 first(p[0], p[1], p[2]);
    const Vec3 second(q[0], q[1], q[2]);
    delta.x = second.x - first.x;
    delta.y = second.y - first.y;
    delta.z = second.z - first.z;
    return sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
}

inline void setSpawnRow(float* row, float x, float y, float z, float w)    // [CHOSEN, not recovered] helper name and float pointer are guessed
/* RECON: unverified */ {
    row[0] = x;
    row[1] = y;
    row[2] = z;
    row[3] = w;
}

struct SpawnTransform    // [CHOSEN, not recovered] stands for the matrix copy constructor
{
    SpawnRow row[4];

    explicit SpawnTransform(const Mat4& source)    // [CHOSEN, not recovered] stands for the matrix copy constructor
    /* RECON: unverified */ {
        const float* m = source.m;    // [CHOSEN, not recovered] float pointer form gives load order
        setSpawnRow(&row[0].x, m[0], m[1], m[2], m[3]);
        setSpawnRow(&row[1].x, m[4], m[5], m[6], m[7]);
        setSpawnRow(&row[2].x, m[8], m[9], m[10], m[11]);
        setSpawnRow(&row[3].x, m[12], m[13], m[14], m[15]);
    }
};

inline void addSpawnOffset(Vec3& position, const Vec3& offset)    // [CHOSEN, not recovered] stands for a vector += operator
/* RECON: unverified */ {
    const float* o = &offset.x;    // [CHOSEN, not recovered] float pointer form gives load order
    position.x += o[0];
    position.y += o[1];
    position.z += o[2];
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
{
    if (!game->queryInterface(IID_IGameServer))
        return;

    bool firstEmptySlot = true;
    if (!m_active)                                        
        return;
    if (!m_nrOfObjectToSpawn)                             
        return;

    for (unsigned int i = 0; i < m_spawnedObjectIds.size(); ++i)
    {
        const ObjectSpawnerTemplate* t = m_template;
        if (t->m_byte1C2)                                 
            continue;
        if (t->m_objectTemplates[m_team].name.empty() || !t->m_objectTemplates[m_team].resolved)
            continue;

        if (m_spawnedObjectIds[i] == -1)
        {
            if (firstEmptySlot != true)
                continue;
            if (m_spawnDelay <= 0.0f)
            {
                if (m_lastSpawnedId != -1)
                {
                    IObject* last = objectManager->getObjectFromGrid(m_lastSpawnedId);
                    if (last)
                    {
                        IArmorGLComp* armor = armorOf(last);
                        if (armor && armor->isDestroyed() == true)
                        {
                            const float distance = fabsf(distanceBetween(last->getAbsolutePosition(),
                                                                         getAbsolutePosition()));
                            if (m_template->m_radius > distance)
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
                if (last)
                {
                    IArmorGLComp* armor = armorOf(last);
                    if (armor && armor->isDestroyed() == true)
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
                else
                {
                    m_lastSpawnedId = -1;
                    m_spawnDelay -= dt;
                }
            }
            firstEmptySlot = false;
        }
        else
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
                if (armor && armor->isDestroyed() == true)
                    m_spawnedObjectIds[i] = -1;
            }
        }
    }

     
    if (m_holdObject)                                     
    {
        IObject* held = objectManager->getObjectFromGrid(m_lastSpawnedId);
        if (held)
        {
            IArmorGLComp* armor = armorOf(held);
            bool release = false;    // [CHOSEN, not recovered] flag local is not visible in listing
            if (armor && armor->isDestroyed())
                release = true;
            else
            {
                IObject* engine = 0;
                getEngineFromChildsAndSiblings(held, engine);
                 
                 
                 
                if (!engine || !(fabsf(static_cast<EngineBase*>(engine)->m_input) < 0.1f)) // [CHOSEN, not recovered] constant value not visible in listing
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
                    {
                        const Vec3& tangent = rootNode->getTangentSpeed(held->getAbsolutePosition());
                        speed.set(tangent.x, tangent.y, tangent.z);
                    }
                }
                if (IPhysicsNode* node = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(held)))
                {
                    node->reset(true);                    
                    node->setPositionalSpeed(speed);      
                }
                SpawnTransform transform(getAbsoluteTransformation());    // [CHOSEN, not recovered] local type stands for the matrix
                addSpawnOffset(transform.row[3], m_spawnOffset);
                held->setAbsoluteTransformation(reinterpret_cast<const Mat4&>(transform));    // [CHOSEN, not recovered] cast stands for the matrix type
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
                    {
                        const Vec3& tangent = rootNode->getTangentSpeed(held->getAbsolutePosition());
                        speed.set(tangent.x, tangent.y, tangent.z);
                    }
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

bool  ObjectSpawner::getHasUseButton()    { return static_cast<const ObjectSpawnerTemplate*>(getTemplate())->m_useButtonRadius > 0.0f; }    // [CHOSEN, not recovered] after handleUpdate (two calls), exact place open

 
 
 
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

 
 

 
 
 
 
 
 
bool ObjectSpawner::getSnappedPosition(Vec3& out)
/* RECON: different 33:56072 */ {
    SpawnTransform transform(getAbsoluteTransformation());    // [CHOSEN, not recovered] local type stands for the matrix
    addSpawnOffset(transform.row[3], m_spawnOffset);    // [CHOSEN, not recovered] stands for a vector += operator
    ICollisionMesh* mesh = getCollisionMesh(m_team);
    if (!mesh)
        return false;

    const LocalBoundingBox* box = static_cast<const LocalBoundingBox*>(mesh->getBoundingBox(1));
    const float topY = transform.row[1].y * box->m_max.y;    // [CHOSEN, not recovered] float local gives product order
    const float topX = transform.row[1].x * box->m_max.y;    // [CHOSEN, not recovered] float local gives product order
    const float topZ = transform.row[1].z * box->m_max.y;    // [CHOSEN, not recovered] float local gives product order
    const Vec3 top(topX, topY, topZ);    // [CHOSEN, not recovered] float locals give product order
    const float bottomY = transform.row[1].y * box->m_min.y;    // [CHOSEN, not recovered] float local gives product order
    const float bottomX = transform.row[1].x * box->m_min.y;    // [CHOSEN, not recovered] float local gives product order
    const float bottomZ = transform.row[1].z * box->m_min.y;    // [CHOSEN, not recovered] float local gives product order
    const Vec3 bottom(bottomX, bottomY, bottomZ);    // [CHOSEN, not recovered] float locals give product order

    ObjectFlagPredicatorEx predicator(0x1000100u, 8u);
    IObject* hitObject = 0;
    Vec3 hitPoint;
    Vec3 hitNormal;
    int hitPart;
    objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                 Vec3(top.x + transform.row[3].x,
                                      top.y + transform.row[3].y,
                                      top.z + transform.row[3].z),
                                 Vec3(bottom.x - top.x,
                                      bottom.y - top.y,
                                      bottom.z - top.z),
                                 &predicator, true, false, false, true, 0);
    if (hitObject)
    {
        const Vec3 position(hitPoint.x - bottom.x,    // [CHOSEN, not recovered] name and split into local guessed
                            hitPoint.y - bottom.y,
                            hitPoint.z - bottom.z);
        out.set(position.x, position.y, position.z);    // [CHOSEN, not recovered] float copy form, call is guessed
        return true;
    }
#if DEDICATED && !defined(_MSC_VER)

    const float height = reinterpret_cast<IHeightmapCluster*>(heightmapCluster)
                             ->getHeightInWorldCoords(transform.row[3].x, transform.row[3].z);
    if (!(((-bottom.y))>((((transform.row[3].y))-(height)))))
#else
    const float height = reinterpret_cast<IHeightmapCluster*>(heightmapCluster)
                             ->getHeightInWorldCoords(transform.row[3].x, transform.row[3].z);
    if (-bottom.y <= transform.row[3].y - height)
#endif
        return false;
#if DEDICATED && !defined(_MSC_VER)
    const float* base = &transform.row[3].x;    // [CHOSEN, not recovered] float pointer form gives load order
    out.set(base[0], height - bottom.y, transform.row[3].z);    // [CHOSEN, not recovered] set call chosen by trial
#else
    out.x = transform.row[3].x;
    out.y = height - bottom.y;
    out.z = transform.row[3].z;
#endif
    return true;
}

 
 
 
 
bool ObjectSpawner::snapSpawnedObject(IObject* object)    // [CHOSEN, not recovered] placement chosen for register allocation
{
    if (!object)    // [CHOSEN, not recovered] separate guard for null object
        return false;
    ICollisionMesh* mesh = static_cast<ICollisionMesh*>(object_detail::LayoutAccess::collisionMesh(object));    // [CHOSEN, not recovered] typed local for mesh at 0x40
    if (!mesh)    // [CHOSEN, not recovered] separate guard for missing mesh
        return false;

    SpawnTransform transform(object->getAbsoluteTransformation());    // [CHOSEN, not recovered] sibling constructor models matrix row copies
    Vec3& position = transform.row[3];    // [CHOSEN, not recovered] shared reference to matrix translation
    const LocalBoundingBox* box = object->getFullBoundingBox();    // [CHOSEN, not recovered] local pointer for first box
    const Vec3 top(transform.row[1].x * box->m_max.y,    // [CHOSEN, not recovered] explicit products for upper extent
                   transform.row[1].y * box->m_max.y,    // [CHOSEN, not recovered] up vector via sibling matrix row
                   transform.row[1].z * box->m_max.y);    // [CHOSEN, not recovered] up vector via sibling matrix row
    box = object->getFullBoundingBox();    // [CHOSEN, not recovered] reuse pointer for second box
    const Vec3 bottom(transform.row[1].x * box->m_min.y,    // [CHOSEN, not recovered] explicit products for lower extent
                      transform.row[1].y * box->m_min.y,    // [CHOSEN, not recovered] up vector via sibling matrix row
                      transform.row[1].z * box->m_min.y);    // [CHOSEN, not recovered] up vector via sibling matrix row

    ObjectIgnorePredicator predicator(0x100u, object);
    IObject* hitObject = 0;
    Vec3 hitPoint;
    Vec3 hitNormal;
    int hitPart;
    objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                 Vec3(top.x + position.x,    // [CHOSEN, not recovered] temporary constructor for ray origin
                                      top.y + position.y,    // [CHOSEN, not recovered] translation via shared row reference
                                      top.z + position.z),    // [CHOSEN, not recovered] translation via shared row reference
                                 Vec3(bottom.x - top.x,    // [CHOSEN, not recovered] temporary constructor for ray direction
                                      bottom.y - top.y,
                                      bottom.z - top.z),
                                 &predicator, true, false, false, true, 0);
    if (hitObject)
    {
        object->setAbsolutePosition(Vec3(hitPoint.x - bottom.x,    // [CHOSEN, not recovered] temporary constructor for hit position
                                         hitPoint.y - bottom.y,
                                         hitPoint.z - bottom.z));
        return true;
    }

    const float height = reinterpret_cast<IHeightmapCluster*>(heightmapCluster)    // [CHOSEN, not recovered] existing cast for terrain interface
                             ->getHeightInWorldCoords(position.x, position.z);
    if (-bottom.y > position.y - height)
    {
        position.y = height - bottom.y;
        object->setAbsolutePosition(position);
        return true;
    }
    return false;
}

void ObjectSpawner::playEffectOnObjectSpawner()    // [CHOSEN, not recovered] moved only for register state
/* RECON: different 33:58511 */ {
    if (!m_effectOnSpawnTemplate)
        return;
    const Vec3 up = V3(0.0f, 1.0f, 0.0f);
    gameLogic->playEffect(getAbsolutePosition(), m_effectOnSpawnTemplate, up);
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
static int stub_end(int*) /* RECON: stub 33:1403 */ { int a[40]; a[0] = 0; a[1] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }

/* RECON: second source of this file record */ #include "Game/Objects/ObjectSpawnerTemplate.cpp"
