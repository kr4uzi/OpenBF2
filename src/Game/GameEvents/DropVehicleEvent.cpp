/* RECON: partial 33:255 */ #line 1 "Game/GameEvents/DropVehicleEvent.cpp"
#include <iostream>
#include <string>
#line 1
#include "DropVehicleEvent.h"

#include "../../Core/EventManager.h"              
#include "../../Core/IBase.h"
#include "../../IO/BitStream.h"                   
#include "../../Math/Vec3.h"
#include "../GameLogic/SquadManager/ISquadManager.h"  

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
 
const int GEDropVehicle = 51;

 
const unsigned int NOTIFY_DROP_VEHICLE = 0x15u;

inline ISquadManager* squadManagerIface()
/* RECON: unverified */ {
    return static_cast<ISquadManager*>(squadManager);
}

 
 
 
struct DropVehicleNotification
{
    DropVehicleNotification(Vec3 pos, unsigned char teamId)
        : position(pos), team(teamId) /* RECON: unverified */ {}

    Vec3 position;
    int  team;
};
}  

 
DropVehicleEvent::DropVehicleEvent(float positionX, float positionZ, int team, bool field15)
    : GameEvent()
    , m_positionX(positionX)
    , m_positionZ(positionZ)
    , m_team(static_cast<unsigned char>(team))
    , m_field15(field15)
/* RECON: unverified */ {
}

 
 
 
 
DropVehicleEvent::DropVehicleEvent(int team, Vec2 position) : GameEvent()
/* RECON: unverified */ {
    m_positionX = position.x;
    m_positionZ = position.y;
    m_team = static_cast<unsigned char>(team);
}

int DropVehicleEvent::getType() const
/* RECON: different 33:48924 */ {
    return GEDropVehicle;
}

 
 
void DropVehicleEvent::executeClient()
/* RECON: different 33:42565 */ {
}

 
 
 
bool DropVehicleEvent::executeServer(int connectionId)
/* RECON: different 33:30649 */ {
    if (squadManagerIface()->getCommander(m_team)                             
            != static_cast<unsigned char>(connectionId))                      
        return false;

    Vec3 position;
    position.x = m_positionX;
    position.y = 0.0f;
    position.z = m_positionZ;
    DropVehicleNotification notification(position, m_team);

    eventManager->postEvent(ECGameLogic, NOTIFY_DROP_VEHICLE, &notification, 0.0f);    
    return true;
}

 
bool DropVehicleEvent::deSerialize(io::BitStream* stream)
{
    stream->readValue(m_positionX, 32);
    stream->readValue(m_positionZ, 32);

    stream->readValue(m_team, 8);

    int field15 = 0;
    stream->readBits(&field15, 1);
    m_field15 = (field15 == 1);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
}

bool DropVehicleEvent::serialize(io::BitStream* stream)
/* RECON: different 33:16292 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    stream->writeBits(&m_positionX, 32);
    stream->writeBits(&m_positionZ, 32);

    int team = m_team;
    stream->writeBits(&team, 8);

    int field15 = m_field15 ? 1 : 0;
    stream->writeBits(&field15, 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
