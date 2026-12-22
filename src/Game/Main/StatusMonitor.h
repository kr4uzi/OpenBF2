#line 1 "Game/Main/StatusMonitor.h"
 
 
 
#ifndef DICE_HFE_GAME_MAIN_STATUSMONITOR_H
#define DICE_HFE_GAME_MAIN_STATUSMONITOR_H

namespace dice {
namespace hfe {

class StatusMonitorImpl;

class StatusMonitor
{
public:
    StatusMonitor();
    ~StatusMonitor();

     
     
     
    void update(bool duringLoad);

private:
    StatusMonitorImpl* m_impl;       
};

}  
}  

#endif
