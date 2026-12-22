#line 1 "Game/Objects/Fx/TrailSystem.h"
 
#ifndef GAME_OBJECTS_FX_TRAILSYSTEM_H
#define GAME_OBJECTS_FX_TRAILSYSTEM_H

#include "ParticleSystemBase.h"

namespace dice { namespace hfe { namespace world {
class TrailSystemTemplate;

 
 
class TrailSystem : public ParticleSystemBase
{
public:
    explicit TrailSystem(const TrailSystemTemplate* objectTemplate);
    virtual ~TrailSystem();
    virtual unsigned int getClassID() const;
};
} } }
#endif
