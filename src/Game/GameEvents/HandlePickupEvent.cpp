/* RECON: partial 33:329 */ #include "../../IO/Input/Input.h"
#include <iostream>
#include "HandlePickupEvent.h"

#include "../IGameLogic.h"
#include "../Objects/IPlayer.h"
#include "../../IO/BitStream.h"
#include "../../IO/Network/NetworkManager.h"
#include "../../Scene/Object/PlayerManager.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace io { extern NetworkManager* networkManager; }

const int GEHandlePickup = 14;

HandlePickupEvent::HandlePickupEvent(unsigned char playerId, unsigned short kitNetId,
                                     unsigned short vehicleNetId)
    : GameEvent()
    , m_playerId(playerId)
    , m_kitNetId(kitNetId)
    , m_vehicleNetId(vehicleNetId)
{
}

void HandlePickupEvent::logInfo(bool, int) /* recon:slot_33_29963 */ {} /* end:slot_33_29963 */
/* RECON_SIMILAR 33:51250 -> 33:51904 dice::hfe::EnterVehicleEvent::deSerialize(dice::hfe::io::BitStream*) src/Game/GameEvents/EnterVehicleEvent.cpp [32/48] */
bool HandlePickupEvent::deSerialize(io::BitStream* stream)
/* recon:slot_33_51250 */ {
    unsigned int playerIdBits = 0;
    stream->readBits(&playerIdBits, 8);
    unsigned int playerId = playerIdBits;
    m_playerId = static_cast<unsigned char>(playerId);

    unsigned int kitNetIdBits = 0;
    stream->readBits(&kitNetIdBits, 16);
    unsigned int kitNetId = kitNetIdBits;
    m_kitNetId = static_cast<unsigned short>(kitNetId);

    unsigned int vehicleNetIdBits = 0;
    stream->readBits(&vehicleNetIdBits, 16);
    unsigned int vehicleNetId = vehicleNetIdBits;
    m_vehicleNetId = static_cast<unsigned short>(vehicleNetId);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
} /* end:slot_33_51250 */
/* RECON_SIMILAR 33:16906 -> 33:14850 dice::hfe::JoinSquadEvent::serialize(dice::hfe::io::BitStream*) [48/71] */
bool HandlePickupEvent::serialize(io::BitStream* stream)
/* RECON: different 33:16906 */ /* recon:slot_33_16906 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int kitNetId = m_kitNetId;
    stream->writeBits(&kitNetId, 16);

    int vehicleNetId = m_vehicleNetId;
    stream->writeBits(&vehicleNetId, 16);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_16906 */

void HandlePickupEvent::executeClient()
/* RECON: different 33:32013 */ /* recon:slot_33_32013 */ {
    world::IObject* kit     = io::networkManager->getObject(m_kitNetId);
    world::IObject* vehicle = io::networkManager->getObject(m_vehicleNetId);
    world::IPlayer* player  = world::playerManager->getPlayerFromId(m_playerId);

    if (!player || !kit || !vehicle)
        return;

    if (!player->getVehicle())
        return;

    gameLogic->handlePickup(kit, player, vehicle, true);
} /* end:slot_33_32013 */
}
}
