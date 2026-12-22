/* RECON: partial */ #line 1 "Game/GameEvents/BeginRoundEvent.h"
 
 
 

#ifndef GAME_GAMEEVENTS_BEGINROUNDEVENT_H      
#define GAME_GAMEEVENTS_BEGINROUNDEVENT_H

#include "../Common/GameEvent.h"
#include "../IGameLogic.h"                     

namespace dice {
namespace hfe {

class BeginRoundEvent : public GameEvent                     
{
public:
     
     
    BeginRoundEvent(BeginRoundState state, unsigned int nextStateChangeAtTick,
                    bool noVehicles, bool executeLocally);

     
    BeginRoundEvent() /* RECON: unverified */ {}
    virtual ~BeginRoundEvent() /* RECON: different 33:30641 33:35882 */ {}

    virtual int  getType() const;                            
    virtual void executeClient();
    virtual bool executeServer(int connectionId);            
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      int          m_beginRoundState;
      unsigned int m_nextStateChangeAtTick;
};

}  
}  

#endif  
