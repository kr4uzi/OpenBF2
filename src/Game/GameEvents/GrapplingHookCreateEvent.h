/* RECON: partial */ #line 1 "Game/GameEvents/GrapplingHookCreateEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_GRAPPLINGHOOKCREATEEVENT_H      
#define GAME_GAMEEVENTS_GRAPPLINGHOOKCREATEEVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

class GrapplingHookCreateEvent : public GameEvent             
{
public:
     
    GrapplingHookCreateEvent(unsigned short ropeNetId, int playerId, float field14,
                             Vec3 fieldA, Vec3 fieldB);
    GrapplingHookCreateEvent();                               
    virtual ~GrapplingHookCreateEvent() /* RECON: different 33:32153 33:37578 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();
    virtual bool executeServer(int connectionId);             
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned short m_ropeNetId;    
      int            m_playerId;     
      float          m_field14;      
      Vec3           m_fieldA;
      Vec3           m_fieldB;
};

}  
}  

#endif  
