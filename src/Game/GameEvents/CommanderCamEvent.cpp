/* RECON: partial 33:185 */ #include <string>
#include "../../IO/Input/Input.h"
#include <iostream>
#include "CommanderCamEvent.h"

#include "../IGame.h"
#include "../Objects/IObject.h"
#include "../Objects/IObjectTemplate.h"
#include "../Objects/IPlayer.h"
#include "../Objects/Game/OverheadCamera.h"
#include "../GameLogic/SquadManager/ISquadManager.h"
#include "../../Core/IBase.h"
#include "../../Core/Ids.h"
#include "../../IO/BitStream.h"
#include "../../Scene/Object/PlayerManager.h"

namespace dice {
namespace hfe {
static const std::string defaultSquadNames[] = {
    "Unassigned", "Alpha", "Bravo", "Charlie", "Delta", "Echo",
    "Foxtrot", "Gamma", "Hotel", "India", "Juliet", "Kilo",
    "Lima", "Mike", "November", "Oscar", "Papa", "Quebec",
    "Romeo", "Sierra", "Tango", "Uniform", "Victor", "Whiskey",
    "Xray", "Yankee", "Zulu"
};

namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
extern IBase* squadManager;

const int GECommanderCam = 36;
namespace {
inline ISquadManager* squadManagerIface()
{
    return static_cast<ISquadManager*>(squadManager);
}
}

void CommanderCamEvent::executeClient()
/* RECON: different 33:24177 */ /* recon:slot_33_24177 */ {
} /* end:slot_33_24177 */

bool CommanderCamEvent::executeServer(int connectionId)
/* RECON: different 33:43488 */ /* recon:slot_33_43488 */ {
    if (!game->queryInterface(IID_IGameServer))
        return false;

    world::IPlayer* player = world::playerManager->getPlayerFromId(connectionId);
    if (!player)
        return false;

    if (player->getIsCommander())
    {
        if (!squadManager)
            return true;

        world::IObject* camera = static_cast<world::IObject*>(
            squadManagerIface()->getCommanderCam(player->getTeam()));

        if (camera && camera->getTemplate()->getClassID() == world::CID_OverheadCameraTemplate)
            static_cast<world::OverheadCamera*>(camera)->forceSetPosition(m_position);

        return false;
    }

    const int commanderId = squadManagerIface()->getCommander(player->getTeam());
    world::playerManager->getPlayerFromId(commanderId);

    return false;
} /* end:slot_33_43488 */

bool CommanderCamEvent::deSerialize(io::BitStream* stream)
/* recon:slot_33_18692 */ {
    struct Reader
    {
        static void read(io::BitStream* s, float* value, unsigned int bits)
        {
            s->readBits(value, bits);
        }
    };

    Vec3& destination = m_position;
    Vec3 position;
    position.x = 0.0f;
    position.y = 0.0f;
    position.z = 0.0f;

    Reader::read(stream, &position.x, 32);
    Reader::read(stream, &position.y, 32);
    Reader::read(stream, &position.z, 32);

    m_position.x = position.x;
    destination.y = position.y;
    destination.z = position.z;

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
} /* end:slot_33_18692 */
/* RECON_SIMILAR 33:59868 -> 33:46205 dice::hfe::GrapplingHookContainerDetachEvent::serialize(dice::hfe::io::BitStream*) [56/68] */
bool CommanderCamEvent::serialize(io::BitStream* stream)
/* RECON: different 33:59868 */ /* recon:slot_33_59868 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    stream->writeBits(&m_position.x, 32);
    stream->writeBits(&m_position.y, 32);
    stream->writeBits(&m_position.z, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_59868 */
}
}
