/* RECON: partial 33:1006 */ #line 1 "Game/Objects/Fx/ExplosionEffectMolotovCocktail.cpp"
#include <iostream>
#include "ExplosionEffectMolotovCocktail.h"
#include "CObjectTickManager.h"
namespace dice { namespace hfe { namespace world {
 
 
 
void CObjectTickManager::add(IPlayer* player)
/* RECON: different 33:24943 */ {
    SObjectTick tick;
    tick.player = player;
    tick.tick = 0.0f;
    std::list<SObjectTick>::iterator pos = ticks.end();
    ticks.insert(pos, tick);
}
 
CExplosionEffectMolotovCocktail::CExplosionEffectMolotovCocktail(const CExplosionEffectMolotovCocktail&) {}
 
 
CExplosionEffectMolotovCocktail::CExplosionEffectMolotovCocktail(const Vec3&, const IProjectileObject*) {}
 
CExplosionEffectMolotovCocktail::~CExplosionEffectMolotovCocktail() {}
 
void CExplosionEffectMolotovCocktail::handleImmediateEffect(IPlayer*, const IProjectileObject*) {}
 
void CExplosionEffectMolotovCocktail::handlePersistentEffect(IPlayer*) {}
 
bool CExplosionEffectMolotovCocktail::updateAndCull(float) { return false; }
} } }

