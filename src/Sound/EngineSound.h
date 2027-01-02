#line 1 "Sound/EngineSound.h"
 


#ifndef SOUND_ENGINESOUND_H      
#define SOUND_ENGINESOUND_H

#include "ISoundNode.h"
#include "ISoundEvaluator.h"
#include "../Math/Vec3.h"
#if DEDICATED && !defined(_MSC_VER)
#include "../Platform/X87Compat.h"
#endif

namespace dice {
namespace hfe {

class ISound;
class EngineSoundTemplate;
namespace world { class EngineTemplate; class EngineBase; class IObject; }

class EngineSound : public ISoundNode
{
public:
#if DEDICATED && !defined(_MSC_VER)
     
    typedef float SwayReturn;
#else
    typedef float SwayReturn;
#endif
    EngineSound(const world::EngineTemplate* engineTemplate, world::EngineBase* engine,
                world::IObject* root, const EngineSoundTemplate* soundTemplate,
                const float* rpmSource);
    virtual const Mat4& getTransform();
    virtual const Vec3* getVelocity();
    virtual ~EngineSound();

    void  setIsRunning(bool running, bool forceStop, bool notLocal);
    void  setVelocity(const Vec3& velocity);
#if DEDICATED && !defined(_MSC_VER)
     
     
    void update(bool engineOn, float input, int material);
#else
    float update(bool engineOn, float input, int material);
#endif
    float updateAudioRpm(bool engineOn, float input, int material);
    SwayReturn updateSwayEffect(bool engineOn);
    void  resetAudioRpm();
    void  playGearShift();
    static void initTemplates(world::EngineTemplate* engineTemplate);

private:
      const EngineSoundTemplate* m_template;
      ISound*        m_sounds[4];
      const float*   m_rpmSource;
      float          m_rpm;
      float          m_values[4];
      ScaleEvaluator m_evaluators[4];
      Vec3           m_velocity;
      world::EngineBase* m_engine;
      world::IObject* m_root;
      unsigned char  m_newStyleAudio; // [CHOSEN, not recovered] match template byte without bool conversion
      float          m_load;
      int            m_noiseCountdown;   
      float          m_noiseRpm;
      float          m_audioRpm;
      float          m_float88;          
      float          m_swayTime;
      int            m_lastGear;
      float          m_audioVelocity;
};

}  
}  

#endif  
