/* RECON: partial */ #line 1 "Game/GameEvents/VoipSessionEvent.h"
 
 

#ifndef GAME_GAMEEVENTS_VOIPSESSIONEVENT_H      
#define GAME_GAMEEVENTS_VOIPSESSIONEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class VoipSessionEvent : public GameEvent                    
{
public:
     
    explicit VoipSessionEvent(int sessionId);

     
    VoipSessionEvent() /* RECON: unverified */ {}
    virtual ~VoipSessionEvent() /* RECON: unverified */ {}

    virtual int  getType() const;                            

    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);
    virtual void executeClient();
    virtual bool executeServer(int connectionId);

protected:
      unsigned short m_sessionId;
};

}  
}  

#endif  
