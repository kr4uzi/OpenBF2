/* RECON: partial 33:323 */ #include "../../IO/Input/Input.h"
#include <iostream>
#include "HandleDropEvent.h"

#include "../IGameLogic.h"
#include "../Objects/IObject.h"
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

const int GEHandleDrop = 13;

HandleDropEvent::HandleDropEvent(unsigned char playerId, unsigned short kitNetId,
                                 unsigned short vehicleNetId, const Vec3& position)
    : GameEvent()
    , m_playerId(playerId)
    , m_kitNetId(kitNetId)
    , m_vehicleNetId(vehicleNetId)
    , m_position(position)
{
}

void HandleDropEvent::logInfo(bool, int) /* recon:slot_33_63251 */ {} /* end:slot_33_63251 */
/* RECON_SIMILAR 33:40523 -> 33:28070 dice::hfe::GrapplingHookContainerDetachEvent::deSerialize(dice::hfe::io::BitStream*) [50/75] */
bool HandleDropEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:40523 */ /* recon:slot_33_40523 */ {
    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = static_cast<unsigned char>(playerId);

    int kitNetId = 0;
    stream->readBits(&kitNetId, 16);
    m_kitNetId = static_cast<unsigned short>(kitNetId);

    int vehicleNetId = 0;
    stream->readBits(&vehicleNetId, 16);
    m_vehicleNetId = static_cast<unsigned short>(vehicleNetId);

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    stream->readBits(&x, 32);
    stream->readBits(&y, 32);
    stream->readBits(&z, 32);

    m_position.x = x;
    m_position.y = y;
    m_position.z = z;

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_40523 */
/* RECON_SIMILAR 33:62209 -> 33:26149 dice::hfe::TargetDirectionEvent::serialize(dice::hfe::io::BitStream*) [69/86] */
bool HandleDropEvent::serialize(io::BitStream* stream)
/* RECON: different 33:62209 */ /* recon:slot_33_62209 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int kitNetId = m_kitNetId;
    stream->writeBits(&kitNetId, 16);

    int vehicleNetId = m_vehicleNetId;
    stream->writeBits(&vehicleNetId, 16);

    stream->writeBits(&m_position.x, 32);
    stream->writeBits(&m_position.y, 32);
    stream->writeBits(&m_position.z, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_62209 */

void HandleDropEvent::executeClient()
/* RECON: different 33:42628 */ /* recon:slot_33_42628 */ {
    world::IObject* kit     = io::networkManager->getObject(m_kitNetId);
    world::IObject* vehicle = io::networkManager->getObject(m_vehicleNetId);
    world::IPlayer* player  = world::playerManager->getPlayerFromId(m_playerId);

    if (!player || !kit || !vehicle)
        return;

    gameLogic->handleDrop(kit, player, vehicle, true);
    kit->setAbsolutePosition(m_position);
} /* end:slot_33_42628 */
}
}
