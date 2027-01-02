/* RECON: partial 33:1223 */ #line 1 "Game/Objects/Game/ArtilleryHandler.cpp"
 
 
 
#include <iostream>
#include "ArtilleryHandler.h"
#include "../../../Platform/X87Compat.h"
#include "ArtilleryArithmetic.h"

#include "RemoteControlledObject.h"
#include "TargetObject.h"
#include "../../../Core/Debug.h"
#include "../../../Core/EventManager.h"
#include "../../../Core/IBase.h"
#include "../../../Core/Ids.h"
#include "../../../Core/System.h"
#include "../../../IO/Network/INetworkable.h"
#include "../../../Physics/BasicPhysicsSystem.h"
#include "../../../Physics/HeightmapCluster.h"
#include "../../../Scene/Object/ObjectPredicator.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Scene/Object/PlayerManager.h"
#include "../../Common/GameEvent.h"
#include "../../GameEvents/ArtilleryEvent.h"
#include "../../GameLogic/SquadManager/ISquadManager.h"
#include "../../IGame.h"
#include "../../IGameLogic.h"
#include "../../Main/Game.h"
#include "../Base/SimpleObjectTemplate.h"
#include "../GameLogicComp/IArmorGLComp.h"
#include "../IObjectTemplate.h"
#include "../IPlayer.h"
#include "../RemoteControlledObjectTemplate.h"
#include "../TargetObjectTemplate.h"
#include "../Weapons/GenericFireArm.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace dice {
namespace hfe {

extern IBase* squadManager;                          

namespace world {

extern IBase* heightmapCluster;                      

namespace {

const int WeaponMessageFire = 7;                     

class RCPredicator : public ObjectPredicator
{
public:
    RCPredicator() : m_unused(0), m_flags(0) /* RECON: unverified */ {}

    virtual bool predicate(IObject* object)
    /* RECON: unverified */ {
        if (!object || !object->getTemplate())
            return false;
        return const_cast<IObjectTemplate*>(object->getTemplate())
                   ->queryImplementation(CID_RemoteControlledObjectTemplate) != 0;
    }

    virtual unsigned int getFlags() const /* RECON: unverified */ { return m_flags; }
    virtual bool performCulling(IObject*) /* RECON: unverified */ { return true; }

private:
    int          m_unused;                           
    unsigned int m_flags;                            
};

IArmorGLComp* armorOf(IObject* object)
/* RECON: unverified */ {
    return static_cast<IArmorGLComp*>(object->getArmorComponent());
}

void normalizeRetail(Vec3& value)
/* RECON: unverified */ {
    const float lengthSquared =
        value.x * value.x + value.y * value.y + value.z * value.z;
    if (std::fabs(lengthSquared - 1.0f) < FLT_EPSILON)
        return;
    if (std::fabs(lengthSquared) >= FLT_EPSILON)
    {
        const float inverseLength = 1.0f / std::sqrt(lengthSquared);
        value.x *= inverseLength;
        value.y *= inverseLength;
        value.z *= inverseLength;
    }
    else
    {
        value = Vec3::getZero();
    }
}

#if DEDICATED && !defined(_MSC_VER)
 
 
typedef float ParabolicDistance;
#else
typedef float ParabolicDistance;
#endif

 
ParabolicDistance calcParabellicXDistance(float gravity, float velocity, float angle, float height)
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
     
    const float sine = sinf(angle);  
    const float time = artillery_arithmetic::parabolicTime(gravity, velocity, height, sine);
    const float cosine = cosf(angle);  
    return ((((cosine)*((velocity))))*((time)));
#else
    const float flightTerm = 2.0f * velocity * std::sin(angle) / gravity;
    const float time = -0.5f * flightTerm +
        std::sqrt(0.5f * flightTerm * (0.5f * flightTerm) -
                  (-2.0f * height) / gravity);
    return std::cos(angle) * velocity * time;
#endif
}

struct ArtilleryHudPayload
{
    ArtilleryHudPayload(const Vec3& p, bool a) : position(p.x, p.y, p.z), accepted(a) /* RECON: unverified */ {}

    Vec3 position;
    bool accepted;
};

}  

ArtilleryManager* ArtilleryManager::m_instance = 0;

ArtilleryManager::ArtilleryManager()
/* RECON: unverified 33:13962 33:51956 */ {
    m_handlers[0] = 0;
    m_handlers[1] = 0;
    if (!m_instance)
        m_instance = this;
}

ArtilleryManager::~ArtilleryManager()
/* RECON: unverified 33:53538 33:66315 */ {
    if (m_handlers[0])
        delete m_handlers[0];
    if (m_handlers[1])
        delete m_handlers[1];
    if (m_instance == this)
        m_instance = 0;
}

void ArtilleryManager::update(float deltaTime)
{
    if (m_handlers[0])
        m_handlers[0]->update(deltaTime);
    if (m_handlers[1])
        m_handlers[1]->update(deltaTime);
}

void ArtilleryManager::init()
/* RECON: different 33:28421 */ {
    if (m_handlers[0])
        delete m_handlers[0];
    if (m_handlers[1])
        delete m_handlers[1];
    m_handlers[0] = new ArtilleryHandler(1);
    m_handlers[1] = new ArtilleryHandler(2);
}

void ArtilleryManager::removeAll()
{
    char stackSpace[0x150];

    if (m_handlers[0])
        delete m_handlers[0];
    if (m_handlers[1])
        delete m_handlers[1];
    m_handlers[0] = 0;
    m_handlers[1] = 0;
}

void ArtilleryManager::reset()
{
    if (gameLogic)
    {
        removeAll();
        init();
    }
}

void ArtilleryManager::refresh()
{
    if (m_handlers[0])
        m_handlers[0]->findArtilleryPieces();
    if (m_handlers[1])
        m_handlers[1]->findArtilleryPieces();
}

 
ArtilleryHandler::ArtilleryHandler(int team)
    : m_team(team)
    , m_minIntervalTicks(0)
    , m_target()
    , m_fireAtTick(0)
    , m_firePending(false)
    , m_activationScale(2.0f)
    , m_fireDelayTicks(60)
    , m_missionActive(false)
{
    findArtilleryPieces();

    TargetObjectTemplate* objectTemplate = static_cast<TargetObjectTemplate*>(
        objectTemplateManager->getTemplate(std::string("UniqueTarget")));
    if (objectTemplate)
    {
        TargetObject* target;
        if (objectTemplate->targetType == 3)
        {
            target = static_cast<TargetObject*>(objectTemplate->createObject());
            if (target)
                target->init();
        }
        else
        {
            if (objectTemplate->getNetworkableInfo().empty())
            {
                Debug(DEBUGTYPE_6, "Game/Objects/Game/ArtilleryHandler.cpp", 189, "").getStream() // [CHOSEN, not recovered] stream address taken before string store
                    << "Target object must be networkable.";
            }
            target = static_cast<TargetObject*>(
                game->createObjectOnAllClients(objectTemplate,
                                               Vec3(), Vec3(), true, 0, 0));
        }

        m_targetObject = target->getWeakPtr();
        target->setTargetActive(false, true);
    }
}

ArtilleryHandler::~ArtilleryHandler()
{
    if (m_targetObject.get())
        game->destroyObject(m_targetObject.get());
}

void ArtilleryHandler::findArtilleryPieces()
/* RECON: different 33:53143 */ {
    m_artillery.clear();

    typedef std::map<unsigned int, IObject*> RemoteObjectMap;
    RemoteObjectMap* objects =
        static_cast<RemoteObjectMap*>(gameLogic->getRemoteControlledObjectMap());
    float longestInterval = 0.0f;

    for (RemoteObjectMap::iterator it = objects->begin(); it != objects->end(); ++it)
    {
        RemoteControlledObject* object = static_cast<RemoteControlledObject*>(it->second);
        const RemoteControlledObjectTemplate* objectTemplate =
            static_cast<const RemoteControlledObjectTemplate*>(object->getTemplate());
        if (objectTemplate->rcType == 1 && object->getTeam() == m_team)
        {
            IArmorGLComp* armor = armorOf(object);
            if (!armor || !armor->isDestroyed())
            {
                ArtilleryObjectStruct entry;
                entry.artillery = object;
                entry.horizontalTurnObject = 0;
                entry.verticalTurnObject = 0;
                entry.missionFailed = false;
                findHelperObjects(entry);
                m_artillery.push_back(entry);

                if (objectTemplate->minTimeBetweenActivation > longestInterval)
                    longestInterval = objectTemplate->minTimeBetweenActivation;
            }
        }
    }

    m_minIntervalTicks = static_cast<int>(longestInterval * 30.0f);
}

 
void ArtilleryHandler::update(float deltaTime)
/* RECON: different 33:14673 */ {
     
     
    if (m_firePending && static_cast<unsigned int>(m_fireAtTick) <
        static_cast<unsigned int>(WorldPref::getTickCount()))
    {
        m_firePending = false;
        doFire();
    }

    if (m_missionActive)
    {
        bool stillTurning = false;
        for (std::list<ArtilleryObjectStruct>::iterator it = m_artillery.begin();
             it != m_artillery.end(); it++)
        {
            ArtilleryObjectStruct& entry = *it;
            RemoteControlledObject* horizontal = entry.horizontalTurnObject;
            if (horizontal)
            {
                const int status = horizontal->updateMission(deltaTime);
                if (status == 1)
                    stillTurning = true;
                else if (status == 3)
                    entry.missionFailed = true;
            }
            RemoteControlledObject* vertical = entry.verticalTurnObject;
            if (vertical)
            {
                const int status = vertical->updateMission(deltaTime);
                if (status == 1)
                    stillTurning = true;
                else if (status == 3)
                    entry.missionFailed = true;
            }
        }
        if (!stillTurning)
            m_missionActive = false;
    }
}

void ArtilleryHandler::findHelperObjects(ArtilleryObjectStruct& artillery)
/* RECON: different 33:19587 */ {
    std::vector<IObject*> children;
    RCPredicator predicator;

    if (artillery.artillery->m_owner)
    {
        getChilds(artillery.artillery->m_owner, children, &predicator, 0);
        for (unsigned int i = 0; i < children.size(); ++i)
        {
            RemoteControlledObject* helper =
                static_cast<RemoteControlledObject*>(children[i]);
            const RemoteControlledObjectTemplate* objectTemplate =
                static_cast<const RemoteControlledObjectTemplate*>(helper->getTemplate());
            if (objectTemplate->rcType == 4)
                artillery.horizontalTurnObject = helper;
            else if (objectTemplate->rcType == 5)
                artillery.verticalTurnObject = helper;
        }
        return;
    }

    Debug(DEBUGTYPE_6, "Game/Objects/Game/ArtilleryHandler.cpp", 308, "")
        << "RC object has no host!";
}

bool ArtilleryHandler::setTarget(Vec2& target)
/* RECON: different 33:22138 */ {
#if DEDICATED && !defined(_MSC_VER)
    const float terrainHeight = ((float)(static_cast<IHeightmapCluster*>(heightmapCluster)
        ->getHeightInWorldCoords(target.x, target.y)));
#else
    const float terrainHeight = static_cast<float>(static_cast<IHeightmapCluster*>(heightmapCluster)
        ->getHeightInWorldCoords(target.x, target.y));
#endif
    const float waterHeight = static_cast<IHeightmapCluster*>(heightmapCluster)
        ->getWaterLevelInWorldCoords(target.x, target.y);

    Vec3 position(target.x, waterHeight > terrainHeight ? waterHeight : terrainHeight, target.y);

    TargetObject* targetObject = static_cast<TargetObject*>(m_targetObject.get());
    targetObject->setAbsolutePosition(position);
    targetObject->setTargetActive(true, true);
    if (setTarget(targetObject))
    {
        m_target = target;
        return true;
    }
    return false;
}

bool ArtilleryHandler::setTarget(IObject* target)
/* RECON: different 33:56851 */ {
    int attempts = 0;
    int successes = 0;
    std::list<ArtilleryObjectStruct>::iterator it;

    for (it = m_artillery.begin(); it != m_artillery.end(); it++)
    {
        ArtilleryObjectStruct& entry = *it;
        RemoteControlledObject* artillery = entry.artillery;
        GenericFireArm* firearm = static_cast<GenericFireArm*>(artillery->getWeapon()); // [CHOSEN, not recovered] inline getter inferred from branch layout
        entry.missionFailed = false;

        float gravity = static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity();
        if (firearm)
        {
            firearm->setTargetObject(target);
            IObjectTemplate* projectileTemplate = firearm->getProjectileTemplate();
            if (projectileTemplate)
            {
                if (projectileTemplate->queryImplementation(CID_SimpleObjectTemplate))
                    gravity *= static_cast<SimpleObjectTemplate*>(
                        projectileTemplate)->m_gravityModifier;
            }
        }

        if (!artillery->getOwner()) // [CHOSEN, not recovered] inline getter and early continue form guessed
            continue; // [CHOSEN, not recovered] early continue form guessed

        Vec3 from = entry.artillery->getAbsolutePosition();
        Vec3 to = target->getAbsolutePosition();
        IWeaponObject* weapon = entry.artillery->m_weapon;
        Vec3 horizontalDirection;
        Vec3 verticalDirection;
        Vec3 projectileDirection;
        Vec3 ignoredHorizontal;
        Vec3 ignoredVertical;
        Vec3 deviatedDirection;

        bool success = calcArtilleryAngles(from, to, firearm->getVelocity(), gravity,
                                           entry.horizontalTurnObject,
                                           entry.verticalTurnObject,
                                           projectileDirection, horizontalDirection,
                                           verticalDirection);
        ++attempts;
        if (!success)
            break;

        ++successes;
        entry.horizontalTurnObject->initMission(horizontalDirection);
        entry.verticalTurnObject->initMission(verticalDirection);

        for (int projectile = 0;
             projectile < static_cast<GenericFireArm*>(weapon)->getBurstSize();
             ++projectile)
        {
            Vec3 deviatedTarget = weapon->deviatePosition(to, projectile);
            calcArtilleryAngles(from, deviatedTarget, firearm->getVelocity(), gravity,
                                entry.horizontalTurnObject, entry.verticalTurnObject,
                                deviatedDirection, ignoredHorizontal, ignoredVertical);
            weapon->setProjectileDeviationFixed(deviatedDirection, projectile);
        }

        m_missionActive = true;
    }

    return successes == attempts;
}

bool ArtilleryHandler::calcArtilleryAngles(Vec3& from, Vec3& to, float velocity, float gravity,
                                            RemoteControlledObject* horizontalTurnObject,
                                            RemoteControlledObject* verticalTurnObject,
                                            Vec3& projectileDirection,
                                            Vec3& horizontalDirection,
                                            Vec3& verticalDirection)
/* RECON: different 33:41522 */ {
    Vec3 direction;
#if DEDICATED && !defined(_MSC_VER)
    direction = artillery_arithmetic::direction(from, to);
#else
    direction.x = to.x - from.x;
    direction.y = to.y - from.y;
    direction.z = to.z - from.z;
    normalizeRetail(direction);
#endif

#if DEDICATED && !defined(_MSC_VER)
    const float height = artillery_arithmetic::heightDifference(to.y, from.y);
#else
    const float height = std::fabs(to.y - from.y);
#endif
    const float quarterPi = 0.78539819f;
#if DEDICATED && !defined(_MSC_VER)
    const float horizontalDistance = artillery_arithmetic::horizontalDistance(from, to);
     
    if ((((horizontalDistance))>(calcParabellicXDistance(gravity, velocity, quarterPi, height))))
        return false;
#else
    const float deltaX = to.x - from.x;
    const float deltaZ = to.z - from.z;
    const float horizontalDistance = std::sqrt(deltaX * deltaX + deltaZ * deltaZ);
    if (horizontalDistance >
        calcParabellicXDistance(gravity, velocity, quarterPi, height))
        return false;
#endif

#if DEDICATED && !defined(_MSC_VER)
     
    const float launchAngle = atanf(artillery_arithmetic::launchArgument(velocity, gravity, horizontalDistance, height));
#else
    const float velocitySquared = velocity * velocity;
    const float factor = 2.0f * velocitySquared / (gravity * horizontalDistance);
    const float halfFactor = 0.5f * factor;
    const float launchAngle =
std::atan
(
        -halfFactor + std::sqrt(halfFactor * halfFactor -
            (velocitySquared * (-2.0f * height) /
                 (horizontalDistance * horizontalDistance * gravity) + 1.0f)));
#endif
    (void)calcParabellicXDistance(gravity, velocity, launchAngle, height);

    const Mat4& horizontalTransform =
        horizontalTurnObject->m_owner->getAbsoluteTransformation();
#if DEDICATED && !defined(_MSC_VER)
    horizontalDirection = artillery_arithmetic::horizontalDirection(direction, horizontalTransform.m[9]);
#else
    const float scale = std::sqrt(
        (direction.y * direction.y - horizontalTransform.m[9] * horizontalTransform.m[9]) /
            (direction.x * direction.x + direction.z * direction.z) + 1.0f);
    horizontalDirection.x = direction.x * scale;
    horizontalDirection.y = horizontalTransform.m[9];
    horizontalDirection.z = direction.z * scale;
#endif

    const Mat4& verticalTransform =
        verticalTurnObject->m_owner->getAbsoluteTransformation();
    verticalDirection.x = verticalTransform.m[8];
    verticalDirection.y = verticalTransform.m[9];
    verticalDirection.z = verticalTransform.m[10];
#if DEDICATED && !defined(_MSC_VER)
     
    const float horizontalLength = artillery_arithmetic::horizontalLength(verticalDirection.x, verticalDirection.z);
    verticalDirection.y = ((float)(((tanf(launchAngle))*((horizontalLength)))));
#else
    verticalDirection.y = std::tan(launchAngle) *
        std::sqrt(verticalDirection.x * verticalDirection.x +
                  verticalDirection.z * verticalDirection.z);
#endif
#if DEDICATED && !defined(_MSC_VER)
    artillery_arithmetic::normalizeVertical(verticalDirection);
    const float cosine = artillery_arithmetic::yawArgument(direction);
#else
    normalizeRetail(verticalDirection);
    float cosine = direction.z /
        std::sqrt(direction.x * direction.x + direction.z * direction.z);
    if (cosine < -1.0f)
        cosine = -1.0f;
    else if (cosine > 1.0f)
        cosine = 1.0f;
#endif
#if DEDICATED && !defined(_MSC_VER)
     
    const float liveYaw = acosf(cosine);  
    float yaw = ((float)(liveYaw));
    if (direction.x < 0.0f)
        yaw = ((float)((((6.2831855f))-(liveYaw))));
#else
    float yaw = std::acos(cosine);
    if (direction.x < 0.0f)
        yaw = 6.2831855f - yaw;
#endif

    Mat4 projectileTransform = Mat4::getIdentity();
    setRotationZXY(projectileTransform, 0.0f,
                   launchAngle * 57.295776f, -yaw * 57.295776f);
    projectileDirection.x = projectileTransform.m[8];
    projectileDirection.y = projectileTransform.m[9];
    projectileDirection.z = projectileTransform.m[10];
    return true;
}
static int stub_18(int*) /* RECON: stub 33:41522 */ { int a[40]; stub_18(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_18(a); } return x+y+z; }
void ArtilleryHandler::requestFire()
{
     
     
    if (static_cast<unsigned int>(WorldPref::getTickCount()) -
            static_cast<unsigned int>(m_fireAtTick) <
        static_cast<unsigned int>(m_minIntervalTicks) -
            static_cast<unsigned int>(m_fireDelayTicks))
    {
        failedFire();
        return;
    }

    m_firePending = true;
    m_fireAtTick = m_fireDelayTicks + WorldPref::getTickCount();
    IObject* target = m_targetObject.get();
    if (target)
        reportFire(target->getAbsolutePosition(), true);
}

void ArtilleryHandler::failedFire()
{
    const Vec3 zero(0.0f, 0.0f, 0.0f);
    reportFire(zero, false);
}

void ArtilleryHandler::reportFire(const Vec3& position, bool accepted)
/* RECON: different 33:44130 */ {
    IPlayer* const localHuman = playerManager->getLocalHumanPlayer();
    const std::list<IPlayer*>& players = playerManager->getPlayers(m_team);

    ArtilleryHudPayload payload(position, accepted);
    for (std::list<IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
#if !DEDICATED
         
         
        if (!isDedicated() && (!localHuman || (*it)->getId() == localHuman->getId()))
        {
            if (!isDedicated())
                eventManager->postEvent(ECHud, 42u, &payload, 0.0f);
            continue;
        }
#endif
        PostRemoteEvent* event =
            new PostRemoteEvent(ECHud, 42u, false, &payload, 16u, 0.0f);
        game->sendGameEventIfConnected((*it)->getId(), event);
    }
}

void ArtilleryHandler::doFire()
/* RECON: different 33:41203 */ {
    if (m_missionActive)
    {
        m_firePending = true;
        return;
    }

    bool firedAny = false;
    const int tick = WorldPref::getTickCount();
    int index = 0;
    for (std::list<ArtilleryObjectStruct>::iterator it = m_artillery.begin();
         it != m_artillery.end(); ++it, ++index)
    {
        RemoteControlledObject* artillery = it->artillery;
        if (!it->missionFailed &&
            gameLogic->getRemoteControlledObject(artillery->m_objectId))
        {
            IObject* owner = artillery->m_owner;
            IArmorGLComp* armor = owner ? armorOf(owner) : 0;
            if (!owner || !armor || !armor->isDestroyed())
            {
                firedAny = true;
                GenericFireArm* firearm =
                    static_cast<GenericFireArm*>(artillery->m_weapon);
                firearm->m_dword1C4 = index + tick;

                IObject* root = getRootParent(artillery);
                io::INetworkable* networkable = root->getNetworkable();
                if (networkable)
                {
                    ArtilleryEvent* event = new ArtilleryEvent();
                    event->m_team = 0;
                    event->m_fireTick = index + tick;
                    event->m_artilleryType = ArtilleryEvent::ArtilleryTypeDidFire;
                    event->m_weaponNetId = networkable->m_networkableId;
                    game->sendGameEventToAllConnected(event);
                }

                const int commanderId =
                    static_cast<ISquadManager*>(squadManager)->getCommander(m_team);
                IPlayer* commander = playerManager->getPlayerFromId(commanderId);
                firearm->enableWeapon();
                firearm->setPlayer(commander);
                firearm->m_byte208 = true;
                firearm->handleMessage(
                    static_cast<TemplateMessage>(WeaponMessageFire), 0, false);
            }
        }
    }

    if (!firedAny)
        failedFire();
}

bool ArtilleryHandler::haveAnyArtillery()
/* RECON: different 33:47882 */ {
    int count = 0;
    for (std::list<ArtilleryObjectStruct>::iterator it = m_artillery.begin();
         it != m_artillery.end(); ++it)
    {
        RemoteControlledObject* artillery = it->artillery;
        if (artillery && artillery->m_owner)
        {
            IArmorGLComp* armor = armorOf(artillery->m_owner);
            if (armor && !armor->isDestroyed())
                ++count;
        }
    }
    return count > 0;
}

}  
}  
}  
/* RECON: missing 33:17927 dice::hfe::world::_GLOBAL__N__ZN4dice3hfe5world16ArtilleryManager10m_instanceE::RCPredicator::getFlags */
/* RECON: missing 33:20136 std::list::erase */
/* RECON: missing 33:20689 dice::hfe::world::_GLOBAL__N__ZN4dice3hfe5world16ArtilleryManager10m_instanceE::RCPredicator::performCulling */
/* RECON: missing 33:33211 dice::hfe::world::_GLOBAL__N__ZN4dice3hfe5world16ArtilleryManager10m_instanceE::RCPredicator::predicate */
/* RECON: missing 33:50070 std::list::resize */
