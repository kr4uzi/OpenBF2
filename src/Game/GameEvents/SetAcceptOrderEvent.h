/* RECON: partial */ #line 1 "Game/GameEvents/SetAcceptOrderEvent.h"
 
 
 

#ifndef GAME_GAMEEVENTS_SETACCEPTORDEREVENT_H      
#define GAME_GAMEEVENTS_SETACCEPTORDEREVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

 
 

#include "enumfwd/OrderType.h"
             

#ifndef ENUMFWD_SquadOrderType
#define ENUMFWD_SquadOrderType
enum SquadOrderType {};
#endif
        

class SetAcceptOrderEvent : public GameEvent                  
{
public:
    SetAcceptOrderEvent(int team, int squadId, bool isAccepted,
                        OrderType orderType, SquadOrderType squadOrderType);
    SetAcceptOrderEvent()
        : m_team(0), m_squadId(0), m_isAccepted(false)
        , m_orderType(0), m_squadOrderType(0) /* RECON: unverified */ {}              
    virtual ~SetAcceptOrderEvent() /* RECON: different 33:33197 33:59955 */ {}

    virtual int  getType() const;                             
    virtual void logInfo(bool, int);                          
    virtual void executeClient();
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      unsigned char m_team;
      unsigned char m_squadId;
      bool          m_isAccepted;
      unsigned char m_orderType;
      unsigned char m_squadOrderType;
};

}  
}  

#endif  
