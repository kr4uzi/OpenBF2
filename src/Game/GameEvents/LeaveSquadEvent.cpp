/* RECON: partial 33:371 */ #line 1 "Game/GameEvents/LeaveSquadEvent.cpp"
#include <iostream>
#line 1
#include "LeaveSquadEvent.h"

#include "../IGame.h"                             
#include "../GameLogic/Player.h"                  
#include "../GameLogic/SquadManager/ISquadManager.h"  
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   
#include "../../Scene/Object/PlayerManager.h"     

namespace dice {
namespace hfe {

extern IBase* squadManager;                       

namespace {
 
const int GELeaveSquad = 17;

}  

 
LeaveSquadEvent::LeaveSquadEvent(int team, int playerId, int squadId, bool clearInvite)
    : JoinSquadEvent(team, playerId, squadId)
    , m_clearInvite(clearInvite)
/* RECON: unverified */ {
}

int LeaveSquadEvent::getType() const
/* RECON: different 33:20644 */ {
    return GELeaveSquad;
}

 
 
void LeaveSquadEvent::executeClient()
/* RECON: different 33:40584 */ {
}

 
 
 
bool LeaveSquadEvent::executeServer(int connectionId)
/* RECON: different 33:35853 */ {
    if (!game->queryInterface(IID_IGameServer))
        return false;

    world::IPlayer* sender = world::playerManager->getPlayerFromId(connectionId);    

    const bool allowed = (m_playerId == connectionId)                                
                      || (sender == 0)                                               
                      || static_cast<Player*>(sender)->getIsSquadLeader();           

    if (!allowed)
        return false;

    if (squadManager)
        static_cast<ISquadManager*>(squadManager)->removeFromSquad(
            m_team, m_squadId, m_playerId, m_clearInvite);                          

    return true;
}

 
 
 
bool LeaveSquadEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:36498 */ {
    int team = 0;
    stream->readBits(&team, 8);
    m_team = static_cast<unsigned char>(team);

    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = static_cast<unsigned char>(playerId);

    int squadId = 0;
    stream->readBits(&squadId, 8);
    m_squadId = static_cast<unsigned char>(squadId);

    int clearInvite = 0;
    stream->readBits(&clearInvite, 1);
    m_clearInvite = (clearInvite == 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

bool LeaveSquadEvent::serialize(io::BitStream* stream)
/* RECON: different 33:12977 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int team = m_team;
    stream->writeBits(&team, 8);

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int squadId = m_squadId;
    stream->writeBits(&squadId, 8);

    int clearInvite = m_clearInvite ? 1 : 0;
    stream->writeBits(&clearInvite, 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
