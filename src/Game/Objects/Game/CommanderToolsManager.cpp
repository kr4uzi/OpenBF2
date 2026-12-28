/* RECON: partial 33:769 */ #line 1 "Game/Objects/Game/CommanderToolsManager.cpp"
 
#include <iostream>
#include "CommanderToolsManager.h"
#include "../../../Platform/X87Compat.h"
#include "CommanderArithmetic.h"

#include "DropVehicle.h"
#include "../../../Core/EventManager.h"
#include "../../../Core/Ids.h"
#include "../../../Core/System.h"
#include "../../../IO/Network/INetworkable.h"
#include "../../../Physics/HeightmapCluster.h"
#include "../../../Scene/Object/ObjectManager.h"
#include "../../../Scene/Object/ObjectPredicator.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../Common/GameEvent.h"
#include "../../IGame.h"
#include "../../IGameLogic.h"
#include "../../Main/Game.h"
#include "../GameLogicComp/IArmorGLComp.h"
#include "../IObject.h"
#include "../IObjectTemplate.h"
#include "../ObjectLayoutAccess.h"
#include "../IPlayer.h"
#include "../RemoteControlledObjectTemplate.h"
#include "RemoteControlledObject.h"
#include "../../../Scene/Object/PlayerManager.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <list>
#include <map>
#include <string>
#include <vector>
#include "../../../Platform/MsvcRand.h"   

namespace dice {
namespace hfe {
namespace world {

extern IBase* heightmapCluster;                   

namespace {

struct DropVehicleHudPayload
{
    DropVehicleHudPayload(int id, float fraction, const Vec3& pos)
        : objectId(id), remainingFraction(fraction), position(pos) /* RECON: unverified */ {}

    int objectId;
    float remainingFraction;
    Vec3 position;
};

}  

CommanderToolState::CommanderToolState()
{
    reset();
}

CommanderToolState::~CommanderToolState()
{
}

void CommanderToolState::reset()
{
    m_uavActiveTime = 0.0f;
    m_scanActiveTime = 0.0f;
    m_uavReloadTime = 0.0f;
    m_scanReloadTime = 0.0f;
    m_artilleryArmor = 0.0f;
    m_uavArmor = 0.0f;
    m_satelliteArmor = 0.0f;
    m_artilleryCount = 0;
    m_uavCount = 0;
    m_satelliteCount = 0;
    m_dropVehicleCount = 0;
}

void CommanderToolState::resetToysStats()
{
    m_artilleryArmor = 0.0f;
    m_uavArmor = 0.0f;
    m_satelliteArmor = 0.0f;
    m_artilleryCount = 0;
    m_uavCount = 0;
    m_satelliteCount = 0;
}

void CommanderToolState::update(float deltaTime)
{
     
     
    if (m_uavActiveTime > 0.0f)
        m_uavActiveTime -= deltaTime;
    if (m_scanActiveTime > 0.0f)
        m_scanActiveTime -= deltaTime;
    if (m_uavReloadTime > 0.0f)
        m_uavReloadTime -= deltaTime;
    if (m_scanReloadTime > 0.0f)
        m_scanReloadTime -= deltaTime;
}

bool CommanderToolState::launchUAV(const Vec3& position)
/* RECON: different 33:40969 */ {
    if (!getUAVIsReady())
        return false;

     
     
    m_uavActiveTime = gameLogic->getUAVActiveTime();
    const float activeTime = gameLogic->getUAVActiveTime();
    m_uavReloadTime = gameLogic->getUAVReloadTime() + activeTime;
    m_uavPosition = position;
    return true;
}

bool CommanderToolState::startScan()
{
    if (!getScanIsReady())
        return false;

    m_scanActiveTime = gameLogic->getSatelliteScanActiveTime();
    const float activeTime = gameLogic->getSatelliteScanActiveTime();
    m_scanReloadTime = gameLogic->getSatelliteScanReloadTime() + activeTime;
    return true;
}

 
 
Vec3 CommanderToolState::CalculateRandomDropVehicleDeviation(int maximum, int minimum)
/* RECON: different 33:66119 */ {
#if DEDICATED && !defined(_MSC_VER)
    
    const int distance=commander_arithmetic::distance(bf2crt::rand(),maximum,minimum);
     
    const double angle = commander_arithmetic::dropAngle(bf2crt::rand() % 360);
    const double storedDistance=((double)((distance)));  
     
     
    const double cosine = std::cos(angle);
    const double firstProduct = storedDistance * cosine;
    const double xValue = firstProduct - std::sin(angle) * storedDistance;
    const double secondProduct = std::sin(angle) * storedDistance;
    const float zValue = std::cos(angle) * storedDistance + secondProduct;
    Vec3 result;
    result.y = 0;
    result.x = (float)xValue;
    result.z = zValue;
    return result;
#else
    const int distance = minimum + bf2crt::rand() % (maximum - minimum);
    const double angle = static_cast<double>(bf2crt::rand() % 360) / 360.0 * 6.28;
    const double cosine =
std::cos
(angle);
    const double sine =
std::sin
(angle);

    Vec3 result;
    result.x = static_cast<float>(distance * cosine - distance * sine);
    result.y = 0.0f;
    result.z = static_cast<float>(distance * sine + distance * cosine);
    return result;
#endif
}

 
 
 
bool CommanderToolState::CheckForCollisionWithStrategicObjects(const Vec3& position)
/* RECON: different 33:58351 */ {
    IObject* hitObject = 0;
    Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
    Vec3 hitNormal( 0.0f, 0.0f, 0.0f );
    int hitPart;
    ObjectFlagPredicator predicator(0x100u);
    const Vec3 from( position.x, 2000.0f, position.z );
    const Vec3 to( position.x, -2500.0f, position.z );
    const Vec3 direction( to.x - from.x, to.y - from.y, to.z - from.z );

    if (!objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                      from, direction, &predicator,
                                      true, false, false, false, CID_SoldierTemplate))
        return false;
    if (!hitObject)
        return false;

    IObject* const root = getRootParent(hitObject);
    if (root->queryInterface(IID_IPlayerControlObject))
        return true;
    if (root->queryInterface(IID_IPlayer))
        return true;
    if (root->getStrategicObjectComponent())
        return true;
    return false;
}

 
 
int CommanderToolState::dropVehicle(const Vec3& position, int team)
/* RECON: different 33:62662 */ {
    float x = position.x;
    float y = position.y;
    float z = position.z;
    Vec3 landingPosition( x, y, z );
    findValidLandingPositionForDropVehicle(landingPosition);

    IObjectTemplate* const vehicleTemplate =
        objectTemplateManager->getTemplate(gameLogic->getTeamDropVehicle(team));
    const Vec3 zero( 0.0f, 0.0f, 0.0f );
    IObject* const vehicle = game->createObjectOnAllClients(
        vehicleTemplate, landingPosition, zero, true, 0, 0);
    if (!vehicle)
        return -1;

    int networkableId = -1;
    io::INetworkable* const networkable = vehicle->getNetworkable();
    if (networkable)
        networkableId = networkable->m_networkableId;
    PostRemoteEvent* const event =
        new PostRemoteEvent(ECGameLogic, 22u, false,
                            &networkableId, 4u, 0.0f);
    game->sendGameEventToAll(event);

    IObjectTemplate* const controllerTemplate =
        objectTemplateManager->getTemplate(std::string("dropVehicle"));
    DropVehicle* const controller =
        static_cast<DropVehicle*>(controllerTemplate->createObject());
    controller->init();
    controller->setVehicle(vehicle);
    controller->m_team = team;
    ++m_dropVehicleCount;
    return vehicle->getNetworkable()->m_networkableId;
}

 
 
 
bool CommanderToolState::IsVehiclePermittedtoLand(Vec3& position)
/* RECON: different 33:40794 */ {
    ObjectFlagPredicator predicator(0x100u);
    const Vec3 from( position.x, 2000.0f, position.z );
    const Vec3 direction( 0.0f, -4500.0f, 0.0f );
    std::vector<IObject*> objects;

    objectManager->setOverrideLineTestLod(1);
    objectManager->getObjectsFromGrid(from, direction, objects, &predicator,
                                      true, 0, false);

    for (std::vector<IObject*>::const_iterator objectIt = objects.begin();
         objectIt != objects.end(); ++objectIt)
    {
        IObject* const root = getRootParent(*objectIt);
        if (!root)
            continue;

        std::list<std::pair<std::string, bool> >* const invalidObjects =
            gameLogic->GetInvalidVehicleDropObjectList();
        for (std::list<std::pair<std::string, bool> >::const_iterator invalidIt =
                 invalidObjects->begin();
             invalidIt != invalidObjects->end(); ++invalidIt)
        {
            const IObjectTemplate* const objectTemplate = root->getTemplate();
            if (objectTemplate
                && invalidIt->first == objectTemplate->getName()
                && invalidIt->second == true)
            {
                return false;  
            }
        }
    }

    objectManager->setOverrideLineTestLod(-1);
    return true;
}

 
bool CommanderToolState::CheckVehicleDropGrid(const Vec3& position, float&)
/* RECON: different 33:65639 */ {
    for (int x = 0; x < 6; ++x)
    {
        for (int z = 0; z < 6; ++z)
        {
            const Vec3 sample(
                position.x + static_cast<float>(x) * 0.5f - 1.5f,
                position.y,
                position.z + static_cast<float>(z) * 0.5f - 1.5f
            );
            if (CheckForCollisionWithStrategicObjects(sample))
                return true;
        }
    }
    return false;
}

 
 
 
 
 
 
void CommanderToolState::findValidLandingPositionForDropVehicle(Vec3& position)
/* RECON: different 33:50585 */ {
    Vec3 deviation( 0.0f, 0.0f, 0.0f );
    float firstRadius = 3.0f;
    float secondRadius = 4.0f;
    float gridHeight;  
    bool found = false;

    do
    {
        const Vec3 candidate(
            position.x + deviation.x,
            position.y + deviation.y,
            position.z + deviation.z
        );
        if (CheckVehicleDropGrid(candidate, gridHeight))
        {
            deviation = CalculateRandomDropVehicleDeviation(
                static_cast<int>(firstRadius), static_cast<int>(secondRadius));
            firstRadius += 0.1f;
            secondRadius += 0.1f;
        }
        else
        {
            found = true;
        }
    }
    while (!found);

    position.x += deviation.x;
    position.y += deviation.y;
    position.z += deviation.z;

    IHeightmapCluster* const cluster =
        static_cast<IHeightmapCluster*>(heightmapCluster);
#if DEDICATED && !defined(_MSC_VER)
    const float terrainHeight = ((float)(cluster->getHeightInWorldCoords(position.x, position.z)));  
#else
    const float terrainHeight = static_cast<float>(cluster->getHeightInWorldCoords(position.x, position.z));
#endif
    const float waterHeight = cluster->getWaterLevelInWorldCoords(position);
    float landingHeight = waterHeight > terrainHeight ? waterHeight : terrainHeight;
#if !defined(_WIN32)
     
    if (gridHeight > landingHeight)
        landingHeight = gridHeight;
#endif
    position.y = gameLogic->getVehicleDropHeight() + landingHeight;
}

 
 
bool CommanderToolState::isXZIntersectionForVehicleVsDecalCloserThan(
    const Vec3& position, float distance, float& height)
/* RECON: different 33:61408 */ {
    const Vec3 from( position.x, 2000.0f, position.z );
    ObjectFlagPredicator predicator(0x100u);
    Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
    Vec3 hitNormal( 0.0f, 0.0f, 0.0f );
    int hitPart;
    IObject* hitObject = 0;

    float vehicleHeight = -9999.0f;
    objectManager->setOverrideLineTestLod(1);
    if (objectManager->intersectLine(
            hitObject, hitPoint, hitNormal, hitPart, from,
            Vec3(0.0f, -2500.0f, 0.0f), &predicator,
            false, false, false, false, CID_SoldierTemplate))
        vehicleHeight = hitPoint.y;

    float decalHeight = -9999.0f;
    objectManager->setOverrideLineTestLod(-1);
    if (objectManager->intersectLine(
            hitObject, hitPoint, hitNormal, hitPart, from,
            Vec3(0.0f, -2500.0f, 0.0f), &predicator,
            false, false, false, false, CID_SoldierTemplate))
        decalHeight = hitPoint.y;
    height = decalHeight;
    return std::fabs(vehicleHeight - height) <= distance;
}

bool CommanderToolState::getUAVIsReady() const
{
    if (m_uavCount == 0 || m_uavArmor <= 0.0f)
        return false;
    return m_uavReloadTime <= 0.0f;
} 

bool CommanderToolState::getScanIsReady() const
{
    if (m_satelliteCount == 0 || m_satelliteArmor <= 0.0f)
        return false;
    return m_scanReloadTime <= 0.0f;
} 

bool CommanderToolState::getUAVActive(Vec3* position) const
{
    if (!(m_uavActiveTime > 0.0f))
        return false;
    float x = m_uavPosition.x;
    float y = m_uavPosition.y;
    float z = m_uavPosition.z;
    position->x = x;
    position->y = y;
    position->z = z;
    return true;
} 

bool CommanderToolState::getScanActive() const
{
    return m_scanActiveTime > 0.0f;
}

CommanderToolsManager* CommanderToolsManager::m_instance = 0;

CommanderToolsManager::CommanderToolsManager()
/* RECON: different 33:19031 */ {
    if (!m_instance)
    {
        eventManager->registerEventHandler(ECGameLogic, this, 0);
        m_instance = this;
    }

    m_lastDropVehicleTimes[0] = 0.0;
    m_lastDropVehicleTimes[1] = 0.0;
    m_lastDropVehicleTimes[2] = 0.0;
}

CommanderToolsManager::~CommanderToolsManager()
/* RECON: unverified */ {
    if (m_instance == this)
    {
        eventManager->unregisterEventHandler(ECGameLogic, this);
        m_instance = 0;
    }
}

void CommanderToolsManager::handleEvent(EventCategory category, unsigned int id,
                                        EventNode*, void* userData)
{
    if (category != ECGameLogic)
        return;

    const CommanderToolNotification* const notification =
        static_cast<const CommanderToolNotification*>(userData);
    switch (id)
    {
    case 17u:
        handleUAVEvent(notification->position, notification->id);
        break;
    case 18u:
        handleSatelliteEvent(notification->id);
        break;
    case 21u:
        handleDropVehicleEvent(notification->position, notification->id);
        break;
    default:
        break;
    }
}

void CommanderToolsManager::update(float deltaTime)
{
    m_teamStates[0].update(deltaTime);
    m_teamStates[1].update(deltaTime);
    updateCommanderToys();
}

void CommanderToolsManager::reset()
{
    m_teamStates[0].reset();
    m_teamStates[1].reset();
}

void CommanderToolsManager::handleUAVEvent(const Vec3& position, int team)
{
     
    if (!m_teamStates[team - 1].launchUAV(position))
        return;

     
    float x = position.x;
    float y = position.y;
    float z = position.z;
    Vec3 payload;
    payload.x = x;
    payload.y = y;
    payload.z = z;
    const std::list<IPlayer*>& players = playerManager->getPlayers(team);
    for (std::list<IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        if ((*it)->getId() != 255)
        {
            PostRemoteEvent* const event =
                new PostRemoteEvent(ECHud, 40u, false,
                                    &payload, 12u, 0.0f);
            game->sendGameEventIfPlaying((*it)->getId(), event);
        }
    }

#if !DEDICATED
     
    if (!isDedicated() && playerManager->getLocalHumanPlayer()
        && playerManager->getLocalHumanPlayer()->getTeam() == team)
    {
        eventManager->postEvent(ECHud, 40u, &payload, 0.0f);
    }
#endif
}

void CommanderToolsManager::handleSatelliteEvent(int playerId)
/* RECON: different 33:35665 */ {
    IPlayer* player = playerId == -1
        ? playerManager->getLocalHumanPlayer()
        : playerManager->getPlayerFromId(playerId);

    if (!player || !player->getIsCommander())
        return;

    const int team = player->getTeam();
    if (team <= 0 || !m_teamStates[team - 1].startScan())
        return;

    if (playerId != -1)
    {
        PostRemoteEvent* const event =
            new PostRemoteEvent(ECHud, 41u, false, 0, 0u, 0.0f);
        game->sendGameEventIfPlaying(playerId, event);
    }
#if !DEDICATED
     
    else if (!isDedicated())
        eventManager->postEvent(ECHud, 41u, 0, 0.0f);
#endif
}

void CommanderToolsManager::handleDropVehicleEvent(const Vec3& position, int team)
/* RECON: different 33:29208 */ {
    const double now = g_system->getExactTime();
    if (now - m_lastDropVehicleTimes[team] < 59.9f)
        return;

    m_lastDropVehicleTimes[team] = now;
    const int objectId = m_teamStates[team - 1].dropVehicle(position, team);
    if (objectId == -1)
        return;

    IPlayer* const local = playerManager->getLocalHumanPlayer();
#if DEDICATED
    (void)local;
#endif
    const std::list<IPlayer*>& players = playerManager->getPlayers(team);

    DropVehicleHudPayload payload(objectId, getPercentOfDropVehicles(team), position);

    for (std::list<IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
#if !DEDICATED
         
        if (!isDedicated() && (!local || local->getId() == (*it)->getId()))
        {
            if (!isDedicated())
                eventManager->postEvent(ECHud, 74u, &payload, 0.0f);
        }
        else
#endif
        {
            PostRemoteEvent* const event =
                new PostRemoteEvent(ECHud, 74u, false, &payload, 20u, 0.0f);
            game->sendGameEventIfConnected((*it)->getId(), event);
        }
    }
}

bool CommanderToolsManager::getUAVActive(int team, Vec3* position)
{
    if (static_cast<unsigned int>(team - 1) > 1u)
        return false;
    return m_teamStates[team - 1].getUAVActive(position);
}

bool CommanderToolsManager::getUAVArmor(int team)
{
    if (static_cast<unsigned int>(team - 1) > 1u)
        return false;
    return m_teamStates[team - 1].m_uavArmor > 0.0f;
}

bool CommanderToolsManager::getSatelliteScanActive(int team)
/* RECON: different 33:51255 */ {
    bool result = false;
    if (static_cast<unsigned int>(team - 1) > 1u)
        return result;
    result = m_teamStates[team - 1].getScanActive();
    return result;
}

float CommanderToolsManager::getPercentOfDropVehicles(int team)
{
     
    const float maximum = static_cast<float>(gameLogic->getNumDropVehiclesForTeam(team));
    return (maximum - static_cast<float>(m_teamStates[team - 1].m_dropVehicleCount)) / maximum;
}

void CommanderToolsManager::addDropVehicleToTeam(int team)
{
    --m_teamStates[team - 1].m_dropVehicleCount;
    IPlayer* const local = playerManager->getLocalHumanPlayer();
#if DEDICATED
    (void)local;
#endif
    const std::list<IPlayer*>& players = playerManager->getPlayers(team);
    float remainingFraction = getPercentOfDropVehicles(team);

    for (std::list<IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
#if !DEDICATED
         
        if (!isDedicated() && (!local || local->getId() == (*it)->getId()))
        {
            if (!isDedicated())
                eventManager->postEvent(ECHud, 75u, &remainingFraction, 0.0f);
        }
        else
#endif
        {
            PostRemoteEvent* const event =
                new PostRemoteEvent(ECHud, 75u, false, &remainingFraction, 4u, 0.0f);
            game->sendGameEventIfConnected((*it)->getId(), event);
        }
    }
}

void CommanderToolsManager::updateCommanderToys()
/* RECON: different 33:39700 */ {
    typedef std::map<unsigned int, IObject*> RemoteObjectMap;
    RemoteObjectMap* const objects =
        static_cast<RemoteObjectMap*>(gameLogic->getRemoteControlledObjectMap());

    m_teamStates[0].resetToysStats();
    m_teamStates[1].resetToysStats();

    float maximumArtillery[2] = {0.0f, 0.0f};
    float maximumSatellite[2] = {0.0f, 0.0f};
    float maximumUAV[2] = {0.0f, 0.0f};

    for (RemoteObjectMap::iterator it = objects->begin(); it != objects->end(); ++it)
    {
        IObject* const object = it->second;
        const RemoteControlledObjectTemplate* const objectTemplate =
            static_cast<const RemoteControlledObjectTemplate*>(object->getTemplate());
        const int type = objectTemplate->rcType;
        const int team = static_cast<RemoteControlledObject*>(object)->getTeam();
        if (static_cast<unsigned int>(team - 1) > 1u)
            continue;
        if (type != 1 && type != 2 && type != 3)
            continue;

        float currentHitPoints = 0.0f;
        float maximumHitPoints = 0.0f;
        IArmorGLComp* const armor = static_cast<IArmorGLComp*>(
            getRootParent(object)->getArmorComponent());
        if (armor)
        {
            currentHitPoints = armor->getHitPoints();
            if (!(currentHitPoints > 0.0f))
                currentHitPoints = 0.0f;
            maximumHitPoints = armor->getMaxHitPoints();
        }

        CommanderToolState& state = m_teamStates[team - 1];
        if (type == 1)
        {
            state.m_artilleryArmor += currentHitPoints;
            ++state.m_artilleryCount;
            maximumArtillery[team - 1] += maximumHitPoints;
        }
        else if (type == 2)
        {
            state.m_satelliteArmor += currentHitPoints;
            ++state.m_satelliteCount;
            maximumSatellite[team - 1] += maximumHitPoints;
        }
        else
        {
            state.m_uavArmor += currentHitPoints;
            ++state.m_uavCount;
            maximumUAV[team - 1] += maximumHitPoints;
        }
    }

     
     
     
    for (int teamIndex = 0; teamIndex < 2; ++teamIndex)
    {
        CommanderToolState& state = m_teamStates[teamIndex];
        if (!(maximumArtillery[teamIndex] > 0.0f))
            state.m_artilleryArmor = 1.0f;
        else
            state.m_artilleryArmor /= maximumArtillery[teamIndex];

        if (!(maximumSatellite[teamIndex] > 0.0f))
            state.m_satelliteArmor = 1.0f;
        else
            state.m_satelliteArmor /= maximumSatellite[teamIndex];

        if (!(maximumUAV[teamIndex] > 0.0f))
            state.m_uavArmor = 1.0f;
        else
            state.m_uavArmor /= maximumUAV[teamIndex];
    }
}

}  
}  
}  
