/* RECON: partial */ #line 1 "Game/GameEvents/CommanderEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_COMMANDEREVENT_H      
#define GAME_GAMEEVENTS_COMMANDEREVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class CommanderEvent : public GameEvent                       
{
public:
     
    
#ifndef ENUMDEF_CommanderEventTypes
#define ENUMDEF_CommanderEventTypes
enum CommanderEventTypes
    {
        CESoldierView  = 6,
        CEOverheadView = 7
    };
#endif


     
     
    CommanderEvent(CommanderEventTypes type, int teamId, int playerId);
    CommanderEvent() : m_commanderEventId(0), m_teamId(0), m_playerId(0) /* RECON: unverified */ {}
    virtual ~CommanderEvent() /* RECON: different 33:41195 33:46956 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      int           m_commanderEventId;
      unsigned char m_teamId;
       
      short         m_playerId;
};

}  
}  

#endif  
