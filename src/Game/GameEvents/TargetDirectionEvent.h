/* RECON: partial */ #line 1 "Game/GameEvents/TargetDirectionEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_TARGETDIRECTIONEVENT_H      
#define GAME_GAMEEVENTS_TARGETDIRECTIONEVENT_H

#include "../Common/GameEvent.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace world { class IObject; }

class TargetDirectionEvent : public GameEvent                 
{
public:
     
     
    TargetDirectionEvent(world::IObject* object, Vec3& field0C, Vec3& field18);
    TargetDirectionEvent() : m_netId(0), m_weaponIndex(0)
        /* RECON: unverified */ { m_field0C.x = m_field0C.y = m_field0C.z = 0.0f;
          m_field18.x = m_field18.y = m_field18.z = 0.0f; }
    virtual ~TargetDirectionEvent() /* RECON: different 33:31407 33:58657 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();                             
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      Vec3           m_field0C;
      Vec3           m_field18;
      unsigned short m_netId;
      unsigned char  m_weaponIndex;
};

}  
}  

#endif  
