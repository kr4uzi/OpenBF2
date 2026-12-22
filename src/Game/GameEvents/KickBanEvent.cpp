/* RECON: partial 33:359 */ #line 1 "Game/GameEvents/KickBanEvent.cpp"
#include "../../IO/Input/Input.h"
#include <iostream>
#include "KickBanEvent.h"

#include "../IGameLogic.h"
#include "../../Core/Debug.h"
#include "../../Core/EventManager.h"
#include "../../IO/BitStream.h"
#include "../../Scene/Object/PlayerManager.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
const int GEKickBan = 55;

namespace {
const unsigned int NOTIFY_KICK_BAN = 0x44u;
}

KickBanEvent::KickBanEvent(int playerId, bool field10, int field14)
    : GameEvent()
    , m_playerId(playerId)
    , m_field10(field10)
    , m_field14(field14)
/* RECON: unverified 33:26151 33:45286 */ {
    if (gameLogic->isServer())
        executeClient();
}

void KickBanEvent::executeClient()
/* RECON: different 33:46749 */ {
    if (!world::playerManager->getPlayerFromId(m_playerId))
        return;

    eventManager->postEvent(ECHud, NOTIFY_KICK_BAN, &m_playerId, 0.0f);
} 
/* RECON_SIMILAR 33:54740 -> 33:45452 dice::hfe::RankEvent::executeServer(int) [44/68] */
bool KickBanEvent::executeServer(int)
/* RECON: different 33:54740 */ {
    Debug(DEBUGTYPE_6, "Game/GameEvents/KickBanEvent.cpp", 97, "")
        << "Server shouldnt get KickBanEvents from outside.";
    return true;
} 

bool KickBanEvent::deSerialize(io::BitStream* stream)
{
    struct Reader
    {
        static void readInt(io::BitStream* stream, int& result, unsigned int bits)
        {
            unsigned int value = 0;
            stream->readBits(&value, bits);
            result = value;
        }

        static void readBool(io::BitStream* stream, bool& result)
        {
            stream->readBits(&result, 1);
        }
    };

    Reader::readInt(stream, m_playerId, 8);
    Reader::readBool(stream, m_field10);
    Reader::readInt(stream, m_field14, 8);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }

    return true;
} 
/* RECON_SIMILAR 33:61218 -> 33:61851 dice::hfe::MedalEvent::serialize(dice::hfe::io::BitStream*) [51/72] */
bool KickBanEvent::serialize(io::BitStream* stream)
/* RECON: different 33:61218 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    stream->writeBits(&m_field10, 1);

    int field14 = m_field14;
    stream->writeBits(&field14, 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} 
}
}
