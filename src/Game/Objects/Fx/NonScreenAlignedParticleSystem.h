#line 1 "Game/Objects/Fx/NonScreenAlignedParticleSystem.h"
 
#ifndef GAME_OBJECTS_FX_NONSCREENALIGNEDPARTICLESYSTEM_H
#define GAME_OBJECTS_FX_NONSCREENALIGNEDPARTICLESYSTEM_H

#include "ParticleSystemBase.h"

namespace dice { namespace hfe { namespace world {
class NonScreenAlignedParticleSystemTemplate;

 
 
class NonScreenAlignedParticleSystem : public ParticleSystemBase
{
public:
    explicit NonScreenAlignedParticleSystem(const NonScreenAlignedParticleSystemTemplate* objectTemplate);
    virtual ~NonScreenAlignedParticleSystem();
    virtual unsigned int getClassID() const;
};
} } }
#endif
