/* RECON: partial */ #line 1 "Game/GameEvents/FixPlayerTeamEvent.h"
 
 
 

#ifndef GAME_GAMEEVENTS_FIXPLAYERTEAMEVENT_H      
#define GAME_GAMEEVENTS_FIXPLAYERTEAMEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {
namespace world { class IPlayer; }

class FixPlayerTeamEvent : public GameEvent                   
{
public:
     
     
    FixPlayerTeamEvent(world::IPlayer* localPlayer, world::IPlayer* player);
     
    FixPlayerTeamEvent() /* RECON: unverified */ {}
    virtual ~FixPlayerTeamEvent() /* RECON: different 33:11256 33:16794 */ {}

    virtual int  getType() const;                             
    virtual void logInfo(bool, int);                          
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned char m_playerTeamId;
      unsigned char m_localPlayerTeamId;
      unsigned char m_playerId;
      unsigned char m_localPlayerId;
};

}  
}  

#endif  
