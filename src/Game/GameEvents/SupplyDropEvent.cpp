/* RECON: partial 33:499 */ #line 1 "Game/GameEvents/SupplyDropEvent.cpp"
#include <iostream>
#include <string>
#line 1
#include "SupplyDropEvent.h"

#include "../../Core/IBase.h"
#include "../../IO/BitStream.h"                   
#include "../GameLogic/SquadManager/ISquadManager.h"  
#include "../Objects/Game/SupplyDropManager.h"

namespace dice {
namespace hfe {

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

extern IBase* squadManager;                       

namespace {
 
const int GESupplyDrop = 37;

inline ISquadManager* squadManagerIface()
/* RECON: unverified */ {
    return static_cast<ISquadManager*>(squadManager);
}

}  

 
SupplyDropEvent::SupplyDropEvent(float positionX, float positionZ, int team)
    : GameEvent()
/* RECON: unverified */ {
    m_position.x = positionX;
    m_position.y = positionZ;
     
     
     
    *reinterpret_cast<unsigned char*>(&m_team) = static_cast<unsigned char>(team);
}

int SupplyDropEvent::getType() const
/* RECON: different 33:11785 */ {
    return GESupplyDrop;
}

 
 
bool SupplyDropEvent::executeServer(int connectionId)
/* RECON: different 33:29056 */ {
    if (!squadManager)
        return true;

    const int team = static_cast<unsigned char>(m_team);               

    if (squadManagerIface()->getCommander(team)                        
            != static_cast<unsigned char>(connectionId))               
        return true;

    world::supplyDropManager->requestSupplyDrop(static_cast<unsigned char>(team), m_position);

    return true;
}

 
bool SupplyDropEvent::deSerialize(io::BitStream* stream)
{
    int team = 0;
    stream->readBits(&team, 32);
    int value = team;
    *(char*)&m_team = (char)value;

    stream->readBits(&m_position.x, 32);
    stream->readBits(&m_position.y, 32);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
} 

bool SupplyDropEvent::serialize(io::BitStream* stream)
/* RECON: different 33:50017 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int team = m_team;
    stream->writeBits(&team, 32);

    stream->writeBits(&m_position.x, 32);
    stream->writeBits(&m_position.y, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
