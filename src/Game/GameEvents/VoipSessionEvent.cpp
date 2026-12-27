/* RECON: partial 33:559 */ #line 1 "Game/GameEvents/VoipSessionEvent.cpp"
#include <iostream>
#line 1
#include "VoipSessionEvent.h"

#include "../IGame.h"                             
#include "../GameLogic/Player.h"                  
#include "../../IO/BitStream.h"                   
#include "../../Scene/Object/PlayerManager.h"     

namespace dice {
namespace hfe {

namespace {
 
const int GEVoipSession = 54;
}  

 
 
 
VoipSessionEvent::VoipSessionEvent(int sessionId)
    : GameEvent()
    , m_sessionId(static_cast<unsigned short>(sessionId))
/* RECON: unverified */ {
}

int VoipSessionEvent::getType() const
/* RECON: different 33:24805 */ {
    return GEVoipSession;
}

 
 
void VoipSessionEvent::executeClient()
/* RECON: different 33:41842 */ {
    if (game->isPlayingDemo())                                               
        return;

    if (!world::playerManager)
        return;

    world::IPlayer* local = world::playerManager->getLocalHumanPlayer();     
    if (!local)
        return;

    static_cast<Player*>(local)->setVoipSessionId(m_sessionId);              
}

 
 
 
 
bool VoipSessionEvent::executeServer(int connectionId)
/* RECON: different 33:45528 */ {
    if (!world::playerManager)
        return false;

    world::IPlayer* player = world::playerManager->getPlayerFromId(connectionId);    
    if (!player)
        return false;

    static_cast<Player*>(player)->setVoipSessionId(m_sessionId);                     
    return true;
}

 
bool VoipSessionEvent::deSerialize(io::BitStream* stream)
{
    int sessionId = 0;
    stream->readBits(&sessionId, 16);
    m_sessionId = static_cast<unsigned short>(sessionId);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
}

bool VoipSessionEvent::serialize(io::BitStream* stream)
/* RECON: different 33:28972 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int sessionId = m_sessionId;
    stream->writeBits(&sessionId, 16);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
