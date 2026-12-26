/* RECON: partial */ #line 1 "Game/GameEvents/InviteEvent.h"
 
 
 

#ifndef GAME_GAMEEVENTS_INVITEEVENT_H      
#define GAME_GAMEEVENTS_INVITEEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class InviteEvent : public GameEvent                          
{
public:
     
     
    InviteEvent(int team, int playerId, int squadId, bool invited);
    InviteEvent() : m_team(0), m_playerId(0), m_squadId(0), m_invited(false) /* RECON: unverified */ {}
    virtual ~InviteEvent() /* RECON: different 33:10742 33:60520 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();                             
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned char m_team;
      unsigned char m_playerId;
      unsigned char m_squadId;
      bool          m_invited;
};

}  
}  

#endif  
