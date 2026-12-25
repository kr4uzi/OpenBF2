#line 1 "Game/Objects/Fx/EffectBundle.h"
 
 
 
#ifndef GAME_OBJECTS_FX_EFFECTBUNDLE_H
#define GAME_OBJECTS_FX_EFFECTBUNDLE_H
#include "../Base/Bundle.h"
#include "../../../Sound/ISoundNode.h"
#include "IEffectController.h"
#include <vector>

namespace dice { namespace hfe {
class ISound;
struct Plane3;
namespace geom { class IParticleSystemInstance; }
namespace world {
class EffectBundleTemplate;
extern bool g_effectsDisabled;  

class EffectBundle : public Bundle, public ISoundNode, public IEffectController
{
    friend struct EffectBundleConsoleAccess;  
    friend class WheelEffectBundle;  
#if !DEDICATED
    friend class AirDraftEffectBundle;  
#endif
    friend class Emitter;            
public:
    explicit EffectBundle(const EffectBundleTemplate* objectTemplate);
    virtual ~EffectBundle();
    virtual void init();
    virtual void disableCachedObject();
    virtual void enableCachedObject();
    virtual void handleUpdate(float deltaTime, unsigned int flags);
    virtual void handleMessage(TemplateMessage message, IPlayer* player, bool recursive);
     
    virtual void overRideTimeToLive(bool enabled) { m_overrideTimeToLive = enabled; }
    virtual void togglePause();
    virtual void addNumEmittersPlaying();
    virtual void decNumEmittersPlaying();
    virtual const Mat4& getTransform();
    virtual const Vec3* getVelocity();
     
    virtual IObject* getObject() const { return const_cast<EffectBundle*>(this); }

    void addParticleSystemInstance(geom::IParticleSystemInstance*, unsigned char viewMask);
    void removeParticleSystemInstance(geom::IParticleSystemInstance*);
    void removeInstances();
    void startEffects();
    void stopEffects();
    bool getIsFirstPerson(bool* fovOverride);
    void updateFirstPerson(bool forceThirdPerson);
    void updateEffectProperties();
    void setSpeedForAllEffects();
    void setAlphaIntensityForAllEffects(float value);
    void setEmitScaleFactorForAllEffects(float value);
    void setEmitSpeedScaleFactorForAllEffects(float value);
    void setEmitDirectionScaleFactorForAllEffects(const Vec3& value);
    void setAgeScaleFactorForAllEffects(float value);
    void setStartAgeForAllEffects(float value);
    void setCollisionPlane(const Plane3& value);
    void setPlayerForGasCloudType(IPlayer* player, int material, int gasCloudType);
     
     
    const std::vector<unsigned int>& getWorkOnMaterials();

protected:
     
    bool m_startOnNextUpdate;
    bool m_keepUpdating;
    bool m_effectsPlaying;
    int m_numEmittersPlaying;
    float m_timeToLive;
    ISound* m_startSound;
    bool m_paused;
    std::vector<geom::IParticleSystemInstance*> m_instances;
    std::vector<unsigned char> m_viewMasks;
    Vec3 m_speed;
    bool m_hasSpeed;
    float m_maxAcceleration;
    bool m_overrideTimeToLive;
    float m_soundIntensity;
    bool m_fovOverride;
    bool m_firstPerson;
};
} } }
#endif
