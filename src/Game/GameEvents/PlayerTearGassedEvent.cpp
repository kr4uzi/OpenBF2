/* RECON: partial 33:397 */ #line 1 "Game/GameEvents/PlayerTearGassedEvent.cpp"
#include "PlayerTearGassedEvent.h"

#include "../IGame.h"                             
#include "../GameLogic/Player.h"                  
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   
#include "../../Scene/Object/PlayerManager.h"     

namespace dice {
namespace hfe {

namespace {
 
const int GEPlayerTearGassedEvent = 65;
}  


PlayerTearGassedEvent::PlayerTearGassedEvent(int playerId, float gasDamage, float f14, float f18)
    : GameEvent()
    , m_playerId(playerId)                                    
    , m_gasDamage(gasDamage)                                  
    , m_field14(f14)                                          
    , m_field18(f18)                                          
{
}

int PlayerTearGassedEvent::getType() const
/* RECON: different 33:30992 */ {
    return GEPlayerTearGassedEvent;
}

 
 
void PlayerTearGassedEvent::executeClient()
/* RECON: different 33:20512 */ {
}

 
 
 
bool PlayerTearGassedEvent::executeServer(int  )
/* RECON: different 33:40307 */ {
    if (!game->queryInterface(IID_IGameServer))
        return false;

    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);       
    if (!player)
        return false;

    static_cast<Player*>(player)->setBlurryVision(m_gasDamage, m_field14, m_field18);   
    return true;
}

 
 
 
 
bool PlayerTearGassedEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:15456 */ {
    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = playerId;                                    

    stream->readBits(&m_gasDamage, 32);
    stream->readBits(&m_field14, 32);
    stream->readBits(&m_field18, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

bool PlayerTearGassedEvent::serialize(io::BitStream* stream)
/* RECON: different 33:15349 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    stream->writeBits(&m_gasDamage, 32);
    stream->writeBits(&m_field14, 32);
    stream->writeBits(&m_field18, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
