/* RECON: partial */ #line 1 "Game/GameEvents/ChallengeResponseEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_CHALLENGERESPONSEEVENT_H      
#define GAME_GAMEEVENTS_CHALLENGERESPONSEEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class ChallengeResponseEvent : public GameEvent               
{
public:
    enum { RESPONSE_SIZE = 73 };

     
     
    ChallengeResponseEvent(char* response, unsigned int field58);
    ChallengeResponseEvent();                                 
    virtual ~ChallengeResponseEvent() /* RECON: different 33:36876 33:49206 */ {}

    virtual int  getType() const;                             
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

     

     
     
    friend class GameServer;

     
     
     
    friend class GameClient;

protected:
      unsigned char m_response[RESPONSE_SIZE];
       
      unsigned int  m_field58;
      unsigned int  m_netVersion;
      int           m_gameId;
};

}  
}  

#endif  
