/* RECON: partial 33:276 */ #include "../../IO/Input/Input.h"
#include <iostream>
#include "ExitVehicleEvent.h"

#include "../IGame.h"
#include "../IGameClient.h"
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
const int GEExitVehicle = 10;

void ExitVehicleEvent::logInfo(bool, int) /* recon:slot_33_54617 */ {} /* end:slot_33_54617 */
/* RECON_SIMILAR 33:41616 -> 33:57219 dice::hfe::VoipOnOffEvent::deSerialize(dice::hfe::io::BitStream*) src/Game/GameEvents/VoipOnOffEvent.cpp [35/35] */
bool ExitVehicleEvent::deSerialize(io::BitStream* stream)
/* recon:slot_33_41616 */ {
    unsigned int playerIdBits = 0;
    stream->readBits(&playerIdBits, 8);
    unsigned int playerId = playerIdBits;
    m_playerId = static_cast<unsigned char>(playerId);

    unsigned int field0DBits = 0;
    stream->readBits(&field0DBits, 1);
    unsigned int field0D = field0DBits;
    m_field0D = (field0D == 1);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
} /* end:slot_33_41616 */
/* RECON_SIMILAR 33:12526 -> 33:54035 dice::hfe::VoipOnOffEvent::serialize(dice::hfe::io::BitStream*) src/Game/GameEvents/VoipOnOffEvent.cpp [62/62] */
bool ExitVehicleEvent::serialize(io::BitStream* stream)
/* RECON: different 33:12526 */ /* recon:slot_33_12526 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int field0D = m_field0D ? 1 : 0;
    stream->writeBits(&field0D, 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_12526 */

void ExitVehicleEvent::executeClient()
/* RECON: different 33:65229 */ /* recon:slot_33_65229 */ {
    IGameClient* gameClient = static_cast<IGameClient*>(game->queryInterface(IID_IGameClient));
    if (gameClient)
        gameClient->exitVehicle(m_playerId, m_field0D);
} /* end:slot_33_65229 */
}
}
