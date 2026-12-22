/* RECON: partial 33:4104 */ #line 1 "Sound/EngineSound.cpp"
 

#include "EngineSound.h"
#include "EngineSwayArithmetic.h"
#include "SoundTickArithmetic.h"
#include "../Platform/X87Compat.h"

#include <cmath>
#include <string>

#include "NullSound.h"                                    
#include "SoundObjectTemplate.h"                          
#include "../Game/Objects/EngineTemplate.h"               
#include "../Game/Objects/IObject.h"                      
#include "../Game/Objects/Game/EngineBase.h"              
#include "../Game/Utility/Vars.h"
#include "../Core/Random.h"
#include "../Core/System.h"
#include "../Math/Math.h"

namespace dice {
namespace hfe {

namespace {
     
    const float g_zero = 0.0f;
     
    float* const g_engineSoundSmoothTime = Vars::getFloat("engine-sound-smooth-time", 0.1f);
    float* const g_rpmWheel = Vars::getFloat("rpm-wheel", 0.06f);
    float* const g_rpmK = Vars::getFloat("rpm-k", 10.0f);
}


 

float ScaleEvaluator::getValue(float value, int sample)
{
    ISoundTemplate* t = m_sound->getTemplate();                                        
    ISoundEvaluator* evaluator = static_cast<ISoundEvaluator*>(t->getVolumeEvaluator());    
    if (m_sound && evaluator)
        return evaluator->getValue(value, sample) * m_scale;
    return m_scale;
}


 

EngineSound::EngineSound(const world::EngineTemplate* engineTemplate, world::EngineBase* engine,
                         world::IObject* root, const EngineSoundTemplate* soundTemplate,
                         const float* rpmSource)
    : m_template(soundTemplate)
/* RECON: different 33:34345 33:37180 */ {
    m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;                                 
    m_engine = engine;                                                                 
    m_root = root;                                                                     
    m_load = 0.0f;                                                                     
    resetAudioRpm();
    const float* source = rpmSource ? rpmSource : &g_zero;
    m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;                                 
    m_rpmSource = source;                                                              
    m_values[1] = m_values[2] = m_values[0] = 0.0f;                                    
    m_values[3] = 0.0f;                                                                
    m_rpm = *source;                                                                   
    m_newStyleAudio = engineTemplate->m_engineSound.m_byte00;                          
    m_sounds[0] = static_cast<ISound*>(engineTemplate->createSoundFromTemplate(std::string("Idle"), engine));
    m_sounds[1] = static_cast<ISound*>(engineTemplate->createSoundFromTemplate(std::string("Rpm1"), engine));
    m_sounds[2] = static_cast<ISound*>(engineTemplate->createSoundFromTemplate(std::string("Rpm2"), engine));
    m_sounds[3] = static_cast<ISound*>(engineTemplate->createSoundFromTemplate(std::string("Load"), engine));
    if (m_sounds[1])
        m_sounds[1]->getTemplate()->setStopType(0);                                    
    if (m_sounds[2])
        m_sounds[2]->getTemplate()->setStopType(0);
    for (int i = 0; i <= 3; ++i)
    {
        if (!m_sounds[i])
            continue;
        if (i != 3)
        {
            m_evaluators[i].m_sound = m_sounds[i];
            m_evaluators[i].m_scale = 1.0f;
            m_sounds[i]->setVolumeEvaluator(&m_evaluators[i], &m_values[i]);           
            m_sounds[i]->setPitchEvaluator(0, &m_values[i]);                           
        }
        m_sounds[i]->setParent(this);                                                  
    }
}

 
EngineSound::~EngineSound()
/* RECON: different 33:26963 33:37449 33:46961 */ {
    for (int i = 0; i <= 3; ++i)
        if (m_sounds[i])
            m_sounds[i]->release();                                                    
}

const Mat4& EngineSound::getTransform()          { return m_root->getAbsoluteTransformation(); }    
const Vec3* EngineSound::getVelocity()     { return &m_velocity; }

 
void EngineSound::resetAudioRpm()
{
    m_load = 0.0f;
    m_audioRpm = 0.0f;
    m_noiseCountdown = 0;
    m_noiseRpm = 0.0f;
    m_float88 = 0.0f;
    m_swayTime = 0.0f;
    m_lastGear = 0;
    m_audioVelocity = 0.0f;
}


 
 

 
void EngineSound::setIsRunning(bool running, bool forceStop, bool notLocal)
/* RECON: different 33:21583 */ {
    static const float zero = 0.0f;                                                    
    if (running)
    {
        if (m_sounds[1] && m_sounds[1]->isPlaying())                                   
            return;
        if (m_sounds[2] && m_sounds[2]->isPlaying())
            return;
        if (m_sounds[0] && m_sounds[0]->isPlaying())
            m_sounds[0]->forceStop();                                                  
        resetAudioRpm();
        if (m_sounds[0])
        {
            const unsigned int flags = m_sounds[0]->getSoundFlags();                   
            m_sounds[0]->setSoundFlags(notLocal ? (flags & ~0x200u) : (flags | 0x200u));    
            m_sounds[0]->setVolumeEvaluator(&m_evaluators[0], &m_values[0]);           
            m_sounds[0]->setPitchEvaluator(0, &m_values[0]);                           
        }
        for (int i = 0; i <= 3; ++i)
        {
            m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
            if (m_sounds[i])
                m_sounds[i]->play();                                                   
        }
    }
    else
    {
        if (m_sounds[0])
        {
            m_sounds[0]->setVolumeEvaluator(&m_evaluators[0], &zero);
            m_sounds[0]->setPitchEvaluator(0, &zero);
        }
        for (int i = 0; i <= 3; ++i)
        {
            if (m_sounds[i] && m_sounds[i]->isPlaying())
            {
                if (forceStop) m_sounds[i]->forceStop();                               
                else           m_sounds[i]->stop();                                    
            }
        }
    }
}

void EngineSound::setVelocity(const Vec3& velocity)      /* RECON: different 33:57164 */ { m_velocity = velocity; }


 
 

#if DEDICATED && !defined(_MSC_VER)
void EngineSound::update(bool engineOn, float input, int material)
#else
float EngineSound::update(bool engineOn, float input, int material)
#endif
/* RECON: different 33:17164 */ {
    float value;
    if (m_newStyleAudio)
    {
#if DEDICATED && !defined(_MSC_VER)
        sound_tick_arithmetic::load(m_load,m_evaluators[1].m_scale,m_evaluators[2].m_scale,engineOn,input);
        value=sound_tick_arithmetic::audioValue(updateAudioRpm(engineOn,input,material));
#else
        const float target = engineOn ? input : 0.0f;
        float delta = target - m_load;
        if (delta < -0.2f)      delta = -0.2f;
        else if (delta > 0.2f)  delta = 0.2f;
        m_load += delta;
        float rpm1 = 1.0f - m_load;
        if (rpm1 < 0.0f) rpm1 = 0.0f; else if (rpm1 > 1.0f) rpm1 = 1.0f;
        m_evaluators[1].m_scale = rpm1;                                                
        float rpm2 = m_load;
        if (rpm2 < 0.0f) rpm2 = 0.0f; else if (rpm2 > 1.0f) rpm2 = 1.0f;
        m_evaluators[2].m_scale = rpm2;                                                
        value = updateAudioRpm(engineOn, input, material) / 1.1f;
        if (value < 0.0f) value = 0.0f; else if (value > 1.0f) value = 1.0f;
#endif
    }
    else
    {
        m_rpm = *m_rpmSource;
#if DEDICATED && !defined(_MSC_VER)
        value=sound_tick_arithmetic::legacyValue(m_rpm);
#else
        value = std::fabs(m_rpm / 1.2f);
#endif
    }
    if (std::fabs(value) < 0.000099999997f)
        value = 0.0f;
    m_values[1] = m_values[2] = m_values[0] = value;
#if !DEDICATED || defined(_MSC_VER)
    return value;
#endif
}

 
 
float EngineSound::updateAudioRpm(bool engineOn, float input, int material)
/* RECON: different 33:50461 */ {
    const float rpm = std::fabs(*m_rpmSource);
    if (!engineOn || input == 0.0f)
        m_noiseRpm = 0.0f;
    else if (m_noiseCountdown <= 0)
    {
#if DEDICATED && !defined(_MSC_VER)
         
         
        const __typeof__(engine_sway_arithmetic::noiseParameters(rpm,
            m_template->m_materialTweak, *g_rpmWheel, m_velocity)) parameters = engine_sway_arithmetic::noiseParameters(rpm,
            m_template->m_materialTweak, *g_rpmWheel, m_velocity);
        const float noiseDraw = static_cast<float>(((Rand.getRaw() >> 7) | 1u) + 1u);
        m_noiseRpm = engine_sway_arithmetic::noise(parameters, noiseDraw);  
        const float delayDraw = static_cast<float>(((Rand.getRaw() >> 7) | 1u) + 1u);
         
        m_noiseCountdown = engine_sway_arithmetic::countdown(parameters, delayDraw);
        if (material < 0 && material != -2)
            m_noiseRpm = ((float)((((0.30000001f))+((m_noiseRpm)))));  
#else
        const float amount = (0.1f * m_template->m_materialTweak)
                           * (6.5f / (rpm * 5.0f + 1.0f)) * *g_rpmWheel;
        const float speedSquared = m_velocity.x * m_velocity.x
                                 + m_velocity.y * m_velocity.y
                                 + m_velocity.z * m_velocity.z;
        const float low = amount * -0.30000001f;
        const float noiseDraw = static_cast<float>(((Rand.getRaw() >> 7) | 1u) + 1u);
        m_noiseRpm = (amount - low) * noiseDraw * 0.000000059604645f + low;
        const float delayDraw = static_cast<float>(((Rand.getRaw() >> 7) | 1u) + 1u);
        m_noiseCountdown = static_cast<int>((std::sqrt(speedSquared) * 0.033333335f
                                           * 23.0f + 2.0f)
                                          * delayDraw * 0.000000059604645f);
        if (material < 0 && material != -2)
            m_noiseRpm += 0.30000001f;
#endif
    }
#if DEDICATED && !defined(_MSC_VER)
    m_noiseCountdown = ((int)(static_cast<int64_t>(m_noiseCountdown) - 1));
#else
    --m_noiseCountdown;
#endif
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const float sway = updateSwayEffect(engineOn);
    const float target = (((((rpm))+((m_noiseRpm))))+(sway));
    if (std::fabs(((float)(((target)-((m_audioRpm)))))) < 0.001f)
    {
        m_audioRpm = ((float)(target));
        m_audioVelocity = 0.0f;
    }
    else
         
        m_audioRpm = ((float)(smooth_in_out(m_audioRpm, ((float)(target)), &m_audioVelocity,
                                      *g_engineSoundSmoothTime, 0.033333335f)));
#else
    const float sway = updateSwayEffect(engineOn);
    const float target = sway + m_noiseRpm + rpm;
    if (std::fabs(target - m_audioRpm) < 0.001f)
    {
        m_audioRpm = target;
        m_audioVelocity = 0.0f;
    }
    else
        m_audioRpm = static_cast<float>(smooth_in_out(m_audioRpm, target, &m_audioVelocity,
                                  *g_engineSoundSmoothTime, 0.033333335f));
#endif
    return m_audioRpm;
}

 
 
EngineSound::SwayReturn EngineSound::updateSwayEffect(bool engineOn)
/* RECON: different 33:12745 */ {
#if DEDICATED && !defined(_MSC_VER)
    
    const int gear = m_engine->m_gear > 0 ? m_engine->m_gear : 1;
    const int oldGear = m_lastGear;
    if (gear != oldGear)
    {
         
        const float factor = static_cast<float>(gear - 1);
        m_lastGear = gear;
        m_swayTime = engine_sway_arithmetic::duration(factor, m_template->m_swayTimeFirst,
                                                     m_template->m_swayTimeLast);
        playGearShift();
    }
    else
        m_swayTime = ((float)((((m_swayTime))-((0.033333335f)))));  

    if (m_swayTime >= 0.0f)
    {
        const float gearValue = static_cast<float>(gear);
         
        const float amplitude = engine_sway_arithmetic::amplitude(gearValue,
            m_template->m_swayAmplitudeFirst, m_template->m_swayAmplitudeLast,
            m_swayTime, oldGear > gear, engineOn);
        const float time = ((float)(g_system->getWallClockTimeExtended()));  
        const float remainder = std::fmod(time, 6.2831855f);  
         
        const float phase = engine_sway_arithmetic::phase(remainder, gearValue,
            m_template->m_swayFrequencyFirst, m_template->m_swayFrequencyLast);
        return ((sinf(phase))*((amplitude)));  
    }
    return (0.0f);
#else
    const int gear = m_engine->m_gear > 0 ? m_engine->m_gear : 1;
    const int oldGear = m_lastGear;
    if (gear != oldGear)
    {
        const float factor = static_cast<float>(gear - 1) * 0.2f;
        m_lastGear = gear;
        m_swayTime = m_template->m_swayTimeFirst
                   + factor * (m_template->m_swayTimeLast - m_template->m_swayTimeFirst);
        playGearShift();
    }
    else
        m_swayTime -= 0.033333335f;

    if (m_swayTime >= 0.0f)
    {
        const float gearValue = static_cast<float>(gear);
        float amplitude = (m_template->m_swayAmplitudeFirst
                           + (m_template->m_swayAmplitudeLast - m_template->m_swayAmplitudeFirst)
                           * gearValue) * m_swayTime;
        if (oldGear > gear)
            amplitude *= 0.5f;
        else
            amplitude *= engineOn ? 1.0f : 0.0f;
        const float time = static_cast<float>(g_system->getWallClockTime());
        const float frequency = m_template->m_swayFrequencyFirst
                              + (m_template->m_swayFrequencyLast - m_template->m_swayFrequencyFirst)
                              * gearValue;
         
         
#if defined(_WIN32)
        const double phase = std::fmod(static_cast<double>(time), static_cast<double>(6.2831855f))
                           * static_cast<double>(frequency) * static_cast<double>(0.85000002f);
        return static_cast<float>(std::sin(phase) * amplitude);
#else
        const float phase = std::fmod(time, 6.2831855f) * 0.85000002f * frequency;
        return std::sin(phase) * amplitude;
#endif
    }
    return 0.0f;
#endif
}

 
void EngineSound::playGearShift()
{
    if (m_sounds[3])
        m_sounds[3]->play();
}


 

void EngineSound::initTemplates(world::EngineTemplate* t)
/* RECON: different 33:59642 */ {
    struct Spec { const char* name; float minDistance; int loopCount; int stopType; };
    static const Spec s_specs[4] =
    {
        { "Idle", 3.0f, 0, 2 },
        { "Rpm1", 3.0f, 0, 0 },
        { "Rpm2", 3.0f, 0, 0 },
        { "Load", 1.0f, 1, 1 },
    };
    for (int i = 0; i < 4; ++i)
    {
        SoundObjectTemplate* s =
            static_cast<SoundObjectTemplate*>(t->addSoundTemplate(s_specs[i].name));
        s->impl()->setIs3dSound(true);                         
        s->impl()->setMinDistance(s_specs[i].minDistance);      
        s->impl()->setLoopCount(s_specs[i].loopCount);          
        s->impl()->setStopType(s_specs[i].stopType);            
    }
}

}  
}  
