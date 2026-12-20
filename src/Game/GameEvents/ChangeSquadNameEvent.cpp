/* RECON: partial 33:177 */ #include <string>
#include "../../IO/Input/Input.h"
#include <iostream>
#include "ChangeSquadNameEvent.h"

#include <cstring>

#include "../../Core/IBase.h"
#include "../../IO/BitStream.h"
#include "../GameLogic/SquadManager/ISquadManager.h"
#include "../Objects/IPlayer.h"
#include "../../Scene/Object/PlayerManager.h"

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

const int GEChangeSquadName = 22;

ChangeSquadNameEvent::ChangeSquadNameEvent(int team, int squadId, int playerId,
                                           const std::string& name)
    : GameEvent()
{
    unsigned int length = static_cast<unsigned int>(name.size());
    if (length > static_cast<unsigned int>(MAX_NAME_LENGTH))
        length = MAX_NAME_LENGTH;

    m_nameLength = static_cast<unsigned char>(length);
    strncpy(m_name, name.c_str(), length);
    m_name[length] = '\0';

    m_team     = static_cast<unsigned char>(team);
    m_squadId  = static_cast<unsigned char>(squadId);
    m_playerId = static_cast<unsigned char>(playerId);
}

void ChangeSquadNameEvent::logInfo(bool, int) /* recon:slot_33_36974 */ {} /* end:slot_33_36974 */

bool ChangeSquadNameEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:45725 */ /* recon:slot_33_45725 */ {
    int squadId = 0;
    stream->readBits(&squadId, 8);
    m_squadId = static_cast<unsigned char>(squadId);

    int team = 0;
    stream->readBits(&team, 8);
    m_team = static_cast<unsigned char>(team);

    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = static_cast<unsigned char>(playerId);

    int length = 0;
    stream->readBits(&length, 8);

    unsigned int onTheWire = static_cast<unsigned int>(length) & 0xFFu;
    unsigned int stored    = onTheWire;
    if (stored > static_cast<unsigned int>(MAX_NAME_LENGTH))
        stored = MAX_NAME_LENGTH;

    m_nameLength = static_cast<unsigned char>(stored);
    stream->readBits(m_name, stored * 8);
    if (onTheWire > stored)
        stream->skipBits((onTheWire - stored) * 8);
    m_name[stored] = '\0';

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_45725 */
/* RECON_SIMILAR 33:13869 -> 33:45667 dice::hfe::SetAcceptOrderEvent::serialize(dice::hfe::io::BitStream*) [60/81] */
bool ChangeSquadNameEvent::serialize(io::BitStream* stream)
/* RECON: different 33:13869 */ /* recon:slot_33_13869 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int squadId = m_squadId;
    stream->writeBits(&squadId, 8);

    int team = m_team;
    stream->writeBits(&team, 8);

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int length = m_nameLength;
    stream->writeBits(&length, 8);

    stream->writeBits(m_name, static_cast<unsigned int>(m_nameLength) * 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_13869 */

void ChangeSquadNameEvent::executeClient()
/* RECON: different 33:63832 */ /* recon:slot_33_63832 */ {
    if (!squadManager)
        return;

    static_cast<ISquadManager*>(squadManager)->setSquadName(
        m_team, m_squadId, m_playerId, std::string(m_name), true);
} /* end:slot_33_63832 */

bool ChangeSquadNameEvent::executeServer(int connectionId)
/* RECON: unverified 33:18739 */ /* recon:slot_33_18739 */ {
    if (!squadManager)
        return true;

    const int leader = static_cast<ISquadManager*>(squadManager)->getSquadLeader(
        m_team, m_squadId);

    if (leader == -1 || leader == connectionId)
    {
        static_cast<ISquadManager*>(squadManager)->setSquadName(
            m_team, m_squadId, m_playerId, std::string(m_name), false);
    }

    return true;
} /* end:slot_33_18739 */
}
}
