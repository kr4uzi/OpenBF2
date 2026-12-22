/* RECON: partial */ #line 1 "Game/Main/StatusMonitorImpl.h"
 
 
 
#ifndef DICE_HFE_GAME_MAIN_STATUSMONITORIMPL_H
#define DICE_HFE_GAME_MAIN_STATUSMONITORIMPL_H

#include <string>

namespace dice {
namespace hfe {

class StatusMonitorImpl
{
public:
     
 
    virtual ~StatusMonitorImpl() /* RECON: unverified */ {}

     
     
     
    virtual bool shouldUpdate(bool duringLoad) = 0;

    virtual void clearScreen() = 0;

     
     
     
     
    virtual void getDimensions(int& width, int& height) = 0;

     
     
    virtual void outputString(int x, int y, const std::string& text) = 0;

    virtual void flushToScreen() = 0;

     
     
    static StatusMonitorImpl* createInstance();
};

}  
}  

#endif
