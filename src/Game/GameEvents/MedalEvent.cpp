/* RECON: partial 33:379 */ #line 1 "Game/GameEvents/MedalEvent.cpp"
#include "MedalEvent.h"

#include "../IGame.h"                             
#include "../IGameLogic.h"                        
#include "../../Core/EventManager.h"              
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   
#include "../../Scene/Object/PlayerManager.h"     

namespace dice {
namespace hfe {

extern const int GEMedal;

namespace {

 
const unsigned int NOTIFY_MEDAL = 0x27u;

 
 
struct MedalNotification
{
    int field14;
    int medal;
    int field10;
};
}  

 
MedalEvent::MedalEvent(world::Medal medal, int field14, int field10)
    : GameEvent()
    , m_medal(static_cast<int>(medal))                        
    , m_field10(field10)                                      
    , m_field14(field14)                                      
/* RECON: unverified 33:28448 33:60177 */ {
     
     
    if (gameLogic->isServer() && world::playerManager->getLocalHumanPlayer())    
        executeClient();
}

int MedalEvent::getType() const
{
    return GEMedal;
}

 
 
void MedalEvent::executeClient()
/* RECON: different 33:55100 */ {
    MedalNotification notification;
    notification.medal   = m_medal;
    notification.field10 = m_field10;
    notification.field14 = m_field14;

    eventManager->postEvent(ECHud, NOTIFY_MEDAL, &notification, 0.0f);    
}

 
 
bool MedalEvent::executeServer(int  )
/* RECON: unverified 33:30349 */ {
    return game->queryInterface(IID_IGameServer) != 0;
}

 
bool MedalEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:32807 */ {
    m_medal   = stream->readUnsigned(32);
    m_field14 = stream->readUnsigned(8);
    m_field10 = stream->readUnsigned(4);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
}

 
bool MedalEvent::serialize(io::BitStream* stream)
/* RECON: different 33:61851 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int medal = m_medal;
    stream->writeBits(&medal, 32);

    int field14 = m_field14;
    stream->writeBits(&field14, 8);

    int field10 = m_field10;
    stream->writeBits(&field10, 4);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
