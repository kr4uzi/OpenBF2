/* RECON: partial 33:335 */ #line 1 "Game/GameEvents/InviteEvent.cpp"
#include <iostream>
#line 1
#include "InviteEvent.h"

#include "../IGame.h"                             
#include "../GameLogic/SquadManager/ISquadManager.h"  
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   

namespace dice {
namespace hfe {

extern IBase* squadManager;                       

namespace {
 
const int GEInvite = 25;

}  

 
InviteEvent::InviteEvent(int team, int playerId, int squadId, bool invited)
    : GameEvent()
    , m_team(static_cast<unsigned char>(team))
    , m_playerId(static_cast<unsigned char>(playerId))
    , m_squadId(static_cast<unsigned char>(squadId))
    , m_invited(invited)
/* RECON: unverified */ {
}

int InviteEvent::getType() const
/* RECON: different 33:47569 */ {
    return GEInvite;
}

 
 
void InviteEvent::executeClient()
/* RECON: different 33:42137 */ {
}

 
 
bool InviteEvent::executeServer(int connectionId)
/* RECON: different 33:55340 */ {
    if (!game->queryInterface(IID_IGameServer))
        return false;

    if (!squadManager)
        return true;

    const int leader = static_cast<ISquadManager*>(squadManager)->getSquadLeader(
        m_team, m_squadId);                                                            

    bool invited = m_invited;
    if (leader != connectionId)
    {
         
        if (invited)
            return false;
        invited = false;
    }

    static_cast<ISquadManager*>(squadManager)->inviteToSquad(
        m_team, m_squadId, m_playerId, invited, false);                                
    return true;
}

bool InviteEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:20701 */ {
    int team = 0;
    stream->readBits(&team, 8);
    m_team = static_cast<unsigned char>(team);

    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = static_cast<unsigned char>(playerId);

    int squadId = 0;
    stream->readBits(&squadId, 8);
    m_squadId = static_cast<unsigned char>(squadId);

    int invited = 0;
    stream->readBits(&invited, 1);
    m_invited = (invited == 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

bool InviteEvent::serialize(io::BitStream* stream)
/* RECON: different 33:12700 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int team = m_team;
    stream->writeBits(&team, 8);

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int squadId = m_squadId;
    stream->writeBits(&squadId, 8);

    int invited = m_invited ? 1 : 0;
    stream->writeBits(&invited, 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
