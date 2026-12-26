/* RECON: partial */ #line 1 "Game/GameEvents/KilledByEvent.h"
 
 
 

#ifndef GAME_GAMEEVENTS_KILLEDBYEVENT_H      
#define GAME_GAMEEVENTS_KILLEDBYEVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

 
 
struct KilledByData                                           
{
      unsigned char  killerPlayerId;
      unsigned char  victimPlayerId;
      bool           isKillerPlayerAlive;
       
      unsigned short field04;                   
                                                          
       
      unsigned int   vehicleTemplateId;         
      unsigned int   someObjTemplateId;         
                                                          
      Vec3           lastHitDirection;
      unsigned char  lastHitBoneIndex;
};

class KilledByEvent : public GameEvent                        
{
public:
    typedef dice::hfe::KilledByData KilledByData;             

    KilledByEvent();                                          
     
     
    explicit KilledByEvent(const KilledByData& data) : GameEvent(), m_data(data) /* RECON: unverified */ {}
    virtual ~KilledByEvent() /* RECON: different 33:12103 33:61096 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();
    virtual bool executeServer(int connectionId);             
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      KilledByData m_data;
};

}  
}  

#endif  
