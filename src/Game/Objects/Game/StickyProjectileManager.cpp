#line 1 "Game/Objects/Game/StickyProjectileManager.cpp"
 

#include "StickyProjectileManager.h"

namespace dice {
namespace hfe {
namespace world {

StickyProjectileManager* stickyProjectileManager = 0;  

StickyProjectileManager::StickyProjectileManager()
{
    if (!stickyProjectileManager)
        stickyProjectileManager = this;
}

StickyProjectileManager::~StickyProjectileManager()
{
    if (stickyProjectileManager == this)
        stickyProjectileManager = 0;
}

 
 
 
void StickyProjectileManager::addStickyProjectile(GenericProjectile* projectile)
{
    m_projectiles.insert(projectile);
}

void StickyProjectileManager::removeStickyProjectile(GenericProjectile* projectile)
{
    m_projectiles.erase(projectile);
}

const std::set<GenericProjectile*>& StickyProjectileManager::getAllStickyProjectiles() const
{
    return m_projectiles;
}

void StickyProjectileManager::reset()
{
    m_projectiles.clear();
}

}  
}  
}  
