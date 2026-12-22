/* RECON: partial */ #line 1 "Game/GameEvents/GrapplingHookContainerCreateEvent.h"
 
 
 
 
 

#ifndef GAME_GAMEEVENTS_GRAPPLINGHOOKCONTAINERCREATEEVENT_H      
#define GAME_GAMEEVENTS_GRAPPLINGHOOKCONTAINERCREATEEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class GrapplingHookContainerCreateEvent : public GameEvent    
{
public:
     
    GrapplingHookContainerCreateEvent(int playerId, int ropeNetId, int field14, float field18);
    GrapplingHookContainerCreateEvent() /* RECON: unverified */ {}                    
    virtual ~GrapplingHookContainerCreateEvent() /* RECON: different 33:16205 33:22210 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();
    virtual bool executeServer(int connectionId);             
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      int   m_playerId;
      int   m_ropeNetId;
      int   m_field14;
      float m_field18;
};

}  
}  

#endif  
