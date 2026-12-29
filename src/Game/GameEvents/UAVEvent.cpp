/* RECON: partial 33:519 */ #line 1 "Game/GameEvents/UAVEvent.cpp"
#include <iostream>
#include <string>
#line 1
#include "UAVEvent.h"

#include "../../Core/EventManager.h"              
#include "../../Core/IBase.h"
#include "../../IO/BitStream.h"                   
#include "../../Math/Vec3.h"
#include "../GameLogic/SquadManager/ISquadManager.h"  
#include "../Objects/Game/CommanderToolsManager.h"    

namespace dice {
namespace hfe {

namespace world {
const Vec3 zeroVec(0.0f, 0.0f, 0.0f);
}

const std::string defaultSquadNames[] = {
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
 
const int GEUAV = 45;

 
 
const unsigned int NOTIFY_UAV_TEAM   = 0x11u;     
const unsigned int NOTIFY_UAV_PLAYER = 0x12u;     

inline ISquadManager* squadManagerIface()
/* RECON: unverified */ {
    return static_cast<ISquadManager*>(squadManager);
}

inline void postTeamNotification(Vec3 position, unsigned char team)
/* RECON: unverified */ {
    world::CommanderToolNotification notification(position, team);
    eventManager->postEvent(ECGameLogic, NOTIFY_UAV_TEAM, &notification, 0.0f);
}

}  

 
UAVEvent::UAVEvent(float positionX, float positionZ, int team, bool isScan)
    : GameEvent()
    , m_positionX(positionX)
    , m_positionZ(positionZ)
    , m_team(static_cast<unsigned char>(team))
    , m_isScan(isScan)
/* RECON: unverified */ {
}

#if !DEDICATED
 
 
UAVEvent::UAVEvent(int team, Vec2 position, bool isScan) : GameEvent()
/* RECON: unverified */ {
    m_positionX = position.x;
    m_positionZ = position.y;
    m_isScan = isScan;
    m_team = static_cast<unsigned char>(team);
}
#endif

int UAVEvent::getType() const
/* RECON: different 33:29715 */ {
    return GEUAV;
}

 
void UAVEvent::executeClient()
/* RECON: different 33:62679 */ {
}

 
 
 
bool UAVEvent::executeServer(int connectionId)
/* RECON: different 33:36601 */ {
    Vec3 position(m_positionX, 0.0f, m_positionZ);

    if (!squadManager)
        return true;

    if (squadManagerIface()->getCommander(m_team)                             
            != static_cast<unsigned char>(connectionId))                      
        return true;

    if (m_isScan)
    {
        world::CommanderToolNotification notification(position, connectionId);
        eventManager->postEvent(ECGameLogic, NOTIFY_UAV_PLAYER, &notification, 0.0f);
    }
    else
    {
        postTeamNotification(position, m_team);
    }

    return true;
}

 
bool UAVEvent::deSerialize(io::BitStream* stream)
{
    stream->readValue(m_positionX, 32);
    stream->readValue(m_positionZ, 32);

    stream->readValue(m_team, 8);

    int isScan = 0;
    stream->readBits(&isScan, 1);
    m_isScan = (isScan == 1);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
}

bool UAVEvent::serialize(io::BitStream* stream)
/* RECON: different 33:54129 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    stream->writeBits(&m_positionX, 32);
    stream->writeBits(&m_positionZ, 32);

    int team = m_team;
    stream->writeBits(&team, 8);

    int isScan = m_isScan ? 1 : 0;
    stream->writeBits(&isScan, 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
