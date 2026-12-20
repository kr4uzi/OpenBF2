/* RECON: partial 33:270 */ #include "../../IO/Input/Input.h"
#include <iostream>
#include "EnterVehicleEvent.h"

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
const int GEEnterVehicle = 9;

void EnterVehicleEvent::logInfo(bool, int) /* recon:slot_33_66110 */ {} /* end:slot_33_66110 */
/* RECON_SIMILAR 33:51904 -> 33:30939 dice::hfe::SetPrivateSquadEvent::deSerialize(dice::hfe::io::BitStream*) src/Game/GameEvents/SetPrivateSquadEvent.cpp [33/49] */
bool EnterVehicleEvent::deSerialize(io::BitStream* stream)
/* recon:slot_33_51904 */ {
    unsigned int playerIdBits = 0;
    stream->readBits(&playerIdBits, 8);
    unsigned int playerId = playerIdBits;
    m_playerId = static_cast<unsigned char>(playerId);

    unsigned int netIdBits = 0;
    stream->readBits(&netIdBits, 16);
    unsigned int netId = netIdBits;
    m_netId = static_cast<unsigned short>(netId);

    unsigned int setAsDefaultVehicleBits = 0;
    stream->readBits(&setAsDefaultVehicleBits, 1);
    unsigned int setAsDefaultVehicle = setAsDefaultVehicleBits;
    m_setAsDefaultVehicle = (setAsDefaultVehicle == 1);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
} /* end:slot_33_51904 */
/* RECON_SIMILAR 33:37533 -> 33:13089 dice::hfe::SetPrivateSquadEvent::serialize(dice::hfe::io::BitStream*) src/Game/GameEvents/SetPrivateSquadEvent.cpp [62/71] */
bool EnterVehicleEvent::serialize(io::BitStream* stream)
/* RECON: different 33:37533 */ /* recon:slot_33_37533 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int netId = m_netId;
    stream->writeBits(&netId, 16);

    int setAsDefaultVehicle = m_setAsDefaultVehicle ? 1 : 0;
    stream->writeBits(&setAsDefaultVehicle, 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_37533 */

void EnterVehicleEvent::executeClient()
/* RECON: different 33:39182 */ /* recon:slot_33_39182 */ {
    IGameClient* gameClient = static_cast<IGameClient*>(game->queryInterface(IID_IGameClient));
    if (gameClient)
        gameClient->enterVehicle(m_playerId, m_netId, m_setAsDefaultVehicle);
} /* end:slot_33_39182 */
}
}
