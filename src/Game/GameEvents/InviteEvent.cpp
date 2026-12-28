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

    if (squadManager)
    {
        const int leader = static_cast<ISquadManager*>(squadManager)->getSquadLeader(
        m_team, m_squadId);                                                            

        if (leader != connectionId)
        {
         
            if (m_invited)
                return false;
        }

        bool invited = m_invited;
        static_cast<ISquadManager*>(squadManager)->inviteToSquad(
        m_team, m_squadId, m_playerId, invited, false);                                
    }

    return true;
}

bool InviteEvent::deSerialize(io::BitStream* stream)
{
    m_team = stream->readUnsigned(8);
    m_playerId = stream->readUnsigned(8);
    m_squadId = stream->readUnsigned(8);
    m_invited = stream->readBool();

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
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
