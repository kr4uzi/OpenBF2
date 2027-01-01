/* RECON: partial 33:905 */ #line 1 "Game/Objects/SpawnPoint.cpp"
 

#include "SpawnPoint.h"
#include "SpawnRotationArithmetic.h"
#include "../../Platform/X87Compat.h"

#include "../../Core/Ids.h"
#include "../IGameLogic.h"                                     
#include "../GameLogic/SpawnSystem/SpawnManager.h"             
#include "../../Core/System.h"                                 
#include <map>
#include <vector>
#include "../../Scene/Object/ObjectManager.h"                  
#include "../../Scene/Object/ObjectPredicator.h"               
#include "../../Physics/HeightmapCluster.h"                    
#include "GameLogicComp/IArmorGLComp.h"                        
#include "IPlayer.h"                                           
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    
#include "Game/ControlPoint.h"                                 
#include "ObjectLayoutAccess.h"                               
#include "Game/Soldier.h"                                     
#include "Game/EntryPoint.h"                                  
#include "ISoldier.h"
#include "../Utility/Vars.h"
#include "../../AI/AIDLL/AI/Main/BFPathfindingCourier.h"
#include "../../AI/AIDLL/AI/Main/CommonSingletonServer.h"
#include <cfloat>
#include <cmath>
#include <iostream>

namespace dice {
namespace hfe {
namespace world {
static const Vec3 zeroVec(0.0f, 0.0f, 0.0f);
}
}
}

static float* g_terrainSpawnOffset = dice::hfe::Vars::getFloat("spawnpoint-terrain-offset", 1.01f);
static float* g_scatterMinDist = dice::hfe::Vars::getFloat("spawnpoint-scatter-mindist", 3.0f);
static float* g_scatterMaxDist = dice::hfe::Vars::getFloat("spawnpoint-scatter-maxdist", 9.0f);
static int* g_findSpawnPosTestLod = dice::hfe::Vars::getInt("spawnpoint-scatter-testlod", 2);

namespace dice {
namespace hfe {

extern IBase* spawnManager;             

 
 
 
 
 
bool aiPathfindingMapContains(const Vec3& position)
/* RECON: unverified */ {
    return static_cast<const ai::IAIPathfindingCourier*>(
        ai::CommonSingletonServer::m_iaiPathfindingCourier)->isValidPosition(position);
}


 
 
struct SpawnRandomSeed
{
    SpawnRandomSeed(unsigned int s) : value(s) /* RECON: unverified */ {}
    unsigned int value;
};

static SpawnRandomSeed rand(1973272912u);

 
static float randomUnitFloat()
/* RECON: unverified */ {
    rand.value =
        (unsigned int)(((unsigned long long)24112u * rand.value) % 0x7FFFFFFFu);
    rand.value =
        (unsigned int)(((unsigned long long)26143u * rand.value) % 0x7FFFFFFFu);
    return (float)(((rand.value >> 7) | 1u) + 1u) * 0.000000059604645f;
}

SpawnPoint::SpawnPoint(const SpawnPointTemplate* objectTemplate)
    : Object(objectTemplate),
      m_refCount(1),
      m_spawnTemplate(objectTemplate),
      m_spawnPreventionDelay(objectTemplate->m_spawnPreventionDelay),
      m_spawnGroupId(0),
      m_lastSpawnTime(-m_spawnPreventionDelay),
      m_active(objectTemplate->m_active)
/* RECON: different 33:41701 33:65945 */ {
    m_overrideEnterOnSpawn = false;                   
    m_proneOnSpawn = false;                           
    m_bool156 = false;                                

     
     
    rand.value = (objectTemplate->getId() + 1) & 0x7FFFFFFF;
}

SpawnPoint::~SpawnPoint() /* RECON: unverified */ {}


void SpawnPoint::addRef()  { ++m_refCount; }
int  SpawnPoint::getRef()  { return m_refCount; }
int  SpawnPoint::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

 
void* SpawnPoint::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)         return const_cast<SpawnPoint*>(this);
    if (iid == world::IID_IObject) return const_cast<SpawnPoint*>(this);
    if (iid == IID_ISpawnPoint)
        return static_cast<ISpawnPoint*>(const_cast<SpawnPoint*>(this));    
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<SpawnPoint*>(this));    
    return 0;
}

 
 
 
 
 
 
 
void SpawnPoint::init()
{
    Object::init();

    if (m_parent)                                     
        return;
    if (gameLogic->isPrecaching())
        return;

    static_cast<SpawnManager*>(spawnManager)
        ->addSpawnPoint(static_cast<ISpawnPoint*>(this), -1);
}

 
void SpawnPoint::destroy(bool force)
{
    if (!gameLogic->isPrecaching())
        static_cast<SpawnManager*>(spawnManager)
            ->remove(static_cast<const ISpawnPoint*>(this));

    Object::destroy(force);
}

 
 
 
 
 
 
void SpawnPoint::setAbsolutePosition(const Vec3& v)
{
    Object::setAbsolutePosition(v);
    static_cast<SpawnManager*>(spawnManager)->makeAverageGroupPositionDirty(getSpawnGroupId());
}

void SpawnPoint::updateFlags(unsigned int set, unsigned int clear)
{
    Object::updateFlags(set, clear);
    static_cast<SpawnManager*>(spawnManager)->makeAverageGroupPositionDirty(getSpawnGroupId());
}

 
bool SpawnPoint::makeScript(io::IStream* stream)
{
    if (Object::makeScript(stream))
        return true;
    return false;
}

 
 
bool SpawnPoint::spawn(world::IObject* obj, float)
{
    if (!obj)
        return false;
    obj->setAbsolutePosition(getAbsolutePosition());
    return true;
}

 
 
bool SpawnPoint::isOccupied(float) const
/* RECON: different 33:67957 */ {
    return m_spawnPreventionDelay + m_lastSpawnTime > WorldPref::getWorldTime();
}

void SpawnPoint::setActive(bool v)               { m_active = v; }
bool SpawnPoint::getEnterOnSpawn()               { return m_spawnTemplate->m_enterOnSpawn
                                                        || m_overrideEnterOnSpawn; }
bool SpawnPoint::getAIEnterOnSpawn()             { return m_spawnTemplate->m_aiEnterOnSpawn; }
void SpawnPoint::setSpawnGroupId(int id)         { m_spawnGroupId = id; }

 
 
int SpawnPoint::getSpawnGroupId()
{
    if (m_spawnTemplate->m_controlPointId != 0xFFFFFFFFu)
        return static_cast<SpawnManager*>(spawnManager)->getMappedSpawnGroupId(
                   static_cast<int>(m_spawnTemplate->m_controlPointId),
                   static_cast<int>(m_spawnTemplate->m_group));
    return m_spawnGroupId;
}

void SpawnPoint::setOverrideEnterOnSpawn(bool v) { m_overrideEnterOnSpawn = v; }
bool SpawnPoint::getOverrideEnterOnSpawn()       { return m_overrideEnterOnSpawn; }
void SpawnPoint::setProneOnSpawn(bool v)         { m_proneOnSpawn = v; }
bool SpawnPoint::getProneOnSpawn()               { return m_proneOnSpawn || m_bool156; }
bool SpawnPoint::getOnlyForAI() const            { return m_spawnTemplate->getOnlyForAI(); }
bool SpawnPoint::getOnlyForHuman() const         { return m_spawnTemplate->getOnlyForHuman(); }

 
 
 
 


 
 
 
namespace {


 
 
 
 
 
static unsigned char g_spawnPointDynamicVeto = 0;

}  

 
 
namespace world { extern IBase* heightmapCluster; }

bool SpawnPoint::getActive(bool isAI, int team)  // [CHOSEN, not recovered] body form chosen for neighbour's register state
/* RECON: different 33:42665 */ {
    m_bool156 = false;                           

    if (!m_active)
        return false;

     
     
     
     
     
    if (getSpawnGroupId() > 191)
    {
        typedef std::map<unsigned int, world::IObject*> ControlPointMap;
        ControlPointMap* points = gameLogic->getControlPointMap();

        bool sameTeam = false;
        for (ControlPointMap::const_iterator it = points->begin(); it != points->end(); ++it)
        {
            if (static_cast<world::ControlPoint*>(it->second)->getTeam() == team)
            {
                sameTeam = true;
                break;
            }
        }
        if (!sameTeam)
            return false;                        

        if (g_spawnPointDynamicVeto)
            return false;
    }

     
    if (isAI ? m_spawnTemplate->m_onlyForHuman : m_spawnTemplate->m_onlyForAI)
        return false;

     
     
     
     
    world::IArmorGLComp* armour = 0;
    for (world::IObject* o = this; o != 0; o = o->getParent())
    {
         
         
        armour = static_cast<world::IArmorGLComp*>(world::object_detail::LayoutAccess::armorComponent(o));
        if (armour)
            break;
    }
    if (armour)
    {
        if (armour->getStatus() != 0)
            return false;
        if (armour->isCriticalDamaged())
            return false;
    }

     
    if (m_spawnTemplate->m_minSpawnHeight != -1.0f)              
    {
        const Vec3& p = getAbsolutePosition();
        world::IHeightmapCluster* hm =
            static_cast<world::IHeightmapCluster*>(world::heightmapCluster);

#if DEDICATED && !defined(_MSC_VER)
        const float ground = ((float)(hm->getHeightInWorldCoords(p.x, p.z)));  
#else
        const float ground = static_cast<float>(hm->getHeightInWorldCoords(p.x, p.z));       
#endif
        const float water  = hm->getWaterLevelInWorldCoords(p.x, p.z);   
        const float surface = (ground > water) ? ground : water;         

        if ((p.y - surface) < m_spawnTemplate->m_minSpawnHeight)
            return false;
    }

     
    const bool aiEntersOnSpawn = m_spawnTemplate->m_aiEnterOnSpawn && isAI;
    if (!aiEntersOnSpawn && !getEnterOnSpawn())
    {
         
        if (m_spawnTemplate->m_scatterSpawnPositions)
            return true;
        if (m_spawnTemplate->m_allowSpawnCloseToVehicle)
            return true;

         
        std::vector<world::IObject*>& hits = world::objectManager->getObjectTempVector();    
        world::ObjectFlagPredicator predicator(0x1000200u);
        world::objectManager->getObjectsFromGrid(getAbsolutePosition(), 1.0f, hits, &predicator);

        const world::IObject* myRoot = world::getRootParent(this);

        for (std::vector<world::IObject*>::const_iterator it = hits.begin(); it != hits.end(); ++it)
        {
            world::IObject* hit = *it;
            if (world::getRootParent(hit) == myRoot)
                continue;                        

            const unsigned int classId = hit->getTemplate()->getClassID();

            if (classId == world::CID_SoldierTemplate)
            {
                 
                 
                world::IPlayer* occupant =
                    static_cast<world::Soldier*>(hit)->getOccupingPlayer();
                if (occupant && occupant->getIsAlive())
                    return false;                
            }
            if (classId == world::CID_PlayerControlObjectTemplate)
                return false;                    
        }
        return true;                             
    }

     
    return world::BFfindEntryPoint(getAbsolutePosition(), isAI ? 15.0f : 5.0f, team, 0,
                                   false, false, true) != 0;
}

world::IObject* SpawnPoint::getObjectToEnter(bool isAI, int team)
{
    const SpawnPointTemplate* objectTemplate =
        static_cast<const SpawnPointTemplate*>(m_template);
    world::IPlayerControlObject* entry = 0;
    if (getEnterOnSpawn())
    {
        if (isAI)
        {
            entry = world::BFfindEntryPoint(getAbsolutePosition(), 15.0f,
                                            team, 0, false, false, true);
            if (!entry)
                return 0;
        }
        else
        {
            entry = world::BFfindEntryPoint(getAbsolutePosition(), 5.0f,
                                            team, 0, false, false, true);
            if (!entry)
                return 0;
        }
    }
    else if (objectTemplate->m_aiEnterOnSpawn && isAI)
    {
        entry = world::BFfindEntryPoint(getAbsolutePosition(), 15.0f,
                                        team, 0, false, false, true);
        if (!entry)
            return 0;
    }
    return world::getRootParent(reinterpret_cast<world::IObject*>(entry));
}



ISpawnPoint* getSpawnPoint(world::IObject* object)
{
    return static_cast<ISpawnPoint*>(object->queryInterface(IID_ISpawnPoint));    
}


 
float getSoldierYPosOffset()
{
    return 0.875f;
}

 
 
 
bool SpawnPoint::getSpawnPosition(Vec3& out, bool checkAI)
/* RECON: different 33:44712 */ {
    out = getAbsolutePosition();                                    

    const SpawnPointTemplate* t = m_spawnTemplate;

     
    if (!t->m_scatterSpawnPositions || getEnterOnSpawn())            
    {
        out.x += t->m_spawnPositionOffset.x;                         
        out.y += t->m_spawnPositionOffset.y;
        out.z += t->m_spawnPositionOffset.z;
        m_lastSpawnPosition = out;                                   
        return true;
    }

     
    world::IObject* root = world::getRootParent(this);
    if (root->queryInterface(world::IID_ISoldier))
        out.y -= getSoldierYPosOffset();                             

    float zDeg, xDeg, yDeg;
    getRotationZXY(getAbsoluteTransformation(), zDeg, xDeg, yDeg);   

     
    float angle = randomUnitFloat() * 140.0f - 70.0f - yDeg;

     
    const float minRadius = *g_scatterMinDist;
    const float span      = *g_scatterMaxDist - minRadius;
    const float radius    = minRadius + randomUnitFloat() * span;

     
    float offX = 0.0f;
    float offY = 0.0f;
    float offZ = -radius;

    for (int attempt = 0; ; ++attempt)
    {
        Vec3 candidate = out;

        angle += static_cast<float>(attempt) * 72.0f;

        Mat4 basis = Mat4::getIdentity();
        if (fabsf(angle) > 1.192092896e-07f)
        {
            Mat4 rot;
            for (int i = 0; i < 16; ++i) rot.m[i] = 0.0f;
            rot.m[0] = 1.0f; rot.m[5] = 1.0f; rot.m[10] = 1.0f; rot.m[15] = 1.0f;
            Vec3 up; up.x = 0.0f; up.y = 1.0f; up.z = 0.0f;
            setRotateAboutLine(rot, angle, up);
            const Mat4 was = basis;
            basis.rotMult(was, rot);
        }

         
         
        const float rx = basis.m[0] * offX + basis.m[4] * offY + basis.m[8]  * offZ;
        const float ry = basis.m[1] * offX + basis.m[5] * offY + basis.m[9]  * offZ;
        const float rz = basis.m[2] * offX + basis.m[6] * offY + basis.m[10] * offZ;
        offX = rx; offY = ry; offZ = rz;

        candidate.x += rx;
        candidate.y += ry;
        candidate.z += rz;

        if (findValidSpawnPos(out, candidate))
        {
            if (!checkAI || aiPathfindingMapContains(candidate))     
            {
                out = candidate;
                m_lastSpawnPosition = candidate;                     
                return true;
            }
        }

        if (attempt >= 4)
            return false;
    }
}


 
 
 
bool SpawnPoint::findValidSpawnPos(const Vec3& base, Vec3& candidate)
/* RECON: different 33:47129 */ {
    world::ObjectIgnorePredicator pred(0x100u, world::getRootParent(this));
    world::IObject* hitObject = 0;
    Vec3 hitPoint, hitNormal;
    int hitPart;
    Vec3 direction(candidate.x - base.x, candidate.y - base.y, candidate.z - base.z);
    const float lengthSquared = direction.x * direction.x + direction.y * direction.y
                              + direction.z * direction.z;
    const float distance = std::sqrt(lengthSquared);
    if (std::fabs(lengthSquared - 1.0f) >= FLT_EPSILON)
    {
        if (std::fabs(lengthSquared) >= FLT_EPSILON)
        {
            const float scale = 1.0f / std::sqrt(lengthSquared);
            direction.x *= scale;
            direction.y *= scale;
            direction.z *= scale;
        }
        else
            direction = Vec3::getZero();
    }

    world::objectManager->setOverrideLineTestLod(*g_findSpawnPosTestLod);
    for (int divisor = 1; divisor <= 2; ++divisor)
    {
        const float distanceToTry = distance / static_cast<float>(divisor);
        Vec3 position(base.x + direction.x * distanceToTry,
                         base.y + direction.y * distanceToTry,
                         base.z + direction.z * distanceToTry);
#if DEDICATED && !defined(_MSC_VER)
        float ground = ((float)(static_cast<world::IHeightmapCluster*>(world::heightmapCluster)
            ->getHeightInWorldCoords(position.x, position.z)));  
#else
        float ground = static_cast<float>(static_cast<world::IHeightmapCluster*>(world::heightmapCluster)
            ->getHeightInWorldCoords(position.x, position.z));
#endif
        const Vec3 down(0.0f, -4.0f, 0.0f);
        if (world::objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                position, down, &pred, true, false, false, true, 0))
            ground = hitPoint.y > ground ? hitPoint.y : ground;
        else if (candidate.y - 4.0f > ground)
            continue;

        position.y = ground + *g_terrainSpawnOffset;
        world::IObject* rayHit = 0;
        const Vec3 feet(position.x, position.y - getSoldierYPosOffset(), position.z);
        if (world::checkIfRayHitAnyObjectOrGround(base, feet, 0, rayHit, true, false, true, 0))
            continue;

        candidate = position;
        static Mat4 transform = Mat4::getIdentity();
        transform.m[12] = position.x;
        transform.m[13] = position.y;
        transform.m[14] = position.z;
        world::ISoldier* soldier = static_cast<world::ISoldier*>(
            world::getRootParent(this)->queryInterface(world::IID_ISoldier));
        if (soldier && !soldier->testIfValidTransformation(world::SoldierPose_Stand, transform, false))
        {
            if (!soldier->testIfValidTransformation(world::SoldierPose_Prone, transform, false))
                continue;
            m_bool156 = true;
        }
        world::objectManager->setOverrideLineTestLod(-1);
        return true;
    }
    world::objectManager->setOverrideLineTestLod(-1);
    return false;
}


 
 
const Vec3& SpawnPoint::getSpawnRotation()
/* RECON: different 33:31159 */ {
    static Vec3 result;       

     
    if (!m_spawnTemplate->m_scatterSpawnPositions || getEnterOnSpawn())       
    {
        float zDeg, xDeg, yDeg;
        getRotationZXY(getAbsoluteTransformation(), zDeg, xDeg, yDeg);        
        result.x = -yDeg;
        result.y = -xDeg;
        result.z = -zDeg;
        return result;
    }

     
    const Vec3& pos = getAbsolutePosition();                                  
    const Vec3& offset = m_spawnTemplate->m_spawnPositionOffset;              

#if DEDICATED && !defined(_MSC_VER)
    bool nearby;
    Vec3 d = spawn_rotation_arithmetic::direction(pos, offset, m_lastSpawnPosition, nearby);
#else
    Vec3 marker;
    marker.x = pos.x + offset.x;
    marker.y = pos.y + offset.y;
    marker.z = pos.z + offset.z;

     
    Vec3 d;
    d.x = marker.x - m_lastSpawnPosition.x;                                   
    d.y = marker.y - m_lastSpawnPosition.y;
    d.z = marker.z - m_lastSpawnPosition.z;
#endif

     
    if (
#if DEDICATED && !defined(_MSC_VER)
        nearby
#else
        sqrtf(d.x * d.x + d.y * d.y + d.z * d.z) < 1.0f
#endif
    )
    {
        float zDeg, xDeg, yDeg;
        getRotationZXY(getAbsoluteTransformation(), zDeg, xDeg, yDeg);
        result.x = -yDeg;
        result.y = -xDeg;
        result.z = -zDeg;
        return result;
    }

     
     
#if !DEDICATED || defined(_MSC_VER)
    const float len2 = d.x * d.x + d.y * d.y + d.z * d.z;
    if (fabsf(len2 - 1.0f) >= 1.192092896e-07f)
    {
        if (fabsf(len2) >= 1.192092896e-07f)
        {
            const float inv = 1.0f / sqrtf(len2);
            d.x *= inv; d.y *= inv; d.z *= inv;
        }
        else
        {
            d.x = 0.0f; d.y = 0.0f; d.z = 0.0f;
        }
    }
#endif

     
    float s = d.x;
    if (s < -1.0f)      s = -1.0f;                  
    else if (s > 1.0f)  s =  1.0f;

#if DEDICATED && !defined(_MSC_VER)
     
    float yaw = ((asinf(s))*((57.29747f)));  
    if (d.z < 0.0f)
        yaw = (((180))-(yaw));
    result.x = ((float)(yaw));
#else
    float yaw = asinf(s) * 57.29747f;
    if (d.z < 0.0f)
        yaw = 180.0f - yaw;
    result.x = yaw;
#endif
     
    result.y = 0.0f;
    result.z = 0.0f;
    return result;
}

 
 
 
}
}
/* RECON: missing 33:14985 dice::hfe::world::Object::setRotationSecondary */
/* RECON: missing 33:15427 dice::hfe::world::Object::getObjectInDestroyList */
/* RECON: missing 33:21470 dice::hfe::world::Object::getRotationSecondary */
/* RECON: missing 33:24368 dice::hfe::world::Object::handleVisualUpdate */
/* RECON: missing 33:25946 dice::hfe::world::IObject::getGridCullerObject */
/* RECON: missing 33:26066 dice::hfe::world::Object::getMaterial */
/* RECON: missing 33:33423 dice::hfe::world::Object::handleCollision */
/* RECON: missing 33:35525 dice::hfe::world::IObject::getGeometryPart */
/* RECON: missing 33:35567 dice::hfe::world::IObject::getObjectCacheID */
/* RECON: missing 33:35824 dice::hfe::world::Object::getBoundingRadiusModifier */
/* RECON: missing 33:38835 dice::hfe::world::IObject::getArmorInfo */
/* RECON: missing 33:38994 dice::hfe::world::IObject::isCreatedByLocalPlayer */
/* RECON: missing 33:39936 dice::hfe::world::IObject::getNetworkable */
/* RECON: missing 33:41005 dice::hfe::world::Object::getDisableChildren */
/* RECON: missing 33:43935 dice::hfe::world::IObject::getLatencyCullerObject */
/* RECON: missing 33:45661 dice::hfe::world::Object::handlePlayerInput */
/* RECON: missing 33:46619 dice::hfe::world::Object::setGroup */
/* RECON: missing 33:48297 dice::hfe::world::Object::handleUpdate */
/* RECON: missing 33:49315 dice::hfe::world::Object::getClassID */
/* RECON: missing 33:49649 dice::hfe::world::Object::getAlpha */
/* RECON: missing 33:52382 dice::hfe::world::IObject::forceDestroy */
/* RECON: missing 33:55393 dice::hfe::world::Object::setObjectInDestroyList */
/* RECON: missing 33:56573 dice::hfe::world::Object::getLayer */
/* RECON: missing 33:57097 dice::hfe::world::Object::getGroup */
/* RECON: missing 33:58090 dice::hfe::world::Object::handleFrameUpdate */
/* RECON: missing 33:58326 dice::hfe::world::Object::setLayer */
/* RECON: missing 33:58521 dice::hfe::world::IObject::setLatencyCullerObject */
/* RECON: missing 33:58672 dice::hfe::world::IObject::getDecalObject */
/* RECON: missing 33:60901 dice::hfe::world::Object::setUpdateFrequencyType */
/* RECON: missing 33:64765 dice::hfe::world::Object::isObjectDestroyed */
/* RECON: missing 33:66259 dice::hfe::world::Object::getUpdateFrequencyType */
/* RECON: missing 33:66300 dice::hfe::world::Object::handleMessage */
/* RECON: missing 33:68302 dice::hfe::world::IObject::setGridCullerObject */
