/* RECON: partial 33:559 */ #include "../../IO/Input/Input.h"
#include <iostream>
#include "VoipSessionEvent.h"

#include "../IGame.h"
#include "../GameLogic/Player.h"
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
const int GEVoipSession = 54;
/* RECON_SIMILAR 33:15317 -> 33:33497 dice::hfe::DestroyObjectEvent::deSerialize(dice::hfe::io::BitStream*) src/Game/GameEvents/DestroyObjectEvent.cpp [24/24] */
bool VoipSessionEvent::deSerialize(io::BitStream* stream)
/* recon:slot_33_15317 */ {
    m_sessionId = static_cast<unsigned short>(stream->readUnsigned(16));

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
} /* end:slot_33_15317 */
/* RECON_SIMILAR 33:28972 -> 33:68367 dice::hfe::DestroyObjectEvent::serialize(dice::hfe::io::BitStream*) src/Game/GameEvents/DestroyObjectEvent.cpp [48/48] */
bool VoipSessionEvent::serialize(io::BitStream* stream)
/* RECON: different 33:28972 */ /* recon:slot_33_28972 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int sessionId = m_sessionId;
    stream->writeBits(&sessionId, 16);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_28972 */

void VoipSessionEvent::executeClient()
/* RECON: different 33:41842 */ /* recon:slot_33_41842 */ {
    if (game->isPlayingDemo())
        return;

    if (!world::playerManager)
        return;

    world::IPlayer* local = world::playerManager->getLocalHumanPlayer();
    if (!local)
        return;

    static_cast<Player*>(local)->setVoipSessionId(m_sessionId);
} /* end:slot_33_41842 */

bool VoipSessionEvent::executeServer(int connectionId)
/* RECON: unverified 33:45528 */ /* recon:slot_33_45528 */ {
    if (world::playerManager) {
        world::IPlayer* player = world::playerManager->getPlayerFromId(connectionId);
        if (player) {
            static_cast<Player*>(player)->setVoipSessionId(m_sessionId);
            return true;
        }
    }
    return false;
} /* end:slot_33_45528 */
}
}
