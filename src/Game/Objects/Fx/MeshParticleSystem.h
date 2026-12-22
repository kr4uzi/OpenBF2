#line 1 "Game/Objects/Fx/MeshParticleSystem.h"
 
#ifndef GAME_OBJECTS_FX_MESHPARTICLESYSTEM_H
#define GAME_OBJECTS_FX_MESHPARTICLESYSTEM_H

#include "ParticleSystemBase.h"

namespace dice { namespace hfe { namespace world {
class MeshParticleSystemTemplate;

 
 
class MeshParticleSystem : public ParticleSystemBase
{
public:
    explicit MeshParticleSystem(const MeshParticleSystemTemplate* objectTemplate);
    virtual ~MeshParticleSystem();
    virtual unsigned int getClassID() const;
};
} } }
#endif
