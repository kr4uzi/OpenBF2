#line 1 "Game/Objects/Game/StickyProjectileManager.h"
 
 
 

#ifndef GAME_OBJECTS_GAME_STICKYPROJECTILEMANAGER_H
#define GAME_OBJECTS_GAME_STICKYPROJECTILEMANAGER_H

#include <set>

namespace dice {
namespace hfe {
namespace world {

class GenericProjectile;

class StickyProjectileManager
{
public:
    StickyProjectileManager();
    ~StickyProjectileManager();

     
     
    void addStickyProjectile(GenericProjectile* projectile);
    void removeStickyProjectile(GenericProjectile* projectile);
    const std::set<GenericProjectile*>& getAllStickyProjectiles() const;
    void reset();

    static StickyProjectileManager* m_instance;

private:
    std::set<GenericProjectile*> m_projectiles;
};

extern StickyProjectileManager* stickyProjectileManager;

}  
}  
}  

#endif  
