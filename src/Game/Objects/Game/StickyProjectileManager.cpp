/* RECON: partial 33:2495 */ #line 1 "Game/Objects/Game/StickyProjectileManager.cpp"
 

#include "StickyProjectileManager.h"

namespace dice {
namespace hfe {
namespace world {

StickyProjectileManager* stickyProjectileManager = 0;  
StickyProjectileManager* StickyProjectileManager::m_instance = 0;

StickyProjectileManager::StickyProjectileManager()
/* RECON: unverified 33:17795 33:43579 */ {
    if (!m_instance)
        m_instance = this;
}

StickyProjectileManager::~StickyProjectileManager()
/* RECON: unverified 33:23596 33:58121 */ {
    if (m_instance == this)
        m_instance = 0;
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
