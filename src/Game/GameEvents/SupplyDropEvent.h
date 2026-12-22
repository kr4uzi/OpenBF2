/* RECON: partial */ #line 1 "Game/GameEvents/SupplyDropEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_SUPPLYDROPEVENT_H      
#define GAME_GAMEEVENTS_SUPPLYDROPEVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

class SupplyDropEvent : public GameEvent                      
{
public:
     
    SupplyDropEvent(float positionX, float positionZ, int team);
    SupplyDropEvent() : m_team(0) /* RECON: unverified */ { m_position.x = 0.0f; m_position.y = 0.0f; }
    virtual ~SupplyDropEvent() /* RECON: different 33:16086 33:58353 */ {}

    virtual int  getType() const;                             
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

     

protected:
      Vec2 m_position;
      int   m_team;
};

}  
}  

#endif  
