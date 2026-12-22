/* RECON: partial */ #line 1 "Game/GameEvents/UpdateTriggerEvent.h"
 
 
 
 
 

#ifndef GAME_GAMEEVENTS_UPDATETRIGGEREVENT_H      
#define GAME_GAMEEVENTS_UPDATETRIGGEREVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

class UpdateTriggerEvent : public GameEvent                   
{
public:
     
     
    UpdateTriggerEvent(unsigned int field0C, const Vec3& min, const Vec3& max,
                       int discarded1, int discarded2);
    UpdateTriggerEvent();                                     
    virtual ~UpdateTriggerEvent() /* RECON: different 33:30707 33:38307 */ {}

    virtual int  getType() const;                             
    virtual void logInfo(bool, int);                          
    virtual void eventReceivedByRemote(void* node);
    virtual void executeClient();                             
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

     

protected:
      unsigned int   m_field0C;
      unsigned short m_netId;
       
      Vec3           m_min;
      Vec3           m_max;
      int            m_field2C;
      int            m_field30;
      int            m_field34;     
};

}  
}  

#endif  
