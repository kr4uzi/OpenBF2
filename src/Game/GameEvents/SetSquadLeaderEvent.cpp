/* RECON: partial 33:464 */ #line 1 "Game/GameEvents/SetSquadLeaderEvent.cpp"
#include <iostream>
#include <string>
#line 1
#include "SetSquadLeaderEvent.h"

#include "../../Core/IBase.h"
#include "../GameLogic/SquadManager/ISquadManager.h"  

namespace dice {
namespace hfe {

extern IBase* squadManager;                       

int GESetSquadLeader = 28;

std::string defaultSquadNames[] = {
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

namespace {
 

 
 
}  

int SetSquadLeaderEvent::getType() const
{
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
