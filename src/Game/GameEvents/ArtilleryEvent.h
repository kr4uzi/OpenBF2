/* RECON: partial */ #line 1 "Game/GameEvents/ArtilleryEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_ARTILLERYEVENT_H      
#define GAME_GAMEEVENTS_ARTILLERYEVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Vec3.h"                  

namespace dice {
namespace hfe {

class ArtilleryEvent : public GameEvent                       
{
public:
     
     
     
     
    static const int ArtilleryTypeRequestFire = 1;            
    static const int ArtilleryTypeDidFire     = 2;            

     
    ArtilleryEvent();
#if !DEDICATED
     
     
     
    ArtilleryEvent(int team, Vec2 target, unsigned int unusedWord);
#endif

    virtual ~ArtilleryEvent() /* RECON: different 33:43106 33:43175 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();                             
    virtual bool executeServer(int connectionId);             
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

      Vec2           m_target;          
      unsigned char  m_team;            
      int            m_fireTick;
      int            m_artilleryType;
      unsigned short m_weaponNetId;
};

}  
}  

#endif  
