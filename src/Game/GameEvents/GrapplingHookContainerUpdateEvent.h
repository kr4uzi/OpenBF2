/* RECON: partial */ #line 1 "Game/GameEvents/GrapplingHookContainerUpdateEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_GRAPPLINGHOOKCONTAINERUPDATEEVENT_H      
#define GAME_GAMEEVENTS_GRAPPLINGHOOKCONTAINERUPDATEEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class GrapplingHookContainerUpdateEvent : public GameEvent    
{
public:
     
    GrapplingHookContainerUpdateEvent(int playerId, int segmentIndex, float t, float field18);
    GrapplingHookContainerUpdateEvent() /* RECON: unverified */ {}                    
    virtual ~GrapplingHookContainerUpdateEvent() /* RECON: different 33:28206 33:47850 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();
    virtual bool executeServer(int connectionId);             
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      int   m_playerId;
      int   m_segmentIndex;
      float m_t;
      float m_field18;
};

}  
}  

#endif  
