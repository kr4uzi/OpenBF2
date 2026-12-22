#line 1 "Game/GameLogic/SquadManager/SquadOrder.h"
 
 
 
#ifndef GAME_GAMELOGIC_SQUADMANAGER_SQUADORDER_H
#define GAME_GAMELOGIC_SQUADMANAGER_SQUADORDER_H
#include "../../../Math/Vec3.h"
namespace dice { namespace hfe {
struct SquadOrder {
    int orderId;                   
    unsigned short targetNetId;    
    Vec3 points[3];                
    bool flag2C;                   
};
} }
#endif
