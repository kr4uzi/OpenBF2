#line 1 "Game/Objects/Fx/ExplosionEffectMolotovCocktail.h"
 
 
 
#ifndef GAME_OBJECTS_FX_EXPLOSIONEFFECTMOLOTOVCOCKTAIL_H
#define GAME_OBJECTS_FX_EXPLOSIONEFFECTMOLOTOVCOCKTAIL_H
#include "IExplosionEffect.h"
#include "../../../Math/Vec3.h"
namespace dice { namespace hfe { namespace world {
class CExplosionEffectMolotovCocktail : public IExplosionEffect
{
public:
    CExplosionEffectMolotovCocktail(const Vec3&, const IProjectileObject*);
     
    CExplosionEffectMolotovCocktail(const CExplosionEffectMolotovCocktail&);
    virtual void handleImmediateEffect(IPlayer*, const IProjectileObject*);
    virtual void handlePersistentEffect(IPlayer*);
    virtual bool updateAndCull(float);
    virtual ~CExplosionEffectMolotovCocktail();
};
#if defined(_M_IX86)

#endif
} } }
#endif
