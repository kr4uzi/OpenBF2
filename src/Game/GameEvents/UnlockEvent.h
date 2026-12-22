/* RECON: partial */ #line 1 "Game/GameEvents/UnlockEvent.h"
 
 
 

#ifndef GAME_GAMEEVENTS_UNLOCKEVENT_H      
#define GAME_GAMEEVENTS_UNLOCKEVENT_H

#include <map>

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class UnlockEvent : public GameEvent                          
{
public:
     
    
#ifndef ENUMFWD_UnlockEventTypes
#define ENUMFWD_UnlockEventTypes
enum UnlockEventTypes {};
#endif


     
     
    UnlockEvent(UnlockEventTypes type, int playerId,
                std::map<int, int>* unlocks);
    UnlockEvent();                                            
    virtual ~UnlockEvent() /* RECON: different 33:36606 33:66364 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();
    virtual bool executeServer(int connectionId);             
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      int m_unlockType;         
      int m_playerId;
      int m_unlocks[2][7];      
};

}  
}  

#endif  
