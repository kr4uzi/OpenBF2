#line 1 "Game/GameLogic/GameLogicDamage.h"
 
 
 
 

#ifndef GAME_GAMELOGIC_GAMELOGICDAMAGE_H      
#define GAME_GAMELOGIC_GAMELOGICDAMAGE_H

#include <list>

#include "../../Core/WeakPtr.h"
#include "../../Math/Vec3.h"
#include "../GameEvents/KilledByEvent.h"          

namespace dice {
namespace hfe {
namespace world {

class IObject;
class IPlayer;
class IArmorGLComp;

 
 
 
 
void fillKilledByData(KilledByData& data, IPlayer* killer, IPlayer* victim, IObject* weapon,
                      IObject* vehicle, IArmorGLComp* armor, int material, bool vehicleKill);

class GameLogicDamage
{
public:
     
     
    static float calcDamage(IObject* object, float damage, int team, bool splash,
                            bool noFriendlyFireMod);

     
    static void serverGiveDamage(IObject* object, float damage, IPlayer* attacker,
                                 std::list<WeakPtr<IPlayer> >* assistList, IObject* sourceObject,
                                 int team, IObject* weapon, IObject* vehicle, Vec3 position,
                                 Vec3 direction, int material, bool lastDamageType, bool unused,
                                 bool canTK, bool vehicleKill);
};

}  
}  
}  

#endif  
