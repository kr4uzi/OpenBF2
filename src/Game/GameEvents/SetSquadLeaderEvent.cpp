/* RECON: partial 33:464 */ #line 1 "Game/GameEvents/SetSquadLeaderEvent.cpp"
#include <iostream>
#line 1
#include "SetSquadLeaderEvent.h"

#include "../../Core/IBase.h"
#include "../GameLogic/SquadManager/ISquadManager.h"  

namespace dice {
namespace hfe {

extern IBase* squadManager;                       

namespace {
 
const int GESetSquadLeader = 28;

 
 
}  

int SetSquadLeaderEvent::getType() const
/* RECON: different 33:29523 */ {
    return GESetSquadLeader;
}

 
 
void SetSquadLeaderEvent::executeClient()
/* RECON: different 33:39476 */ {
    if (squadManager)
        static_cast<ISquadManager*>(squadManager)->setSquadLeader(
            m_team, m_squadId, m_playerId, true);                                       
}

 
 
 
bool SetSquadLeaderEvent::executeServer(int connectionId)
{
    if (!squadManager)
        return true;

    const int leader = static_cast<ISquadManager*>(squadManager)->getSquadLeader(
        m_team, m_squadId);                                                         

    const bool allowed = (leader == -1)
                      || (leader == connectionId)
                      || (leader == static_cast<unsigned char>(connectionId));    

    if (allowed)
        static_cast<ISquadManager*>(squadManager)->setSquadLeader(
            m_team, m_squadId, connectionId, false);                            

    return true;
}

}  
}  
