/* RECON: partial */ #line 1 "Game/GameEvents/SetSquadLeaderEvent.h"
 
 

#ifndef GAME_GAMEEVENTS_SETSQUADLEADEREVENT_H      
#define GAME_GAMEEVENTS_SETSQUADLEADEREVENT_H

#include "JoinSquadEvent.h"

namespace dice {
namespace hfe {

class SetSquadLeaderEvent : public JoinSquadEvent             
{
public:
     
    SetSquadLeaderEvent(int team, int playerId, int squadId)
        : JoinSquadEvent(team, playerId, squadId) /* RECON: unverified */ {}
    SetSquadLeaderEvent() /* RECON: unverified */ {}                                  
    virtual ~SetSquadLeaderEvent() /* RECON: different 33:23155 33:54916 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();
    virtual bool executeServer(int connectionId);

     
     
     
};

}  
}  

#endif  
