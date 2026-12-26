#line 1 "Game/Objects/Fx/AirDraftEffectBundle.h"
 
 
#ifndef GAME_OBJECTS_FX_AIRDRAFTEFFECTBUNDLE_H
#define GAME_OBJECTS_FX_AIRDRAFTEFFECTBUNDLE_H

#if !DEDICATED
#include "../Base/SimpleObject.h"
#include <map>
#include <memory>

namespace dice { namespace hfe {
class ISound;
class ObjectSoundNodeFixed;
namespace world {
class AirDraftEffectBundleTemplate;
class EffectBundle;
class EngineBase;

class AirDraftEffectBundle : public SimpleObject
{
public:
    explicit AirDraftEffectBundle(const AirDraftEffectBundleTemplate* objectTemplate);
    virtual ~AirDraftEffectBundle();
    virtual void init();
    virtual void disableCachedObject();
    virtual void destroy(bool force);
    virtual void handleVisualUpdate(float deltaTime, float interpolation);
    virtual void handleUpdate(float deltaTime, unsigned int flags);
    virtual void handleMessage(TemplateMessage message, IPlayer* player, bool recursive);
    virtual void initNetworkableComp();

    void getEngine();
    void calculateCurrentDistanceAndEffectPosition();
    void updateEffectProperties(float distance, float engineIntensity);
    void setCurrentMaterial(int material, bool recursive);
    void stopEffect();

protected:
     
    std::map<int, EffectBundle*> m_effects;  
    EngineBase* m_engine;                   
    bool m_needsEngine;                      
    int m_material;                          
     
    unsigned char m_unaccessed168[4];         
    Vec3 m_effectPosition;                   
    Mat4 m_effectTransformation;             
    EffectBundle* m_currentEffect;           
    bool m_playing;                          
    ISound* m_sound;                         
    std::unique_ptr<ObjectSoundNodeFixed> m_soundNode;  
    float m_soundIntensity;                  
    unsigned int m_expiryFrame;              
};
} } }
#endif
#endif
