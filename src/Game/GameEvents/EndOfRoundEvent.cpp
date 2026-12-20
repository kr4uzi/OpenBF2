/* RECON: partial 33:264 */ #include "../../IO/Input/Input.h"
#include <iostream>
#include "EndOfRoundEvent.h"

#include "../IGameLogic.h"
#include "../GameLogic/ScoreSystem/ScoreManager.h"
#include "../../Core/Debug.h"
#include "../../Core/IBase.h"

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
namespace world { extern IBase* scoreManager; }

const int GEEndOfRound = 48;

EndOfRoundEvent::EndOfRoundEvent(int roundId, const TicketHistory&  ,
                                 int winnerTeamId, int victoryType)
    : GameEvent()
    , m_roundId(roundId)
    , m_winnerTeamId(winnerTeamId)
    , m_victoryType(victoryType)
{
    if (gameLogic->isServer() && world::playerManager->getLocalHumanPlayer())
        executeClient();
}

void EndOfRoundEvent::executeClient()
/* RECON: different 33:62273 */ /* recon:slot_33_62273 */ {
    if (!gameLogic)
        return;

    if (world::playerManager)
    {
        gameLogic->resetPlayerFreeCameraPosition(
            world::playerManager->getLocalHumanPlayer());
    }

    world::ScoreManager* scores = reinterpret_cast<world::ScoreManager*>(world::scoreManager);
    scores->forceSetWinner(static_cast<unsigned char>(m_winnerTeamId));
    scores->setVictoryType(static_cast<unsigned char>(m_victoryType));
} /* end:slot_33_62273 */
/* RECON_SIMILAR 33:26598 -> 33:54740 dice::hfe::KickBanEvent::executeServer(int) src/Game/GameEvents/KickBanEvent.cpp [44/68] */
bool EndOfRoundEvent::executeServer(int)
/* recon:slot_33_26598 */ {
    Debug(DEBUGTYPE_6, "Game/GameEvents/EndOfRoundEvent.cpp", 120, "")
        << "Server shouldnt get endofroundevents from outside.";
    return true;
} /* end:slot_33_26598 */
/* RECON_SIMILAR 33:23366 -> 33:32807 dice::hfe::MedalEvent::deSerialize(dice::hfe::io::BitStream*) [30/46] */
bool EndOfRoundEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:23366 */ /* recon:slot_33_23366 */ {
    int roundId = 0;
    stream->readBits(&roundId, 32);
    m_roundId = roundId;

    int winnerTeamId = 0;
    stream->readBits(&winnerTeamId, 32);
    m_winnerTeamId = winnerTeamId;

    int victoryType = 0;
    stream->readBits(&victoryType, 32);
    m_victoryType = victoryType;

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_23366 */
/* RECON_SIMILAR 33:28816 -> 33:61851 dice::hfe::MedalEvent::serialize(dice::hfe::io::BitStream*) [53/65] */
bool EndOfRoundEvent::serialize(io::BitStream* stream)
/* RECON: different 33:28816 */ /* recon:slot_33_28816 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int roundId = m_roundId;
    stream->writeBits(&roundId, 32);

    int winnerTeamId = m_winnerTeamId;
    stream->writeBits(&winnerTeamId, 32);

    int victoryType = m_victoryType;
    stream->writeBits(&victoryType, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
} /* end:slot_33_28816 */
}
}
