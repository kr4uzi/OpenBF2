/* RECON: partial 33:1012 */ #line 1 "Game/Objects/Fx/ExplosionEffectTearGas.cpp"
#include <iostream>
#include "ExplosionEffectTearGas.h"
namespace dice { namespace hfe { namespace world {
 
CExplosionEffectTearGas::CExplosionEffectTearGas(const CExplosionEffectTearGas&) {}
 
CExplosionEffectTearGas::CExplosionEffectTearGas(const Vec3&, const IProjectileObject*) {}
 
CExplosionEffectTearGas::~CExplosionEffectTearGas() {}
 
void CExplosionEffectTearGas::handleImmediateEffect(IPlayer*, const IProjectileObject*) {}
 
void CExplosionEffectTearGas::handlePersistentEffect(IPlayer*) {}
 
bool CExplosionEffectTearGas::updateAndCull(float) { return false; }
} } }

