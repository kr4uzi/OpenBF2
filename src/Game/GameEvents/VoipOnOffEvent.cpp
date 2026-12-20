/* RECON: partial 33:547 */ #include "../../IO/Input/Input.h"
#include <iostream>
#include "VoipOnOffEvent.h"

#include "../IGame.h"
#include "../IGameServer.h"
#include "../GameLogic/Player.h"
#include "../../Core/Ids.h"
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
const int GEVoipOnOff = 35;

void VoipOnOffEvent::logInfo(bool, int) /* recon:slot_33_20258 */ {} /* end:slot_33_20258 */
/* RECON_SIMILAR 33:57219 -> 33:41616 dice::hfe::ExitVehicleEvent::deSerialize(dice::hfe::io::BitStream*) src/Game/GameEvents/ExitVehicleEvent.cpp [35/35] */
bool VoipOnOffEvent::deSerialize(io::BitStream* stream)
/* recon:slot_33_57219 */ {
    unsigned int playerIdBits = 0;
    stream->readBits(&playerIdBits, 8);
    unsigned int playerId = playerIdBits;
    m_playerId = static_cast<unsigned char>(playerId);

    unsigned int voipEnabledBits = 0;
    stream->readBits(&voipEnabledBits, 1);
    unsigned int voipEnabled = voipEnabledBits;
    m_voipEnabled = (voipEnabled == 1);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
} /* end:slot_33_57219 */
/* RECON_SIMILAR 33:54035 -> 33:12526 dice::hfe::ExitVehicleEvent::serialize(dice::hfe::io::BitStream*) src/Game/GameEvents/ExitVehicleEvent.cpp [62/62] */
bool VoipOnOffEvent::serialize(io::BitStream* stream)
/* RECON: different 33:54035 */ /* recon:slot_33_54035 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int voipEnabled = m_voipEnabled ? 1 : 0;
    stream->writeBits(&voipEnabled, 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_54035 */

void VoipOnOffEvent::executeClient()
/* RECON: different 33:12323 */ /* recon:slot_33_12323 */ {
    if (game->isPlayingDemo())
        return;

    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);
    world::IPlayer* local  = world::playerManager->getLocalHumanPlayer();

    if (!player || !local)
        return;

    if (player->getId() != local->getId())
        static_cast<Player*>(player)->setVoipEnabled(m_voipEnabled);
} /* end:slot_33_12323 */

bool VoipOnOffEvent::executeServer(int  )
/* RECON: different 33:64446 */ /* recon:slot_33_64446 */ {
    IGameServer* server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    if (!server)
        return false;

    server->updatePlayersVoipStatusOnAllClients(m_playerId, m_voipEnabled);
    return true;
} /* end:slot_33_64446 */
}
}
