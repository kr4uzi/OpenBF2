/* RECON: partial */ #line 1 "Game/GameEvents/CreatePlayerEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_CREATEPLAYEREVENT_H      
#define GAME_GAMEEVENTS_CREATEPLAYEREVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

namespace world { class IPlayer; }

class CreatePlayerEvent : public GameEvent                   
{
public:
     
    CreatePlayerEvent();

    CreatePlayerEvent(world::IPlayer* player, bool isRemote);
    virtual ~CreatePlayerEvent() /* RECON: different 33:37010 33:38558 */ {}

    virtual int  getType() const;                            

    virtual void logInfo(bool, int) const;
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);
    virtual void executeClient();

protected:
      unsigned char  m_teamId;
      unsigned char  m_spawnGroupId;
      bool           m_isRemote;
      bool           m_isAIPlayer;
      char           m_playerName[32];
      unsigned char  m_playerId;
      unsigned char  m_pad31;               
      unsigned short m_playerNetId;
      unsigned short m_word34;              
      unsigned short m_pad36;               
};

}  
}  

#endif  
