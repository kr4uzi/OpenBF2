/* RECON: partial */ #line 1 "Game/GameEvents/JoinSquadEvent.h"
 
 
 

#ifndef GAME_GAMEEVENTS_JOINSQUADEVENT_H      
#define GAME_GAMEEVENTS_JOINSQUADEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class JoinSquadEvent : public GameEvent                      
{
public:
     
    JoinSquadEvent(int team, int playerId, int squadId);
    JoinSquadEvent() : m_team(0), m_playerId(0), m_squadId(0) /* RECON: unverified */ {}    
    virtual ~JoinSquadEvent() /* RECON: different 33:11663 33:60148 */ {}

    virtual int  getType() const;                            
    virtual void executeClient();                            
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned char m_team;
      unsigned char m_playerId;
      unsigned char m_squadId;
};

}  
}  

#endif  
