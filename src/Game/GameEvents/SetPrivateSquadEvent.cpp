/* RECON: partial 33:456 */ #line 1 "Game/GameEvents/SetPrivateSquadEvent.cpp"
#include <string>
#include "../../IO/Input/Input.h"
#include <iostream>
#include "SetPrivateSquadEvent.h"

#include "../../Core/IBase.h"
#include "../../IO/BitStream.h"
#include "../GameLogic/SquadManager/ISquadManager.h"

namespace dice {
namespace hfe {
static const std::string defaultSquadNames[] = {
    "Unassigned", "Alpha", "Bravo", "Charlie", "Delta", "Echo",
    "Foxtrot", "Gamma", "Hotel", "India", "Juliet", "Kilo",
    "Lima", "Mike", "November", "Oscar", "Papa", "Quebec",
    "Romeo", "Sierra", "Tango", "Uniform", "Victor", "Whiskey",
    "Xray", "Yankee", "Zulu"
};

namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
extern IBase* squadManager;

const int GESetPrivateSquad = 23;

SetPrivateSquadEvent::SetPrivateSquadEvent(int team, int squadId, bool isPrivate)
    : GameEvent()
    , m_team(static_cast<unsigned char>(team))
    , m_squadId(static_cast<unsigned char>(squadId))
    , m_isPrivate(isPrivate)
/* RECON: different 33:26700 33:30589 */ {
}

void SetPrivateSquadEvent::logInfo(bool, int) {} 
/* RECON_SIMILAR 33:30939 -> 33:51904 dice::hfe::EnterVehicleEvent::deSerialize(dice::hfe::io::BitStream*) src/Game/GameEvents/EnterVehicleEvent.cpp [33/49] */
bool SetPrivateSquadEvent::deSerialize(io::BitStream* stream)
{
    unsigned int squadIdBits = 0;
    stream->readBits(&squadIdBits, 8);
    unsigned int squadId = squadIdBits;
    m_squadId = static_cast<unsigned char>(squadId);

    unsigned int teamBits = 0;
    stream->readBits(&teamBits, 8);
    unsigned int team = teamBits;
    m_team = static_cast<unsigned char>(team);

    unsigned int isPrivateBits = 0;
    stream->readBits(&isPrivateBits, 1);
    unsigned int isPrivate = isPrivateBits;
    m_isPrivate = (isPrivate == 1);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
} 
/* RECON_SIMILAR 33:13089 -> 33:37533 dice::hfe::EnterVehicleEvent::serialize(dice::hfe::io::BitStream*) src/Game/GameEvents/EnterVehicleEvent.cpp [62/71] */
bool SetPrivateSquadEvent::serialize(io::BitStream* stream)
/* RECON: different 33:13089 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int squadId = m_squadId;
    stream->writeBits(&squadId, 8);

    int team = m_team;
    stream->writeBits(&team, 8);

    int isPrivate = m_isPrivate ? 1 : 0;
    stream->writeBits(&isPrivate, 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} 
/* RECON_SIMILAR 33:67120 -> 33:39476 dice::hfe::SetSquadLeaderEvent::executeClient() [21/21] */
void SetPrivateSquadEvent::executeClient()
/* RECON: different 33:67120 */ {
    if (squadManager)
        static_cast<ISquadManager*>(squadManager)->setIsPrivate(
            m_team, m_squadId, m_isPrivate, true);
} 

bool SetPrivateSquadEvent::executeServer(int connectionId)
/* RECON: unverified 33:35948 */ {
    if (!squadManager)
        return true;

    const int leader = static_cast<ISquadManager*>(squadManager)->getSquadLeader(
        m_team, m_squadId);

    if (leader == static_cast<unsigned char>(connectionId))
        static_cast<ISquadManager*>(squadManager)->setIsPrivate(
            m_team, m_squadId, m_isPrivate, false);

    return true;
} 
}
}
