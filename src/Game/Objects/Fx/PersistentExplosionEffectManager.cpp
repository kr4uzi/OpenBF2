/* RECON: partial 33:1017 */ #line 1 "Game/Objects/Fx/PersistentExplosionEffectManager.cpp"
 
#include <iostream>
#include "PersistentExplosionEffectManager.h"

#include "IExplosionEffect.h"
#include "ExplosionEffectFlashBang.h"
#include "ExplosionEffectTearGas.h"
#include "ExplosionEffectMolotovCocktail.h"
#include "../../../Core/Ids.h"           
#include "../IObject.h"                  
#include "../Projectiles/GenericProjectile.h"
#if !DEDICATED
#include "../../HudInformationLayer.h"   
#include "../../Main/BF2ClientSeams.h"   
#endif

namespace dice {
namespace hfe {
namespace world {

namespace {

     
     
     
    int projectileObjectGetExplosionType(const IProjectileObject* projectile)
    /* RECON: unverified */ {
        return static_cast<const GenericProjectile*>(projectile)->getExplosionType();
    }

}  

 
 
 
 
 
 
 
 
template<class Effect>
IExplosionEffect* CPersistentExplosionEffectManager::initExplosionEffect(
        const Vec3& position, const IProjectileObject* projectile)
{
    IExplosionEffect* const effect = new Effect(position, projectile);
    m_effects.push_back(effect);
    return effect;
}

 
 
bool  blindingLightDamageShow  = false;    
float blindingLightDamageAlpha = 0.0f;     

CPersistentExplosionEffectManager::CPersistentExplosionEffectManager()
    : m_effects()                        
/* RECON: different 33:10588 33:40700 */ {
#if !DEDICATED
    if (g_hudInformationLayer) {
        HudInformationLayer* const layer =
            static_cast<HudInformationLayer*>(g_hudInformationLayer);
        layer->registerFloat(std::string("BlindingLightDamageAlpha"), &blindingLightDamageAlpha);
        layer->registerBool(std::string("BlindingLightDamageShow"), &blindingLightDamageShow);
    }
#endif
}

 
 
 
 
static int stub_3(int*) /* RECON: stub 33:10588 */ { int a[40]; stub_3(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_3(a); } return x+y+z; }  
CPersistentExplosionEffectManager::~CPersistentExplosionEffectManager()
{
}

 
 
 
void CPersistentExplosionEffectManager::handleExplosionEffect(IPlayer* causedBy,
                                                              const Vec3& position,
                                                              const IObject* projectile)
/* RECON: different 33:32766 */ {
    if (!projectile)
        return;

    const IProjectileObject* projectileObject = static_cast<const IProjectileObject*>(
        projectile->queryInterface(IID_IProjectileObject));             
    if (!projectileObject)
        return;

    IExplosionEffect* effect = createExplosionEffect(position, projectileObject);
    if (effect)
        effect->handleImmediateEffect(causedBy, projectileObject);      
}

 
 
 
 
 
void CPersistentExplosionEffectManager::handleObject(IPlayer* player)
{
    for (std::list<IExplosionEffect*>::iterator it = m_effects.begin(); it != m_effects.end(); ++it)
        (*it)->handlePersistentEffect(player);                          
}

 
 
 
 
 
 
 
void CPersistentExplosionEffectManager::updateExplosionEffects(float deltaTime)
/* RECON: different 33:23796 */ {
    for (std::list<IExplosionEffect*>::iterator it = m_effects.begin(); it != m_effects.end(); )
    {
        if (!(*it)->updateAndCull(deltaTime))                           
        {
            delete *it;                                                 
            it = m_effects.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

 
void CPersistentExplosionEffectManager::killAllEffects()
{
    for (std::list<IExplosionEffect*>::iterator it = m_effects.begin(); it != m_effects.end(); ++it)
    {
        delete *it;
        m_effects.erase(it--);
    }
}

 
 
 
 
 
 
 
IExplosionEffect* CPersistentExplosionEffectManager::createExplosionEffect(
        const Vec3& position, const IProjectileObject* projectile)
/* RECON: different 33:52156 */ {
    switch (projectileObjectGetExplosionType(projectile))               
    {
    case 1:  return initExplosionEffect<CExplosionEffectFlashBang>(position, projectile);
    case 2:  return initExplosionEffect<CExplosionEffectMolotovCocktail>(position, projectile);
    case 3:  return initExplosionEffect<CExplosionEffectTearGas>(position, projectile);
    default: return 0;
    }
}

 
 
bool CPersistentExplosionEffectManager::isObjectAffected(const IPlayer*  ) const
{
    return false;
}

}  
}  
}  
