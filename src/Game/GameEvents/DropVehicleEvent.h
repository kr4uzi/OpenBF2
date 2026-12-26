/* RECON: partial */ #line 1 "Game/GameEvents/DropVehicleEvent.h"
 
 
 

#ifndef GAME_GAMEEVENTS_DROPVEHICLEEVENT_H      
#define GAME_GAMEEVENTS_DROPVEHICLEEVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

class DropVehicleEvent : public GameEvent                     
{
public:
     
    DropVehicleEvent(float positionX, float positionZ, int team, bool field15);
     
    DropVehicleEvent(int team, Vec2 position);
    DropVehicleEvent()
        : m_positionX(0.0f), m_positionZ(0.0f), m_team(0), m_field15(false) /* RECON: unverified */ {}
    virtual ~DropVehicleEvent() /* RECON: different 33:15414 33:20791 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();                             
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      float         m_positionX;
      float         m_positionZ;
      unsigned char m_team;
      bool          m_field15;
};

}  
}  

#endif  
