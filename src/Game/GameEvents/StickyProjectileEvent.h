/* RECON: partial */ #line 1 "Game/GameEvents/StickyProjectileEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_STICKYPROJECTILEEVENT_H      
#define GAME_GAMEEVENTS_STICKYPROJECTILEEVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Mat4.h"

namespace dice {
namespace hfe {
namespace world { class GenericProjectile; class IObject; }

class StickyProjectileEvent : public GameEvent                
{
public:
     
     
    StickyProjectileEvent(world::GenericProjectile* projectile, world::IObject* target,
                          const Mat4& transform);
    StickyProjectileEvent();                                  
    virtual ~StickyProjectileEvent() /* RECON: different 33:17455 33:65793 */ {}

    virtual int  getType() const;                             
    virtual void logInfo(bool, int);                          
    virtual void executeClient();
    virtual bool executeServer(int connectionId);             
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      Mat4           m_transform;
      unsigned short m_projectileNetId;
      unsigned short m_targetNetId;
      unsigned char  m_targetNetIdCount;    
      unsigned char  m_playerId;            
      unsigned char  m_childIndex;          
};

}  
}  

#endif  
