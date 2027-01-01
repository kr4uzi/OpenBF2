/* RECON: partial 33:934 */ #line 1 "Game/GameLogic/SquadManager/SquadManager.cpp"
 
#include <iostream>
#include "SquadManager.h"
#include "../SpawnSystem/SpawnGroup.h"    
#include "../SpawnSystem/SpawnManager.h"    

#include <list>

#include "../../../Core/EventManager.h"                
#include "../../../Core/Ids.h"                        
#include "../../../Core/SettingsRepostitory.h"
#include "../../../Core/StringUtil.h"
#include "../../../AI/AIInterface/AIInstance.h"
#include "../../../AI/AIInterface/IAIEventCourier.h"
#include "../../../AI/AIInterface/SingletonServer.h"
#include "../../../Scene/Object/PlayerManager.h"      
#include "../../../Scene/Object/PlayerScoreData.h"    
#include "../../Common/GameEvent.h"                   
#include "../../GameEvents/ChangeSquadNameEvent.h"    
#include "../../GameEvents/IssueSquadOrderEvent.h"    
#include "../../GameEvents/SetAcceptOrderEvent.h"     
#include "../../GameEvents/SetPrivateSquadEvent.h"    
#include "../../GameEvents/SetSquadLeaderEvent.h"     
#include "../../IGame.h"                              
#include "../../IGameLogic.h"                         
#if !DEDICATED
#include "../../Main/Game.h"
#endif
#include "../../Objects/ICameraObject.h"              
#include "../../Objects/IObject.h"                    
#include "../../Objects/IPlayer.h"                    
#include "../../Objects/Game/OrderMarker.h"           
#include "../../Python/PythonHost.h"                   
#include "../../Python/PyRef.h"
#include "Squad.h"                                    
#include "Team.h"                                     


namespace dice {
namespace hfe {

 
 
IBase* SquadManager::create(unsigned int iid, IBase* outer)
{
    if (outer)                                           
        return 0;

    SquadManager* manager = new SquadManager;            
    IBase* result = static_cast<IBase*>(manager->queryInterface(iid));    
    if (!result)
        manager->release();                              
    return result;
}

 
 
std::string defaultSquadNames[27] =
{
    "Unassigned", "Alpha",  "Bravo",   "Charlie", "Delta",   "Echo",    "Foxtrot",
    "Gamma",      "Hotel",  "India",   "Juliet",  "Kilo",    "Lima",    "Mike",
    "November",   "Oscar",  "Papa",    "Quebec",  "Romeo",   "Sierra",  "Tango",
    "Uniform",    "Victor", "Whiskey", "Xray",    "Yankee",  "Zulu"
};

namespace {

 
const char* const kSquadNames[27] =
{
    "Unassigned", "Alpha",  "Bravo",   "Charlie", "Delta",   "Echo",    "Foxtrot",
    "Gamma",      "Hotel",  "India",   "Juliet",  "Kilo",    "Lima",    "Mike",
    "November",   "Oscar",  "Papa",    "Quebec",  "Romeo",   "Sierra",  "Tango",
    "Uniform",    "Victor", "Whiskey", "Xray",    "Yankee",  "Zulu"
};

}  

 
 
namespace world {

const Vec3 zeroVec(0.0f, 0.0f, 0.0f);

}

SquadManager::SquadManager()
    : m_refCount(1)                                      
    , m_firstCommanderSelectDelay(15.0f)                 
    , m_commanderSelectDelay(10.0f)                      
    , m_field1C(20.0f)                                   
    , m_orderMarker1(0)                                  
    , m_orderMarker2(0)                                  
/* RECON: different 33:23044 33:28724 */ {
     
    for (int i = 0; i <= 9; ++i)                         
    {
        const std::string name(kSquadNames[i]);
        create(1, name);                                 
        create(2, name);                                 
    }
}

 
SquadManager::~SquadManager()
{
    removeAllSquads();
     
}

 
 
void SquadManager::removeAllSquads()
/* RECON: different 33:67301 */ {
    for (std::map<int, Team>::iterator it = m_teams.begin(); it != m_teams.end(); ++it)
        it->second.removeAllSquads();                    
}

int SquadManager::create(int teamId, const std::string& name)
{
    Team* team = getTeam(teamId);
    if (!team)
    {
         
        m_teams.insert(std::make_pair(teamId, Team(teamId)));
        team = getTeam(teamId);                          
    }
    return team->createSquad(name);
}

 
 
 
extern IBase* spawnManager;

const Team* SquadManager::getTeam(int team) const
/* RECON: different 33:54438 */ {
    std::map<int, Team>::const_iterator i = m_teams.find(team);
    return (i == m_teams.end()) ? 0 : &i->second;
}

 
Team* SquadManager::getTeam(int team)
{
    std::map<int, Team>::iterator i = m_teams.find(team);
    if (i != m_teams.end())
        return &i->second;
    return 0;
}

void SquadManager::remove(int teamId, int squadId)
{
    Team* const team = getTeam(teamId);
    if (team)
        team->removeSquad(squadId);
}

void SquadManager::resetSquad(int teamId, int squadId)
{
    Squad* const squad = getSquad(teamId, squadId);
    if (squad)
        squad->reset(true);
}

void SquadManager::inviteToSquad(int teamId, int squadId, int playerId,
                                 bool invite, bool suppressEvent)
/* RECON: different 33:42679 */ {
    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (!player || player->getTeam() != teamId)
        return;

    if (invite)
    {
        if (player->getIsAIPlayer())
        {
            addToSquad(player->getTeam(), squadId, playerId);
        }
        else
        {
            player->setSquadInviteMask(player->getSquadInviteMask() | (1u << squadId));
            if (!suppressEvent)
            {
                if (playerId == 255)
                    eventManager->postEvent(ECHud, 16, &squadId, 0.0f);
                else
                    game->sendGameEventIfConnected(playerId,
                        new PostRemoteEvent(ECHud, 16, false, &squadId, 4, 0.0f));
            }
        }
    }
    else
    {
        player->setSquadInviteMask(player->getSquadInviteMask() & ~(1u << squadId));
    }
}

 
bool SquadManager::addToSquad(int teamId, int squadId, int playerId)
{
    return addToSquad(64, squadId, playerId, teamId);
}

bool SquadManager::addToSquad(int  , int squadId, int playerId, int teamId)
{
    char errorMessage[316];
    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (!player)
        return false;

    Team* const team = getTeam(teamId);
    if (!team)
        return false;

    Squad* const squad = team->getSquad(squadId);
    if (!squad)
        return false;

    if ((player->getScoreData()->m_field10 > 0 && !player->getIsAlive())
        || player->getIsManDown())
    {
        return false;
    }

    if (world::playerManager->getNrOfPlayersInSquad(teamId, squadId) > 5)
    {
        if (playerId == 255)
            eventManager->postEvent(ECHud, 11, &squadId, 0.0f);
        else
            game->sendGameEventIfConnected(playerId,
                new PostRemoteEvent(ECHud, 11, false, &squadId, 4, 0.0f));
        return false;
    }

    if (squad->getIsPrivate())
    {
        const unsigned int inviteMask = player->getSquadInviteMask();
        if ((inviteMask & (1 << squad->getSquadId())) == 0
            && world::playerManager->getNrOfPlayersInSquad(teamId, squadId) > 0)
        {
            if (squad->m_leaderPlayerId == 255)
                eventManager->postEvent(ECHud, 17, &playerId, 0.0f);
            else
            {
                PostRemoteEvent* const event =
                    new PostRemoteEvent(ECHud, 17, false, &playerId, 4, 0.0f);
                const int leaderId = squad->m_leaderPlayerId;
                game->sendGameEventIfConnected(leaderId, event);
            }

            if (playerId == 255)
                eventManager->postEvent(ECHud, 12, &squadId, 0.0f);
            else
                game->sendGameEventIfConnected(playerId,
                    new PostRemoteEvent(ECHud, 12, false, &squadId, 4, 0.0f));
            return false;
        }
    }

    if (player->getIsCommander())
    {
        const int playerTeam = player->getTeam();
         
         
        setCommander(-1, playerTeam);
    }
    return squad->addToSquad(playerId);
}

 
 
Squad* SquadManager::getSquad(int teamId, int squadId)
{
    Team* const team = getTeam(teamId);
    if (!team)
        return 0;
    return team->getSquad(squadId);                       
}
ISquadInfo* SquadManager::getSquadInfo(int teamId, int squadId)
/* RECON: different 33:38972 */ {
    return getSquad(teamId, squadId);
}
bool SquadManager::setSquadLeader(int teamId, int squadId, int playerId, bool suppressEvent)
/* RECON: different 33:41273 */ {
    Squad* const squad = getSquad(teamId, squadId);
    if (!squad)
        return false;

    if (!suppressEvent && game)
        game->sendGameEventToAllConnected(new SetSquadLeaderEvent(teamId, playerId, squadId));

    world::IPlayer* const oldLeader =
        world::playerManager->getPlayerFromId(squad->m_leaderPlayerId);
    world::IPlayer* const newLeader = world::playerManager->getPlayerFromId(playerId);
    squad->setSquadLeader(playerId);

    if (gameLogic->isServer())
    {
        for (std::set<int>::iterator it = squad->m_members.begin();
             it != squad->m_members.end(); ++it)
        {
            if (*it == 255)
                eventManager->postEvent(ECHud, 24, &playerId, 0.0f);
            else
                game->sendGameEventIfConnected(*it,
                    new PostRemoteEvent(ECHud, 24, false, &playerId, 4, 0.0f));
        }
    }

    {
        python::PyRef args = python::buildArgs(squadId, oldLeader, newLeader);
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(13), args.get());
    }

    if (ai::g_aiInstance && ai::aiInstance()->isInitialized())
    {
         
        ai::BFSingletonServer::m_iaiEventCourier->eventNewSquadLeader(teamId, squadId);
    }
    return true;
}
int SquadManager::getSquadLeader(int teamId, int squadId)
/* RECON: different 33:29748 */ {
    if (gameLogic->isServer())
    {
        Squad* const squad = getSquad(teamId, squadId);
        return squad ? squad->m_leaderPlayerId : -1;
    }

    const std::list<world::IPlayer*>& players =
        world::playerManager->getPlayersInSquadSortedByScore(teamId, squadId);
    for (std::list<world::IPlayer*>::const_iterator it = players.begin();
         it != players.end(); ++it)
    {
        if ((*it)->getIsSquadLeader())
            return (*it)->getId();
    }
    return -1;
}

 
 
void SquadManager::setIsPrivate(int teamId, int squadId, bool isPrivate, bool suppressEvent)
/* RECON: different 33:15372 */ {
    if (squadId == 0)
        return;

    Squad* const squad = getSquad(teamId, squadId);
    if (!squad)
        return;

    squad->m_isPrivate = isPrivate;
    if (!suppressEvent && game)
        game->sendGameEventToAllConnected(new SetPrivateSquadEvent(teamId, squadId, isPrivate));
}

 
 
 
 
int SquadManager::getFirstUnusedSquad(int teamId) const
{
    const Team* const team = getTeam(teamId);
    return team ? team->getFirstUnusedSquad() : -1;
}

 
 
void SquadManager::issueSquadOrder(int teamId, int squadId, SquadOrder& order, // [CHOSEN, not recovered] position in file chosen by register state
                                   bool suppressEvent)
{
    if (squadId == 0)
        return;

    Squad* const squad = getSquad(teamId, squadId);
    if (!squad)
        return;

    squad->issueSquadOrder(order);
    if (suppressEvent || !game)
        return;

    game->sendGameEventToAllConnected(
        new IssueSquadOrderEvent(teamId, squadId, &order, static_cast<OrderType>(0)));

    std::set<int>& members = squad->m_members;
    for (std::set<int>::iterator it = members.begin();
         it != members.end(); ++it)
    {
        world::IPlayer* const player = world::playerManager->getPlayerFromId(*it);
        if (!player)
            continue;

        if (player->getIsAIPlayer())
        {
            struct
            {
                int playerId; // [CHOSEN, not recovered] guessed payload field name
                int orderId; // [CHOSEN, not recovered] guessed payload field name
            } aiPayload;
            aiPayload.playerId = *it;
            aiPayload.orderId = order.orderId;
            eventManager->postEvent(ECAI, 9, &aiPayload, 0.0f);
            continue;
        }

        if (player->getId() == squad->m_leaderPlayerId)
        {
            if (player->getId() == 255)
                eventManager->postEvent(ECHud, 28, &squadId, 0.0f);
            else
                game->sendGameEventIfConnected(player->getId(),
                    new PostRemoteEvent(ECHud, 28, false, &squadId, 4, 0.0f));
        }
        else
        {
            if (player->getId() == 255)
                eventManager->postEvent(ECHud, 23, &squadId, 0.0f);
            else
                game->sendGameEventIfConnected(player->getId(),
                    new PostRemoteEvent(ECHud, 23, false, &squadId, 4, 0.0f));
        }
    }
}

void SquadManager::issueCommanderOrder(int teamId, int squadId, SquadOrder& order,
                                       bool suppressEvent)
/* RECON: different 33:19092 */ {
    if (squadId == 0)
        return;

    Squad* const squad = getSquad(teamId, squadId);
    if (!squad)
        return;

    squad->issueCommanderOrder(order);
    if (suppressEvent || !game)
        return;

    game->sendGameEventToAllConnected(
        new IssueSquadOrderEvent(teamId, squadId, &order, static_cast<OrderType>(1)));

    if (getCommander(teamId) == 255)
    {
        eventManager->postEvent(ECHud, 27, &squadId, 0.0f);
    }
    else
    {
        game->sendGameEventIfConnected(getCommander(teamId),
            new PostRemoteEvent(ECHud, 27, false, &squadId, 4, 0.0f));
    }

    IBase* const aiSingleton = ai::g_aiInstance;    
    for (std::set<int>::iterator it = squad->m_members.begin();
         it != squad->m_members.end(); ++it)
    {
        world::IPlayer* const player = world::playerManager->getPlayerFromId(*it);
        if (!player)
            continue;

         
        if (aiSingleton && reinterpret_cast<ai::IAIInstance*>(aiSingleton)->isInitialized())
        {
            int aiPayload[2] = { *it, order.orderId };
            eventManager->postEvent(ECAI, 8, aiPayload, 0.0f);
        }
        if (player->getId() == 255)
        {
            eventManager->postEvent(ECHud, 26, &squadId, 0.0f);
        }
        else
        {
            game->sendGameEventIfConnected(player->getId(),
                new PostRemoteEvent(ECHud, 26, false, &squadId, 4, 0.0f));
        }
    }
}

 
 
 
void SquadManager::issueRequest(int teamId, int squadId, SquadOrder& order,
                                bool suppressEvent)
/* RECON: different 33:16941 */ {
    if (squadId == 0)
        return;

    Squad* const squad = getSquad(teamId, squadId);
    if (!squad)
        return;

    squad->issueRequest(order);
    if (suppressEvent || !game)
        return;

    game->sendGameEventToAllConnected(
        new IssueSquadOrderEvent(teamId, squadId, &order, static_cast<OrderType>(2)));

    const int leaderId = squad->m_leaderPlayerId;
    if (leaderId >= 0)
    {
        if (ai::g_aiInstance && ai::aiInstance()->isInitialized())
        {
             
             
             
            struct CommanderRequestPayload
            {
                SquadOrder order;
                int team;
                int squad;
                Vec3 position;
            } payload;
            

            payload.order = order;
            payload.team = teamId;
            payload.squad = squadId;
            payload.position = order.points[0];
            eventManager->postEvent(ECAI, 15, &payload, 0.0f);

             
            const std::string mode = settings->stringGet("GSGameMode", "gpm_cq");
            if (compareIgnoreCase(mode, std::string("gpm_coop")) == 0 && leaderId != 255)
                game->sendGameEventIfConnected(leaderId,
                    new PostRemoteEvent(ECHud, 30, false, &order, 4, 0.0f));
            else
                eventManager->postEvent(ECHud, 30, &order, 0.0f);
        }
        else if (leaderId == 255)
            eventManager->postEvent(ECHud, 30, &order, 0.0f);
        else
            game->sendGameEventIfConnected(leaderId,
                new PostRemoteEvent(ECHud, 30, false, &order, 4, 0.0f));
    }

    const int commanderId = getCommander(teamId);
    if (commanderId >= 0)
    {
        int commanderPayload[2] = { squadId, order.orderId };
        if (commanderId == 255)
            eventManager->postEvent(ECHud, 29, commanderPayload, 0.0f);
        else
            game->sendGameEventIfConnected(commanderId,
                new PostRemoteEvent(ECHud, 29, false, commanderPayload, 8, 0.0f));
    }
}

 
 
 
 
 
 
void SquadManager::reset()
/* RECON: different 33:64357 */ {
    for (std::map<int, Team>::iterator it = m_teams.begin(); it != m_teams.end(); ++it)
        it->second.reset();
}

 
 
 
namespace {

inline void reAddDynamicSpawnGroup(Squad* squad)
/* RECON: unverified */ {
    if (squad->m_spawnGroupId >= 0)
    {
        const int groupId = static_cast<SpawnManager*>(spawnManager)
                                ->createExistingDynamicSpawnGroup(squad->m_spawnGroupId);
        ISpawnGroup* const group = static_cast<SpawnManager*>(spawnManager)->getSpawnGroup(groupId);
        if (group)
        {
            group->setSquad(squad->getSquadId());
            group->setTeam(squad->m_team->getTeamId());
        }
    }
}

}

void SquadManager::reAddDynamicSpawnGroups()
/* RECON: different 33:63445 */ {
    for (int i = 0; i <= 9; ++i)
    {
        reAddDynamicSpawnGroup(getSquad(1, i));
        reAddDynamicSpawnGroup(getSquad(2, i));
    }
}

 
 
void SquadManager::sendSquadManagerState(int connectionId)
/* RECON: different 33:46635 */ {
    for (int squadId = 0; squadId < 10; ++squadId)
    {
        Squad* const team1Squad = getSquad(1, squadId);
        if (team1Squad->getSquadName() != kSquadNames[squadId])
            game->sendGameEvent(connectionId, new ChangeSquadNameEvent(
                1, squadId, team1Squad->m_leaderPlayerId, team1Squad->getSquadName()));
        if (team1Squad->getIsPrivate())
            game->sendGameEvent(connectionId, new SetPrivateSquadEvent(
                1, squadId, team1Squad->getIsPrivate()));

        Squad* const team2Squad = getSquad(2, squadId);
        if (team2Squad->getSquadName() != kSquadNames[squadId])
            game->sendGameEvent(connectionId, new ChangeSquadNameEvent(
                2, squadId, team2Squad->m_leaderPlayerId, team2Squad->getSquadName()));
        if (team2Squad->getIsPrivate())
            game->sendGameEvent(connectionId, new SetPrivateSquadEvent(
                2, squadId, team2Squad->getIsPrivate()));
    }
}


 
 
 
float SquadManager::getFirstCommanderSelectDelay() const { return m_firstCommanderSelectDelay; }

 
 
void  SquadManager::setFirstCommanderSelectDelay(float v){ m_firstCommanderSelectDelay = v; }

 
 
 
 
 
float SquadManager::getCommanderSelectDelay() const      { return m_commanderSelectDelay; }

 
 
void  SquadManager::setCommanderSelectDelay(float v)     { m_commanderSelectDelay = v; }

 
void SquadManager::addRef()
/* RECON: different 33:51021 */ {
    ++m_refCount;                                        
}

 
 
 
 
int SquadManager::getRef()
{
    return m_refCount;
}

 
 
 
 
int SquadManager::release()
{
    const int count = m_refCount - 1;
    m_refCount = count;
    if (count == 0 && this)                              
        delete this;                                     
    return count;
}

 
void* SquadManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<SquadManager*>(this);
    if (iid == IID_ISquadManager)                        
        return const_cast<SquadManager*>(this);
    return 0;
}

 
 
 
bool SquadManager::setIsAccepted(int teamId, int squadId, bool accepted,
                                 OrderType orderType, SquadOrderType squadOrderType,
                                 bool suppressEvent)
/* RECON: different 33:44105 */ {
    if (squadId <= 0)                                     
        return false;

    Squad* const squad = getSquad(teamId, squadId);
    if (!squad)
        return false;

    squad->setIsAccepted(accepted, orderType, squadOrderType);

    if (ai::g_aiInstance && ai::aiInstance()->isInitialized())
    {
        if (orderType == 1)
            ai::BFSingletonServer::m_iaiEventCourier->event_commanderOrderAccepted(squadId);
    }

     
     
    if (!suppressEvent && game)
    {
        game->sendGameEventToAllConnected(                                      
            new SetAcceptOrderEvent(teamId, squadId, accepted, orderType, squadOrderType));
    }
#if !DEDICATED
     
    if (!isDedicated())
    {
        world::IPlayer* const player = world::playerManager->getLocalHumanPlayer();
        if (player && player->getTeam() == teamId && player->getSquadId() == squadId)
            updateOrderMarkers(player);
    }
#endif
    return true;
}




void SquadManager::removeFromSquad(int teamId, int squadId, int playerId, bool kicked)
/* RECON: different 33:39263 */ {
    Team* const team = getTeam(teamId);
    if (!team)
        return;
    Squad* const squad = team->getSquad(squadId);
    if (!squad)
        return;
    if (squad->m_members.find(playerId) == squad->m_members.end())
        return;
    if (kicked)
        inviteToSquad(teamId, squadId, playerId, false, false);
    squad->removeFromSquad(playerId, false, kicked);
}



void SquadManager::setCommander(int teamId, int playerId)
/* RECON: different 33:36277 */ {
    Team* const team = getTeam(teamId);
    if (team)
        team->setCommander(playerId);
}

void* SquadManager::getCommanderCam(int teamId)
{
    Team* const team = getTeam(teamId);
    if (!team)
        return 0;
    return team->getCommanderCam();
}

void SquadManager::setCommanderOverheadCamZoomMode(int playerId, bool topDown)
/* RECON: different 33:40550 */ {
    if (!world::playerManager || !game)
        return;

    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (player)
        player->setOverheadCameraTopDownView(topDown);
}

bool SquadManager::setSquadName(int teamId, int squadId, int playerId,
                                const std::string& name, bool suppressEvent)
{
    char errorMessage[316];
    if (squadId == 0)
        return false;

    Squad* const squad = getSquad(teamId, squadId);
    if (!squad || !squad->m_members.empty())
        return false;

    if (!suppressEvent)
    {
        for (int otherSquadId = 0; otherSquadId <= 9; ++otherSquadId)
        {
            if (otherSquadId == squadId)
                continue;

            Squad* const other = getSquad(teamId, otherSquadId);
            if (other && other->m_leaderPlayerId != -1 && other->getSquadName() == name)
            {
                if (playerId == 255)
                    eventManager->postEvent(ECHud, 15, &otherSquadId, 0.0f);
                else
                    game->sendGameEventIfConnected(playerId,
                        new PostRemoteEvent(ECHud, 15, false, &otherSquadId, 4, 0.0f));
                return false;
            }
        }
    }

    squad->reset(true);
    if (squad->setSquadName(name))
    {
        if (!suppressEvent && game)
        {
            addToSquad(teamId, squadId, playerId);
            game->sendGameEventToAllConnected(
                new ChangeSquadNameEvent(teamId, squadId, playerId, name));

            if (playerId == 255)
                eventManager->postEvent(ECHud, 14, &squadId, 0.0f);
            else
                game->sendGameEventIfConnected(playerId,
                    new PostRemoteEvent(ECHud, 14, false, &squadId, 4, 0.0f));
        }
        return true;
    }

    return false;
}

void SquadManager::setCommanderToOverheadCamMode(int playerId)
/* RECON: different 33:14183 */ {
    if (!world::playerManager)
        return;
    if (!game)
        return;

    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (!player)
        return;
    if (!player->getIsCommander())
        return;
    if (player->getOverheadCameraEnabled())
        return;

    const int teamId = player->getTeam();
    if (!getCommanderCam(teamId))
        return;

    world::IObject* object = player->getVehicle();
    void* playerControlObject = 0;
    while (object)
    {
        playerControlObject = object->queryInterface(world::IID_IPlayerControlObject);
        if (playerControlObject)
            break;
        object = object->getParent();
    }

    if (playerControlObject)
    {
        world::ICameraObject* const camera = player->getCamera();
        if (camera)
        {
            world::IObject* const cameraObject =
                static_cast<world::IObject*>(camera->queryInterface(world::IID_IObject));
            cameraObject->handleMessage(static_cast<world::TemplateMessage>(3), player, false);
        }
        player->setOverheadCameraEnabled(true);
    }
}

void SquadManager::setCommanderToSoldierMode(int playerId)
/* RECON: different 33:55542 */ {
    if (!world::playerManager || !game)
        return;

    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (!player || !player->getOverheadCameraEnabled())
        return;

    player->setOverheadCameraEnabled(false);
    world::ICameraObject* const camera = player->getCamera();
    if (camera)
    {
        world::IObject* const object =
            static_cast<world::IObject*>(camera->queryInterface(world::IID_IObject));
        object->handleMessage(static_cast<world::TemplateMessage>(2), player, false);
    }
}

int SquadManager::getCommander(int team)
/* RECON: different 33:58447 */ {
    if (gameLogic->isServer())                                      
    {
        Team* const t = getTeam(team);
        if (!t)
            return -1;
        return t->getCommander();                                   
    }

     
    const std::list<world::IPlayer*>& players =
        world::playerManager->getPlayersSortedByScore(team);         
    for (std::list<world::IPlayer*>::const_iterator i = players.begin(); i != players.end(); ++i)
    {
        if ((*i)->getIsCommander())                                 
            return (*i)->getId();                                   
    }
    return -1;
}

 
 
 
void SquadManager::applyForCommander(int teamId, int playerId)
{
    Team* const team = getTeam(teamId);
    if (team)
        team->applyForCommander(playerId);
}

 
 
 
int SquadManager::popNextCommanderApplicant(int teamId)
{
    Team* const team = getTeam(teamId);
    return team ? team->popNextCommanderApplicant() : -1;
}

 
 
 
void SquadManager::acceptCommander(int teamId, int playerId)
{
    Team* const team = getTeam(teamId);
    if (team)
        team->acceptCommander(playerId);
}

 
 
 
 
void SquadManager::declineCommander(int teamId, int playerId)
{
    Team* const team = getTeam(teamId);
    if (team)
        team->declineCommander(playerId);
}

void SquadManager::resignCommander(int teamId)
{
    if (Team* const team = getTeam(teamId))
        team->resignCommander();
}

void SquadManager::removeCommanderApplicant(int teamId, int playerId)
{
    if (Team* const team = getTeam(teamId))
        team->removeCommanderApplicant(playerId);
}

 
 
void SquadManager::addOrderMarker(int markerId, SquadOrder& order)
{
    removeOrderMarker(markerId);
    if (markerId == 0)
        m_orderMarker2 = new world::OrderMarker(order, 0);
    else if (markerId == 1)
        m_orderMarker1 = new world::OrderMarker(order, 1);
}


 
 
void SquadManager::removeAllOrderMarkers()
{
    removeOrderMarker(0);
    removeOrderMarker(1);
}

 
 
void SquadManager::removeOrderMarker(int markerId)
{
    if (markerId == 0)
    {
        if (m_orderMarker2)
        {
            delete m_orderMarker2;
            m_orderMarker2 = 0;
        }
    }
    else if (markerId == 1)
    {
        if (m_orderMarker1)
        {
            delete m_orderMarker1;
            m_orderMarker1 = 0;
        }
    }
}

 
 
void SquadManager::updateOrderMarkers(world::IPlayer* player)
{
    if (!player || player != world::playerManager->getLocalHumanPlayer())
        return;

    const int squadId = player->getSquadId();
    const int teamId = player->getTeam();
    Squad* const squad = getSquad(teamId, squadId);
    if (!squad)
        return;

    SquadOrder* const squadOrder = squad->getSquadOrders();
    if (squadOrder && player->getSquadId())
        addOrderMarker(0, *squadOrder);
    else
        removeOrderMarker(0);

    SquadOrder* const commanderOrder = squad->getCommanderOrders();
    if (commanderOrder && commanderOrder->orderId > 3 && player->getIsSquadLeader())
        addOrderMarker(1, *commanderOrder);
    else
        removeOrderMarker(1);
}

bool SquadManager::findNewSquadLeader(int teamId, int squadId, int excludedPlayerId)
/* RECON: different 33:47217 */ {
    Squad* const squad = getSquad(teamId, squadId);
    if (!squad)
        return false;

    for (std::set<int>::iterator it = squad->m_members.begin();
         it != squad->m_members.end(); ++it)
    {
        world::IPlayer* const player = world::playerManager->getPlayerFromId(*it);
        if (player && !player->getIsAIPlayer() && player->getId() != excludedPlayerId)
        {
            setSquadLeader(teamId, squadId, *it, false);
            return true;
        }
    }

    for (std::set<int>::iterator it = squad->m_members.begin();
         it != squad->m_members.end(); ++it)
    {
        world::IPlayer* const player = world::playerManager->getPlayerFromId(*it);
        if (player && player->getId() != excludedPlayerId)
        {
            setSquadLeader(teamId, squadId, *it, false);
            return true;
        }
    }
    return false;
}

}  
}  
/* RECON: missing 33:19692 std::_Rb_tree::insert_unique */
/* RECON: missing 33:21167 std::_Rb_tree::find */
/* RECON: missing 33:22792 dice::hfe::CommanderManager::CommanderManager */
/* RECON: missing 33:24639 std::_Rb_tree::_M_insert */
/* RECON: missing 33:33656 dice::hfe::Squad::getSquadName */
/* RECON: missing 33:37238 std::list::erase */
/* RECON: missing 33:42359 dice::hfe::Squad::getIsPrivate */
/* RECON: missing 33:43213 dice::hfe::world::findSpawnPoints */
/* RECON: missing 33:52655 dice::hfe::Squad::getSpawnGroupId */
/* RECON: missing 33:52703 dice::hfe::python::buildArgs */
/* RECON: missing 33:58197 std::list::erase */
/* RECON: missing 33:61724 dice::hfe::python::buildArgs */
/* RECON: missing 33:67441 dice::hfe::Squad::getSquadId */
/* RECON: missing 33:67728 std::_Rb_tree::find */
