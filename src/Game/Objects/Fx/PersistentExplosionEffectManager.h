#line 1 "Game/Objects/Fx/PersistentExplosionEffectManager.h"
 
 
 
 

#ifndef GAME_OBJECTS_FX_PERSISTENTEXPLOSIONEFFECTMANAGER_H      
#define GAME_OBJECTS_FX_PERSISTENTEXPLOSIONEFFECTMANAGER_H

#include <list>

 
 
#include "../../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace world {

class IExplosionEffect;
class IObject;
class IPlayer;
class IProjectileObject;

class CPersistentExplosionEffectManager
{
public:
    CPersistentExplosionEffectManager();
    ~CPersistentExplosionEffectManager();

     
     
     
    void handleExplosionEffect(IPlayer* causedBy, const Vec3& position, const IObject* projectile);

     
     
     
    void handleObject(IPlayer* player);

     
     
    void updateExplosionEffects(float deltaTime);

    void killAllEffects();

    IExplosionEffect* createExplosionEffect(const Vec3& position,
                                           const IProjectileObject* projectile);

    bool isObjectAffected(const IPlayer* player) const;    

private:
    template<class Effect>
    IExplosionEffect* initExplosionEffect(const Vec3&, const IProjectileObject*);
      std::list<IExplosionEffect*> m_effects;    
};

 
 
 
 
extern bool  blindingLightDamageShow;     
extern float blindingLightDamageAlpha;    

 
 
extern CPersistentExplosionEffectManager* g_pPersistentExplosionEffectManager;

}  
}  
}  

#endif  
