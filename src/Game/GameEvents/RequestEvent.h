/* RECON: partial */ #line 1 "Game/GameEvents/RequestEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_REQUESTEVENT_H      
#define GAME_GAMEEVENTS_REQUESTEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class RequestEvent : public GameEvent                         
{
public:
     
     
     
     
    
#ifndef ENUMFWD_RequestTypes
#define ENUMFWD_RequestTypes
enum RequestTypes {};
#endif


     
    RequestEvent(int teamId, int squadId, RequestTypes type);
    RequestEvent() /* RECON: unverified */ {}                                         
    virtual ~RequestEvent() /* RECON: different 33:40675 33:60092 */ {}

    virtual int  getType() const;                             
     
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

protected:
      int           m_requestType;    
      unsigned char m_teamId;
      unsigned char m_squadId;
};

}  
}  

#endif  
