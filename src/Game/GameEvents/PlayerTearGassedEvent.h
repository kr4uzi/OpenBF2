/* RECON: partial */ #line 1 "Game/GameEvents/PlayerTearGassedEvent.h"
 
 
 

#ifndef GAME_GAMEEVENTS_PLAYERTEARGASSEDEVENT_H      
#define GAME_GAMEEVENTS_PLAYERTEARGASSEDEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class PlayerTearGassedEvent : public GameEvent                
{
public:
     
    PlayerTearGassedEvent(int playerId, float gasDamage, float f14, float f18);
    PlayerTearGassedEvent()
        : m_playerId(0), m_gasDamage(0.0f), m_field14(0.0f), m_field18(0.0f) /* RECON: unverified */ {}
    virtual ~PlayerTearGassedEvent() /* RECON: different 33:12776 33:20979 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();                             
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      int   m_playerId;
      float m_gasDamage;
      float m_field14;
      float m_field18;
};

}  
}  

#endif  
