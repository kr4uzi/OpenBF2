#line 1 "Game/Objects/Fx/ExplosionEffectTearGas.h"
 
 
 
#ifndef GAME_OBJECTS_FX_EXPLOSIONEFFECTTEARGAS_H
#define GAME_OBJECTS_FX_EXPLOSIONEFFECTTEARGAS_H
#include "IExplosionEffect.h"
#include "../../../Math/Vec3.h"
namespace dice { namespace hfe { namespace world {
class CExplosionEffectTearGas : public IExplosionEffect
{
public:
    CExplosionEffectTearGas(const Vec3&, const IProjectileObject*);
     
    CExplosionEffectTearGas(const CExplosionEffectTearGas&);
    virtual void handleImmediateEffect(IPlayer*, const IProjectileObject*);
    virtual void handlePersistentEffect(IPlayer*);
    virtual bool updateAndCull(float);
    virtual ~CExplosionEffectTearGas();
};
#if defined(_M_IX86)

#endif
} } }
#endif
