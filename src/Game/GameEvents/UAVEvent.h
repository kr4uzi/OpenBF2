/* RECON: partial */ #line 1 "Game/GameEvents/UAVEvent.h"
 
 
 

#ifndef GAME_GAMEEVENTS_UAVEVENT_H      
#define GAME_GAMEEVENTS_UAVEVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

class UAVEvent : public GameEvent                             
{
public:
     
    UAVEvent(float positionX, float positionZ, int team, bool isScan);
#if !DEDICATED
     
    UAVEvent(int team, Vec2 position, bool isScan);
#endif
    UAVEvent() : m_positionX(0.0f), m_positionZ(0.0f), m_team(0), m_isScan(false) /* RECON: unverified */ {}
    virtual ~UAVEvent() /* RECON: different 33:35870 33:52264 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();                             
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      float         m_positionX;
      float         m_positionZ;
      unsigned char m_team;
      bool          m_isScan;
};

}  
}  

#endif  
