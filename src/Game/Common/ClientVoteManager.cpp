/* RECON: partial 33:975 */ #line 1 "Game/Common/ClientVoteManager.cpp"
 
#include <iostream>
#include "ClientVoteManager.h"
#include "VoteEvent.h"
#include "../IGame.h"
#include "../IGameLogic.h"
#include "../GameLogic/SquadManager/ISquadManager.h"
#include "../GameServer/ServerInfo.h"           
                                                
#include "../Main/Game.h"                       
#include "../Objects/IPlayer.h"
#include "../../Scene/Object/PlayerManager.h"
#include "../../Core/EventManager.h"
#if !DEDICATED
#include <cmath>                                
#include <string>
#include "../GeneralSettings.h"                 
#include "../MapList.h"                         
#include "../Main/BF2ClientSeams.h"             
#include "../../Core/ClassManager.h"            
#include "../../Core/StringUtil.h"              
#include "../../Menu/BF2HudManager.h"           
                                                
                                                
                                                
#include "../../Menu/HudQuestionManager.h"      
#endif

namespace dice {
namespace hfe {

static const std::string defaultSquadNames[] = {
    "Unassigned",
    "Alpha",
    "Bravo",
    "Charlie",
    "Delta",
    "Echo",
    "Foxtrot",
    "Gamma",
    "Hotel",
    "India",
    "Juliet",
    "Kilo",
    "Lima",
    "Mike",
    "November",
    "Oscar",
    "Papa",
    "Quebec",
    "Romeo",
    "Sierra",
    "Tango",
    "Uniform",
    "Victor",
    "Whiskey",
    "Xray",
    "Yankee",
    "Zulu"
};

extern IBase* squadManager;
#if !DEDICATED
extern ClassManager* classManager;              
#endif

ClientVoteManager* ClientVoteManager::_instance = 0;      

// Helper taking a player list entry and returning the player to query.
world::IPlayer* getPlayer(world::IPlayer* player);
 
int ClientVoteManager::getNumYesVotesCasted()
{
    int count = 0;
    if (world::playerManager) {
        const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
        std::list<world::IPlayer*>::const_iterator it = players.begin();
        while (it != players.end()) {
            if (static_cast<int>(getPlayer(*it)->getVotingStatus()) == 2
                || static_cast<int>(getPlayer(*it)->getVotingStatus()) == 1) ++count;
            ++it;
        }
    }
    return count;
}

int ClientVoteManager::getNumNoVotesCasted()
/* RECON: different 33:61051 */ {
    int count = 0;
    if (!world::playerManager) return count;
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
    std::list<world::IPlayer*>::const_iterator it = players.begin();
    while (it != players.end()) {
        count = (static_cast<int>(getPlayer(*it)->getVotingStatus()) == 3) ? count + 1 : count;
        ++it;
    }
    return count;
}


 
ClientVoteManager::ClientVoteManager()
{
    m_dword04 = 0;
#if DEDICATED
    m_dword08 = 254;
#endif
    m_votesNeeded = 0;
    m_voteTimeRemaining = 0;
    m_disallowedTime = 0;
    m_voteCaster = 0;
    m_reminderTimer = 0;
    m_promptTimer = 0;
    m_localTeam = 0;
#if DEDICATED
    m_messagesEnabled = true;
    m_messageDisplayed = false;
#else
    m_messageDisplayed = false;
    m_dword08 = 254;
    m_messagesEnabled = true;
#endif
     
}

 
 
ClientVoteManager* ClientVoteManager::getInstance()
/* RECON: unverified 33:11230 */ {
    if (!_instance)
        _instance = new ClientVoteManager();      
    return _instance;
}

 
void ClientVoteManager::release()
/* RECON: unverified 33:64581 */ {
    if (_instance)
    {
        delete _instance;
        _instance = 0;                                
    }
}

 
 
void ClientVoteManager::requestStateUpdate(int playerId)
{
    if (isDedicated())
        return;
#if !DEDICATED
    VoteEvent* const event = new VoteEvent;                
    event->m_voteType   = 0;                               
    event->m_voteStatus = 9;                               
    event->m_voteCaster = 254;                             
    event->setVoteItem(playerId);

    if (gameLogic->isServer())                             
        eventManager->postEventNextUpdate(ECGameLogic, 15, event);    
    else
        game->sendGameEvent(playerId, event);              
#else
    (void)playerId;
#endif
}

 
 
 
 
void ClientVoteManager::receiveVote(const VoteEvent& event)
/* RECON: different 33:45203 */ {
    if (isDedicated())
        return;
#if !DEDICATED
    if (!world::playerManager)                                             
        return;

    switch (event.m_voteStatus)                                            
    {
    case Vote::VSIssue:
    {
        if (!votePertainsToLocalClient(event))
            return;
        resetActiveVote();
        m_dword04 = event.m_voteType;                                      
        m_dword08 = event.m_voteItem;                                      
        m_string0C.clear();                                                
        m_voteTimeRemaining = event.m_time;                                
        m_voteCaster = event.m_voteCaster;                                 
        m_votesNeeded = event.m_votesNeeded;                               

        if (voteTypeRequiresTargetPlayer(static_cast<Vote::VoteType>(m_dword04)))
        {
            world::IPlayer* const target =
                world::playerManager->getPlayerFromId(event.m_voteItem);   
            if (target)
            {
                target->setTargetOfVote(true);                             
                m_string0C = target->getName();                            
            }
        }

         
         
        if (world::playerManager->getLocalHumanPlayer()->getId() == event.m_voteCaster)
            m_disallowedTime = 300.0f;

        world::IPlayer* const caster =
            world::playerManager->getPlayerFromId(event.m_voteCaster);     
        if (!caster)
            return;
        m_string14 = caster->getName();                                    
        displayMessage(static_cast<ClientVoteMessage>(7), true);
        caster->setVotingStatus(static_cast<world::PlayerVotingStatus>(1));    
        return;
    }

    case Vote::VSFailed:
        displayMessage(static_cast<ClientVoteMessage>(10), true);
        resetActiveVote();
        return;

    case Vote::VSPrematureEnd:
    {
        world::IPlayer* const target =
            world::playerManager->getPlayerFromId(event.m_voteItem);       
        if (m_dword04 == Vote::VTMutiny && target)
        {
            target->setCommanderReapplyWaitTime(5.0);                      
            displayMessage(static_cast<ClientVoteMessage>(13), true);
        }
        else
        {
            displayMessage(static_cast<ClientVoteMessage>(12), true);
        }
        resetActiveVote();
        return;
    }

    case Vote::VSPassed:
        if (m_dword04 == Vote::VTMutiny)                                   
        {
            world::IPlayer* const target =
                world::playerManager->getPlayerFromId(event.m_voteItem);   
            if (target)
                target->setCommanderReapplyWaitTime(5.0);                  
        }
        displayMessage(static_cast<ClientVoteMessage>(9), true);
        resetActiveVote();
        return;

    case Vote::VSUpdate:
    {
        world::IPlayer* const caster =
            world::playerManager->getPlayerFromId(event.m_voteCaster);     
        if (!caster)
            return;
        const int option = event.m_voteOption;                             
        if (option == Vote::VOFor)
            caster->setVotingStatus(static_cast<world::PlayerVotingStatus>(2));
        else if (option == Vote::VOAgainst)
            caster->setVotingStatus(static_cast<world::PlayerVotingStatus>(3));
        else if (option == Vote::VONotVoted)
            return;
        if (caster == world::playerManager->getLocalHumanPlayer())         
            displayMessage(static_cast<ClientVoteMessage>(11), false);
        return;
    }

    case Vote::VSDiscardTarget:
        if (world::playerManager->getLocalHumanPlayer()->getId() == event.m_voteCaster)
            displayMessage(static_cast<ClientVoteMessage>(3), false);
        return;

    case Vote::VSDiscardConflict:
        if (world::playerManager->getLocalHumanPlayer()->getId() == event.m_voteCaster)
            displayMessage(static_cast<ClientVoteMessage>(1), false);
        return;

    case Vote::VSTooFewPlayers:
        if (world::playerManager->getLocalHumanPlayer()->getId() == event.m_voteCaster)
            displayMessage(static_cast<ClientVoteMessage>(6), false);
        return;

    case Vote::VSParticipation:
    {
        world::IPlayer* const player =
            world::playerManager->getPlayerFromId(event.m_voteCaster);     
        if (player)
            player->setParticipateInVoting(event.m_voteOption == 0);       
        return;
    }

    default:                                                               
        return;
    }
#else
    (void)event;
#endif
}

 
bool ClientVoteManager::voteTypeRequiresTargetPlayer(Vote::VoteType type)
{
    return type == Vote::VTKickPlayer || type == Vote::VTMutiny;
}

 
 
 
bool ClientVoteManager::votePertainsToLocalClient(const VoteEvent& event)
/* RECON: different 33:62407 */ {
    switch (event.m_voteType)                                               
    {
    case Vote::VTMap:
        return true;
    case Vote::VTKickPlayer:
        if (serverInfo && !serverInfo->m_block.teamVoteOnly)                
            return true;
         
    case Vote::VTMutiny:
    {
        world::IPlayer* const target = world::playerManager->getPlayerFromId(event.m_voteItem);
        if (!target)
            return false;
        return world::playerManager->getLocalHumanPlayer()->getTeam() == target->getTeam();
    }
    default:
        return false;
    }
}

 
 
bool ClientVoteManager::participatesInVoting()
{
    if (!world::playerManager)
        return false;
    return world::playerManager->getLocalHumanPlayer()->getParticipateInVoting();
}

bool ClientVoteManager::getDisallowedForTimePeriod()  
{
    return m_disallowedTime > 0.0f;
}

 
 
 
 
void ClientVoteManager::displayMessage(ClientVoteMessage message, bool evenIfNotParticipating)
{
    if (isDedicated())
        return;
#if !DEDICATED
    if (!m_messagesEnabled)                                                
        return;
    if (!participatesInVoting() && !evenIfNotParticipating)
        return;

    switch (static_cast<int>(message))                                     
    {
     
     
    case 0:
        hudManager->addServerChat(
            hudManager->replaceWideTokenFromInt(
                hudManager->getLocalizedString("HUD_HUD_KICKVOTE_UNABLE_TO_ISSUE"),
                "#MINUTES#",
                static_cast<int>(std::ceil(m_disallowedTime * (1.0f / 60.0f)))),
            0);
        break;

     
    case 1:
        hudManager->addServerChat(hudManager->getLocalizedString("HUD_HUD_KICKVOTE_IN_PROGRESS"), 0);
        break;
    case 2:
        hudManager->addServerChat(hudManager->getLocalizedString("HUD_HUD_KICKVOTE_CANNOT_KICK_SELF"), 0);
        break;
    case 3:
        hudManager->addServerChat(hudManager->getLocalizedString("HUD_HUD_KICKVOTE_PLAYER_NOT_IN"), 0);
        break;
    case 4:
        hudManager->addServerChat(hudManager->getLocalizedString("HUD_HUD_KICKVOTE_CANNOT_KICK_HOST"), 0);
        break;
     
    case 6:
        hudManager->addServerChat(hudManager->getLocalizedString("HUD_HUD_KICKVOTE_UNABLE_TO_START_VOTE"), 0);
        break;

     
     
    case 7:
    {
        const int minutes = static_cast<int>(std::ceil(m_voteTimeRemaining * (1.0f / 60.0f)));
        if (m_dword04 == Vote::VTKickPlayer)
        {
            if (m_string14 == world::playerManager->getLocalHumanPlayer()->getName()
                || m_string0C == world::playerManager->getLocalHumanPlayer()->getName())
            {
                if (hudManager->getQuestionManager())
                    hudManager->getQuestionManager()->removeQuestions(6, -1, true, 10.0f);
                hudManager->refreshChatCategory(8);
                hudManager->addServerTeamChat(
                    hudManager->replaceWideTokenFromInt(
                        hudManager->replaceWideTokenFromString(
                            hudManager->replaceWideTokenFromString(
                                hudManager->getLocalizedString("HUD_HUD_KICKVOTE_PLAYER_START_LOCAL"),
                                "#PLAYERNAME1#", m_string14.c_str()),
                            "#PLAYERNAME2#", m_string0C.c_str()),
                        "#MINUTES#", minutes),
                    0);
                m_messageDisplayed = true;
            }
            else if (hudManager->getQuestionManager())
            {
                hudManager->getQuestionManager()->addQuestion(6, m_dword04, true);
                m_messageDisplayed = false;
            }
        }
        else if (m_dword04 == Vote::VTMutiny)
        {
            if (m_string14 == world::playerManager->getLocalHumanPlayer()->getName()
                || m_string0C == world::playerManager->getLocalHumanPlayer()->getName())
            {
                if (hudManager->getQuestionManager())
                    hudManager->getQuestionManager()->removeQuestions(6, -1, true, 10.0f);
                hudManager->refreshChatCategory(8);
                hudManager->addServerTeamChat(                             
                    hudManager->replaceWideTokenFromInt(
                        hudManager->replaceWideTokenFromString(
                            hudManager->replaceWideTokenFromString(
                                hudManager->getLocalizedString("HUD_HUD_KICKVOTE_COMMANDER_START_LOCAL"),
                                "#PLAYERNAME1#", m_string14.c_str()),
                            "#PLAYERNAME2#", m_string0C.c_str()),
                        "#MINUTES#", minutes),
                    0);
                m_messageDisplayed = true;
            }
            else if (hudManager->getQuestionManager())                     
            {
                hudManager->getQuestionManager()->addQuestion(6, m_dword04, true);
                m_messageDisplayed = false;
            }
        }
        else if (m_dword04 == Vote::VTMap)
        {
            const MapList::Entry* const entry = mapList->getEntry(m_dword08);
            std::string mapName;
            if (entry)
                mapName = entry->name;                                     
            if (m_string14 == world::playerManager->getLocalHumanPlayer()->getName()
                || m_string0C == world::playerManager->getLocalHumanPlayer()->getName())
            {
                if (hudManager->getQuestionManager())
                    hudManager->getQuestionManager()->removeQuestions(6, -1, true, 10.0f);
                hudManager->refreshChatCategory(8);
                const std::string levelKey =
                    formatString("HUD_LEVELNAME_%s", mapName.c_str());
                hudManager->addServerTeamChat(
                    hudManager->replaceWideTokenFromInt(
                        hudManager->replaceWideToken(
                            hudManager->replaceWideTokenFromString(
                                hudManager->getLocalizedString("HUD_HUD_KICKVOTE_MAP_START_LOCAL"),
                                "#PLAYERNAME#", m_string14.c_str()),
                            "#MAPNAME#", hudManager->getLocalizedString(levelKey.c_str())),
                        "#MINUTES#", minutes),
                    0);
                m_messageDisplayed = true;
            }
            else if (hudManager->getQuestionManager())
            {
                hudManager->getQuestionManager()->addQuestion(6, m_dword04, true);
                m_messageDisplayed = false;
            }
        }
        break;
    }

     
    case 8:
    {
        if (hudManager->getQuestionManager())
            hudManager->getQuestionManager()->removeQuestions(6, -1, true, 10.0f);
        hudManager->refreshChatCategory(8);
        const int yesVotes = getNumYesVotesCasted();
        if (m_dword04 == Vote::VTKickPlayer)
        {
            hudManager->addServerChat(
                hudManager->replaceWideTokenFromInt(
                    hudManager->replaceWideTokenFromString(
                        hudManager->replaceWideTokenFromInt(
                            hudManager->getLocalizedString("HUD_HUD_KICKVOTE_PLAYER_STAT"),
                            "#YESVOTES#", yesVotes),
                        "#PLAYERNAME#", m_string0C.c_str()),
                    "#NEEDED#", m_votesNeeded),
                0);
        }
        else if (m_dword04 == Vote::VTMutiny)
        {
            hudManager->addServerChat(
                hudManager->replaceWideTokenFromInt(
                    hudManager->replaceWideTokenFromString(
                        hudManager->replaceWideTokenFromInt(
                            hudManager->getLocalizedString("HUD_HUD_KICKVOTE_COMMANDER_STAT"),
                            "#YESVOTES#", yesVotes),
                        "#PLAYERNAME#", m_string0C.c_str()),
                    "#NEEDED#", m_votesNeeded),
                0);
        }
        else if (m_dword04 == Vote::VTMap)
        {
            const MapList::Entry* const entry = mapList->getEntry(m_dword08);
            std::string mapName;
            if (entry)
                mapName = entry->name;
            const std::string levelKey = formatString("HUD_LEVELNAME_%s", mapName.c_str());
            hudManager->addServerChat(
                hudManager->replaceWideTokenFromInt(
                    hudManager->replaceWideToken(
                        hudManager->replaceWideTokenFromInt(
                            hudManager->getLocalizedString("HUD_HUD_KICKVOTE_MAP_STAT"),
                            "#YESVOTES#", yesVotes),
                        "#MAPNAME#", hudManager->getLocalizedString(levelKey.c_str())),
                    "#NEEDED#", m_votesNeeded),
                0);
        }
        break;
    }

     
    case 9:
    {
        if (hudManager->getQuestionManager())
            hudManager->getQuestionManager()->removeQuestions(6, -1, true, 10.0f);
        hudManager->refreshChatCategory(8);
        const int yesVotes = getNumYesVotesCasted();
        if (m_dword04 == Vote::VTKickPlayer)
        {
            hudManager->addServerChat(
                hudManager->replaceWideTokenFromString(
                    hudManager->replaceWideTokenFromInt(
                        hudManager->replaceWideTokenFromString(
                            hudManager->replaceWideTokenFromInt(
                                hudManager->getLocalizedString("HUD_HUD_KICKVOTE_PLAYER_KICKED"),
                                "#YESVOTES#", yesVotes),
                            "#PLAYERNAME#", m_string0C.c_str()),
                        "#NEEDED#", m_votesNeeded),
                    "#PLAYERNAME#", m_string0C.c_str()),
                0);
        }
        else if (m_dword04 == Vote::VTMutiny)
        {
            hudManager->addServerChat(
                hudManager->replaceWideTokenFromString(
                    hudManager->replaceWideTokenFromInt(
                        hudManager->replaceWideTokenFromString(
                            hudManager->replaceWideTokenFromInt(
                                hudManager->getLocalizedString("HUD_HUD_KICKVOTE_COMMANDER_KICKED"),
                                "#YESVOTES#", yesVotes),
                            "#PLAYERNAME#", m_string0C.c_str()),
                        "#NEEDED#", m_votesNeeded),
                    "#PLAYERNAME#", m_string0C.c_str()),
                0);
        }
        else if (m_dword04 == Vote::VTMap)
        {
            const MapList::Entry* const entry = mapList->getEntry(m_dword08);
            std::string mapName;
            if (entry)
                mapName = entry->name;
            const std::string levelKey = formatString("HUD_LEVELNAME_%s", mapName.c_str());
             
            hudManager->addServerChat(
                hudManager->replaceWideToken(
                    hudManager->replaceWideTokenFromInt(
                        hudManager->replaceWideToken(
                            hudManager->replaceWideTokenFromInt(
                                hudManager->getLocalizedString("HUD_HUD_KICKVOTE_MAP_CHANGE"),
                                "#YESVOTES#", yesVotes),
                            "#MAPNAME#", hudManager->getLocalizedString(levelKey.c_str())),
                        "#NEEDED#", m_votesNeeded),
                    "#MAPNAME#", hudManager->getLocalizedString(levelKey.c_str())),
                0);
        }
        break;
    }

     
    case 10:
    {
        if (hudManager->getQuestionManager())
            hudManager->getQuestionManager()->removeQuestions(6, -1, true, 10.0f);
        hudManager->refreshChatCategory(8);
        const int yesVotes = getNumYesVotesCasted();
        if (m_dword04 == Vote::VTKickPlayer)
        {
            hudManager->addServerChat(
                hudManager->replaceWideTokenFromString(
                    hudManager->replaceWideTokenFromInt(
                        hudManager->replaceWideTokenFromString(
                            hudManager->replaceWideTokenFromInt(
                                hudManager->getLocalizedString("HUD_HUD_KICKVOTE_PLAYER_STAYS"),
                                "#YESVOTES#", yesVotes),
                            "#PLAYERNAME#", m_string0C.c_str()),
                        "#NEEDED#", m_votesNeeded),
                    "#PLAYERNAME#", m_string0C.c_str()),
                0);
        }
        else if (m_dword04 == Vote::VTMutiny)
        {
            hudManager->addServerChat(
                hudManager->replaceWideTokenFromString(
                    hudManager->replaceWideTokenFromInt(
                        hudManager->replaceWideTokenFromString(
                            hudManager->replaceWideTokenFromInt(
                                hudManager->getLocalizedString("HUD_HUD_KICKVOTE_COMMANDER_STAYS"),
                                "#YESVOTES#", yesVotes),
                            "#PLAYERNAME#", m_string0C.c_str()),
                        "#NEEDED#", m_votesNeeded),
                    "#PLAYERNAME#", m_string0C.c_str()),
                0);
        }
        else if (m_dword04 == Vote::VTMap)
        {
            const MapList::Entry* const entry = mapList->getEntry(m_dword08);
            std::string mapName;
            if (entry)
                mapName = entry->name;
            const std::string levelKey = formatString("HUD_LEVELNAME_%s", mapName.c_str());
             
            hudManager->addServerChat(
                hudManager->replaceWideTokenFromInt(
                    hudManager->replaceWideToken(
                        hudManager->replaceWideTokenFromInt(
                            hudManager->getLocalizedString("HUD_HUD_KICKVOTE_MAP_STAYS"),
                            "#YESVOTES#", yesVotes),
                        "#MAPNAME#", hudManager->getLocalizedString(levelKey.c_str())),
                    "#NEEDED#", m_votesNeeded),
                0);
        }
        break;
    }

     
     
     
     
    case 11:
    {
        const int status = static_cast<int>(
            world::playerManager->getLocalHumanPlayer()->getVotingStatus());    
        if (status == 2 || status == 1)
            hudManager->addServerChat(hudManager->getLocalizedString("HUD_HUD_KICKVOTE_VOTE_YES"), 0);
        else if (status == 3)
            hudManager->addServerChat(hudManager->getLocalizedString("HUD_HUD_KICKVOTE_VOTE_NO"), 0);
        break;
    }

     
    case 12:
        if (hudManager->getQuestionManager())
            hudManager->getQuestionManager()->removeQuestions(6, -1, true, 10.0f);
        hudManager->refreshChatCategory(8);
        getNumYesVotesCasted();                                            
        hudManager->addServerChat(                                         
            hudManager->replaceWideTokenFromString(
                hudManager->getLocalizedString("HUD_HUD_KICKVOTE_PLAYER_NOT_IN_GAME"),
                "#PLAYERNAME#", m_string0C.c_str()),
            0);
        break;
    case 13:
        if (hudManager->getQuestionManager())
            hudManager->getQuestionManager()->removeQuestions(6, -1, true, 10.0f);
        hudManager->refreshChatCategory(8);
        hudManager->addServerChat(                                         
            hudManager->replaceWideTokenFromString(
                hudManager->getLocalizedString("HUD_HUD_KICKVOTE_COMMANDER_NOT_IN_GAME"),
                "#PLAYERNAME#", m_string0C.c_str()),
            0);
        break;

    default:                                                               
        break;
    }
#else
    (void)message;
    (void)evenIfNotParticipating;
#endif
}

 
 
bool ClientVoteManager::sendMutinyIssue()
/* RECON: different 33:49704 */ {
    bool result = false;
    if (!participatesInVoting() || !world::playerManager || m_dword04) return result;
    if (getDisallowedForTimePeriod()) {
        displayMessage(static_cast<ClientVoteMessage>(0), false);
        result = false;
        return result;
    }
    const int team = world::playerManager->getLocalHumanPlayer()->getTeam();
    const int commander = static_cast<ISquadManager*>(squadManager)->getCommander(team);
    VoteEvent* event = new VoteEvent;
    event->m_voteType = 3;
    event->m_voteStatus = 0;
    event->m_voteCaster = 254;
    event->setVoteItem(commander);
    event->setVoteCaster(world::playerManager->getLocalHumanPlayer()->getId());
    if (!gameLogic->isServer()) {
        const int playerId = world::playerManager->getLocalHumanPlayer()->getId();
        game->sendGameEvent(playerId, event);
    } else {
        eventManager->postEventNextUpdate(ECGameLogic, 15, event);
    }
    result = true;
    return result;
}

 
 
 
bool ClientVoteManager::sendKickIssue(int playerId)
/* RECON: different 33:66253 */ {
    bool result = false;
    if (!participatesInVoting() || !world::playerManager || m_dword04) return result;
    if (playerId == world::playerManager->getLocalHumanPlayer()->getId()) {
        displayMessage(static_cast<ClientVoteMessage>(2), false);
        result = false;
        return result;
    }
    if (playerId == 255 || playerId == -1) {
        displayMessage(static_cast<ClientVoteMessage>(4), false);
        result = false;
        return result;
    }
    if (world::playerManager) {
        world::IPlayer* const target = world::playerManager->getPlayerFromId(playerId);
        if (target) {
            result = false;
            if (target->getIsAIPlayer()) return result;
        }
    }
    if (getDisallowedForTimePeriod()) {
        displayMessage(static_cast<ClientVoteMessage>(0), false);
        result = false;
        return result;
    }
    VoteEvent* event = new VoteEvent;
    event->m_voteType = 2;
    event->m_voteStatus = 0;
    event->m_voteCaster = 254;
    event->setVoteItem(playerId);
    event->setVoteCaster(world::playerManager->getLocalHumanPlayer()->getId());
    if (!gameLogic->isServer()) {
        const int localId = world::playerManager->getLocalHumanPlayer()->getId();
        game->sendGameEvent(localId, event);
    } else {
        eventManager->postEventNextUpdate(ECGameLogic, 15, event);
    }
    m_messageDisplayed = false;
    result = true;
    return result;
}

 
 
 
bool ClientVoteManager::sendMapIssue(int mapIndex)
/* RECON: different 33:19625 */ {
    if (!participatesInVoting()) return false;
    if (!world::playerManager) return false;
    if (m_dword04) return false;
    if (getDisallowedForTimePeriod()) {
        displayMessage(static_cast<ClientVoteMessage>(0), false);
        return false;
    }
    VoteEvent* event = new VoteEvent;
    event->m_voteType = 1;
    event->m_voteStatus = 0;
    event->m_voteCaster = 254;
    event->setVoteItem(mapIndex);
    event->setVoteCaster(world::playerManager->getLocalHumanPlayer()->getId());
    if (!gameLogic->isServer()) {
        const int playerId = world::playerManager->getLocalHumanPlayer()->getId();
        game->sendGameEvent(playerId, event);
    } else {
        eventManager->postEventNextUpdate(ECGameLogic, 15, event);
    }
    return true;
}

 
 
bool ClientVoteManager::sendVote(Vote::VoteOption option)
/* RECON: different 33:32902 */ {
    if (!participatesInVoting() || !world::playerManager) return false;
    if ((m_dword04 == 2 || m_dword04 == 3)
        && m_dword08 == world::playerManager->getLocalHumanPlayer()->getId()) return false;
    VoteEvent* event = new VoteEvent;
    event->m_voteType = m_dword04;
    event->m_voteStatus = 4;
    event->m_voteCaster = 254;
    event->m_voteOption = option;
    event->setVoteItem(m_dword08);
    if (gameLogic->isServer()) {
        eventManager->postEventNextUpdate(ECGameLogic, 15, event);
    } else {
        world::IPlayer* player = world::playerManager->getLocalHumanPlayer();
        const int playerId = player->getId();
        game->sendGameEvent(playerId, event);
    }
    m_messageDisplayed = true;
    return true;
}


#if !DEDICATED
 
 
void ClientVoteManager::resetActiveVote()
/* RECON: unverified */ {
    m_reminderTimer = 0.0f;                       
    m_promptTimer   = 0.0f;                       
    m_dword04       = 0;                          

    if (!world::playerManager)
        return;

    const __typeof__(world::playerManager->getPlayers()) &players = world::playerManager->getPlayers();
    for (__typeof__(players.begin()) it = players.begin(); it != players.end(); ++it)
    {
        (*it)->setVotingStatus(static_cast<world::PlayerVotingStatus>(0));    
        (*it)->setTargetOfVote(false);                                        
    }
}

 
 
 
void ClientVoteManager::setVotingParticipationStatus(bool participate)
/* RECON: unverified */ {
    VoteEvent* const event = new VoteEvent;       
    event->m_voteType   = 0;                      
    event->m_voteStatus = 8;                      
    event->m_voteCaster = 254;                    
    event->m_voteOption = (participate == 0);     

    event->setVoteItem(world::playerManager->getLocalHumanPlayer()->getId());

    if (gameLogic->isServer())                                                  
        eventManager->postEventNextUpdate(ECGameLogic, 15, event);              
    else
        game->sendGameEvent(world::playerManager->getLocalHumanPlayer()->getId(),
                            event);                                             

    world::playerManager->getLocalHumanPlayer()->setParticipateInVoting(participate);   
}

 
 
 
 
void ClientVoteManager::update(float dt)
/* RECON: unverified */ {
    if (!world::playerManager)                                      
        return;

     
     
     
    const bool votingEnabled = serverInfo->m_block.votingEnabled != 0;
    if (votingEnabled != m_messagesEnabled)
    {
        hudManager->refreshChatCategory(8);                    
        if (hudManager->getQuestionManager())                  
            hudManager->getQuestionManager()
                ->removeQuestions(6, -1, true, 0.0f);
    }
    m_messagesEnabled = votingEnabled;
    if (!votingEnabled)
        return;

     
    GeneralSettings* const generalSettings = static_cast<GeneralSettings*>(
        classManager->getSingleton(std::string("GeneralSettings")));    
    if (generalSettings)
    {
        if (world::playerManager->getLocalHumanPlayer())             
        {
            const bool participates =
                world::playerManager->getLocalHumanPlayer()->getParticipateInVoting();   
            if (generalSettings->getOutOfVoting() == participates)   
                setVotingParticipationStatus(generalSettings->getOutOfVoting() == 0);    
        }
    }

     
    if (world::playerManager->getLocalHumanPlayer())
    {
        if (m_localTeam != world::playerManager->getLocalHumanPlayer()->getTeam())       
        {
            const int team = world::playerManager->getLocalHumanPlayer()->getTeam();
            const bool duringCommanderVote = (m_dword04 == 3);       
            m_localTeam = team;
            if (duringCommanderVote)
                resetActiveVote();
        }
    }

     
     
    float disallowed = m_disallowedTime - dt;
    m_disallowedTime = disallowed;                                   
    if (!(0.0f < disallowed))
        disallowed = 0.0f;
    m_disallowedTime = disallowed;

     
    if (m_dword04)
    {
        m_voteTimeRemaining -= dt;                                   
        m_reminderTimer     += dt;                                   

        if (!m_messageDisplayed)                                     
            m_promptTimer += dt;                                     
        else
            m_promptTimer = 0.0f;

        if (m_promptTimer >= 5.0f)                                   
        {
            m_promptTimer = 0.0f;
            displayMessage(static_cast<ClientVoteMessage>(7), false);
        }
        if (m_reminderTimer >= 30.0f)                                
        {
            m_reminderTimer = 0.0f;
            displayMessage(static_cast<ClientVoteMessage>(8), false);
        }
    }
}
 
 
bool ClientVoteManager::votingEnabled()
/* RECON: unverified */ {
    if (!world::playerManager) return false;
     
    if (!world::playerManager->getLocalHumanPlayer()->getParticipateInVoting()) return false;
    return m_messagesEnabled;
}

 
 
bool ClientVoteManager::voteIssueAllowed()
/* RECON: unverified */ {
    if (!world::playerManager) return false;
    if (!world::playerManager->getLocalHumanPlayer()->getParticipateInVoting()) return false;   
    if (!m_messagesEnabled) return false;                                         
    return m_dword04 == 0;                                                        
}

 
bool ClientVoteManager::getTeamVoteOnly()
/* RECON: unverified */ {
    if (!serverInfo) return true;
    return serverInfo->m_block.teamVoteOnly != 0;
}
#endif  

}  
}  
