/* RECON: partial */ #line 1 "Game/GameEvents/SpottedEvent.h"
 
 
 
 
 

#ifndef GAME_GAMEEVENTS_SPOTTEDEVENT_H      
#define GAME_GAMEEVENTS_SPOTTEDEVENT_H

#include "../Common/GameEvent.h"
#include "../IGame.h"                       
#include "../../Math/Vec3.h"                

namespace dice {
namespace hfe {

class SpottedEvent : public GameEvent                         
{
public:
     
     
    SpottedEvent();

    virtual ~SpottedEvent() /* RECON: different 33:10433 33:59806 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();                             
    virtual bool executeServer(int connectionId);             
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

     
     
      unsigned short     m_spotterVehicleNetId;
      unsigned short     m_targetNetId;
      unsigned char      m_team;           
      Vec2               m_position;       
      world::VehicleType m_vehicleType;
      int                m_hudEventId;     
};

}  
}  

#endif  
