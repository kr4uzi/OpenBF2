/* RECON: partial 33:541 */ #include "../../IO/Input/Input.h"
#include <iostream>
#include "VerifyPlayerTeamEvent.h"

#include "FixPlayerTeamEvent.h"
#include "../IGame.h"
#include "../Objects/IPlayer.h"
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
const int GEVerifyPlayerTeam = 68;

VerifyPlayerTeamEvent::VerifyPlayerTeamEvent(world::IPlayer* localPlayer, world::IPlayer* player)
    : GameEvent()
    , m_playerTeamId(static_cast<unsigned char>(player->getTeam()))
    , m_localPlayerTeamId(static_cast<unsigned char>(localPlayer->getTeam()))
    , m_playerId(static_cast<unsigned char>(player->getId()))
    , m_localPlayerId(static_cast<unsigned char>(localPlayer->getId()))
{
}

void VerifyPlayerTeamEvent::logInfo(bool, int) /* recon:slot_33_22564 */ {} /* end:slot_33_22564 */
/* RECON_SIMILAR 33:39180 -> 33:36498 dice::hfe::LeaveSquadEvent::deSerialize(dice::hfe::io::BitStream*) [35/57] */
bool VerifyPlayerTeamEvent::deSerialize(io::BitStream* stream)
/* recon:slot_33_39180 */ {
    unsigned int playerTeamBits = 0;
    stream->readBits(&playerTeamBits, 8);
    unsigned int playerTeamId = playerTeamBits;
    m_playerTeamId = static_cast<unsigned char>(playerTeamId);

    unsigned int localPlayerTeamBits = 0;
    stream->readBits(&localPlayerTeamBits, 8);
    unsigned int localPlayerTeamId = localPlayerTeamBits;
    m_localPlayerTeamId = static_cast<unsigned char>(localPlayerTeamId);

    unsigned int playerBits = 0;
    stream->readBits(&playerBits, 8);
    unsigned int playerId = playerBits;
    m_playerId = static_cast<unsigned char>(playerId);

    unsigned int localPlayerBits = 0;
    stream->readBits(&localPlayerBits, 8);
    unsigned int localPlayerId = localPlayerBits;
    m_localPlayerId = static_cast<unsigned char>(localPlayerId);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
} /* end:slot_33_39180 */
/* RECON_SIMILAR 33:58844 -> 33:12977 dice::hfe::LeaveSquadEvent::serialize(dice::hfe::io::BitStream*) [48/65] */
bool VerifyPlayerTeamEvent::serialize(io::BitStream* stream)
/* RECON: different 33:58844 */ /* recon:slot_33_58844 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerTeamId = m_playerTeamId;
    stream->writeBits(&playerTeamId, 8);

    int localPlayerTeamId = m_localPlayerTeamId;
    stream->writeBits(&localPlayerTeamId, 8);

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int localPlayerId = m_localPlayerId;
    stream->writeBits(&localPlayerId, 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_58844 */

void VerifyPlayerTeamEvent::executeClient()
/* RECON: different 33:13990 */ /* recon:slot_33_13990 */ {
    world::playerManager->getPlayerFromId(m_playerId);
    world::playerManager->getPlayerFromId(m_localPlayerId);
} /* end:slot_33_13990 */

bool VerifyPlayerTeamEvent::executeServer(int  )
/* RECON: different 33:49284 */ /* recon:slot_33_49284 */ {
    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);
    world::IPlayer* local  = world::playerManager->getPlayerFromId(m_localPlayerId);

    if (!player || !local)
        return false;

    if (player->getTeam() != m_playerTeamId)
    {
        game->sendGameEvent(m_localPlayerId,
                            new FixPlayerTeamEvent(local, player));
    }

    return true;
} /* end:slot_33_49284 */
}
}
