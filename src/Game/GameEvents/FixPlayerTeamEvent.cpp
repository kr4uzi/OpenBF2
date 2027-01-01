/* RECON: partial 33:282 */ #line 1 "Game/GameEvents/FixPlayerTeamEvent.cpp"
#include <iostream>
#line 1
#include "FixPlayerTeamEvent.h"

#include "../Objects/IPlayer.h"                   
#include "../../IO/BitStream.h"                   
#include "../../Scene/Object/PlayerManager.h"     

namespace dice {
namespace hfe {

namespace {
 
}
int GEFixPlayerTeam = 69;
namespace {
}  

 
 
FixPlayerTeamEvent::FixPlayerTeamEvent(world::IPlayer* localPlayer, world::IPlayer* player)
    : GameEvent()
{
    m_localPlayerTeamId = static_cast<unsigned char>(localPlayer->getTeam());
    m_playerTeamId = static_cast<unsigned char>(player->getTeam());
    m_localPlayerId = static_cast<unsigned char>(localPlayer->getId());
    m_playerId = static_cast<unsigned char>(player->getId());
}

int  FixPlayerTeamEvent::getType() const { return GEFixPlayerTeam; }
void FixPlayerTeamEvent::logInfo(bool, int) {}

 
 
void FixPlayerTeamEvent::executeClient()
/* RECON: different 33:67158 */ {
    char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);         
    world::IPlayer* local  = world::playerManager->getPlayerFromId(m_localPlayerId);    

    if (!player || !local)
        return;

    if (world::playerManager->getLocalHumanPlayer() != local)                           
        return;

    if (m_localPlayerTeamId == m_playerTeamId)
        return;                                                                         

    player->setTeam(m_playerTeamId, true);                                              
}

 
 
 
bool FixPlayerTeamEvent::executeServer(int  )
/* RECON: different 33:10833 */ {
    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);         
    world::IPlayer* local  = world::playerManager->getPlayerFromId(m_localPlayerId);    

    if (!player || !local)
        return false;

    m_playerTeamId = static_cast<unsigned char>(player->getTeam());                     
    return true;
}

 
bool FixPlayerTeamEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:65615 */ {
    char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
    m_localPlayerTeamId = stream->readUnsigned(8);
    m_playerTeamId = stream->readUnsigned(8);
    m_localPlayerId = stream->readUnsigned(8);
    m_playerId = stream->readUnsigned(8);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
}

bool FixPlayerTeamEvent::serialize(io::BitStream* stream)
/* RECON: different 33:21491 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerTeamId = m_playerTeamId;
    stream->writeBits(&playerTeamId, 8);

    int localPlayerTeamId = m_localPlayerTeamId;
    stream->writeBits(&localPlayerTeamId, 8);

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int localPlayerId = m_localPlayerId;
    stream->writeBits(&localPlayerId, 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
