#line 1 "Game/Objects/Fx/SpriteParticleSystem.h"
 
#ifndef GAME_OBJECTS_FX_SPRITEPARTICLESYSTEM_H
#define GAME_OBJECTS_FX_SPRITEPARTICLESYSTEM_H

#include "ParticleSystemBase.h"

namespace dice { namespace hfe { namespace world {
class SpriteParticleSystemTemplate;

 
 
class SpriteParticleSystem : public ParticleSystemBase
{
public:
    explicit SpriteParticleSystem(const SpriteParticleSystemTemplate* objectTemplate);
    virtual ~SpriteParticleSystem();
    virtual unsigned int getClassID() const;
};
} } }
#endif
