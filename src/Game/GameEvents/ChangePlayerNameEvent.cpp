/* RECON: partial 33:171 */ #include "../../IO/Input/Input.h"
#include <iostream>
#include "ChangePlayerNameEvent.h"

#include "../IGame.h"
#include "../IGameServer.h"
#include "../Objects/IPlayer.h"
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
const int GEChangePlayerName = 12;

ChangePlayerNameEvent::ChangePlayerNameEvent(world::IPlayer* player)
    : GameEvent()
{
    int length = static_cast<int>(player->getName().size());
    if (length > MAX_NAME_LENGTH)
        length = MAX_NAME_LENGTH;

    int i = 0;
    for (; i < length; ++i)
        m_name[i] = player->getName()[i];
    m_name[i] = '\0';

    m_playerId = static_cast<unsigned char>(player->getId());
}

ChangePlayerNameEvent::ChangePlayerNameEvent(int playerId, const std::string& name)
    : GameEvent()
{
    int length = static_cast<int>(name.size());
    if (length > MAX_NAME_LENGTH)
        length = MAX_NAME_LENGTH;

    int i = 0;
    for (; i < length; ++i)
        m_name[i] = name[i];
    m_name[i] = '\0';

    m_playerId = static_cast<unsigned char>(playerId);
}

void ChangePlayerNameEvent::logInfo(bool, int) /* recon:slot_33_23274 */ {} /* end:slot_33_23274 */

bool ChangePlayerNameEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:54963 */ /* recon:slot_33_54963 */ {
    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = static_cast<unsigned char>(playerId);

    stream->readBits(m_name, NAME_BUFFER_SIZE * 8);
    m_name[NAME_BUFFER_SIZE - 1] = '\0';

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_54963 */
/* RECON_SIMILAR 33:32407 -> 33:14850 dice::hfe::JoinSquadEvent::serialize(dice::hfe::io::BitStream*) [46/65] */
bool ChangePlayerNameEvent::serialize(io::BitStream* stream)
/* RECON: different 33:32407 */ /* recon:slot_33_32407 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    stream->writeBits(m_name, NAME_BUFFER_SIZE * 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_32407 */

void ChangePlayerNameEvent::executeClient()
/* RECON: different 33:47680 */ /* recon:slot_33_47680 */ {
    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);
    if (!player)
        return;

    player->setName(std::string(m_name));
} /* end:slot_33_47680 */

bool ChangePlayerNameEvent::executeServer(int connectionId)
/* RECON: different 33:49421 */ /* recon:slot_33_49421 */ {
    IGameServer* server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    if (!server)
        return false;

    if (connectionId != m_playerId)
        return false;

    server->changePlayerName(m_playerId, std::string(m_name));
    return true;
} /* end:slot_33_49421 */
}
}
