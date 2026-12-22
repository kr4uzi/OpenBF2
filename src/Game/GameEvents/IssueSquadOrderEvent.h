/* RECON: partial */ #line 1 "Game/GameEvents/IssueSquadOrderEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_ISSUESQUADORDEREVENT_H      
#define GAME_GAMEEVENTS_ISSUESQUADORDEREVENT_H

#include "../Common/GameEvent.h"
#include "../GameLogic/SquadManager/Squad.h"

namespace dice {
namespace hfe {

 
 

#include "enumfwd/OrderType.h"


class IssueSquadOrderEvent : public GameEvent                 
{
public:
     
     
     
    IssueSquadOrderEvent(int teamId, int squadId, SquadOrder* order, OrderType type);
    IssueSquadOrderEvent();                                   
    virtual ~IssueSquadOrderEvent() /* RECON: different 33:17009 33:65469 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();                             
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);
    virtual void logInfo(bool, int);

protected:
      unsigned char  m_teamId;
      unsigned char  m_squadId;
      unsigned char  m_orderId;
      Vec3           m_points[3];
      unsigned short m_targetNetId;
      unsigned char  m_orderType;
      bool           m_flag37;
};

}  
}  

#endif  
