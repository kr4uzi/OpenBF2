/* RECON: partial 33:450 */ #line 1 "Game/GameEvents/SetNightVisionEvent.cpp"
#include "SetNightVisionEvent.h"

#include "../IGame.h"                             
#include "../GameLogic/Player.h"                  
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   
#include "../../Scene/Object/PlayerManager.h"     

namespace dice {
namespace hfe {

namespace {
 
const int GESetNightVisionEvent = 66;
}  


SetNightVisionEvent::SetNightVisionEvent(int playerId, bool nightVision)
    : GameEvent()
    , m_playerId(playerId)                                    
    , m_nightVision(nightVision)                              
{
}

int SetNightVisionEvent::getType() const
/* RECON: different 33:47989 */ {
    return GESetNightVisionEvent;
}

 
void SetNightVisionEvent::executeClient()
/* RECON: different 33:41962 */ {
}

 
 
bool SetNightVisionEvent::executeServer(int connectionId)
/* RECON: unverified 33:19508 */ {
    if (!game->queryInterface(IID_IGameServer))
        return false;

    if (connectionId != m_playerId)
        return false;

    world::IPlayer* player = world::playerManager->getPlayerFromId(connectionId);    
    if (!player)
        return false;

    static_cast<Player*>(player)->setNightVision(m_nightVision, false);              
    return true;
}

 
bool SetNightVisionEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:33426 */ {
    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = playerId;                                    

    int nightVision = 0;
    stream->readBits(&nightVision, 1);
    m_nightVision = (nightVision == 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

bool SetNightVisionEvent::serialize(io::BitStream* stream)
/* RECON: different 33:66246 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int nightVision = m_nightVision ? 1 : 0;
    stream->writeBits(&nightVision, 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
