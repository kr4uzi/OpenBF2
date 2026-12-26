/* RECON: partial 33:2495 */ #line 1 "Game/Objects/Game/StickyProjectileManager.cpp"
 

#include "StickyProjectileManager.h"

namespace dice {
namespace hfe {
namespace world {

StickyProjectileManager* stickyProjectileManager = 0;  
StickyProjectileManager* StickyProjectileManager::m_instance = 0;

StickyProjectileManager::StickyProjectileManager()
{
    if (!m_instance)
        m_instance = this;
}

StickyProjectileManager::~StickyProjectileManager()
{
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
static int stub_4(int*) /* RECON: stub 33:53542 */ { int a[40]; a[0] = 0; a[1] = 0; stub_4(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_4(a); } return x+y+z; }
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
