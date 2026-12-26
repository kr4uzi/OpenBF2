/* RECON: partial */ #line 1 "Game/GameEvents/DestroyPlayerEvent.h"
 

#ifndef GAME_GAMEEVENTS_DESTROYPLAYEREVENT_H      
#define GAME_GAMEEVENTS_DESTROYPLAYEREVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class DestroyPlayerEvent : public GameEvent                   
{
public:
    explicit DestroyPlayerEvent(int playerId);                
    DestroyPlayerEvent() : m_playerId(0) /* RECON: unverified */ {}                   
    virtual ~DestroyPlayerEvent() /* RECON: different 33:43956 33:49205 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

     

protected:
      unsigned char m_playerId;
};

}  
}  

#endif  
