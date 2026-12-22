/* RECON: partial 33:201 */ #line 1 "Game/GameEvents/ConnectionTypeEvent.cpp"
#include "../../IO/Input/Input.h"
#include <iostream>
#include "ConnectionTypeEvent.h"

#include "../IGame.h"
#include "../../Core/Debug.h"
#include "../../Core/Ids.h"
#include "../../IO/BitStream.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
const int GEConnectionType = 3;

namespace {
unsigned int bitsToHold(unsigned int highest)
/* RECON: unverified */ {
    unsigned int bits = 0;
    do
        ++bits;
    while (((1u << bits) - 1u) < highest);
    return bits;
}

void writeRangedBits(io::BitStream* stream, unsigned int value,
                     unsigned int lower, unsigned int upper)
/* RECON: unverified */ {
    if (value > upper)
    {
        stream->setError(4);
        Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
            << "(fatal error) Value out of bounds val: " << value
            << " lower " << lower
            << " upper: " << upper;
        return;
    }

    int scratch = static_cast<int>(value);
    stream->writeBits(&scratch, bitsToHold(upper + 1));
}
}

void ConnectionTypeEvent::logInfo(bool, int) {} 

bool ConnectionTypeEvent::deSerialize(io::BitStream* stream)
{
    unsigned int maxValue = CONNECTION_TYPE_COUNT;
    unsigned int bits = 0;
    do {
        ++bits;
    } while (maxValue > ((1U << bits) - 1U));

    unsigned int connectionType = 0;
    stream->readBits(&connectionType, bits);
    const unsigned int type = connectionType;
    m_connectionType = type;

    if (stream->hasError()) {
        stream->clearError();
        return false;
    }
    return true;
} 

bool ConnectionTypeEvent::serialize(io::BitStream* stream)
/* RECON: different 33:26810 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    writeRangedBits(stream, m_connectionType, 0, CONNECTION_TYPE_MAX);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} 

bool ConnectionTypeEvent::executeServer(int connectionId)
/* RECON: unverified 33:55874 */ {
    IGameServer* server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    if (!server)
        return false;

    server->setConnectionType(connectionId,
                              static_cast<ConnectionType>(m_connectionType));
    server->chokeBandwidth();
    return true;
} 
}
}
