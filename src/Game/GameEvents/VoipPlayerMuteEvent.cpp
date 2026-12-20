/* RECON: partial 33:553 */ #include "../../IO/Input/Input.h"
#include <iostream>
#include "VoipPlayerMuteEvent.h"

#include "../IGame.h"
#include "../Main/Game.h"
#include "../GameLogic/Player.h"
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
const int GEVoipPlayerMuteEvent = 38;

namespace {
const unsigned int NOTIFY_VOIP_PLAYER_MUTE = 0x3Bu;

struct VoipPlayerMuteNotification
{
    unsigned char muted;
    int           mutedPlayerId;
};
}

void VoipPlayerMuteEvent::logInfo(bool, int) /* recon:slot_33_42953 */ {} /* end:slot_33_42953 */
/* RECON_SIMILAR 33:10375 -> 33:31004 dice::hfe::JoinSquadEvent::deSerialize(dice::hfe::io::BitStream*) [28/50] */
bool VoipPlayerMuteEvent::deSerialize(io::BitStream* stream)
/* recon:slot_33_10375 */ {
    unsigned int muted = 0;
    stream->readBits(&muted, 1);
    unsigned int mutedValue = muted;
    m_muted = (mutedValue == 1);

    unsigned int mutedPlayerId = 0;
    stream->readBits(&mutedPlayerId, 8);
    unsigned int mutedPlayerValue = mutedPlayerId;
    m_mutedPlayerId = static_cast<unsigned char>(mutedPlayerValue);

    unsigned int targetPlayerId = 0;
    stream->readBits(&targetPlayerId, 8);
    unsigned int targetPlayerValue = targetPlayerId;
    m_targetPlayerId = static_cast<unsigned char>(targetPlayerValue);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
} /* end:slot_33_10375 */
/* RECON_SIMILAR 33:28325 -> 33:12977 dice::hfe::LeaveSquadEvent::serialize(dice::hfe::io::BitStream*) [56/77] */
bool VoipPlayerMuteEvent::serialize(io::BitStream* stream)
/* RECON: different 33:28325 */ /* recon:slot_33_28325 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int muted = m_muted ? 1 : 0;
    stream->writeBits(&muted, 1);

    int mutedPlayerId = m_mutedPlayerId;
    stream->writeBits(&mutedPlayerId, 8);

    int targetPlayerId = m_targetPlayerId;
    stream->writeBits(&targetPlayerId, 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_28325 */

void VoipPlayerMuteEvent::executeClient()
/* RECON: different 33:50273 */ /* recon:slot_33_50273 */ {
    if (game->isPlayingDemo())
        return;

    world::IPlayer* local = world::playerManager->getLocalHumanPlayer();
    if (!local || local->getId() != m_targetPlayerId)
        return;

    VoipPlayerMuteNotification notification;
    notification.muted         = static_cast<unsigned char>(m_muted ? 1 : 0);
    notification.mutedPlayerId = m_mutedPlayerId;
    eventManager->postEvent(ECHud, NOTIFY_VOIP_PLAYER_MUTE, &notification, 0.0f);

    world::IPlayer* muted = world::playerManager->getPlayerFromId(m_mutedPlayerId);
    if (muted)
        static_cast<Player*>(muted)->setIsMuted(m_muted);
} /* end:slot_33_50273 */

bool VoipPlayerMuteEvent::executeServer(int  )
/* RECON: different 33:33926 */ /* recon:slot_33_33926 */ {
    world::IPlayer* local = world::playerManager->getLocalHumanPlayer();

    if (local && local->getId() == m_targetPlayerId)
    {
        return false;
    }

    game->sendGameEvent(m_targetPlayerId,
                        new VoipPlayerMuteEvent(m_muted, m_mutedPlayerId,
                                                m_targetPlayerId));

    VoipPlayerMuteNotification notification;
    notification.muted         = static_cast<unsigned char>(m_muted ? 1 : 0);
    notification.mutedPlayerId = m_mutedPlayerId;

    game->sendGameEventIfConnected(
        m_targetPlayerId,
        new PostRemoteEvent(ECHud, NOTIFY_VOIP_PLAYER_MUTE, true,
                            &notification, 8u, 0.0f));

    return true;
} /* end:slot_33_33926 */
}
}
