/* RECON: partial */ #line 1 "Game/GameEvents/RankEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_RANKEVENT_H      
#define GAME_GAMEEVENTS_RANKEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class RankEvent : public GameEvent                            
{
public:
     
    
#ifndef ENUMFWD_RankEventTypes
#define ENUMFWD_RankEventTypes
enum RankEventTypes {};
#endif


    RankEvent(RankEventTypes type, unsigned int newRank,
              unsigned int field14, int playerId);
    RankEvent() : m_rankType(0), m_newRank(0), m_field14(0), m_playerId(0) /* RECON: unverified */ {}    
    virtual ~RankEvent() /* RECON: different 33:33967 33:35673 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();                             
    virtual bool executeServer(int connectionId);             
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);            

protected:
      int          m_rankType;      
      unsigned int m_newRank;       
      unsigned int m_field14;       
      int          m_playerId;
};

}  
}  

#endif  
