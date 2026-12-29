/* RECON: partial 33:983 */ #line 1 "Game/GameServer/ServerVoteManager.cpp"
#include <iostream>
#include "ServerVoteManager.h"

#include <cmath>                                    

#include "../Common/VoteEvent.h"
#include "../Main/Game.h"
#if !DEDICATED
#include "../Common/ClientVoteManager.h"
#include "../GameServerSettings.h"
#include "../../Core/ClassManager.h"
#endif
#include "../IGame.h"                               
#include "../IGameServer.h"                         
#include "../IGameLogic.h"                          
#include "../MapList.h"                             
#include "../Objects/IPlayer.h"
#include "../../Scene/Object/PlayerManager.h"       
#include "../../Core/System.h"                      
#include "../../Core/Ids.h"                         
#include "../../Core/IBase.h"
#include "ServerSettings.h"                         
#include "BanList.h"                                
#include "../GameLogic/SquadManager/ISquadManager.h"  

namespace dice {
namespace hfe {

#if !DEDICATED
extern ClassManager* classManager;
#endif
extern IBase* squadManager;                         

namespace {
inline ISquadManager* squadManagerIface()
/* RECON: unverified */ {
    return static_cast<ISquadManager*>(squadManager);
}

 
 
 
const float kMapChangeDelay = 5.0f;
const double kCommanderReapplyWait = 5.0;
}  

ServerVoteManager* ServerVoteManager::_instance = 0;    

ServerVoteManager* ServerVoteManager::getInstance()
{
    if (!_instance)
        _instance = new ServerVoteManager();
    return _instance;
}

 
void ServerVoteManager::release()
/* RECON: different 33:25200 */ {
    if (_instance)
    {
        delete _instance;
        _instance = 0;
    }
}

 
 
static int stub_3(int*) /* RECON: stub 33:25200 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_3(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_3(a); } return x+y+z; }  
ServerVoteManager::ServerVoteManager()
{
    m_mapVote.m_type        = Vote::VTMap;          
    m_kickVotes[1].m_type   = Vote::VTKickPlayer;   
    m_kickVotes[2].m_type   = Vote::VTKickPlayer;   
    m_mutinyVotes[1].m_type = Vote::VTMutiny;       
    m_mutinyVotes[2].m_type = Vote::VTMutiny;       
    m_mapChangePending = false;
    m_nextMapIndex = 0;
}

 
void ServerVoteManager::reset()
{
    m_kickVotes[1].m_inProgress = false;   m_kickVotes[1].m_endTime = 0.0f;
    m_kickVotes[2].m_inProgress = false;   m_kickVotes[2].m_endTime = 0.0f;
    m_mutinyVotes[1].m_inProgress = false; m_mutinyVotes[1].m_endTime = 0.0f;
    m_mutinyVotes[2].m_inProgress = false; m_mutinyVotes[2].m_endTime = 0.0f;
    m_mapVote.m_inProgress = false;        m_mapVote.m_endTime = 0.0f;
    m_mapChangePending = false;
    m_nextMapIndex = 0;
}

 
 
 
int ServerVoteManager::getNumberOfPotentialVoters(Vote::VoteType type, int team, int item)
/* RECON: different 33:66304 */ {
    int count = 0;
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();    
    std::list<world::IPlayer*>::const_iterator it;
    switch (type)
    {
    case Vote::VTKickPlayer:
        for (it = players.begin(); it != players.end(); ++it)
        {
            if (!(*it)->getIsAIPlayer() && (*it)->getParticipateInVoting() && (*it)->getId() != item
                && (!getTeamVoteOnly() || (*it)->getTeam() == team))
                ++count;
        }
        break;
    case Vote::VTMutiny:
        for (it = players.begin(); it != players.end(); ++it)
        {
            if (!(*it)->getIsAIPlayer() && (*it)->getParticipateInVoting() && (*it)->getId() != item
                && (*it)->getTeam() == team)
                ++count;
        }
        break;
    case Vote::VTMap:
        for (it = players.begin(); it != players.end(); ++it)
        {
            if (!(*it)->getIsAIPlayer() && (*it)->getParticipateInVoting())
                ++count;
        }
        break;
    default:
        break;
    }
    return count;
}

 
int ServerVoteManager::calcVotesNeeded(Vote::VoteType type, Vote& vote, int team, int item)
{
    const float voters = (float)getNumberOfPotentialVoters(type, team, item);
    const float needed = (float)ceil(vote.getMajority() * voters);
    return (int)needed;
}

void  ServerVoteManager::setVoteMapMajority(float majority) { m_mapVote.setMajority(majority); }
float ServerVoteManager::getVoteMapMajority() const         { return m_mapVote.getMajority(); }

 
void ServerVoteManager::setVoteKickPlayerMajority(float majority, int team)
/* RECON: different 33:37126 */ {
    char debugText[336];

    int index = team;
    if ((unsigned int)(team - 1) >= 2u)
        index = 1;
    m_kickVotes[index].setMajority(majority);
}

float ServerVoteManager::getVoteKickPlayerMajority(int team) const
/* RECON: different 33:45425 */ {
    char debugText[336];

    int index = team;
    if ((unsigned int)(team - 1) >= 2u)
        index = 1;
    return m_kickVotes[index].getMajority();
}

void ServerVoteManager::setEnableMapVote(bool enable) { m_mapVote.m_enabled = enable; }
bool ServerVoteManager::getEnableMapVote() const      { return m_mapVote.m_enabled; }

void ServerVoteManager::setEnableKickPlayerVote(bool enable, int team)
/* RECON: different 33:54343 */ {
    int index = team;
    if ((unsigned int)(team - 1) >= 2u)
        index = 1;
    m_kickVotes[index].m_enabled = enable;
}

bool ServerVoteManager::getEnableKickPlayerVote(int team) const
/* RECON: different 33:12709 */ {
    int index = team;
    if ((unsigned int)(team - 1) >= 2u)
        index = 1;
    return m_kickVotes[index].m_enabled;
}

 
float ServerVoteManager::getVotingTime() const
/* RECON: different 33:19377 */ {
#if !DEDICATED
     
    if (!isDedicated())
    {
        IGameServerSettings* settings = static_cast<IGameServerSettings*>(
            classManager->getSingleton(std::string("GameServerSettings")));
        return static_cast<float>(settings->getVoteTime());
    }
#endif
    if (serverSettings)
        return (float)serverSettings->m_voteTime;           
    return 60.0f;                                           
}

int ServerVoteManager::getMinPlayersForIssue() const
/* RECON: different 33:68114 */ {
#if !DEDICATED
     
    if (!isDedicated())
    {
        IGameServerSettings* settings = static_cast<IGameServerSettings*>(
            classManager->getSingleton(std::string("GameServerSettings")));
        return settings->getMinPlayersForVoting();
    }
#endif
    if (serverSettings)
        return serverSettings->m_minPlayersForVoting;       
    return 3;
}

bool ServerVoteManager::getTeamVoteOnly() const
/* RECON: different 33:27476 */ {
#if !DEDICATED
     
    if (!isDedicated())
    {
        IGameServerSettings* settings = static_cast<IGameServerSettings*>(
            classManager->getSingleton(std::string("GameServerSettings")));
        return settings->getTeamVoteOnly();
    }
#endif
    if (serverSettings)
        return serverSettings->m_teamVoteOnly;              
    return true;
}

 
 
 
 
void ServerVoteManager::updateKickPlayers()
/* RECON: different 33:44830 */ {
    std::list<int>::iterator it;
    for (it = m_playersToKick.begin(); it != m_playersToKick.end(); ++it)
    {
        std::string reason("KICKED");
        if (!world::playerManager->getPlayerFromId(*it))
            continue;
        IGameServer* server = (IGameServer*)game->queryInterface(IID_IGameServer);
        if (server)
            server->kickPlayer(*it, (io::PResult)21, std::string(""));    
    }
    m_playersToKick.clear();
}

 
void ServerVoteManager::kickPlayer(int playerId, bool)
{
    if (game->queryInterface(IID_IGameServer))
    {
        if (world::playerManager->getPlayerFromId(playerId))
            m_playersToKick.push_back(playerId);    
    }
}

void ServerVoteManager::changeMap(int mapIndex)
{
    gameLogic->setNextLevel(mapIndex);              
    gameLogic->runNextLevel();                      
}

 
 
 
bool ServerVoteManager::voteInProgressConflictsWithNewIssue(Vote::VoteType type, int team)
{
    char debugText[336];

    if (type == Vote::VTMutiny)
    {
        if ((unsigned int)(team - 1) > 1u)
            return true;
        if (m_mutinyVotes[team].voteInProgress())
            return true;
    }
    else if (type == Vote::VTKickPlayer)
    {
        if (getTeamVoteOnly())
        {
            if ((unsigned int)(team - 1) > 1u)
                return true;
        }
        if (getTeamVoteOnly())
        {
            if (m_kickVotes[team].voteInProgress())
                return true;
        }
        if (!getTeamVoteOnly() && m_kickVotes[1].voteInProgress())
            return true;
    }
    else if (m_kickVotes[1].voteInProgress()
        || m_kickVotes[2].voteInProgress()
        || m_mapVote.voteInProgress()
        || m_mutinyVotes[1].voteInProgress()
        || m_mutinyVotes[2].voteInProgress())
        return true;
    return false;
}

 
 
 
 
 
Vote* ServerVoteManager::getVoteObjectFromType(Vote::VoteType type, int team)
{
    char debugText[336];

    if (type == Vote::VTMap)
        return &m_mapVote;
    if (type == Vote::VTKickPlayer)
    {
        if (getTeamVoteOnly() && (unsigned int)(team - 1) > 1u)
            return &m_kickVotes[1];                 
        if (getTeamVoteOnly())
            return &m_kickVotes[team];
        return &m_kickVotes[1];
    }
    if (type == Vote::VTMutiny)
    {
        if ((unsigned int)(team - 1) > 1u)
            return &m_mutinyVotes[0];               
        return &m_mutinyVotes[team];                
    }
    return &m_mapVote;                              
}

 
 
void ServerVoteManager::update(float dt)
{
    if (!world::playerManager)
        return;
    if (m_mapChangePending
        && (double)g_system->getExactTime() - m_mapChangeRequestTime > (double)kMapChangeDelay)
    {
        changeMap(m_nextMapIndex);
        m_mapChangePending = false;
        return;
    }
    updateVote(m_kickVotes[1], dt);                 
    updateVote(m_kickVotes[2], dt);                 
    updateVote(m_mutinyVotes[1], dt);               
    updateVote(m_mutinyVotes[2], dt);               
    updateVote(m_mapVote, dt);                      
}

 
 
bool ServerVoteManager::handlePrematureVoteEnd(Vote& vote)
/* RECON: different 33:52242 */ {
    if (vote.m_type != Vote::VTMutiny)
    {
        if (vote.m_type == Vote::VTKickPlayer && !world::playerManager->getPlayerFromId(vote.m_voteItem))
        {
             
            BanList::_instance->consoleAddAddressToBanList(std::string(vote.m_voteItemName), std::string("round"));
        }
        else
            return false;
    }
    else
    {
        world::IPlayer* target = world::playerManager->getPlayerFromId(vote.m_voteItem);
        if (target)
        {
            if (target->getIsCommander())                                     
                return false;
            target->setCommanderReapplyWaitTime(kCommanderReapplyWait);       
        }
    }
    vote.m_inProgress = false;
    vote.m_endTime = 0.0f;
    VoteEvent* event = new VoteEvent();
    event->m_voteType = vote.m_type;
    event->setVoteItem(vote.m_voteItem);
    std::vector<int>& counts = vote.getVoteCount();
    event->m_votesFor     = (unsigned char)counts[0];
    event->m_votesAgainst = (unsigned char)counts[1];
    event->m_voteStatus   = Vote::VSPrematureEnd;
    event->m_votesNeeded  = (unsigned char)vote.m_votesNeeded;
#if !DEDICATED
     
    if (!isDedicated())
        ClientVoteManager::getInstance()->receiveVote(*event);
#endif
    game->sendGameEventToAllPlaying(event);                                   
    return true;
}

 
void ServerVoteManager::updateVote(Vote& vote, float dt)
/* RECON: different 33:30924 */ {
    const int type = vote.m_type;
    vote.update(dt);
    if (!vote.m_inProgress || handlePrematureVoteEnd(vote))
        return;

    std::vector<int>& counts = vote.getVoteCount();
    const int item        = vote.m_voteItem;
    const int votesNeeded = vote.m_votesNeeded;
    bool notComplete = !vote.voteComplete();
    if (vote.m_inProgress && vote.voteInProgress() && counts[0] >= votesNeeded)
        notComplete = false;
    if (notComplete)
        return;

    vote.m_inProgress = false;
    vote.m_endTime = 0.0f;
    VoteEvent* event = new VoteEvent();
    event->m_voteType = type;
    event->setVoteItem(item);
    const unsigned char votesFor = (unsigned char)counts[0];
    event->m_votesFor     = votesFor;
    event->m_votesAgainst = (unsigned char)counts[1];
    bool passed;
    if (votesFor < votesNeeded)
    {
        event->m_voteStatus  = Vote::VSFailed;
        event->m_votesNeeded = (unsigned char)(votesNeeded - counts[0]);
        passed = false;
    }
    else
    {
        event->m_votesNeeded = 0;
        event->m_voteStatus  = Vote::VSPassed;
        passed = true;
    }
#if !DEDICATED
     
    if (!isDedicated())
        ClientVoteManager::getInstance()->receiveVote(*event);
#endif
    game->sendGameEventToAllPlaying(event);                                   
    if (!passed)
        return;

    if (type == Vote::VTKickPlayer)
    {
        kickPlayer(item, false);
        BanList::_instance->consoleAddAddressToBanList(std::string(vote.m_voteItemName), std::string("round"));    
    }
    else if (type == Vote::VTMutiny)
    {
        world::IPlayer* target = world::playerManager->getPlayerFromId(item);
        if (target && squadManager)
        {
            target->setCommanderReapplyWaitTime(kCommanderReapplyWait);       
            if (target->getIsCommander())                                     
                squadManagerIface()->resignCommander(target->getTeam());        
        }
    }
    else if (type == Vote::VTMap)
    {
        m_mapChangePending = true;
        m_mapChangeRequestTime = (double)g_system->getExactTime();
        m_nextMapIndex = item;
    }
}

 
void ServerVoteManager::discardVote(int playerId, Vote::VoteType type, int item, Vote::VoteStatus status)
{
    VoteEvent* event = new VoteEvent();
    event->m_voteStatus = status;
    event->m_voteType   = type;
    event->setVoteItem(item);
    event->setVoteCaster(playerId);
    event->m_time = 0.0f;
#if !DEDICATED
     
    if (!isDedicated())
        ClientVoteManager::getInstance()->receiveVote(*event);
#endif
    game->sendGameEvent((unsigned int)playerId, event);                       
}

 
void ServerVoteManager::receiveMapVote(int playerId, const VoteEvent& event)
/* RECON: different 33:35984 */ {
    if (!mapList->getEntry(event.m_voteItem))
        return;
    const int mapIndex = event.m_voteItem;
    if (mapIndex == -1)
        return;

    int currentMap = mapList->getCurrentMap();
    int item = event.m_voteItem;
    if (currentMap == item)
        return;

    int option = event.m_voteOption;
    if (!event.m_voteStatus)
        option = 0;
    getInstance()->castVote((Vote::VoteType)event.m_voteType, (Vote::VoteStatus)event.m_voteStatus,
                            playerId, item, (Vote::VoteOption)option, 0);
}

 
 
void ServerVoteManager::receiveMutinyVote(int playerId, const VoteEvent& event)
/* RECON: different 33:28513 */ {
    if (!event.m_voteStatus)
    {
        world::IPlayer* target = world::playerManager->getPlayerFromId(event.m_voteItem);
        if (!target)
            return;
        world::IPlayer* caster = world::playerManager->getPlayerFromId(playerId);
        if (!caster)
            return;
        if (caster->getTeam() != target->getTeam())
            return;
    }
    const int item = event.m_voteItem;
    int option = event.m_voteOption;
    if (!event.m_voteStatus)
        option = 0;
    getInstance()->castVote((Vote::VoteType)event.m_voteType, (Vote::VoteStatus)event.m_voteStatus,
                            playerId, item, (Vote::VoteOption)option, 0);
}

 
 
 
void ServerVoteManager::receiveKickVote(int playerId, const VoteEvent& event)
/* RECON: different 33:67218 */ {
    if (!event.m_voteStatus)
    {
        world::IPlayer* target = world::playerManager->getPlayerFromId(event.m_voteItem);
        if (!target)
            return;
        if (target == world::playerManager->getLocalHumanPlayer())          
            return;
        if (target->getIsAIPlayer())                                        
            return;
    }
    IGameServer* server = (IGameServer*)game->queryInterface(IID_IGameServer);
    if (server && server->getConnectionState(event.m_voteItem) != 4)
    {
        discardVote(playerId, (Vote::VoteType)event.m_voteType, event.m_voteItem, Vote::VSDiscardTarget);
        return;
    }
    int option = 0;
    if (event.m_voteStatus)
        option = event.m_voteOption;
    int item = event.m_voteItem;
    getInstance()->castVote((Vote::VoteType)event.m_voteType, (Vote::VoteStatus)event.m_voteStatus,
                            playerId, item, (Vote::VoteOption)option, 0);
}

 
bool ServerVoteManager::castVote(Vote::VoteType type, Vote::VoteStatus status, int playerId, int item,
                                 Vote::VoteOption option, int team)
/* RECON: different 33:15541 */ {
    char debugText[272];

    world::IPlayer* player = world::playerManager->getPlayerFromId(playerId);
    if (!player)
        return false;
    if (!team)
        team = player->getTeam();                                           
    Vote* vote = getVoteObjectFromType(type, team);
    bool newIssue = false;
    if (!vote->m_enabled)
        return false;
    if (m_mapChangePending)
    {
        discardVote(playerId, type, item, Vote::VSDiscardConflict);
        return false;
    }
    if (status == 0 && voteInProgressConflictsWithNewIssue(type, team))
    {
        discardVote(playerId, type, item, Vote::VSDiscardConflict);
        return false;
    }
    if ((unsigned int)(type - 2) <= 1u && playerId == item)                
        return false;
    if (vote->getPlayerVote(playerId) >= 0)                                 
        return false;
    if (!vote->voteInProgress())
    {
        newIssue = true;
        const int potentialVoters = getNumberOfPotentialVoters(type, team, item);
        std::string itemName;
        if (type == Vote::VTKickPlayer)
        {
            IGameServer* server = (IGameServer*)game->queryInterface(IID_IGameServer);
             
             
            world::IPlayer* target = world::playerManager->getPlayerFromId(vote->m_voteItem);
            if (server && target)
                server->getPlayerConnectionIp(target, itemName);            
        }
        vote->issueVote(getVotingTime(), item, std::string(itemName), playerId, 0, 2,
                        calcVotesNeeded(type, *vote, team, item),
                        (unsigned int)potentialVoters);
    }
    const bool laid = vote->layVote(playerId, option);
    std::vector<int>& counts = vote->getVoteCount();
    if (laid)
    {
        VoteEvent* event = new VoteEvent();
        event->m_voteType = type;
        event->setVoteItem(item);
        event->m_votesNeeded  = (unsigned char)vote->getVotesNeeded();
        event->m_votesFor     = (unsigned char)counts[0];
        event->m_votesAgainst = (unsigned char)counts[1];
        event->setVoteCaster(playerId);
        event->m_voteOption = option;
        if (newIssue)
        {
            event->m_voteStatus = Vote::VSIssue;
            event->m_time = getVotingTime();
        }
        else
        {
            event->m_voteStatus = Vote::VSUpdate;
        }
#if !DEDICATED
         
        if (!isDedicated())
            ClientVoteManager::getInstance()->receiveVote(*event);
#endif
        game->sendGameEventToAllPlaying(event);                             
    }
    return laid;
}

 
 
void ServerVoteManager::updateVotingParticipationStatus(int playerId, Vote::VoteOption option)
{
    world::IPlayer* player = world::playerManager->getPlayerFromId(playerId);
    if (!player)
        return;
    const bool participate = (option == Vote::VOFor);
    player->setParticipateInVoting(participate);
    VoteEvent* event = new VoteEvent();
    event->m_voteType   = 0;
    event->m_voteStatus = Vote::VSParticipation;
    event->m_voteOption = option;
    event->setVoteItem(playerId);
    event->setVoteCaster(playerId);
    event->m_time = 0.0f;
#if !DEDICATED
     
    if (!isDedicated())
        ClientVoteManager::getInstance()->receiveVote(*event);
#endif
    game->sendGameEventToAllPlaying(event);                                 
}

 
 
 
void ServerVoteManager::updateClientState(int playerId)
{
    if (!world::playerManager)
        return;
    Vote* vote = 0;
    world::IPlayer* player = world::playerManager->getPlayerFromId(playerId);
    if (!player)
        return;
    if (player->getIsAIPlayer() || (player->getTeam() != 1 && player->getTeam() != 2))
        return;
    const int team = player->getTeam();
    if (m_mapVote.m_inProgress)
        vote = &m_mapVote;
    else if (m_mutinyVotes[team].m_inProgress)
        vote = &m_mutinyVotes[team];
    Vote* kickVote;
    if (getTeamVoteOnly() && (kickVote = &m_kickVotes[team])->m_inProgress)
        vote = kickVote;
    else if (!getTeamVoteOnly())
        vote = m_kickVotes[1].m_inProgress ? &m_kickVotes[1] : vote;
    if (!vote)
        return;

    if (vote->getPlayerVote(playerId) < 0)
        vote->layVote(playerId, Vote::VONotVoted);
    std::vector<int>& counts = vote->getVoteCount();

    VoteEvent* issue = new VoteEvent();
    issue->m_voteType = vote->m_type;
    issue->setVoteItem(vote->m_voteItem);
    issue->m_votesNeeded  = vote->getVotesNeeded();
    issue->m_votesFor     = (unsigned char)counts[0];
    issue->m_votesAgainst = (unsigned char)counts[1];
    issue->setVoteCaster(vote->m_issuer);
    issue->m_voteOption = 0;
    issue->m_voteStatus = Vote::VSIssue;
    issue->m_time = vote->timeRemaining();
#if !DEDICATED
     
    if (world::playerManager->getLocalHumanPlayer() &&
        world::playerManager->getLocalHumanPlayer()->getId() == playerId)
    {
        if (!isDedicated())
        {
            ClientVoteManager::getInstance()->receiveVote(*issue);
            delete issue;
        }
    }
    else
#else
    if (!world::playerManager->getLocalHumanPlayer() ||
        world::playerManager->getLocalHumanPlayer()->getId() != playerId)
#endif
        game->sendGameEvent((unsigned int)playerId, issue);                 

    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        if ((*it)->getIsAIPlayer() || !(*it)->getParticipateInVoting())
            continue;
        if ((int)(*it)->getVotingStatus() != 2 && (int)(*it)->getVotingStatus() != 3)
            continue;
        VoteEvent* update = new VoteEvent();
        update->m_voteType = vote->m_type;
        update->setVoteItem(vote->m_voteItem);
        update->m_votesNeeded  = vote->getVotesNeeded();
        update->m_votesFor     = (unsigned char)counts[0];
        update->m_votesAgainst = (unsigned char)counts[1];
        update->setVoteCaster(vote->m_issuer);
        update->m_voteOption = ((int)(*it)->getVotingStatus() != 2) ? 1 : 0;
        update->m_voteStatus = Vote::VSUpdate;
        update->m_time = vote->timeRemaining();
#if !DEDICATED
         
        if (world::playerManager->getLocalHumanPlayer() &&
            world::playerManager->getLocalHumanPlayer()->getId() == playerId)
        {
            if (!isDedicated())
            {
                ClientVoteManager::getInstance()->receiveVote(*update);
                delete update;
            }
        }
        else
#else
        if (!world::playerManager->getLocalHumanPlayer() ||
            world::playerManager->getLocalHumanPlayer()->getId() != playerId)
#endif
            game->sendGameEvent((unsigned int)playerId, update);
    }
}

 
 
void ServerVoteManager::receiveVote(int playerId, const VoteEvent& event)
/* RECON: different 33:29968 */ {
    char debugText[336];

    if (serverSettings && !serverSettings->m_votingEnabled)                 
        return;
    if (!world::playerManager)
        return;
    if (playerId == -1)
        playerId = 255;
    if (!event.m_voteStatus)                                                
    {
        world::IPlayer* player = world::playerManager->getPlayerFromId(playerId);
        if (!player)
            return;
#if !DEDICATED
         
        if (!isDedicated() && world::playerManager->getNumberOfHumanPlayers() == 1 &&
            event.m_voteType == Vote::VTMap)
        {
            receiveMapVote(playerId, event);
            return;
        }
#endif
        const int voters = getNumberOfPotentialVoters((Vote::VoteType)event.m_voteType,
                                                      player->getTeam(), playerId);
        if (voters < getMinPlayersForIssue())
        {
            VoteEvent* reply = new VoteEvent();
            reply->m_voteStatus = Vote::VSTooFewPlayers;
            reply->m_voteType   = event.m_voteType;
            reply->setVoteItem(event.m_voteItem);
            reply->setVoteCaster(playerId);
            reply->m_time = 0.0f;
#if !DEDICATED
             
            if (!isDedicated())
                ClientVoteManager::getInstance()->receiveVote(*reply);
#endif
            game->sendGameEventToAllPlaying(reply);                         
            return;
        }
    }
    switch (event.m_voteType)
    {
    case Vote::VTMap:        receiveMapVote(playerId, event);    break;
    case Vote::VTKickPlayer: receiveKickVote(playerId, event);   break;
    case Vote::VTMutiny:     receiveMutinyVote(playerId, event); break;
    case Vote::VTNone:
        if (event.m_voteStatus == Vote::VSParticipation)
            updateVotingParticipationStatus(playerId, (Vote::VoteOption)event.m_voteOption);
        else if (event.m_voteStatus == Vote::VSClientState)
            getInstance()->updateClientState(playerId);
        break;
    default:
        break;
    }
}

}  
}  
/* RECON: missing 33:15172 dice::hfe::Vote::~Vote */
/* RECON: missing 33:17298 std::_Rb_tree::clear */
/* RECON: missing 33:25224 std::__simple_alloc::deallocate */
/* RECON: missing 33:63416 std::vector::~vector */
