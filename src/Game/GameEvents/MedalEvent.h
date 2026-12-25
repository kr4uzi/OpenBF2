/* RECON: partial */ #line 1 "Game/GameEvents/MedalEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_MEDALEVENT_H      
#define GAME_GAMEEVENTS_MEDALEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

namespace world {
 
 
 

#ifndef ENUMFWD_Medal
#define ENUMFWD_Medal
enum Medal {};
#endif

}

class MedalEvent : public GameEvent                           
{
public:
     
     
    MedalEvent(world::Medal medal, int field14, int field10);
    MedalEvent() : m_medal(0), m_field10(0), m_field14(0) /* RECON: unverified */ {}     
    virtual ~MedalEvent() /* RECON: different 33:30143 33:31197 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();
    virtual bool executeServer(int connectionId);             
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      int m_medal;         
      int m_field10;
      int m_field14;
};

}  
}  

#endif  
