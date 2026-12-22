/* RECON: partial 33:159 */ #line 1 "Game/GameEvents/BeginRoundEvent.cpp"
#include "BeginRoundEvent.h"

#include "../../Core/Debug.h"                     
#include "../../Core/EventManager.h"              
#include "../../IO/BitStream.h"                   
#include "../../Scene/Object/PlayerManager.h"     
#include "../IGameLogic.h"                        

namespace dice {
namespace hfe {

 
 
const int GEBeginRound = 56;

 
 
BeginRoundEvent::BeginRoundEvent(BeginRoundState state, unsigned int nextStateChangeAtTick,
                                 bool  , bool executeLocally)
    : GameEvent()
    , m_beginRoundState(static_cast<int>(state))                                  
    , m_nextStateChangeAtTick(nextStateChangeAtTick)                              
/* RECON: unverified 33:28674 33:59907 */ {
     
    if (executeLocally && world::playerManager->getLocalHumanPlayer())             
        executeClient();
}

int BeginRoundEvent::getType() const
/* RECON: different 33:11437 */ {
    return GEBeginRound;
}

 
bool BeginRoundEvent::serialize(io::BitStream* stream)
/* RECON: different 33:60638 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int state = m_beginRoundState;
    stream->writeBits(&state, 32);

    int tick = static_cast<int>(m_nextStateChangeAtTick);
    stream->writeBits(&tick, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
 
bool BeginRoundEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:24038 */ {
    int state = 0;
    stream->readBits(&state, 32);
    m_beginRoundState = state;

    int tick = 0;
    stream->readBits(&tick, 32);
    m_nextStateChangeAtTick = static_cast<unsigned int>(tick);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
 
void BeginRoundEvent::executeClient()
/* RECON: different 33:59941 */ {
    if (!gameLogic->isServer())
    {
        gameLogic->setBeginRoundState(static_cast<BeginRoundState>(m_beginRoundState));    
        gameLogic->setNextStateChangeAtTick(m_nextStateChangeAtTick);                      
    }
    eventManager->postEvent(static_cast<EventCategory>(2), 72u, 0, 0.0f);                  
}

 
 
bool BeginRoundEvent::executeServer(int)
{
    Debug(DEBUGTYPE_6, "Game/GameEvents/BeginRoundEvent.cpp", 99, "")
        << "Server shouldnt get beginroundevents from outside.";
    return true;
}

}  
}  
