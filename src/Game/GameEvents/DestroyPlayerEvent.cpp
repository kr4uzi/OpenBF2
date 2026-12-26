/* RECON: partial 33:249 */ #line 1 "Game/GameEvents/DestroyPlayerEvent.cpp"
#include <iostream>
#line 1
#include "DestroyPlayerEvent.h"

#include "../IGame.h"                             
#include "../IGameClient.h"
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   

namespace dice {
namespace hfe {

namespace {
 
const int GEDestroyPlayer = 8;

}  

 
DestroyPlayerEvent::DestroyPlayerEvent(int playerId)
    : GameEvent()
    , m_playerId(static_cast<unsigned char>(playerId))
/* RECON: unverified */ {
}

int DestroyPlayerEvent::getType() const
/* RECON: different 33:58594 */ {
    return GEDestroyPlayer;
}

 
void DestroyPlayerEvent::executeClient()
/* RECON: different 33:35912 */ {
    IGameClient* gameClient = static_cast<IGameClient*>(game->queryInterface(IID_IGameClient));
    if (gameClient)
        gameClient->destroyPlayer(m_playerId);
}

bool DestroyPlayerEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:55405 */ {
    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = static_cast<unsigned char>(playerId);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

bool DestroyPlayerEvent::serialize(io::BitStream* stream)
/* RECON: different 33:41299 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
