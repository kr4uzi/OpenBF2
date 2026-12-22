/* RECON: partial */ #line 1 "Game/GameEvents/MissileInitEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_MISSILEINITEVENT_H      
#define GAME_GAMEEVENTS_MISSILEINITEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class MissileInitEvent : public GameEvent                     
{
public:
     
    MissileInitEvent(unsigned short projectileNetId, int playerId, int weaponSlot,
                     bool useDefaultVehicle);
    MissileInitEvent() /* RECON: unverified */ {}                                     
    virtual ~MissileInitEvent() /* RECON: different 33:15540 33:32161 */ {}

    virtual int  getType() const;                             
    virtual void logInfo(bool, int);                          
    virtual void executeClient();
    virtual bool executeServer(int connectionId);             
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned short m_projectileNetId;
      unsigned char  m_playerId;
      unsigned char  m_weaponSlot;
      bool           m_useDefaultVehicle;    
};

}  
}  

#endif  
