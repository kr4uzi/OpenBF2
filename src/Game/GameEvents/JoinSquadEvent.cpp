/* RECON: partial 33:351 */ #line 1 "Game/GameEvents/JoinSquadEvent.cpp"
#include <iostream>
#line 1
#include "JoinSquadEvent.h"

#include "../IGame.h"                             
#include "../GameLogic/SquadManager/ISquadManager.h"  
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   
#include "../Objects/IPlayer.h"                   
#include "../../Scene/Object/PlayerManager.h"     

namespace dice {
namespace hfe {

extern IBase* squadManager;                       

namespace {
 
const int GEJoinSquad = 16;

 
 
 
}  

 
JoinSquadEvent::JoinSquadEvent(int team, int playerId, int squadId)
    : m_team(static_cast<unsigned char>(team))
    , m_playerId(static_cast<unsigned char>(playerId))
    , m_squadId(static_cast<unsigned char>(squadId))
/* RECON: unverified */ {
}

int JoinSquadEvent::getType() const
/* RECON: different 33:12188 */ {
    return GEJoinSquad;
}

 
void JoinSquadEvent::executeClient()
/* RECON: different 33:53254 */ {
}

 
 
bool JoinSquadEvent::executeServer(int connectionId)
/* RECON: different 33:63780 */ {
    if (!game->queryInterface(IID_IGameServer))
        return false;

     
     
     
    world::IPlayer* const sender = world::playerManager->getPlayerFromId(connectionId);
    if (sender && sender->getTeam() != m_team)
        return true;

    if (squadManager)
        static_cast<ISquadManager*>(squadManager)->addToSquad(
            m_team, m_squadId, connectionId);                                   

    return true;
}

 
 
 
 
bool JoinSquadEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:31004 */ {
    int team = 0;
    stream->readBits(&team, 8);
    m_team = static_cast<unsigned char>(team);

    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = static_cast<unsigned char>(playerId);

    int squadId = 0;
    stream->readBits(&squadId, 8);
    m_squadId = static_cast<unsigned char>(squadId);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
bool JoinSquadEvent::serialize(io::BitStream* stream)
/* RECON: different 33:14850 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int team = m_team;
    stream->writeBits(&team, 8);

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int squadId = m_squadId;
    stream->writeBits(&squadId, 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
