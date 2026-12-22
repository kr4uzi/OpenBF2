#line 1 "Game/Objects/Fx/ParticleSystemBase.h"
 
 
#ifndef GAME_OBJECTS_FX_PARTICLESYSTEMBASE_H
#define GAME_OBJECTS_FX_PARTICLESYSTEMBASE_H

#include "../Object.h"

namespace dice { namespace hfe {
namespace geom { class IParticleSystemInstance; }
namespace world {
class ParticleSystemTemplateBase;

class ParticleSystemBase : public Object
{
public:
    explicit ParticleSystemBase(const ParticleSystemTemplateBase* objectTemplate);
    virtual ~ParticleSystemBase();
    virtual void init();
    virtual void destroy(bool force);
    virtual bool makeScript(io::IStream* stream);
    virtual void handleUpdate(float deltaTime, unsigned int flags);
    virtual void handleMessage(TemplateMessage message, IPlayer* player, bool recursive);
    virtual void handleVisualUpdate(float deltaTime, float interpolation);
    virtual float getVisualBoundingRadius() const;
     
    virtual geom::IParticleSystemInstance* getParticleSystemInstance();

protected:
     
     
    geom::IParticleSystemInstance* m_instance;
};
} } }
#endif
