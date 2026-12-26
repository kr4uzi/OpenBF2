/* RECON: partial */ #line 1 "Game/GameEvents/GrapplingHookContainerDetachEvent.h"
 
 
 

#ifndef GAME_GAMEEVENTS_GRAPPLINGHOOKCONTAINERDETACHEVENT_H      
#define GAME_GAMEEVENTS_GRAPPLINGHOOKCONTAINERDETACHEVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

class GrapplingHookContainerDetachEvent : public GameEvent    
{
public:
     
    GrapplingHookContainerDetachEvent(int playerId, const Vec3& position);
    GrapplingHookContainerDetachEvent();                      
    virtual ~GrapplingHookContainerDetachEvent() /* RECON: different 33:39001 33:66554 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      int  m_playerId;      
      Vec3 m_position;
};

}  
}  

#endif  
