#line 1 "Game/Objects/Fx/IExplosionEffect.h"
 
 
 
 

#ifndef GAME_OBJECTS_FX_IEXPLOSIONEFFECT_H      
#define GAME_OBJECTS_FX_IEXPLOSIONEFFECT_H

namespace dice {
namespace hfe {
namespace world {

class IPlayer;
class IProjectileObject;

class IExplosionEffect
{
public:
    virtual void handleImmediateEffect(IPlayer* causedBy,
                                       const IProjectileObject* projectile) = 0;    
    virtual void handlePersistentEffect(IPlayer* player) = 0;                       
    virtual bool updateAndCull(float deltaTime) = 0;                                
    virtual ~IExplosionEffect() {}                                                  
};

}  
}  
}  

#endif  
