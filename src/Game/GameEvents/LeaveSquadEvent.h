/* RECON: partial */ #line 1 "Game/GameEvents/LeaveSquadEvent.h"
 
 
 

#ifndef GAME_GAMEEVENTS_LEAVESQUADEVENT_H      
#define GAME_GAMEEVENTS_LEAVESQUADEVENT_H

#include "JoinSquadEvent.h"

namespace dice {
namespace hfe {

class LeaveSquadEvent : public JoinSquadEvent                 
{
public:
     
    LeaveSquadEvent(int team, int playerId, int squadId, bool clearInvite);
    LeaveSquadEvent() : m_clearInvite(false) /* RECON: unverified */ {}               
    virtual ~LeaveSquadEvent() /* RECON: different 33:16236 33:65121 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();                             
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      bool m_clearInvite;
};

}  
}  

#endif  
