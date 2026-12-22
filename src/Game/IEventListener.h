/* RECON: partial */ #line 1 "Game/IEventListener.h"
 
 
 
 

#ifndef GAME_IEVENTLISTENER_H        
#define GAME_IEVENTLISTENER_H

namespace dice {
namespace hfe {

 
 
 

#ifndef ENUMDEF_EventCategory
#define ENUMDEF_EventCategory
enum EventCategory {                                
    ECGameLogic = 0,
    ECGame      = 1,
    ECHud       = 2,     
    ECAI        = 3,
     
    ECSound     = 4,
    ECCore      = 5,
    ECNetwork   = 6,
     
    ECEditor    = 8,
    ECPhysics   = 9
};
#endif


class EventNode;     

 
class IEventListener
{
public:
    virtual void handleEvent(EventCategory category,
                             unsigned int  id,
                             EventNode*    node,
                             void*         userData) = 0;

     
protected:
    ~IEventListener() /* RECON: unverified */ {}
};

}  
}  

#endif
