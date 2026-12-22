#line 1 "Game/Objects/Fx/CObjectTickManager.h"
 
#ifndef BF2_COBJECTTICKMANAGER_H
#define BF2_COBJECTTICKMANAGER_H
#include <list>
namespace dice { namespace hfe { namespace world {
class IPlayer;
class CObjectTickManager
{
public:
    struct SObjectTick
    {
        IPlayer* player;
         
         
        float tick;
    };
    void add(IPlayer* player);
     
     
    std::list<SObjectTick> ticks;
};
} } }
#endif
