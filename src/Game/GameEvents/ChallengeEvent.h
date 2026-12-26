/* RECON: partial */ #line 1 "Game/GameEvents/ChallengeEvent.h"
 
 
 

#ifndef GAME_GAMEEVENTS_CHALLENGEEVENT_H      
#define GAME_GAMEEVENTS_CHALLENGEEVENT_H

#include <string>

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class ChallengeEvent : public GameEvent                       
{
public:
    enum { CHALLENGE_SIZE = 10, MOD_NAME_BUFFER_SIZE = 16, MAX_MOD_NAME_LENGTH = 15 };

     
     
     
    ChallengeEvent(const char* challengeString, const std::string& modName);
    ChallengeEvent();                                         
    virtual ~ChallengeEvent() /* RECON: different 33:11895 33:31511 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

     
    friend class GameClient;

protected:
      char          m_challengeString[CHALLENGE_SIZE + 1];
      char          m_modName[MOD_NAME_BUFFER_SIZE];
      unsigned char m_modNameLength;
};

}  
}  

#endif  
