#line 1 "Game/GameLogic/SquadManager/ClientSquadManager.cpp"
 
 

#include "ClientSquadManager.h"

#include "../../IGame.h"                               
#include "../../IGameLogic.h"                          
#include "../../Objects/IPlayer.h"                     
                                                       
#include "../../../Scene/Object/PlayerManager.h"       
#include "../../../Core/Debug.h"                       
#include "../../../Core/Ids.h"                         
#include "../../GameEvents/SetSquadLeaderEvent.h"
#include "../../GameEvents/ChangeSquadNameEvent.h"
#include "../../GameEvents/SetPrivateSquadEvent.h"
#include "../../GameEvents/SetAcceptOrderEvent.h"
#include "../../GameEvents/IssueSquadOrderEvent.h"
#include "../../GameEvents/JoinSquadEvent.h"
#include "../../GameEvents/LeaveSquadEvent.h"
#include "../../GameEvents/InviteEvent.h"
#include "../../GameEvents/CommanderEvent.h"

namespace dice {
namespace hfe {

namespace {
 
 
const unsigned int kBroadcastPlayerId = static_cast<unsigned int>(-1);
}

 
ClientSquadManager::ClientSquadManager()
    : m_refCount(1)
{
    m_commanderPlayerId[0] = -1;                                   
    m_commanderPlayerId[1] = -1;                                   
}

 
 
ClientSquadManager::~ClientSquadManager()
{
    removeAllSquads();
}

 
 
void ClientSquadManager::addRef()  { ++m_refCount; }
int  ClientSquadManager::getRef()  { return m_refCount; }
int  ClientSquadManager::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0 && this)
        delete this;                                               
    return r;
}
void* ClientSquadManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<ClientSquadManager*>(this);
    if (iid == IID_ISquadManager)
        return const_cast<ClientSquadManager*>(this);
    return 0;
}

 
 
 
IBase* ClientSquadManager::create(unsigned int iid, IBase* outer)
{
    if (outer)
        return 0;
    ClientSquadManager* manager = new ClientSquadManager;          
    IBase* result = static_cast<IBase*>(manager->queryInterface(iid));    
    if (!result)
        manager->release();                                        
    return result;
}

 

 
 
 
bool ClientSquadManager::setSquadLeader(int team, int squadId, int playerId, bool local)
{
    if (local)
    {
        return SquadManager::setSquadLeader(team, squadId, playerId, local);
    }
    if (game)
    {
        SetSquadLeaderEvent* event = new SetSquadLeaderEvent(team, playerId, squadId);    
        game->sendGameEvent(kBroadcastPlayerId, event);            
    }
    return true;
}

 
 
bool ClientSquadManager::setSquadName(int team, int squadId, int playerId, const std::string& name, bool local)
{
    if (!world::playerManager->getLocalHumanPlayer())              
        return false;
    if (local)
        return SquadManager::setSquadName(team, squadId, playerId, name, local);
    if (playerId == world::playerManager->getLocalHumanPlayer()->getId())    
    {
        if (game)
        {
            ChangeSquadNameEvent* event = new ChangeSquadNameEvent(team, squadId, playerId, name);    
            game->sendGameEvent(kBroadcastPlayerId, event);
        }
        return true;
    }
    return false;
}

void ClientSquadManager::setIsPrivate(int team, int squadId, bool isPrivate, bool local)
{
    if (local)
    {
        SquadManager::setIsPrivate(team, squadId, isPrivate, local);
        return;
    }
    if (game)
    {
        SetPrivateSquadEvent* event = new SetPrivateSquadEvent(team, squadId, isPrivate);    
        game->sendGameEvent(kBroadcastPlayerId, event);
    }
}

 
bool ClientSquadManager::setIsAccepted(int team, int squadId, bool accepted, OrderType orderType,
                                       SquadOrderType squadOrderType, bool local)
{
    if (local)
        return SquadManager::setIsAccepted(team, squadId, accepted, orderType, squadOrderType, local);
    if (game)
    {
        GameEvent* event = new SetAcceptOrderEvent(team, squadId, accepted, orderType, squadOrderType);    
        game->sendGameEvent(kBroadcastPlayerId, event);
    }
    return true;
}

 
 
 
void ClientSquadManager::issueSquadOrder(int team, int squadId, SquadOrder& order, bool local)
{
    if (local)
    {
        SquadManager::issueSquadOrder(team, squadId, order, local);
        return;
    }
    if (game)
    {
        GameEvent* event = new IssueSquadOrderEvent(team, squadId, &order, static_cast<OrderType>(0));    
        game->sendGameEvent(kBroadcastPlayerId, event);
    }
}

void ClientSquadManager::issueCommanderOrder(int team, int squadId, SquadOrder& order, bool local)
{
    if (local)
    {
        SquadManager::issueCommanderOrder(team, squadId, order, local);
        return;
    }
    if (game)
    {
        GameEvent* event = new IssueSquadOrderEvent(team, squadId, &order, static_cast<OrderType>(1));
        game->sendGameEvent(kBroadcastPlayerId, event);
    }
}

void ClientSquadManager::issueRequest(int team, int squadId, SquadOrder& order, bool local)
{
    if (local)
    {
        SquadManager::issueRequest(team, squadId, order, local);
        return;
    }
    if (game)
    {
        GameEvent* event = new IssueSquadOrderEvent(team, squadId, &order, static_cast<OrderType>(2));
        game->sendGameEvent(kBroadcastPlayerId, event);
    }
}

 
bool ClientSquadManager::addToSquad(int team, int squadId, int playerId)
{
    if (game)
    {
        JoinSquadEvent* event = new JoinSquadEvent(team, playerId, squadId);    
        game->sendGameEvent(kBroadcastPlayerId, event);
    }
    return true;
}

 
void ClientSquadManager::removeFromSquad(int team, int squadId, int playerId, bool clearInvite)
{
    if (game)
    {
        LeaveSquadEvent* event = new LeaveSquadEvent(team, playerId, squadId, clearInvite);    
        game->sendGameEvent(kBroadcastPlayerId, event);
    }
}

 
 
void ClientSquadManager::inviteToSquad(int team, int squadId, int playerId, bool invited, bool  )
{
    InviteEvent* event = new InviteEvent(team, playerId, squadId, invited);    
    game->sendGameEventIfConnected(kBroadcastPlayerId, event);
}

 
int ClientSquadManager::getFirstUnusedSquad(int  ) const
{
    Debug(DEBUGTYPE_6, "Game/GameLogic/SquadManager/ClientSquadManager.cpp", 195)
        << "ClientSquadManager::getFirstUnusedSquad should not be called on client.";
    return -1;
}

 
 
 

void ClientSquadManager::applyForCommander(int team, int playerId)
{
    if (game)
    {
        CommanderEvent* event = new CommanderEvent(static_cast<CommanderEvent::CommanderEventTypes>(4), team, playerId);    
        game->sendGameEvent(kBroadcastPlayerId, event);
    }
}

 
int ClientSquadManager::popNextCommanderApplicant(int  )
{
    Debug(DEBUGTYPE_6, "Game/GameLogic/SquadManager/ClientSquadManager.cpp", 212)
        << "ClientSquadManager::popNextCommanderApplicant should not be called on client.";
    return -1;
}

void ClientSquadManager::acceptCommander(int team, int playerId)
{
    if (game)
    {
        CommanderEvent* event = new CommanderEvent(static_cast<CommanderEvent::CommanderEventTypes>(0), team, playerId);
        game->sendGameEvent(kBroadcastPlayerId, event);
    }
}

void ClientSquadManager::declineCommander(int team, int playerId)
{
    if (game)
    {
        CommanderEvent* event = new CommanderEvent(static_cast<CommanderEvent::CommanderEventTypes>(1), team, playerId);
        game->sendGameEvent(kBroadcastPlayerId, event);
    }
}

 
void ClientSquadManager::resignCommander(int team)
{
    if (game)
    {
        const int playerId = world::playerManager->getLocalHumanPlayer()->getId();    
        CommanderEvent* event = new CommanderEvent(static_cast<CommanderEvent::CommanderEventTypes>(2), team, playerId);    
        game->sendGameEvent(kBroadcastPlayerId, event);
    }
}

 
 
void ClientSquadManager::setCommander(int team, int playerId)
{
    world::IPlayer* previous = world::playerManager->getPlayerFromId(m_commanderPlayerId[team - 1]);    
    world::IPlayer* next     = world::playerManager->getPlayerFromId(playerId);
    if (previous)
        previous->setIsCommander(false);                           
    if (next)
        next->setIsCommander(true);
    m_commanderPlayerId[team - 1] = playerId;
}

int ClientSquadManager::getCommander(int team)
{
    return m_commanderPlayerId[team - 1];
}

 
 
 
void ClientSquadManager::setCommanderToSoldierMode(int playerId)
{
    if (!game || !gameLogic)
        return;
    const int localId   = world::playerManager->getLocalHumanPlayer()->getId();
    const int localTeam = world::playerManager->getLocalHumanPlayer()->getTeam();      
    CommanderEvent* event = new CommanderEvent(CommanderEvent::CESoldierView, localTeam, localId);    
    game->sendGameEvent(kBroadcastPlayerId, event);
    if (world::IPlayer* player = world::playerManager->getPlayerFromId(playerId))
        player->setOverheadCameraEnabled(false);                   
}

 
 
void ClientSquadManager::setCommanderToOverheadCamMode(int playerId)
{
    if (!game || !gameLogic || !world::playerManager)
        return;
    if (!world::playerManager->getLocalHumanPlayer()->getIsCommander())
        return;
    const int localId   = world::playerManager->getLocalHumanPlayer()->getId();
    const int localTeam = world::playerManager->getLocalHumanPlayer()->getTeam();
    CommanderEvent* event = new CommanderEvent(CommanderEvent::CEOverheadView, localTeam, localId);   
    game->sendGameEvent(kBroadcastPlayerId, event);
    if (world::IPlayer* player = world::playerManager->getPlayerFromId(playerId))
        player->setOverheadCameraEnabled(true);
}

 
void ClientSquadManager::setCommanderOverheadCamZoomMode(int playerId, bool zoom)
{
    if (!game || !gameLogic || !world::playerManager)
        return;
    if (!world::playerManager->getLocalHumanPlayer()->getIsCommander())
        return;
    const int localId   = world::playerManager->getLocalHumanPlayer()->getId();
    const int localTeam = world::playerManager->getLocalHumanPlayer()->getTeam();
    CommanderEvent* event = new CommanderEvent(static_cast<CommanderEvent::CommanderEventTypes>(8), localTeam, localId);
    game->sendGameEvent(kBroadcastPlayerId, event);
    SquadManager::setCommanderOverheadCamZoomMode(playerId, zoom);
}

}  
}  
