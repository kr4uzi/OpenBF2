/* RECON: partial 33:499 */ #include <string>
#include "../../IO/Input/Input.h"
#include <iostream>
#include "SupplyDropEvent.h"

#include "../../Core/IBase.h"
#include "../../IO/BitStream.h"
#include "../GameLogic/SquadManager/ISquadManager.h"
#include "../Objects/Game/SupplyDropManager.h"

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

const int GESupplyDrop = 37;

namespace {
inline ISquadManager* squadManagerIface()
{
    return static_cast<ISquadManager*>(squadManager);
}
}

bool SupplyDropEvent::deSerialize(io::BitStream* stream)
/* recon:slot_33_47738 */ {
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
} /* end:slot_33_47738 */
/* RECON_SIMILAR 33:50017 -> 33:49591 dice::hfe::ContentCheckEvent::serialize(dice::hfe::io::BitStream*) [41/73] */
bool SupplyDropEvent::serialize(io::BitStream* stream)
/* RECON: different 33:50017 */ /* recon:slot_33_50017 */ {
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
} /* end:slot_33_50017 */

bool SupplyDropEvent::executeServer(int connectionId)
/* RECON: different 33:29056 */ /* recon:slot_33_29056 */ {
    if (!squadManager)
        return true;

    const int team = static_cast<unsigned char>(m_team);

    if (squadManagerIface()->getCommander(team)
            != static_cast<unsigned char>(connectionId))
        return true;

    world::supplyDropManager->requestSupplyDrop(static_cast<unsigned char>(team), m_position);

    return true;
} /* end:slot_33_29056 */
}
}
