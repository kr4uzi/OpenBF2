/* RECON: partial */ #line 1 "Game/GameEvents/SetNightVisionEvent.h"
 
 

#ifndef GAME_GAMEEVENTS_SETNIGHTVISIONEVENT_H      
#define GAME_GAMEEVENTS_SETNIGHTVISIONEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class SetNightVisionEvent : public GameEvent                  
{
public:
    SetNightVisionEvent(int playerId, bool nightVision);
    SetNightVisionEvent() : m_playerId(0), m_nightVision(false) /* RECON: unverified */ {}    
    virtual ~SetNightVisionEvent() /* RECON: different 33:26990 33:36753 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();                             
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      int  m_playerId;
      bool m_nightVision;
};

}  
}  

#endif  
