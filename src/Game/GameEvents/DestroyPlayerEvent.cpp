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

int GEDestroyPlayer = 8;

namespace {

}  

 
DestroyPlayerEvent::DestroyPlayerEvent(int playerId)
    : GameEvent()
    , m_playerId(static_cast<unsigned char>(playerId))
/* RECON: unverified */ {
}

int DestroyPlayerEvent::getType() const
{
    return GEDestroyPlayer;
}

 
void DestroyPlayerEvent::executeClient()
/* RECON: different 33:35912 */ {
    IGameClient* gameClient = static_cast<IGameClient*>(game->queryInterface(IID_IGameClient));
    if (gameClient)
        gameClient->destroyPlayer(m_playerId);
}

bool DestroyPlayerEvent::deSerialize(io::BitStream* stream)
{
    m_playerId = stream->readUnsigned(8);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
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
