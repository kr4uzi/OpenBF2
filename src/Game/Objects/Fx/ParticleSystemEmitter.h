#line 1 "Game/Objects/Fx/ParticleSystemEmitter.h"
 
#ifndef GAME_OBJECTS_FX_PARTICLESYSTEMEMITTER_H
#define GAME_OBJECTS_FX_PARTICLESYSTEMEMITTER_H

#include "ParticleSystemBase.h"

namespace dice { namespace hfe { namespace world {
class ParticleSystemEmitterTemplate;

 
 
class ParticleSystemEmitter : public ParticleSystemBase
{
public:
    explicit ParticleSystemEmitter(const ParticleSystemEmitterTemplate* objectTemplate);
    virtual ~ParticleSystemEmitter();
    virtual unsigned int getClassID() const;
};
} } }
#endif
