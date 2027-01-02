/* RECON: partial 33:2019 */ #line 1 "Game/Objects/GameLogicComp/ArmorGLComp.cpp"
#include <iostream>
#line 1
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../../../Platform/NumericPolicyCheck.h"
#endif

 
 

#include "ArmorGLComp.h"

#include <cmath>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "ArmorGLCompTemplate.h"
#include "DamageEffects.h"
#include "../../../Core/Ids.h"
#include "../../../Core/StringUtil.h"
#include "../../../Core/System.h"                        
#include "../../../Core/EventManager.h"                  
#include "../../../Game/Utility/Vars.h"
#include "../../../Physics/HeightmapCluster.h"           
#include "../../../Physics/IPhysicsNode.h"               
#define OBJECT_INTERFACE_PREDICATOR_DEFER_INLINE // [CHOSEN, not recovered] defer definition past the observed call
#include "../../../Physics/PhysicsUtil.h" // [CHOSEN, not recovered] includes the predicator header indirectly
#include "../../../Scene/Object/ObjectManager.h"         
#include "../../../Scene/Object/ObjectPredicator.h" // [CHOSEN, not recovered] retain explicit predicator dependency
#undef OBJECT_INTERFACE_PREDICATOR_DEFER_INLINE // [CHOSEN, not recovered] limit deferral to predicator include
#include "../../../Scene/Object/PlayerManager.h"         
#include "../../../Scene/Object/GroundContactArithmetic.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../IGame.h"                                 
#include "../../IGameLogic.h"                            
#include "../../Common/GameEvent.h"                      
#include "../Fx/ParticleTemplate.h"                      
#include "../IObject.h"
#include "../IStrategicObjectComp.h"            
#include "../StrategicObjectComp.h"             
#include "../IObjectTemplate.h"
#include "../ObjectLayoutAccess.h"                       
#include "../GeometryPartAccess.h"
#include "../../../Geom/GeometryInstanceData.h"
#include "../../../Geom/DecalSystem/DecalObjectAccess.h"
#include "../../../Physics/ICollisionMesh.h"             
#include "../../../Math/Mat4.h"
#include "../../../Platform/X87Compat.h"
#include "../ActiveObjectArithmetic.h"
#include <cstdio>
#include <cstdlib>
#include <float.h>
#include "../../../Core/Debug.h"                         
#include "../../../AI/AIInterface/AIInstance.h"           
#include "../../../AI/AIInterface/BFKnowledge/IAIObject.h"
#include "../../../IO/Network/INetworkable.h"            
#include "../../GameLogic/ScoreSystem/ScoreManager.h"     
#include "../Game/Soldier.h"                              
#include "../IPlayer.h"                                   
#include "../../Main/Game.h"                              
#include "../Fx/EffectBundle.h"                           

namespace dice {
namespace hfe {

namespace world { extern IBase* heightmapCluster; }      
namespace world { extern IBase* scoreManager; }          
extern bool g_godMode; // [CHOSEN, not recovered] bool inferred from byte test

namespace world {

 
 
namespace {
     
    float* const g_armorInvunerableTime     = hfe::Vars::getFloat("armor-invunerable-time", 1.0f);           
    float* const g_armorWaterSafetyCheckTime = hfe::Vars::getFloat("armor-water-safetycheck-time", 2.5f);    

 
 
#ifdef _MSC_VER
typedef int  (__thiscall *GeometryGetIntFn)(void*);
typedef void (__thiscall *GeometrySetIntFn)(void*, int);
const unsigned int kGeometrySetGeomIndexSlot = 0x6C;
const unsigned int kGeometryGetGeomIndexSlot = 0x70;
const unsigned int kGeometryGetGeomCountSlot = 0x74;
#endif

int geometryGetGeomCount(void* geometry)
/* RECON: unverified */ {
    if (!geometry)
        return 0;
#ifdef _MSC_VER
    void** const vtable = *reinterpret_cast<void***>(geometry);
    return ((GeometryGetIntFn)(
        vtable[kGeometryGetGeomCountSlot / 4]))(geometry);
#else
    return geometry_part::getSubgeomCount(geometry);                          
#endif
}

int geometryGetPartCount(void* geometry)
/* RECON: unverified */ {
    return geometry_part::count(geometry);
}

 
 
 
#ifdef _MSC_VER
const unsigned int kGeometryShowDamageSlot = 0xC0;
typedef void (__thiscall *GeometryShowDamageFn)(void*, int, int);
#endif

void geometryInitDamageState(void* geometry)
/* RECON: unverified */ {
    if (!geometry)
        return;

    geom::GeometryInstanceData* const instance = static_cast<geom::GeometryInstanceData*>(geometry);
    instance->m_float28 = 1.0f;
    instance->setOpacity(instance->m_float2C);
}

void geometryShowDamage(void* geometry, int a, int b)
/* RECON: unverified */ {
    if (!geometry)
        return;

#ifdef _MSC_VER
    void** const vtable = *reinterpret_cast<void***>(geometry);
    ((GeometryShowDamageFn)(
        vtable[kGeometryShowDamageSlot / 4]))(geometry, a, b);
#else
    geometry_part::updateFlags(geometry, static_cast<unsigned int>(a), static_cast<unsigned int>(b));    
#endif
}

void geometrySetPartTransform(void* geometry, const Mat4* transform, int part)
/* RECON: unverified */ {
    geometry_part::setTransform(geometry, transform, part);
}


}

 
 
ArmorGLComp::ArmorGLComp(ArmorGLCompTemplate* objectTemplate) // [CHOSEN, not recovered] position in file chosen by register state
    : m_refCount(1)
    , m_template(objectTemplate)
    , m_hitPoints(objectTemplate->m_hitPoints)           
    , m_sendingMessage(false)
    , m_destroyed(false)
    , m_criticallyDamaged(false)
    , m_lastCollisionHeight(-1.0f)
    , m_lastHitMaterialIndex(-1)
    , m_lastGroundHitMaterialIndex(-1)
     
    , m_lastHitCanTK(true)
    , m_lastHitBoneIndex(-1)
    , m_inDeepWater(false)
    , m_wasInWater(false)
    , m_collisionWithWater(false)
    , m_byte57(false)
    , m_byte58(false)
    , m_byte59(false)
    , m_byte5A(false)
    , m_wreckTime(0.0f)
    , m_destroyedTime(-1.0f)
    , m_colHead(0)
    , m_colTail(0)
    , m_criticalDamageTimer(0.0f)
    , m_deepWaterDamageTimer(0.0f)
    , m_waterDamageTimer(0.0f)
    , m_effectCount(0)
    , m_effects(0)
    , m_lastDamageEffects(0)
    , m_byte188(false)
    , m_wreckEffectCount(0)
    , m_wreckEffects(0)
    , m_dword214(0)
    , m_byte218(false)
    , m_lastDamageType(0)
     
     
    , m_invulnerableUntilTick(0)
    , m_byte238(false)
    , m_pendingDestroy(false)
    , m_previousHitPoints(objectTemplate->m_hitPoints)   
    , m_upSideDownTimer(0.0f)
    , m_upSideDownLatch(false)
    , m_accumulatedDamageNorm(0.0f)
    , m_healAccumulated(0)
     
    , m_lastWaterCheckTime(0.0f)
/* RECON: different 33:65429 33:66686 */ {
    m_status = getStatus();
}

bool ArmorGLComp::isSpectacularWreckArmorEffect(const std::string& name)
/* RECON: different 33:41744 */ {
    if (!m_template)
        return false;
    for (int i = 0; i < static_cast<int>(m_template->m_queuedEffectNames.size()); ++i)
    {
        if (equalsIgnoreCase(m_template->m_queuedEffectNames[i], name))
        {
            if (m_template->m_queuedEffectFlags[i])
                return true;
            return false;
        }
    }
    return false;
}

 
 

 
 
bool ArmorGLComp::collision(int first, int materialId, IObject* other) // [CHOSEN, not recovered] placement for registers and parameter names inferred
{
    std::map<int, std::vector<HandledCollision*>*>::iterator it = m_handledCollisions.find(materialId); // [CHOSEN, not recovered] iterator declaration form inferred from find
    if (it == m_handledCollisions.end()) // [CHOSEN, not recovered] missing key branch written first
    {
        m_handledCollisions.insert(std::make_pair(materialId, new std::vector<HandledCollision*>())); // [CHOSEN, not recovered] inline allocation and pair form inferred

        HandledCollision* record = new HandledCollision; // [CHOSEN, not recovered] branch local inferred from separate slot
        record->object = other; // [CHOSEN, not recovered] direct field assignment form inferred
        record->timer = 1.0f; // [CHOSEN, not recovered] float literal spelling inferred from bits
        record->first = first; // [CHOSEN, not recovered] direct field assignment form inferred
        m_handledCollisions[materialId]->push_back(record); // [CHOSEN, not recovered] subscript inferred from lower bound insertion
        setLastHitMaterialIndex(materialId); // [CHOSEN, not recovered] separate setter inferred from vtable loads
        return true; // [CHOSEN, not recovered] success return placed in branch
    }
    else // [CHOSEN, not recovered] branch structure inferred from separate pushes
    {
        for (unsigned int i = 0; i < it->second->size(); ++i) // [CHOSEN, not recovered] unsigned index loop form inferred
        {
            if ((*it->second)[i]->object == other && (*it->second)[i]->first == first) // [CHOSEN, not recovered] repeated subscript and combined tests inferred
                return false;
        }

        HandledCollision* record = new HandledCollision; // [CHOSEN, not recovered] branch local inferred from separate slot
        record->object = other; // [CHOSEN, not recovered] direct field assignment form inferred
        record->timer = 1.0f; // [CHOSEN, not recovered] float literal spelling inferred from bits
        record->first = first; // [CHOSEN, not recovered] direct field assignment form inferred
        m_handledCollisions[materialId]->push_back(record); // [CHOSEN, not recovered] subscript inferred from lower bound insertion
        setLastHitMaterialIndex(materialId); // [CHOSEN, not recovered] separate setter inferred from vtable loads
        return true; // [CHOSEN, not recovered] success return placed in branch
    }
}

void ArmorGLComp::init(IObject* object)
/* RECON: different 33:38976 */ {
    m_object = object;

    const unsigned int tickCount = WorldPref::getTickCount();
    const float protectTicks = 30.0f * *g_armorInvunerableTime;
    m_invulnerableUntilTick = tickCount + static_cast<int>(protectTicks);        

    setUseDestroyedLod(false, true);

    m_wreckEffects = &m_template->m_wreckDamageEffects;    
    m_effects      = &m_template->m_damageEffects;         

    IObject* root = getRootParent(m_object);
    if (root)
    {
        void* geometry = object_detail::LayoutAccess::geometry(root);           
        if (geometry)
        {
            geometryInitDamageState(geometry);
            if (m_hitPoints > m_template->m_showDamageAsDirt)                    
                geometryShowDamage(geometry, 1, 0);
        }
    }

    ResetStrategicObject();
}
void ArmorGLComp::destroy()
{
    if (!IObject::useForceDestroy && (!gameLogic || gameLogic->getGameStatus() == 1))
    {
        setHitPoints(-m_template->m_wreckHitPoints);            
        playEffect();
    }
}

bool      ArmorGLComp::hasUpdate() const          { return true; }    

void ArmorGLComp::setHitPoints(float hitPoints)
{
    _setHitPoints(hitPoints);                             
    m_byte25C = false;
}

int ArmorGLComp::getStatus() const
{
    if (m_hitPoints > 0.0f)
        return 0;
    if (m_hitPoints > -m_template->m_wreckHitPoints)
        return 1;
    return 2;
}

 
 
 
 
void  ArmorGLComp::ClearEffects()                     { m_effects = 0; }

void ArmorGLComp::handleUpdate(float deltaTime)
/* RECON: different 33:27534 */ {
    if (m_pendingDestroy)
    {
        playEffect();
        destroyOrResetObject();
        m_pendingDestroy = false;
        return;
    }

    if (gameLogic->isServer())
        UpdateInWaterStatus();

    if (m_destroyed)
    {
        if (m_hitPoints <= 0.0f) // [CHOSEN, not recovered] nested test retained from reconstruction
        {
            const ArmorGLCompTemplate* t = m_template; // [CHOSEN, not recovered] local template pointer form unproven
            if (t->m_canBeDestroyed && t->m_timeToStayAsWreck != -1.0f) // [CHOSEN, not recovered] combined test and wreck sentinel inferred
                updateDestroy();
        }
    }
    else if (gameLogic->isServer())
    {
        m_criticalDamageTimer += deltaTime;
        if (m_criticalDamageTimer >= 1.0f)
        {
            const ArmorGLCompTemplate* t = m_template; // [CHOSEN, not recovered] local template pointer form unproven
            if (t->m_criticalDamage >= m_hitPoints && t->m_hpLostWhileCriticalDamage != 0.0f) // [CHOSEN, not recovered] combined critical damage tests inferred
            {
                gameLogic->giveDamage(m_object, t->m_hpLostWhileCriticalDamage * m_criticalDamageTimer, // [CHOSEN, not recovered] inline product and operand order inferred
                                      0, 0, 0, -1, 0, 0,
                                      Vec3(0.0f, 0.0f, 0.0f), // [CHOSEN, not recovered] temporary as in UpdateWaterDamage
                                      Vec3(m_lastHitDirection.x, m_lastHitDirection.y, m_lastHitDirection.z), // [CHOSEN, not recovered] member-wise temporary as in UpdateWaterDamage
                                      -1, false, true, false);
            }
            m_criticalDamageTimer = 0.0f;
        }

        UpdateUpSideDownDamage(deltaTime);
        UpdateWaterDamage(deltaTime);
    }

    float remaining = deltaTime; // [CHOSEN, not recovered] local for time carried between entries
    while (m_colHead != m_colTail) // [CHOSEN, not recovered] loop form inferred from tail comparison
    {
        m_colValues[m_colHead] -= remaining; // [CHOSEN, not recovered] in-place subtraction form inferred
        if (m_colValues[m_colHead] < 0.0f) // [CHOSEN, not recovered] negative case first for loop exit
        {
            remaining = -m_colValues[m_colHead];
            m_colHead = (m_colHead + 1) & 0xF;
        }
        else
        {
            break;
        }
    }

    if (!m_byte57 && m_object->getAbsolutePosition().y > m_lastCollisionHeight) // [CHOSEN, not recovered] combined collision and height tests inferred
    {
        m_lastCollisionHeight = m_object->getAbsolutePosition().y;
    }
    m_byte57 = false;

    m_lastHitTimeout -= deltaTime;
    if (m_lastHitTimeout < 0.0f)
    {
        m_lastHitTimeout = 0.0f;
        m_lastHitPlayer = WeakPtr<IPlayer>(); // [CHOSEN, not recovered] temporary inferred from two control releases
        m_lastHitCanTK = true;
    }

    m_byte238 = false;

    std::map<int, std::vector<HandledCollision*>*>::iterator it; // [CHOSEN, not recovered] separate declaration inferred from zero store
    for (it = m_handledCollisions.begin(); // [CHOSEN, not recovered] map loop form inferred from stores
         it != m_handledCollisions.end(); it++) // [CHOSEN, not recovered] postincrement inferred from saved iterator
    {
        std::vector<HandledCollision*>::iterator collision = it->second->begin(); // [CHOSEN, not recovered] iterator declaration form unproven
        while (collision != it->second->end()) // [CHOSEN, not recovered] loop form inferred from end check
        {
            HandledCollision* hc = *collision; // [CHOSEN, not recovered] local inferred from preserved record pointer
            hc->timer -= deltaTime;
            if (hc->timer < 0.0f)
            {
                it->second->erase(collision);
                delete hc;
            }
            else
            {
                ++collision; // [CHOSEN, not recovered] prefix increment form unproven
            }
        }
    }
}
void ArmorGLComp::handleMessage(TemplateMessage message, IPlayer*, bool)
{
    if (message == static_cast<TemplateMessage>(39))
        setUseDestroyedLod(true, false);
}

 
 
void ArmorGLComp::setLastHitBoneIndex(int index, bool force)
{
    if (force || gameLogic->isServer())
        m_lastHitBoneIndex = index;
}
void ArmorGLComp::setLastHitMaterialIndex(int index)
{
    if (m_destroyed)
        return;
    m_lastHitMaterialIndex = index;
    if (index <= 15)
        m_lastGroundHitMaterialIndex = index;
    if (index == 1)
        m_wasInWater = true;
}

 
static int stub_18(int*) /* RECON: stub 33:33143 */ { int a[40]; a[0] = 0; a[1] = 0; stub_18(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_18(a); } return x+y+z; }  
void ArmorGLComp::addColObject(IObject* object)
{
    float remaining = (1.0f);
    for (int i = m_colHead; i != m_colTail; i = (i + 1) & 0xF)
        remaining = ((remaining)-((m_colValues[i])));
    if (remaining < 0.0f)
        remaining = 0.0f;
    m_colObjects[m_colTail] = object;
    m_colValues[m_colTail] = remaining;
    m_colTail = (m_colTail + 1) & 0xF;
    if (m_colTail == m_colHead)
        m_colHead = (m_colTail + 1) & 0xF;
}

 
void      ArmorGLComp::clearColObjectList(){ m_colTail = 0; m_colHead = 0; }    

 

 
 
float ArmorGLComp::getAngleMod()           { return m_template->m_angleMod; }

float ArmorGLComp::getAttackDamage()       { return m_template->m_attackDamage; }
float ArmorGLComp::getSpeedMod()           { return m_template->m_speedMod; }
float ArmorGLComp::getMaxHitPoints()       { return m_template->m_maxHitPoints; }
float ArmorGLComp::getMaxWreckHitPoints()  { return m_template->m_maxWreckHitPoints; }

 
 
bool  ArmorGLComp::getDamageFromWater()    { return m_template->m_hpLostWhileInWater > 0.0f; }

float ArmorGLComp::getExplosionForceMod()  { return m_destroyed != true ? m_template->m_explosionForceMod : m_template->m_wreckExplosionForceMod; }
                                                                           

 
 
float ArmorGLComp::getExplosionForceMax()  { return m_destroyed != true ? m_template->m_explosionForceMax : m_template->m_wreckExplosionForceMax; }
int   ArmorGLComp::getDefaultMaterial() const { return m_template->m_defaultMaterial; }
bool ArmorGLComp::isInvunerable()
/* RECON: different 33:36289 */ {
    IObject* root   = getRootParent(m_object);
    if (m_object)
    {
        if (m_object->getTemplate()->getClassID() == CID_GenericProjectileTemplate)
            return true;
    }
    else if (root)
    {
        if (root->getTemplate()->getClassID() == CID_GenericProjectileTemplate)
            return true;
    }
    return m_invulnerableUntilTick > static_cast<unsigned int>(WorldPref::getTickCount());
}
void ArmorGLComp::addRef()  { ++m_refCount; }

 
int  ArmorGLComp::getRef()  { return m_refCount; }              
int ArmorGLComp::release()
{
    int remaining = m_refCount;
    remaining--;
    m_refCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}
void* ArmorGLComp::queryInterface(unsigned int iid) const
/* RECON: different 33:19836 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return const_cast<ArmorGLComp*>(this);
    return iid == IID_IArmorGLComp ? const_cast<ArmorGLComp*>(this) : 0;
}
unsigned int ArmorGLComp::getInterfaceID() const  { return IID_IArmorGLComp; }
void      ArmorGLComp::setObject(IObject* object) { m_object = object; }
IObject*  ArmorGLComp::getObject() const          { return m_object; }
float ArmorGLComp::getHitPoints()          { return m_hitPoints; }         
bool  ArmorGLComp::isDestroyed()           { return m_destroyed; }         
bool  ArmorGLComp::isCriticalDamaged()     { return m_criticallyDamaged; }
bool  ArmorGLComp::isSendingMessage()      { return m_sendingMessage; }

 
bool ArmorGLComp::collision()              { m_byte57 = true; }            
IObject** ArmorGLComp::getColObjectList()  { return m_colObjects; }         

 
 
bool  ArmorGLComp::getCollisionWithWater() { return m_collisionWithWater; }
void  ArmorGLComp::setLastCollisionHeight(float height) { m_lastCollisionHeight = height; }
float ArmorGLComp::getLastCollisionHeight()             { return m_lastCollisionHeight; }

 
int   ArmorGLComp::getLastHitMaterialIndex()       { return m_lastHitMaterialIndex; }
int  ArmorGLComp::getLastHitBoneIndex() const   { return m_lastHitBoneIndex; }
const Vec3& ArmorGLComp::getLastHitDirection() const { return m_lastHitDirection; }    
int   ArmorGLComp::getLastGroundHitMaterialIndex() { return m_lastGroundHitMaterialIndex; }
IPlayer* ArmorGLComp::getLastHitPlayer()        { return m_lastHitPlayer.get(); }        
void  ArmorGLComp::setLastHitCanTK(bool canTK)  { m_lastHitCanTK = canTK; }
bool  ArmorGLComp::getLastHitCanTK()            { return m_lastHitCanTK; }
IObject* ArmorGLComp::getLastHitWeapon()        { return m_lastHitWeapon.get(); }
IObject* ArmorGLComp::getLastHitVehicle()       { return m_lastHitVehicle.get(); }
void ArmorGLComp::setLastHitPlace(Vec3 place)   /* RECON: different 33:37934 */ { m_lastHitPlace = place; }
const Vec3& ArmorGLComp::getLastHitPlace()      { return m_lastHitPlace; }               
void  ArmorGLComp::setLastDamageType(int type)  { m_lastDamageType = type; }

int   ArmorGLComp::getLastDamageType()          { return m_lastDamageType; }
std::list<DamageFromPlayer>*  ArmorGLComp::getDamageFromPlayers()        { return &m_damageFromPlayers; }
std::list<DamageFromPlayer>*  ArmorGLComp::getVehicleDamageFromPlayers() { return &m_vehicleDamageFromPlayers; }

std::list<WeakPtr<IPlayer> >* ArmorGLComp::getTeamDamagePlayers()        { return &m_teamDamagePlayers; }
void  ArmorGLComp::accumulateDamageNorm(float amount) { m_accumulatedDamageNorm += amount; }
float ArmorGLComp::getAccumulatedDamageNorm() const   { return m_accumulatedDamageNorm; }
void  ArmorGLComp::resetAccumulatedDamageNorm()       { m_accumulatedDamageNorm = 0.0f; }

 
 
 
 
bool ArmorGLComp::isInColList(IObject* object)
{
    for (int i = m_colHead; i != m_colTail; i = (i + 1) & 0xF)
        if (m_colObjects[i] == object)
            return true;
    return false;
}

 

 
 
 
void ArmorGLComp::UpdateInWaterStatus()
/* RECON: different 33:32097 */ {
    IObject* object = m_object;
    IPhysicsNode* node = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(object));    
    if (!node || node->getIsSleeping() || m_destroyed)                        
        m_wasInWater = false;

    const Vec3 pos = object->getAbsolutePosition();
    bool timerFired = false;
    if (!m_wasInWater)
    {
#if DEDICATED && !defined(_MSC_VER)
        const float worldTime=((float)((WorldPref::getWorldTime())));
        if (active_object_arithmetic::after(worldTime,*g_armorWaterSafetyCheckTime,m_lastWaterCheckTime))
#else
        const float worldTime = static_cast<float>(WorldPref::getWorldTime());
        if (worldTime > *g_armorWaterSafetyCheckTime + m_lastWaterCheckTime)
#endif
        {
            timerFired = true;
            const unsigned int x = Rand.getRaw();                         
#if DEDICATED && !defined(_MSC_VER)
            m_lastWaterCheckTime=active_object_arithmetic::waterCheckTime(worldTime,((static_cast<int>(x)>>7)|1)+1);
#else
            const float roll = static_cast<float>(((static_cast<int>(x) >> 7) | 1) + 1) * 5.9604645e-08f;
            m_lastWaterCheckTime = worldTime - (roll * 0.30000001f + 0.0f);
#endif
        }
    }

    m_collisionWithWater = false;
    m_inDeepWater = false;
    if (m_wasInWater || timerFired)
    {
        const float water = static_cast<IHeightmapCluster*>(heightmapCluster)
                                ->getWaterLevelInWorldCoords(pos.x, pos.z);    
#if DEDICATED && !defined(_MSC_VER)
        if ((((water))>((((pos.y))+((m_template->m_waterLevel))))))
#else
        if (water > pos.y + m_template->m_waterLevel)                         
#endif
        {
            m_collisionWithWater = true;
#if DEDICATED && !defined(_MSC_VER)
            if ((((water))>((((pos.y))+((m_template->m_deepWaterLevel))))))
#else
            if (water > pos.y + m_template->m_deepWaterLevel)                 
#endif
                m_inDeepWater = true;
            node->setSleepiness(40);
            m_wasInWater = true;
        }
    }
}

DamageEffects* ArmorGLComp::getEffect(int  )
{
    if (!m_effects || m_effects->empty())
        return 0;

#if DEDICATED && !defined(_MSC_VER)
    const float previous = m_previousHitPoints;
    const int previousState = (int)(float)ceil(previous
        / (previous >= 0.0f ? m_template->getMaxHitPoints()
                            : m_template->getWreckHitPoints())
        * 100.0f);
    const float current = m_hitPoints;
    const int currentState = (int)(float)ceil(current
        / (current >= 0.0f ? m_template->getMaxHitPoints()
                           : m_template->getWreckHitPoints())
        * 100.0f);
#else
    const int previousState = static_cast<int>(ceilf(m_previousHitPoints
        / (m_previousHitPoints >= 0.0f ? m_template->getMaxHitPoints()
                                       : m_template->getWreckHitPoints())
        * 100.0f));
    const int currentState = static_cast<int>(ceilf(m_hitPoints
        / (m_hitPoints >= 0.0f ? m_template->getMaxHitPoints()
                               : m_template->getWreckHitPoints())
        * 100.0f));
#endif

    if (m_effects->rbegin()->first < currentState)
    {
        StopAllEffects();
        return 0;
    }

    std::map<int, DamageEffects*>::reverse_iterator it;
    std::map<int, DamageEffects*>::reverse_iterator found;
    bool changed = false;
    for (found = it = m_effects->rbegin(); it != m_effects->rend(); it++)
    {
        const int key = it->first;
        if (currentState > key)
        {
            if (previousState <= key)
                changed = true;
            break;
        }
        if (previousState > key)
            changed = true;
        found = it;
    }

    if (previousState < currentState && (found->first == 0 || found->first == -100))
        changed = false;
    if (!changed)
        return 0;

    if (found->first == 0 || found->first == -100)
        m_byte188 = true;
    else
        m_byte188 = false;
    StopAllEffects();
    return found->second;
}

 
 
 
 
 
void ArmorGLComp::UpdateWaterDamage(float deltaTime)
/* RECON: different 33:13967 */ {
    if (m_collisionWithWater && m_template->m_hpLostWhileInWater > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
        if ((((0))>(active_object_arithmetic::decay(m_waterDamageTimer,deltaTime))))
#else
        m_waterDamageTimer -= deltaTime;
        if (m_waterDamageTimer < 0.0f)
#endif
        {
            gameLogic->giveDamage(m_object, m_template->m_hpLostWhileInWater, 0, 0, 0, -1, 0, 0,
                                  Vec3(0.0f, 0.0f, 0.0f), // [CHOSEN, not recovered] temporary like UpdateUpSideDownDamage, for register state
                                  Vec3(m_lastHitDirection.x, m_lastHitDirection.y, m_lastHitDirection.z), // [CHOSEN, not recovered] temporary like UpdateUpSideDownDamage, for register state
                                  -1, false, true, false);
            m_waterDamageTimer = 1.0f;
        }
    }
    else
    {
        m_waterDamageTimer = m_template->m_waterDamageDelay;
    }

    if (m_inDeepWater && m_template->m_hpLostWhileInDeepWater > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
        if (!(((0))>(active_object_arithmetic::decay(m_deepWaterDamageTimer,deltaTime))))
#else
        m_deepWaterDamageTimer -= deltaTime;
        if (m_deepWaterDamageTimer >= 0.0f)
#endif
            return;
        gameLogic->giveDamage(m_object, m_template->m_hpLostWhileInDeepWater, 0, 0, 0, -1, 0, 0,
                              Vec3(0.0f, 0.0f, 0.0f), // [CHOSEN, not recovered] temporary like UpdateUpSideDownDamage, for register state
                              Vec3(m_lastHitDirection.x, m_lastHitDirection.y, m_lastHitDirection.z), // [CHOSEN, not recovered] temporary like UpdateUpSideDownDamage, for register state
                              -1, false, true, false);
        m_deepWaterDamageTimer = 1.0f;
    }
    else
    {
        m_deepWaterDamageTimer = m_template->m_deepWaterDamageDelay;
    }
}

 
 
 
 
 
 
 
#if DEDICATED && !defined(_MSC_VER)
namespace {
struct TransformRow // [CHOSEN, not recovered] invented row type, name guessed
{ // [CHOSEN, not recovered] invented row type
    float x, y, z, w; // [CHOSEN, not recovered] invented row type, names guessed
    TransformRow(float x_ = 0.0f, float y_ = 0.0f, float z_ = 0.0f, float w_ = 0.0f) : x(x_), y(y_), z(z_), w(w_) /* RECON: unverified */ {} // [CHOSEN, not recovered] zero fill of rows, form guessed
    void set(float x_, float y_, float z_, float w_) /* RECON: unverified */ { float* v = &x; v[0] = x_; v[1] = y_; v[2] = z_; v[3] = w_; } // [CHOSEN, not recovered] pointer writes keep the store order
}; // [CHOSEN, not recovered] invented row type
struct TransformCopy // [CHOSEN, not recovered] invented row-wise matrix copy, name guessed
{ // [CHOSEN, not recovered] invented matrix copy type
    TransformRow rows[4]; // [CHOSEN, not recovered] rows zeroed before the copy
    TransformCopy(const Mat4& source) // [CHOSEN, not recovered] signature guessed
    /* RECON: unverified */ { // [CHOSEN, not recovered] invented matrix copy body
        rows[0].set(source.m[0], source.m[1], source.m[2], source.m[3]); // [CHOSEN, not recovered] row copy form guessed
        rows[1].set(source.m[4], source.m[5], source.m[6], source.m[7]); // [CHOSEN, not recovered] row copy form guessed
        rows[2].set(source.m[8], source.m[9], source.m[10], source.m[11]); // [CHOSEN, not recovered] row copy form guessed
        rows[3].set(source.m[12], source.m[13], source.m[14], source.m[15]); // [CHOSEN, not recovered] row copy form guessed
    } // [CHOSEN, not recovered] invented matrix copy body
}; // [CHOSEN, not recovered] invented matrix copy type
}
#endif

void ArmorGLComp::UpdateUpSideDownDamage(float deltaTime)
/* RECON: different 33:28344 */ {
#if DEDICATED && !defined(_MSC_VER)
    if (((active_object_arithmetic::decay(m_upSideDownTimer,deltaTime))>=((0)))) // [CHOSEN, not recovered] existing decay helper kept, form unproven
#else
    m_upSideDownTimer -= deltaTime;
    if (m_upSideDownTimer >= 0.0f)
#endif
        return;
    m_upSideDownTimer = 1.0f;

#if DEDICATED && !defined(_MSC_VER)
    if (m_template->m_hpLostWhileUpSideDown <= 0.0099999998f) // [CHOSEN, not recovered] constant value and spelling not confirmed
        return;

    BF_ASSERT(m_object); // [CHOSEN, not recovered] removed diagnostic, text guessed
    Vec3 normal(0.0f, 0.0f, 0.0f);
    const TransformCopy transform(m_object->getAbsoluteTransformation()); // [CHOSEN, not recovered] invented row-wise matrix copy
    if (isCloseToGround(normal)
        && normal.x * transform.rows[1].x + normal.y * transform.rows[1].y + normal.z * transform.rows[1].z < 0.30000001f) // [CHOSEN, not recovered] rows member of invented type
#else
    if (!(m_template->m_hpLostWhileUpSideDown > 0.0099999998f)) // [CHOSEN, not recovered] constant value and spelling not confirmed
        return;

    Vec3 normal; normal.x = normal.y = normal.z = 0.0f;
    const Mat4 transform = m_object->getAbsoluteTransformation();
    if (isCloseToGround(normal)
        && transform.m[5] * normal.y + transform.m[4] * normal.x + transform.m[6] * normal.z < 0.30000001f) // [CHOSEN, not recovered] constant value and spelling not confirmed
#endif
    {
        if (m_upSideDownLatch)
        {
            m_upSideDownLatch = false;
        }
        else
        {
            IPhysicsNode* node =
                static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(getRootParent(m_object)));
            if (node)
                node->setSleepiness(40);
            gameLogic->giveDamage(m_object, m_template->m_hpLostWhileUpSideDown, 0, 0, 0, -1, 0, 0,
                                  Vec3(0.0f, 0.0f, 0.0f),
                                  Vec3(m_lastHitDirection.x, m_lastHitDirection.y, m_lastHitDirection.z), // [CHOSEN, not recovered] member-wise temporary, form guessed
                                  -1, false, true, false);
        }
    }
    else
    {
        m_upSideDownLatch = true;
    }
}

 
 
bool ArmorGLComp::isCloseToGround(Vec3& normal)
/* RECON: different 33:50604 */ {
    const Vec3 pos = m_object->getAbsolutePosition();
    const float radius = m_object->getPhysicBoundingRadius();
    IHeightmapCluster* cluster = static_cast<IHeightmapCluster*>(heightmapCluster);

    unsigned char material = 0;
#if DEDICATED && !defined(_MSC_VER)
     
    if ((((cluster->getWaterLevelInWorldCoords(pos.x, pos.z)))>((((pos.y))-((radius)))))
        || ((cluster->getHeightAndNormalInWorldCoords(pos.x, pos.z, normal, material))>((((pos.y))-((radius))))))
#else
    if (cluster->getWaterLevelInWorldCoords(pos.x, pos.z) > pos.y - radius
        || cluster->getHeightAndNormalInWorldCoords(pos.x, pos.z, normal, material) > pos.y - radius)
#endif
    {
        normal.x = 0.0f; normal.y = 1.0f; normal.z = 0.0f;
        return true;
    }

    Vec3 from = pos;
    Vec3 to = pos;
#if DEDICATED && !defined(_MSC_VER)
     
    to.y=((float)((((pos.y))-((((radius))+((radius)))))));
#else
    to.y = pos.y - (radius + radius);
#endif
    if (!checkIfRayHitAnyObject(from, to, m_object, true))
        return false;
    normal.x = 0.0f; normal.y = 1.0f; normal.z = 0.0f;
    return true;
}

 

 
 
 
ArmorGLComp::~ArmorGLComp()
{
    StopAllEffects();
    std::map<int, std::vector<HandledCollision*>*>::iterator it;
    for (it = m_handledCollisions.begin(); it != m_handledCollisions.end(); ++it)
    {
        std::vector<HandledCollision*>* list = it->second;
        std::vector<HandledCollision*>::iterator vi;
        for (vi = list->begin(); vi != list->end(); ++vi)
            delete *vi;
        delete list;
    }
}

 
 
 
 
 
 
void ArmorGLComp::setUseDestroyedLodRecursive(IObject* object, bool useDestroyed)
/* RECON: different 33:33148 */ {
    typedef void (*DecalClearFn)(void*);
    typedef int  (*GeomCountFn)(void*);
    typedef void (*SetPartTransformFn)(void*, const Mat4*, int);

    if (!object)
        return;

    if (getObject() == object)
    {
        if (object->getDecalObject())
        {
            void* decal = object->getDecalObject();
            (*static_cast<DecalClearFn**>(decal))[6](decal);
        }
        if (useDestroyed == true)
            wakeUpObjects(object->getAbsolutePosition(), object->getPhysicBoundingRadius(), object, true);
    }

    void* geometry = object_detail::LayoutAccess::geometry(object);           
    if (geometry)
    {
        if (useDestroyed)
        {
            if ((*static_cast<GeomCountFn**>(geometry))[30](geometry) > 1) object->SetActiveLod(static_cast<ObjectLodType>(1));
            else                                   object->updateFlags(0, 2);
        }
        else
        {
            if ((*static_cast<GeomCountFn**>(geometry))[30](geometry) > 1) object->SetActiveLod(static_cast<ObjectLodType>(0));
            else                                   object->updateFlags(2, 0);
        }
    }

    if (useDestroyed && geometry && m_byte238 && m_template->m_hideChildrenOnSpectacularDeath)
    {
        for (int i = 1; i < (*static_cast<GeomCountFn**>(geometry))[24](geometry); ++i)
            (*static_cast<SetPartTransformFn**>(geometry))[21](geometry, &Mat4::getZero(), i);
    }

    for (IObject* child = object->getChild(); child; child = child->getSibling())
        setUseDestroyedLodRecursive(child, useDestroyed);
}

 
 
 
 
class CollisionFaceInfo // [CHOSEN, not recovered] complete forward declaration for mesh output
{ // [CHOSEN, not recovered] layout inferred from stack interval
public: // [CHOSEN, not recovered] access level not visible
    CollisionFaceInfo() : face(0) /* RECON: unverified */ {} // [CHOSEN, not recovered] first word zeroed before query
    const void* face; // [CHOSEN, not recovered] first word interpreted as pointer
    unsigned int unknown[3]; // [CHOSEN, not recovered] remainder of sixteen byte stack slot
}; // [CHOSEN, not recovered] extent includes possible alignment padding

void ArmorGLComp::setUseDestroyedCollision(IObject* object, bool useDestroyed)
{
    if (!object) // [CHOSEN, not recovered] early return matches null branch
        return;

    ICollisionMesh* mesh = static_cast<ICollisionMesh*>(object_detail::LayoutAccess::collisionMesh(object)); // [CHOSEN, not recovered] existing accessor for offset 0x40
    if (mesh) // [CHOSEN, not recovered] nesting preserves recursion without mesh
    {
        if (mesh->setGeometry(useDestroyed)) // [CHOSEN, not recovered] success first matches fallthrough
            object->updateFlags(IObject::OFHasCollision, 0); // [CHOSEN, not recovered] flag name inferred from 0x100
        else
            object->updateFlags(0, IObject::OFHasCollision); // [CHOSEN, not recovered] flag name inferred from 0x100

        const bool destroyable = object->getTemplate()->getClassID() == CID_DestroyableObjectTemplate; // [CHOSEN, not recovered] local inferred from saved comparison
        if ((m_template->m_canBeRepairedWhenWreck && (object_detail::LayoutAccess::flags(m_object) & IObject::OFHasMobilePhysics) == 0) // [CHOSEN, not recovered] accessor and flag name inferred
            || destroyable) // [CHOSEN, not recovered] combined test follows branch destinations
        {
            ObjectInterfacePredicator predicator(IObject::OFHasCollision, IID_ISoldier); // [CHOSEN, not recovered] flag name and deferred constructor definition
            std::vector<IObject*> soldiers; // [CHOSEN, not recovered] local inferred from grid output
            const float radius = object->getPhysicBoundingRadius(); // [CHOSEN, not recovered] local inferred from saved float
            objectManager->getObjectsFromGrid(object->getAbsolutePosition(), radius, soldiers, &predicator); // [CHOSEN, not recovered] inline position argument follows call order
            for (int i = 0; i < static_cast<int>(soldiers.size()); ++i) // [CHOSEN, not recovered] cast and increment spelling inferred
            {
                IObject* const soldier = soldiers[i]; // [CHOSEN, not recovered] local inferred from preserved soldier pointer
                const Vec3& soldierPosition = soldier->getAbsolutePosition(); // [CHOSEN, not recovered] reference inferred from direct loads

                Vec3 from = soldierPosition.plus(Vec3(0.0f, 1.0f, 0.0f)); // [CHOSEN, not recovered] plus and temporary match vector stores
                Vec3 delta(0.0f, -2.0f, 0.0f); // [CHOSEN, not recovered] constructor inferred from three stores
                Vec3 hitNormal; // [CHOSEN, not recovered] default construction accounts for zeros
                Vec3 hitPosition; // [CHOSEN, not recovered] default construction accounts for zeros
                float planeDist;
                float along;
                int material = 1; // [CHOSEN, not recovered] declaration order inferred from register use
                CollisionFaceInfo faceInfo; // [CHOSEN, not recovered] reconstructed output type at minus 0x88

                if (mesh->getDistancePeek(2, false, // [CHOSEN, not recovered] direct condition follows return test
                                          object->getAbsoluteTransformation(), // [CHOSEN, not recovered] inline arguments match reverse call order
                                          object->getInvAbsoluteTransformation(), // [CHOSEN, not recovered] inline arguments match reverse call order
                                          from, delta, hitNormal, hitPosition,
                                          planeDist, along, &material, &faceInfo, // [CHOSEN, not recovered] address of reconstructed face record
                                          true, false))
                {
                    soldier->setAbsolutePosition(hitPosition.plus(Vec3(0.0f, 1.0f, 0.0f))); // [CHOSEN, not recovered] plus and temporary match vector stores

                    IPhysicsNode* const node = static_cast<IPhysicsNode*>( // [CHOSEN, not recovered] typed local for physics node
                        object_detail::LayoutAccess::physicsNode(soldier)); // [CHOSEN, not recovered] existing accessor for offset 0x44
                    if (node) // [CHOSEN, not recovered] nested test matches null branch
                        node->reset(true);
                }
            }
        }
    }

    setUseDestroyedCollision(object->getChild(), useDestroyed);
    setUseDestroyedCollision(object->getSibling(), useDestroyed);
}

inline ObjectInterfacePredicator::ObjectInterfacePredicator(unsigned int flags, unsigned int iid) // [CHOSEN, not recovered] identical inline definition after caller
    : ObjectFlagPredicator(flags), m_iid(iid) /* RECON: different 33:13842 */ {} // [CHOSEN, not recovered] existing constructor body retained

 
 
void ArmorGLComp::destroyOrResetObject()
{
    if (m_object->getTemplate()->getClassID() != CID_SoldierTemplate)
    {
        game->destroyObject(m_object);
        return;
    }
    IPlayerControlObject* pco =
        static_cast<IPlayerControlObject*>(m_object->queryInterface(IID_IPlayerControlObject));
    if (!pco || !pco->getOccupingPlayer())                                    
        game->destroyObject(m_object);
}

void ArmorGLComp::StopAllEffects()
/* RECON: different 33:19712 */ {
    for (int i = 0; i < m_effectCount; ++i)
    {
        const unsigned int id = m_effectIds[i];
        IObject* found = 0;
        for (IObject* child = m_object->getChild(); child; child = child->getSibling())
        {
            if (child->getObjectId() == id)                                   
            {
                found = child;
                break;
            }
        }
        if (found)
            found->destroy(true);
    }
}

 
 
 
void ArmorGLComp::reset()
/* RECON: different 33:48996 */ {
    m_lastHitPlayer = WeakPtr<IPlayer>();
    m_lastHitMaterialIndex = -1;
    m_effectCount = 0;
    m_lastCollisionHeight = -1.0f;
    m_criticalDamageTimer = 0.0f;
    m_waterDamageTimer = 0.0f;
    m_deepWaterDamageTimer = 0.0f;
    m_lastGroundHitMaterialIndex = -1;
    m_byte57 = false;
    m_wasInWater = false;
    m_collisionWithWater = false;
    m_inDeepWater = false;
    m_lastHitCanTK = true;
    updateStatus(m_template->m_maxHitPoints, true);
    m_hitPoints = m_template->m_maxHitPoints;
    m_wreckTime = 0.0f;
    m_destroyedTime = -1.0f;
    m_healAccumulated = 0;
    m_damageFromPlayers.clear();
    m_teamDamagePlayers.clear();
    m_byte25C = true;
    m_invulnerableUntilTick = WorldPref::getTickCount()
                            + static_cast<int>(30.0f * *g_invunerableTime);
    m_lastWaterCheckTime = 0.0f;
}

 
 
 
void ArmorGLComp::ResetStrategicObject()
/* RECON: different 33:28088 */ {
    if (!playerManager->getLocalHumanPlayer())
        return;

     
     
    IStrategicObjectComp* strategicObject = static_cast<IStrategicObjectComp*>(
        m_object->queryComponent(IID_IStrategicObjectComp, IID_IStrategicObjectComp));
    if (!strategicObject)
        return;

     
     
     
     
    const std::string name = strategicObject->getStrategicObjectName();           
    const std::string key  = name + static_cast<char>(strategicObject->getIndex() + '0');    

    std::map<std::string, StrategicObjectHolder*>* holders =
        gameLogic->getStrategicObjectMap();
    std::map<std::string, StrategicObjectHolder*>::iterator it = holders->find(key);
    if (it != holders->end())
        it->second->setNrDestroyedObjects(0);           
}

static int stub_77(int*) /* RECON: stub 33:2031 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; stub_77(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_77(a); } return x+y+z; }  
void ArmorGLComp::setUseDestroyedLod(bool useDestroyed, bool fromInit)
{
    if (m_object->getTemplate()->getClassID() == CID_SoldierTemplate)
        return;
    IObject* root = getRootParent(m_object);
    setUseDestroyedLodRecursive(root, useDestroyed);
    setUseDestroyedCollision(root, useDestroyed);
    if (!useDestroyed && !fromInit)
    {
         
         
        IObject* object = m_object;
        void* payload = object_detail::LayoutAccess::aiObject(object);       
        if (payload && object->getTemplate()->getClassID() == CID_DestroyableObjectTemplate)
            eventManager->postEvent(static_cast<EventCategory>(3), 18u, payload, 0.0f);    
    }
}


 
namespace {
    float* const g_armorInvunerableTimeAfterWreck = hfe::Vars::getFloat("armor-invunerable-time-afterwreck", 1.0f);    
    float* const g_armorMaxSoldierWreckTime       = hfe::Vars::getFloat("armor-max-soldier-wrecktime", 60.0f);         

     


     
     
     
    bool playEffectAllowed(IObject*  )
    /* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
         
        return false;
#else
        if (IObject::useForceDestroy)                             
            return false;
        if (isDedicated())                                        
            return false;
        if (gameLogic->isPrecaching())                            
            return false;
        if (gameLogic && gameLogic->getGameStatus() != 1)         
            return false;
        return true;
#endif
    }

     
     
    inline void addScaledRow(Vec3& sum, const float* row, float scale)
    /* RECON: unverified */ {
        Vec3 product;
        product.x = scale * row[0];
        product.y = scale * row[1];
        product.z = scale * row[2];
        sum.x = product.x + sum.x;
        sum.y = product.y + sum.y;
        sum.z = product.z + sum.z;
    }

     
     
     
     
#if DEDICATED && !defined(_MSC_VER)
    void geometrySetDamageFade(void* geometry, float fraction)
    /* RECON: unverified */ {
        geom::GeometryInstanceData* const instance=static_cast<geom::GeometryInstanceData*>(geometry);
        instance->m_float28=((float)(fraction));
        instance->setOpacity(((float)(((fraction)*((instance->m_float2C))))));
    }
#else
    void geometrySetDamageFade(void* geometry, float fraction)
    /* RECON: unverified */ {
        geom::GeometryInstanceData* const instance = static_cast<geom::GeometryInstanceData*>(geometry);
        instance->m_float28 = fraction;
        instance->setOpacity(fraction * instance->m_float2C);
    }
#endif

    IPlayerControlObject* findPco(IObject* start)
    /* RECON: unverified */ {
        for (IObject* o = start; o; o = o->getParent())
            if (void* p = o->queryInterface(IID_IPlayerControlObject))
                return static_cast<IPlayerControlObject*>(p);
        return 0;
    }

     
     
    inline unsigned int lehmerStep(unsigned int x, unsigned int factor)
    /* RECON: unverified */ {
        const unsigned int lo = (x & 0xFFFFu) * factor;
         
         
        const int hi = (static_cast<int>(x) >> 16) * static_cast<int>(factor);
        const int carry = static_cast<int>(lo >> 16) + hi;
        unsigned int r = (lo & 0xFFFFu)
                       + ((static_cast<unsigned int>(carry) & 0x7FFFu) << 16)
                       + static_cast<unsigned int>(carry >> 15);
        const int reduced = static_cast<int>(r - 0x7FFFFFFFu);
        return reduced < 0 ? r : static_cast<unsigned int>(reduced);
    }
}

 
DamageFromPlayer::DamageFromPlayer(IPlayer* p, float a, double t)
    : player(p->getWeakPtr()), amount(a), worldTime(t)
{
}

 
 
 
void ArmorGLComp::damage(float amount, IPlayer* perpetrator)
/* RECON: different 33:10831 */ {
    if (amount == 0.0f) // [CHOSEN, not recovered] separate early returns inferred from branches
        return;
    if (m_hitPoints <= -m_template->m_wreckHitPoints) // [CHOSEN, not recovered] guard form inferred from unordered comparison
        return;
    if (isInvunerable()) // [CHOSEN, not recovered] virtual call identified by slot
        return;
    if (!gameLogic->isServer()) // [CHOSEN, not recovered] virtual call identified by slot
        return;

    const float hitPoints = m_hitPoints; // [CHOSEN, not recovered] local inferred from retained value
    if (hitPoints > 0.0f && amount > hitPoints) // [CHOSEN, not recovered] combined condition follows two comparisons
    {
        const bool stationary = (m_object->getFlags() & IObject::OFHasMobilePhysics) == 0; // [CHOSEN, not recovered] accessor and flag name inferred
        float scale = stationary ? 0.5f : 0.1f; // [CHOSEN, not recovered] ternary and nonmobile factor inferred
        float limit = stationary ? 0.8f : 0.1f; // [CHOSEN, not recovered] ternary and nonmobile limit inferred
        if (!m_template->m_canBeDestroyed)
        {
            scale = 0.9f; // [CHOSEN, not recovered] unconfirmed override retained from reconstruction
            limit = 0.9f; // [CHOSEN, not recovered] unconfirmed override retained from reconstruction
        }
        const float difference = hitPoints - amount; // [CHOSEN, not recovered] local inferred from early subtraction
        const float maxOver = m_template->m_wreckHitPoints * limit; // [CHOSEN, not recovered] local and product order inferred
        float over = fabsf(difference) * scale; // [CHOSEN, not recovered] absolute value and product form inferred
        if (over > maxOver) // [CHOSEN, not recovered] clamp form inferred from conditional move
            over = maxOver;
        amount = hitPoints + over; // [CHOSEN, not recovered] sum operand order inferred
    }

#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] same copy path as UpdateUpSideDownDamage
    TransformCopy transform(m_object->getAbsoluteTransformation()); // [CHOSEN, not recovered] existing helper matches row initialization
    Mat4& rotation = *reinterpret_cast<Mat4*>(&transform); // [CHOSEN, not recovered] view four rows as Mat4
    { // [CHOSEN, not recovered] temporary lifetime inferred from stack reuse
        const TransformCopy source(rotation); // [CHOSEN, not recovered] existing helper for second row copy
        rotation.setTranspose(*reinterpret_cast<const Mat4*>(&source)); // [CHOSEN, not recovered] view copied rows as Mat4
    }
#else // [CHOSEN, not recovered] other builds lack TransformCopy
    Mat4 rotation = m_object->getAbsoluteTransformation(); // [CHOSEN, not recovered] equivalent copy for other builds
    rotation.setTranspose(Mat4(rotation)); // [CHOSEN, not recovered] equivalent transpose for other builds
#endif // [CHOSEN, not recovered] matches existing helper guard
    const float x = m_lastHitPlace.x, y = m_lastHitPlace.y, z = m_lastHitPlace.z; // [CHOSEN, not recovered] locals inferred from initial loads
    const float lx = rotation.m[0] * x + rotation.m[4] * y + rotation.m[8] * z; // [CHOSEN, not recovered] local and operand order inferred
    const float ly = rotation.m[1] * x + rotation.m[5] * y + rotation.m[9] * z; // [CHOSEN, not recovered] local and operand order inferred
    const float lz = rotation.m[2] * x + rotation.m[6] * y + rotation.m[10] * z; // [CHOSEN, not recovered] local and operand order inferred
    m_lastHitPlace.set(lx, ly, lz); // [CHOSEN, not recovered] setter inferred from three stores
    const Vec3 hit = m_lastHitPlace; // [CHOSEN, not recovered] copy form inferred from stack stores
    if (hit.z > 1.0f) // [CHOSEN, not recovered] nested tests inferred from branch destinations
    {
        if (hit.x > 0.0f) // [CHOSEN, not recovered] positive side first for fallthrough
            m_dword230 = amount + m_dword230; // [CHOSEN, not recovered] sum order follows amount load
        else
            m_dword22C = amount + m_dword22C; // [CHOSEN, not recovered] sum order follows amount load
    }

    _setHitPoints(m_hitPoints - amount);
    m_healAccumulated = 0.0f; // [CHOSEN, not recovered] reset guessed, function not exact
    bool spectacular = false; // [CHOSEN, not recovered] local inferred from shared boolean store
    if (perpetrator) // [CHOSEN, not recovered] conditional assignment form retained
        spectacular = checkIfSpectacularHit(amount); // [CHOSEN, not recovered] local holds return before store
    m_byte238 = spectacular; // [CHOSEN, not recovered] local inferred from shared boolean store
    if (perpetrator && g_godMode) // [CHOSEN, not recovered] combined condition inferred from successive tests
        m_byte238 = true;
    damageCheckPerputrator(perpetrator, amount);
}

 
 
 
 
 
 
 
void ArmorGLComp::damageCheckPerputrator(IPlayer* player, float amount)
/* RECON: different 33:27895 */ {
    if (!player)
        return;
    m_damageFromPlayers.push_back(DamageFromPlayer(player, amount, WorldPref::getWorldTime()));

    if (m_object->getTemplate()->getClassID() == CID_SoldierTemplate)
    {
        for (std::list<WeakPtr<IPlayer> >::iterator it = m_teamDamagePlayers.begin();
             it != m_teamDamagePlayers.end(); ++it)
        {
            if (it->get() == player)
                return;
        }
        float sum = 0.0f;
        for (std::list<DamageFromPlayer>::iterator r = m_damageFromPlayers.begin();
             r != m_damageFromPlayers.end(); ++r)
        {
            if (r->player.get() == player)
                sum = sum + r->amount;
        }
        const float limit = reinterpret_cast<ScoreManager*>(scoreManager)->getTeamDamageLimit();    
        if (sum >= getMaxHitPoints() * limit / 100.0f)
            m_teamDamagePlayers.push_back(player->getWeakPtr());                 
        return;
    }

    IPlayerControlObject* pco = findPco(m_object);
    if (!pco)
        return;
    IPlayerControlObject* rootPco = findPco(getRootParent(m_object));
    std::map<int, IPlayerControlObject*>* pcos = rootPco->getPcos();            
    bool occupied = false;
    for (std::map<int, IPlayerControlObject*>::iterator seat = pcos->begin(); seat != pcos->end(); ++seat)
    {
        if (seat->second->getOccupingPlayer())                                  
        {
            occupied = true;
            break;
        }
    }
    if (!occupied && !rootPco->getDefaultTeam())                                
    {
        m_vehicleDamageFromPlayers.clear();
        return;
    }
    m_vehicleDamageFromPlayers.push_back(DamageFromPlayer(player, amount, WorldPref::getWorldTime()));
}

 
 
 
 
 
 
void ArmorGLComp::_setHitPoints(float hitPoints)
/* RECON: different 33:11551 */ {
    const float current = m_hitPoints;
    m_previousHitPoints = m_hitPoints;
    const float ceiling = ceilf(current);
    ArmorGLCompTemplate* t = m_template;
    if (hitPoints > ceiling && !(t->m_maxHitPoints < hitPoints))
    {
        IPlayerControlObject* pco = findPco(m_object);
        if (pco && gameLogic->isServer())
        {
            if (m_object->getTemplate()->getClassID() == CID_SoldierTemplate)
            {
                if (IPlayer* p = pco->getOccupingPlayer())                      
                    p->setHealRepairedAtTick(WorldPref::getTickCount(), false, false);    
            }
            else
            {
                IPlayerControlObject* rootPco = findPco(getRootParent(m_object));
                std::map<int, IPlayerControlObject*>* pcos = rootPco->getPcos();    
                for (std::map<int, IPlayerControlObject*>::iterator seat = pcos->begin();
                     seat != pcos->end(); ++seat)
                {
                    if (IPlayer* p = seat->second->getOccupingPlayer())
                        p->setHealRepairedAtTick(WorldPref::getTickCount(), false, true);
                }
            }
        }
        t = m_template;
    }

    float value = t->m_maxHitPoints;
    if (hitPoints <= value)
    {
        value = -t->m_wreckHitPoints;
        if (value <= hitPoints)
            value = hitPoints;
    }
    m_hitPoints = value;
    if (!t->m_canBeDestroyed)
    {
        float floor = -t->m_wreckHitPoints;
        if (floor <= m_hitPoints)
            floor = m_hitPoints;
        m_hitPoints = floor;
    }
    updateStatus(m_hitPoints, true);
    playEffect();
}

 
 
 
void ArmorGLComp::updateStatus(float hitPoints, bool notify)
/* RECON: different 33:64771 */ {
    bool rootIsLive = false;
    IObject* obj = m_object;
    m_sendingMessage = true;
    IObject* root = getRootParent(obj);
    if (root && (object_detail::LayoutAccess::flags(root) & 0x20) == 0)
        rootIsLive = true;

#if !DEDICATED
     
    if (((m_template->m_showDamageAsDirt)>(0.0f)) && root)
    {
        if (void* geometry = object_detail::LayoutAccess::geometry(root))
        {
            if (((hitPoints)>(m_template->m_showDamageAsDirt)))
                geometryShowDamage(geometry, 1, 0);
            else
                geometryShowDamage(geometry, 0, 1);
        }
    }
#endif

    ArmorGLCompTemplate* t;
    float hp;
    if (hitPoints <= 0.0f && !m_destroyed)
    {
        if (m_byte238)
        {
            t = m_template;
            if (t->m_destroyOnSpectacularDeath)
            {
                m_pendingDestroy = true;
                return;                                                         
            }
        }
        getRootParent(m_object)->updateFlags(2048, 0);                          
        m_destroyed = true;
        t = m_template;
        m_criticallyDamaged = true;
        m_byte58 = true;
        if (t->m_canBeDestroyed)
        {
            const unsigned int tick = WorldPref::getTickCount();
            const float window = 30.0f * *g_armorInvunerableTimeAfterWreck;
            m_invulnerableUntilTick = static_cast<int>(window) + tick;
        }
        m_lastHitTimeout = 10.0f;
        m_wreckTime = static_cast<float>(WorldPref::getWorldTime());
        if (m_template->m_wreckDelay <= 0.0099999998f)
            setUseDestroyedLod(true, false);
        else
            objectManager->postMessage(m_object, static_cast<TemplateMessage>(39), m_template->m_wreckDelay);    
        onDestroyedObjectAI();
        if (notify && rootIsLive)
            m_object->handleMessage(static_cast<TemplateMessage>(24), 0, false);    
        t = m_template;
        if (t->m_explosionDamage > 0.0f)
        {
            IPlayer* lastHit = m_lastHitPlayer.get();
            Vec3 pos = m_object->getAbsolutePosition();
            gameLogic->handleExplosion(pos, m_template->m_explosionRadius, m_template->m_explosionMaterial,
                                       m_template->m_explosionDamage, lastHit, this, -1, 0, 0,
                                       m_template->m_explosionForce, m_object, 0, 1.0f, m_lastHitCanTK,
                                       true);                                   
            if (m_template->m_useMMOnDeath)
            {
                Vec3 normal( 0.0f, 0.0f, 0.0f );
                unsigned char material = 0;
                const Vec3 p = m_object->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
                 
                const float ground = ((float)(static_cast<IHeightmapCluster*>(heightmapCluster)
                                         ->getHeightAndNormalInWorldCoords(p.x, p.z, normal, material)));
#else
                const float ground = static_cast<IHeightmapCluster*>(heightmapCluster)
                                         ->getHeightAndNormalInWorldCoords(p.x, p.z, normal, material);    
#endif
                const float radius = m_object->getPhysicBoundingRadius();       
#if DEDICATED && !defined(_MSC_VER)
                if (ground_contact_arithmetic::explosionTouchesGround(ground, p.y, radius))
#else
                if (ground >= p.y - radius)
#endif
                {
                    Vec3 at( p.x, ground, p.z );
                    Vec3 zero( 0.0f, 0.0f, 0.0f );
                    Vec3 negated( -normal.x, -normal.y, -normal.z );
                    gameLogic->doImpact(m_template->m_explosionMaterial, material,
                                        static_cast<MaterialCollisionType>(0), at, normal, negated,
                                        m_object, 0, 0, 0, zero, false);        
                }
            }
            if (gameLogic->isServer())
            {
                IPhysicsNode* node =
                    static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(m_object));
                if (node)
                {
                    float force = m_template->getExplosionForce();              
                    if (force > m_template->getExplosionForceMax())              
                        force = m_template->getExplosionForceMax();
                    Vec3 impulse( 0.0f, force, 0.0f );
                    node->setIsAwake();                                         
                    Vec3 zero( 0.0f, 0.0f, 0.0f );
                    node->addAccelerationAtRelativePosition(zero, impulse);     
                }
            }
        }
        t = m_template;
        hp = m_hitPoints;
    }
    else if (hitPoints > 0.0f && m_destroyed)
    {
        if (m_object->getTemplate()->getClassID() != CID_SoldierTemplate)
        {
            setUseDestroyedLod(false, false);
            m_destroyed = false;
            m_byte188 = false;
            if (rootIsLive)
                m_object->handleMessage(static_cast<TemplateMessage>(25), 0, false);
        }
        if (void* geometry = object_detail::LayoutAccess::geometry(m_object))
            geometryInitDamageState(geometry);                                  
        m_wreckTime = 0.0f;
        m_destroyedTime = -1.0f;
        t = m_template;
        hp = m_hitPoints;
    }
    else
    {
        t = m_template;
        if (-t->m_wreckHitPoints < m_hitPoints)
            hp = m_hitPoints;
        else
        {
            if (object_detail::LayoutAccess::aiObject(m_object))
            {
                if (m_object->getTemplate()->getClassID() != CID_DestroyableObjectTemplate)
                    m_object->setComponent(ai::IID_IAIObject, 0);               
                t = m_template;
            }
            if (t->m_wreckExplosionDamage > 0.0f)
            {
                IPlayer* lastHit = m_lastHitPlayer.get();
                Vec3 pos = m_object->getAbsolutePosition();
                gameLogic->handleExplosion(pos, m_template->m_wreckExplosionRadius,
                                           m_template->m_wreckExplosionMaterial,
                                           m_template->m_wreckExplosionDamage, lastHit, this, -1, 0, 0,
                                           m_template->m_wreckExplosionForce, m_object, 0, 1.0f,
                                           m_lastHitCanTK, true);
                t = m_template;
            }
            hp = m_hitPoints;
        }
    }

    const float criticalDamage = t->m_criticalDamage;
    m_sendingMessage = false;
    m_criticallyDamaged = criticalDamage > hp;
    if (m_destroyed)
    {
        if (getStatus() != m_status && !m_byte59)
        {
            m_byte59 = true;
            m_byte5A = false;
            updateStrategicObject(true);
            m_status = getStatus();
        }
    }
    else
    {
        if (getStatus() != m_status && !m_byte5A)
        {
            m_byte59 = false;
            m_byte5A = true;
            updateStrategicObject(false);
            m_status = getStatus();
        }
    }
}

 
 
 
void ArmorGLComp::updateDestroy()
/* RECON: different 33:62225 */ {
#if DEDICATED && !defined(_MSC_VER)
    const float worldTime=((float)((WorldPref::getWorldTime())));
    ArmorGLCompTemplate* t=m_template;
    bool ready=active_object_arithmetic::after(worldTime,t->m_timeToStayAsWreck,m_wreckTime);
#else
    const float worldTime = static_cast<float>(WorldPref::getWorldTime());
    ArmorGLCompTemplate* t = m_template;
    bool ready = worldTime > t->m_timeToStayAsWreck + m_wreckTime;
#endif
    const bool belowFloor = -t->m_wreckHitPoints >= m_hitPoints;
    if (m_object->getTemplate()->getClassID() != CID_SoldierTemplate)
    {
        if (belowFloor)
            ready = true;
    }
    else
    {
        IObject* obj = m_object;
        if (!obj->getParent())
        {
            if (!static_cast<Soldier*>(m_object)->hasRagdollLanded())
                ready = false;
            obj = m_object;
        }
        IPlayerControlObject* pco = static_cast<IPlayerControlObject*>(
            obj->queryInterface(IID_IPlayerControlObject));
        if (pco && pco->getOccupingPlayer())
            ready = false;
#if DEDICATED && !defined(_MSC_VER)
        if (active_object_arithmetic::after(worldTime,*g_armorMaxSoldierWreckTime,m_wreckTime))
#else
        if (worldTime > *g_armorMaxSoldierWreckTime + m_wreckTime)
#endif
            ready = true;
    }
    if (ready && m_destroyedTime == -1.0f)
        m_destroyedTime = worldTime;

    bool expired = false;
    if (ready)
    {
#if DEDICATED && !defined(_MSC_VER)
        float left=active_object_arithmetic::wreckRemaining(m_template->m_timeToStayAfterDestroyed,m_destroyedTime,worldTime,expired);
#else
        float left = m_template->m_timeToStayAfterDestroyed + m_destroyedTime - worldTime;
        if (left <= 0.0f)
            left = 0.0f;
#endif
        IObject* obj = m_object;
#if !DEDICATED || defined(_MSC_VER)
        expired = left <= 0.0f;
#endif
        if (object_detail::LayoutAccess::geometry(obj))
        {
            if (obj->getTemplate()->getClassID() == CID_SoldierTemplate)
            {
#if DEDICATED && !defined(_MSC_VER)
                const float fractionLive=(((left))/((m_template->m_timeToStayAfterDestroyed)));
                float fraction=fractionLive;
                if ((((0))>(fraction))) fraction=(0);
                else if (((fraction)>((1)))) fraction=(1);
#else
                float fraction = left / m_template->m_timeToStayAfterDestroyed;
                if (0.0f > fraction)
                    fraction = 0.0f;
                else if (fraction > 1.0f)
                    fraction = 1.0f;
#endif
                geometrySetDamageFade(object_detail::LayoutAccess::geometry(m_object), fraction);
            }
        }
    }

    if (!gameLogic->isServer())
        return;
    if (expired)
    {
        destroyOrResetObject();
        return;
    }
    if (m_object->getTemplate()->getClassID() == CID_SoldierTemplate)
        return;
#if DEDICATED && !defined(_MSC_VER)
    float bleed=active_object_arithmetic::wreckBleed(m_template->m_wreckHitPoints,m_template->m_timeToStayAsWreck);
#else
    float bleed = m_template->m_wreckHitPoints / (30.0f * m_template->m_timeToStayAsWreck);
#endif
    IObject* obj = m_object;
    if (ai::g_aiInstance && ai::aiInstance()->isBotsGame())                      
    {
        if ((object_detail::LayoutAccess::flags(obj) & 8) != 0)
#if DEDICATED && !defined(_MSC_VER)
            bleed=((float)((((bleed))*((3)))));
#else
            bleed = bleed * 3.0f;
#endif
    }
    Vec3 direction = m_lastHitDirection;
    Vec3 zero( 0.0f, 0.0f, 0.0f );
    gameLogic->giveDamage(obj, bleed, 0, 0, 0, -1, 0, 0, zero, direction, -1, false, true, false);    
}

 
 
 
 
void ArmorGLComp::onDestroyedObjectAI()
/* RECON: different 33:48621 */ {
    IObject* obj = m_object;
    ai::IAIObject* aiObject = static_cast<ai::IAIObject*>(object_detail::LayoutAccess::aiObject(obj));
    if (!aiObject)
        return;
    const bool soldier = obj->getTemplate()->getClassID() == CID_SoldierTemplate;
    bool notify = false;
    if (object_detail::LayoutAccess::parent(m_object) || !soldier)
        notify = true;
    void* target = aiObject;
    if (soldier)
    {
        if (IPlayerControlObject* pco = findPco(m_object))
        {
            if (IPlayer* occupant = pco->getOccupingPlayer())
                target = object_detail::LayoutAccess::aiObject(occupant->getVehicle());    
        }
    }
    else if (m_object->getTemplate()->getClassID() == CID_DestroyableObjectTemplate)
    {
        notify = false;
        int id = -1;
        if (!m_damageFromPlayers.empty())
        {
            WeakPtr<IPlayer> first = m_damageFromPlayers.front().player;
            if (IPlayer* p = first.get())
                id = p->getId();                                                 
        }
        struct { int id; void* aiObject; } payload = { id, aiObject };
        eventManager->postEvent(ECAI, 17, &payload, 0.0f);
    }
    if (notify)
    {
        eventManager->postEvent(ECAI, 14, target, 0.0f);
        ai::IAIObject* replacement = aiObject->getWreckObject(m_object);
        m_object->setComponent(ai::IID_IAIObject, 0);
        if (replacement)
        {
            m_object->setComponent(ai::IID_IAIObject, replacement);
            replacement->release();
        }
    }
}

 
 
 
 
 
void ArmorGLComp::updateWreckStatus()
/* RECON: different 33:12127 */ {
    ArmorGLCompTemplate* t = m_template;
    if (!(-t->m_wreckHitPoints >= m_hitPoints))
        return;
    IObject* obj = m_object;
    if (object_detail::LayoutAccess::aiObject(obj))
    {
        if (obj->getTemplate()->getClassID() != CID_DestroyableObjectTemplate)
            m_object->setComponent(ai::IID_IAIObject, 0);
        t = m_template;
    }
    if (t->m_wreckExplosionDamage > 0.0f)
    {
        IPlayer* lastHit = m_lastHitPlayer.get();
        Vec3 pos = m_object->getAbsolutePosition();
        gameLogic->handleExplosion(pos, m_template->m_wreckExplosionRadius, m_template->m_wreckExplosionMaterial,
                                   m_template->m_wreckExplosionDamage, lastHit, this, -1, 0, 0,
                                   m_template->m_wreckExplosionForce, m_object, 0, 1.0f, m_lastHitCanTK,
                                   true);
    }
}

 
 
 
void ArmorGLComp::fullDestroy()
/* RECON: different 33:32469 */ {
    IPlayerControlObject* pco = findPco(m_object);
    if (pco && gameLogic->isServer())
    {
        if (m_object->getTemplate()->getClassID() == CID_SoldierTemplate)
        {
            if (IPlayer* p = pco->getOccupingPlayer())
                p->setHealRepairedAtTick(0, false, false);
        }
        else
        {
            IPlayerControlObject* rootPco = findPco(getRootParent(m_object));
            std::map<int, IPlayerControlObject*>* pcos = rootPco->getPcos();    
            for (std::map<int, IPlayerControlObject*>::iterator seat = pcos->begin();
                 seat != pcos->end(); ++seat)
            {
                if (IPlayer* p = seat->second->getOccupingPlayer())
                    p->setHealRepairedAtTick(0, false, false);
            }
        }
    }
    m_hitPoints = 0.0f;
    updateStatus(m_hitPoints, true);
}

 
 
 
void ArmorGLComp::updateStrategicObject(bool destroyed)
/* RECON: different 33:42429 */ {
    if (!playerManager->getLocalHumanPlayer())
        return;
    IStrategicObjectComp* strategicObject = static_cast<IStrategicObjectComp*>(
        m_object->queryComponent(IID_IStrategicObjectComp, IID_IStrategicObjectComp));
    if (!strategicObject)
        return;
    const std::string name = strategicObject->getStrategicObjectName();         
    const std::string key  = name + static_cast<char>(strategicObject->getIndex() + '0');    
    std::map<std::string, StrategicObjectHolder*>* holders =
        gameLogic->getStrategicObjectMap();
    std::map<std::string, StrategicObjectHolder*>::iterator it = holders->find(key);
    if (it == holders->end())
    {
        Debug(DEBUGTYPE_6, "Game/Objects/GameLogicComp/ArmorGLComp.cpp", 1744, "")
            << "Couldn't update number of destroyed parts!";
    }
    else if (destroyed)
        it->second->setNrDestroyedObjects(it->second->getNrDestroyedObjects() + 1);    
    else
        it->second->setNrDestroyedObjects(it->second->getNrDestroyedObjects() - 1);
}

 
 
 
 
bool ArmorGLComp::checkIfSpectacularHit(float amount)
/* RECON: different 33:54429 */ {
    const float remaining = m_hitPoints - amount;
    io::INetworkable* networkable = m_object->getNetworkable();                 
    unsigned int seed = networkable->m_networkableId;                           
    seed = lehmerStep(seed, 24112u);
    seed = lehmerStep(seed, 26143u);
    const int raw = static_cast<int>(((seed >> 7) | 1u) + 1u);
    const float rolled = ceilf(static_cast<float>(raw) * 0.000000059604645f * 3.0f + 0.0f);
    if (static_cast<int>(rolled) == 3)
    {
        if (fabsf(remaining) > m_template->getHitPoints() / 5.0f               
            || amount > m_template->getHitPoints() * 0.25f)
            return true;
    }
    return false;
}

 
 
 
 
 
void ArmorGLComp::setLastHitDirection(const Vec3& direction, bool force)
/* RECON: different 33:18408 */ {
    if (!(force || gameLogic->isServer()))
        return;
    if (!(m_hitPoints > 0.0f))
        return;
    Vec3& hitDirection = m_lastHitDirection;
    const float x = direction.x;
    const float y = direction.y;
    const float z = direction.z;
    hitDirection.x = x;
    hitDirection.y = y;
    hitDirection.z = z;

    const float squared = x * x + y * y + z * z;
    if (FLT_EPSILON > fabsf(squared - 1.0f))
        return;
    if (FLT_EPSILON > fabsf(squared))
    {
        hitDirection.x = 0.0f;
        hitDirection.y = 0.0f;
        hitDirection.z = 0.0f;
        return;
    }

    const float inverse = 1.0f / sqrtf(squared);
    hitDirection.x = inverse * hitDirection.x;
    hitDirection.y *= inverse;
    hitDirection.z *= inverse;
}

void ArmorGLComp::setLastHitPlayer(IPlayer* player)
/* RECON: different 33:37938 */ {
    if (m_destroyed)
        return;
    if (player)
        m_lastHitPlayer = player->getWeakPtr();
    else
        m_lastHitPlayer = WeakPtr<IPlayer>();
    m_lastHitTimeout = 2.0f;
}

void ArmorGLComp::setLastHitVehicle(IObject* vehicle)
{
    if (vehicle)
        m_lastHitVehicle = vehicle->getWeakPtr();
    else
        m_lastHitVehicle = WeakPtr<IObject>();
}

void ArmorGLComp::setLastHitWeapon(IObject* weapon)
{
    if (weapon)
        m_lastHitWeapon = weapon->getWeakPtr();                                 
    else
        m_lastHitWeapon = WeakPtr<IObject>();
}

 
 
 
 
 
static int stub_100(int*) /* RECON: stub 33:55612 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_100(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_100(a); } return x+y+z; }  
DamageEffects* ArmorGLComp::getWreckEffect(int state)
{
    if (!m_wreckEffects || m_wreckEffects->empty())
        return 0;
    if (state <= 0)
    {
        std::map<int, DamageEffects*>::iterator it = m_wreckEffects->find(state);
        if (it == m_wreckEffects->end())
        {
            it = m_wreckEffects->find(0);
            if (it == m_wreckEffects->end())
                return 0;
        }
        return it->second;
    }
    if (m_wreckEffects->rbegin()->first < state)
        return 0;

    std::map<int, DamageEffects*>::reverse_iterator it;
    std::map<int, DamageEffects*>::reverse_iterator found;
    for (found = it = m_wreckEffects->rbegin(); it != m_wreckEffects->rend(); it++)
    {
        if (it->first < state)
            break;
        found = it;
    }
    return found->second;
}

 
 
 
 
 
 
void ArmorGLComp::playEffect()
/* RECON: different 33:55612 */ {
    if (!playEffectAllowed(m_object))
        return;
    if (!m_effects || m_effects->empty())                                        
        return;

    DamageEffects* const effects = getEffect(0);
    if (effects == m_lastDamageEffects)                                          
        return;
    if (!gameLogic->isServer() && m_byte188 && m_byte25C)                        
        return;

    if (effects)
    {
        int count = 0;
        const std::list<const IObjectTemplate*>& templates  = effects->getEffects(m_byte238);
        const std::list<Vec3>&                   positions  = effects->getPositions(m_byte238);
        const std::list<Vec3>&                   rotations  = effects->getDirections(m_byte238);
        std::list<Vec3>::const_iterator position = positions.begin();
        std::list<Vec3>::const_iterator rotation = rotations.begin();
        for (std::list<const IObjectTemplate*>::const_iterator it = templates.begin();
             it != templates.end(); ++it, ++position, ++rotation)
        {
            const IObjectTemplate* const effectTemplate = *it;
            IObject* const effect = effectTemplate->createObject();
            if (!effect)
                continue;

            if (!m_byte188)
            {
                 
                m_effectIds[count] = effect->getObjectId();                      
                ++count;
                if (count > 31)                                                  
                    Debug(DEBUGTYPE_6, "Game/Objects/GameLogicComp/ArmorGLComp.cpp", 1082, "")
                        << "TBM: can't have more then 32 damage Effects on the same damage level";
                if (effectTemplate->getClassID() == CID_EffectBundleTemplate)
                    static_cast<EffectBundle*>(effect)->overRideTimeToLive(true);
                effect->init();
                m_object->addChild(effect);
                Mat4 transform = Mat4::getIdentity();
#if !DEDICATED
                setObjectRotation(transform, *rotation);
#else
                setRotationZXY(transform, -rotation->z, -rotation->y, -rotation->x);
#endif
                transform.m[12] = position->x;
                transform.m[13] = position->y;
                transform.m[14] = position->z;
                effect->setRelativeTransformation(transform);
            }
            else
            {
                 
                effect->init();
                if (m_template->getAlignLastEffectToHitDirection())              
                {
#if !DEDICATED
                    Mat4 transform = effect->getTransformation();  
#else
                    Mat4 transform = effect->getParent() ? effect->getRelativeTransformation()
                                                         : effect->getAbsoluteTransformation();
#endif
                    Vec3& right   = *reinterpret_cast<Vec3*>(&transform.m[0]);
                    Vec3& up      = *reinterpret_cast<Vec3*>(&transform.m[4]);
                    Vec3& forward = *reinterpret_cast<Vec3*>(&transform.m[8]);
                    Vec3& origin  = *reinterpret_cast<Vec3*>(&transform.m[12]);
                    const Vec3 hitDirection = m_lastHitDirection;                 
                    if (fabsf(hitDirection.x) < 0.000099999997f
                        && fabsf(hitDirection.y) < 0.000099999997f)
                    {
                         
                         
                         
                        right.x = 0.0f;  right.y = 1.0f;  right.z = 0.0f;
                        up.x = 0.0f;     up.y = 0.0f;
                        forward.y = 0.0f; forward.z = 0.0f;
                        if (hitDirection.z < 0.0f)
                        {
                            forward.x = -1.0f;
                            up.z = -1.0f;
                        }
                        else
                        {
                            forward.x = 1.0f;
                            up.z = 1.0f;
                        }
                    }
                    else
                    {
                        forward = hitDirection;
                        right.makeOrthonormalBasis(forward, up);     
                    }
                     
                     
                    const Mat4& owner = m_object->getAbsoluteTransformation();
                    origin.x = owner.m[12];
                    origin.y = owner.m[13];
                    origin.z = owner.m[14];
                    addScaledRow(origin, &owner.m[8], position->z);
                    addScaledRow(origin, &owner.m[4], position->y);
                    addScaledRow(origin, &owner.m[0], position->x);
                    effect->setAbsoluteTransformation(transform);
                }
                else
                {
                     
                     
                    Mat4 transform = Mat4::getIdentity();
#if !DEDICATED
                    setObjectRotation(transform, *rotation);
#else
                    setRotationZXY(transform, -rotation->z, -rotation->y, -rotation->x);
#endif
                     
                     
                    Vec3& origin = *reinterpret_cast<Vec3*>(&transform.m[12]);
                    addScaledRow(origin, &transform.m[8], position->z);
                    addScaledRow(origin, &transform.m[4], position->y);
                    addScaledRow(origin, &transform.m[0], position->x);
                    const Mat4& owner = m_object->getAbsoluteTransformation();
#if !DEDICATED
                    transform *= owner;  
#else
                    const Mat4 local = transform;
                    transform.mult(local, owner);
#endif
                    effect->setAbsoluteTransformation(transform);
                }
            }
            effect->handleMessage(static_cast<TemplateMessage>(0), 0, false);   
        }
        m_effectCount = count;                                                   
    }
    m_lastDamageEffects = effects;
}

 
 
 
void ArmorGLComp::heal(float amount)
/* RECON: different 33:54397 */ {
    if (!gameLogic->isServer())                                           
        return;
    if (!m_template->m_canBeRepairedWhenWreck && m_destroyed == true)
        return;

    const float hp = amount / 100.0f * m_template->m_maxHitPoints;        
    const float accumulated = m_healAccumulated + hp;
    m_healAccumulated = accumulated;
    if (accumulated > 50.0f || getHitPoints() >= m_template->getMaxHitPoints())
    {
        m_damageFromPlayers.clear();                                      
        m_healAccumulated = 0.0f;
    }
    _setHitPoints(hp + m_hitPoints);
}

 
 
 
bool ArmorGLComp::isInsideRepairRadius(const Vec3& position)
/* RECON: different 33:24022 */ {
    if (m_template->m_repairPoints.empty())
        return true;
    for (int i = 0; i < static_cast<int>(m_template->m_repairPoints.size()); ++i)
    {
        const RepairPoint& point = m_template->m_repairPoints[i];
#if DEDICATED && !defined(_MSC_VER)
         
         
        
        Vec3 delta;
        const Vec3 repairPosition(point.position.x, point.position.y, point.position.z);
        const Vec3 queryPosition(position.x, position.y, position.z);
        delta.x = repairPosition.x - queryPosition.x;
        delta.y = repairPosition.y - queryPosition.y;
        delta.z = repairPosition.z - queryPosition.z;
        const float distance = sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
        if (m_template->m_repairPoints[i].radius >= distance)
#else
        const float x = position.x - point.position.x;
        const float y = position.y - point.position.y;
        const float z = position.z - point.position.z;
        if (std::sqrt(z * z + y * y + x * x) <= point.radius)
#endif
            return true;
    }
    return false;
}

 
 
 
void ArmorGLComp::revive(float amount)
/* RECON: different 33:62465 */ {
    if (getStatus() != 1)
        return;

    IPlayerControlObject* const pco = findPco(m_object);
    if (!pco || !pco->isOccupied())
        return;
    if (!gameLogic->isServer())
        return;

    if (m_object->getTemplate()->getClassID() == CID_SoldierTemplate)
    {
        ISoldier* const soldier = static_cast<ISoldier*>(m_object->queryInterface(IID_ISoldier));
        if (soldier)
        {
            Mat4 transform = m_object->getAbsoluteTransformation();
            transform.m[13] += 1.0f;
            if (!soldier->testIfValidTransformation(SoldierPose_Prone, transform, false))
                return;
        }
    }

    const float revivedHitPoints = m_hitPoints + amount;
    if (revivedHitPoints <= m_template->m_wreckHitPoints)
    {
        updateStatus(0.0f, true);
        m_previousHitPoints = m_hitPoints;
        m_hitPoints = revivedHitPoints;
        return;
    }

    setSoldierIsRevived();
    if (m_object->getNetworkable())
    {
        unsigned short networkableId =
            static_cast<unsigned short>(m_object->getNetworkable()->m_networkableId);
        game->sendGameEventToAllPlaying(
            new PostRemoteEvent(ECGameLogic, 14u, true,
                                &networkableId, 2u, 0.0f));
    }
    m_healAccumulated = 0.0f;
    m_damageFromPlayers.clear();
}

 
 
 
 
void ArmorGLComp::setSoldierIsRevived()
/* RECON: different 33:36494 */ {
    if (m_object->getTemplate()->getClassID() != CID_SoldierTemplate)
    {
#if defined(_MSC_VER)
        __debugbreak();
#else
        std::abort();
#endif
    }

    m_hitPoints = m_template->m_maxHitPoints;
    setUseDestroyedLod(false, false);
    m_destroyed = false;
    m_byte188 = false;
    m_object->handleMessage(static_cast<TemplateMessage>(25), 0, false);
    if (void* geometry = object_detail::LayoutAccess::geometry(m_object))
        geometryInitDamageState(geometry);
    m_wreckTime = 0.0f;
    m_destroyedTime = -1.0f;
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:2031 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
