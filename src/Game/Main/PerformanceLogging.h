/* RECON: partial */ #line 1 "Game/Main/PerformanceLogging.h"
 
 
#ifndef GAME_MAIN_PERFORMANCELOGGING_H
#define GAME_MAIN_PERFORMANCELOGGING_H

#include "../IEventListener.h"

namespace dice {
namespace hfe {

 
 
 
 
 
 
 
 
class PerformanceLogging : public IEventListener
{
public:
     
    virtual void handleEvent(EventCategory, unsigned int, EventNode*, void*) /* RECON: unverified */ {}
};

}  
}  

#endif  
