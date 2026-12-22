/* RECON: partial 33:2495 */ #line 1 "Game/Objects/Game/StickyProjectileManager.cpp"
 

#include "StickyProjectileManager.h"

namespace dice {
namespace hfe {
namespace world {

StickyProjectileManager* stickyProjectileManager = 0;  

StickyProjectileManager::StickyProjectileManager()
/* RECON: different 33:17795 33:43579 */ {
    if (!stickyProjectileManager)
        stickyProjectileManager = this;
}

StickyProjectileManager::~StickyProjectileManager()
/* RECON: different 33:23596 33:58121 */ {
    if (stickyProjectileManager == this)
        stickyProjectileManager = 0;
}

 
 
 
void StickyProjectileManager::addStickyProjectile(GenericProjectile* projectile)
{
    m_projectiles.insert(projectile);
}

void StickyProjectileManager::removeStickyProjectile(GenericProjectile* projectile)
/* RECON: different 33:53542 */ {
    m_projectiles.erase(projectile);
}

const std::set<GenericProjectile*>& StickyProjectileManager::getAllStickyProjectiles() const
{
    return m_projectiles;
}

void StickyProjectileManager::reset()
/* RECON: different 33:28581 */ {
    m_projectiles.clear();
}

}  
}  
}  
