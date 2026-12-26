/* RECON: partial */ #line 1 "Game/GameEvents/GrapplingHookUpdateEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_GRAPPLINGHOOKUPDATEEVENT_H      
#define GAME_GAMEEVENTS_GRAPPLINGHOOKUPDATEEVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

class GrapplingHookUpdateEvent : public GameEvent             
{
public:
    GrapplingHookUpdateEvent();                               
    virtual ~GrapplingHookUpdateEvent() /* RECON: different 33:14685 33:56296 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();
    virtual bool executeServer(int connectionId);             
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

     
      unsigned short m_ropeNetId;
      unsigned char  m_segmentIndex;
      Vec3           m_start;
      Vec3           m_end;
      bool           m_flag28;
};

}  
}  

#endif  
