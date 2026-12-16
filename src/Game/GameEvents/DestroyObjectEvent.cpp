/* RECON: partial 33:243 */ #include "../../IO/Input/Input.h"
#include <iostream>
#include "DestroyObjectEvent.h"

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
const int GEDestroyObject = 7;

void DestroyObjectEvent::logInfo(bool, int) /* recon:slot_33_53582 */ {} /* end:slot_33_53582 */

bool DestroyObjectEvent::deSerialize(io::BitStream* stream)
/* recon:slot_33_33497 */ {
    int netId = 0;
    stream->readBits(&netId, 16);
    m_netId = static_cast<unsigned short>(netId);

    if (stream->hasError()) {
        stream->clearError();
        return false;
    }
    return true;
} /* end:slot_33_33497 */

bool DestroyObjectEvent::serialize(io::BitStream* stream)
/* RECON: different 33:68367 */ /* recon:slot_33_68367 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int netId = m_netId;
    stream->writeBits(&netId, 16);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_68367 */

void DestroyObjectEvent::executeClient()
/* RECON: different 33:54232 */ /* recon:slot_33_54232 */ {
    IGameClient* gameClient = static_cast<IGameClient*>(game->queryInterface(IID_IGameClient));
    if (gameClient)
        gameClient->destroyObject(m_netId);
} /* end:slot_33_54232 */
}
}
