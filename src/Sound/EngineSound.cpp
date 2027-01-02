/* RECON: partial 33:4104 */ #line 1 "Sound/EngineSound.cpp"
 

#include "EngineSound.h"
#include "EngineSwayArithmetic.h"
#include "SoundTickArithmetic.h"
#include "../Platform/X87Compat.h"

#include <cmath>
#include <string>
#include <iostream>

#include "NullSound.h"                                    
#include "SoundObjectTemplate.h"                          
#include "../Game/Objects/EngineTemplate.h"               
#include "../Game/Objects/IObject.h"                      
#include "../Game/Objects/Game/EngineBase.h"              
#include "../Game/Utility/Vars.h"
#include "../Core/Debug.h" // [CHOSEN, not recovered] assumed header for BF_ASSERT
#include "../Core/Random.h"
#include "../Core/System.h"
#include "../Math/Math.h"

namespace {
    const float g_zero = 0.0f; // [CHOSEN, not recovered] fallback value inferred from symbol name
    const dice::hfe::Vec3 g_zeroVec(0.0f, 0.0f, 0.0f);
    float* const g_smoothTime = dice::hfe::Vars::getFloat("engine-sound-smooth-time", 0.1f);

    inline float clampValue(float value, float low, float high)
    /* RECON: unverified */ {
        return value < low ? low : (value > high ? high : value);
    }

    inline float vectorLength(const dice::hfe::Vec3& v) // [CHOSEN, not recovered] helper name and signature guessed
    /* RECON: unverified */ {
        return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); // [CHOSEN, not recovered] inlined length, statement form guessed
    }

    inline float randomUnit(dice::hfe::Random& random) // [CHOSEN, not recovered] inlined generator, name and signature guessed
    /* RECON: unverified */ {
        int seed = static_cast<int>(random.m_seed); // [CHOSEN, not recovered] local form guessed
        int low = (seed & 65535) * 24112; // [CHOSEN, not recovered] statement form guessed
        int high = (seed >> 16) * 24112 + (low >> 16); // [CHOSEN, not recovered] statement form guessed
        seed = ((low & 65535) - 2147483647) + ((high & 32767) << 16) + (high >> 15); // [CHOSEN, not recovered] statement form guessed
        if (seed < 0) // [CHOSEN, not recovered] statement form guessed
            seed += 2147483647; // [CHOSEN, not recovered] statement form guessed
        low = (seed & 65535) * 26143; // [CHOSEN, not recovered] statement form guessed
        high = (seed >> 16) * 26143 + (low >> 16); // [CHOSEN, not recovered] statement form guessed
        seed = ((low & 65535) - 2147483647) + ((high & 32767) << 16) + (high >> 15); // [CHOSEN, not recovered] statement form guessed
        if (seed < 0) // [CHOSEN, not recovered] statement form guessed
            seed += 2147483647; // [CHOSEN, not recovered] statement form guessed
        random.m_seed = seed; // [CHOSEN, not recovered] statement form guessed
        return ((seed >> 7 | 1) + 1) / 16777216.0f; // [CHOSEN, not recovered] division form of scale guessed
    }

    inline float randomRange(dice::hfe::Random& random, float minimum, float maximum) // [CHOSEN, not recovered] helper name and signature guessed
    /* RECON: unverified */ {
        return minimum + randomUnit(random) * (maximum - minimum); // [CHOSEN, not recovered] statement form guessed
    }
}

namespace dice {
namespace hfe {

float* g_wheelRotationFactor = Vars::getFloat("rpm-wheel", 0.06f);
float* g_rpmK = Vars::getFloat("rpm-k", 10.0f);


 

float ScaleEvaluator::getValue(float value, int sample)
{
    ISoundTemplate* t = m_sound->getTemplate();                                        
    ISoundEvaluator* evaluator = static_cast<ISoundEvaluator*>(t->getVolumeEvaluator());    
    if (m_sound && evaluator)
        return evaluator->getValue(value, sample) * m_scale;
    return m_scale;
}


 

EngineSound::EngineSound(const world::EngineTemplate* engineTemplate, world::EngineBase* engine, // [CHOSEN, not recovered] retained descriptive parameter names
                         world::IObject* root, const EngineSoundTemplate* soundTemplate, // [CHOSEN, not recovered] retained descriptive parameter names
                         const float* rpmSource) // [CHOSEN, not recovered] retained descriptive parameter name
    : m_template(soundTemplate) // [CHOSEN, not recovered] retain initial template member initializer
/* RECON: different 33:34345 33:37180 */ {
    float* velocity = &m_velocity.x; // [CHOSEN, not recovered] address components as in TemplateVec3
    velocity[0] = 0.0f; // [CHOSEN, not recovered] component writes in listing order
    velocity[1] = 0.0f; // [CHOSEN, not recovered] component writes in listing order
    velocity[2] = 0.0f; // [CHOSEN, not recovered] component writes in listing order
    m_engine = engine; // [CHOSEN, not recovered] retain assignment after velocity initialization
    m_root = root; // [CHOSEN, not recovered] retain assignment after engine store
    m_load = 0.0f; // [CHOSEN, not recovered] retain assignment before reset
    resetAudioRpm();
    m_rpmSource = rpmSource ? rpmSource : &g_zero; // [CHOSEN, not recovered] conditional expression for fallback selection
    velocity[0] = 0.0f; // [CHOSEN, not recovered] reuse velocity pointer after reset
    velocity[1] = 0.0f; // [CHOSEN, not recovered] reuse velocity pointer after reset
    velocity[2] = 0.0f; // [CHOSEN, not recovered] reuse velocity pointer after reset
    m_values[0] = m_values[2] = m_values[1] = 0.0f; // [CHOSEN, not recovered] chain follows update and store order
    m_rpm = *m_rpmSource; // [CHOSEN, not recovered] read through stored source pointer
    BF_ASSERT(engineTemplate); // [CHOSEN, not recovered] removed diagnostic, text guessed
    m_newStyleAudio = engineTemplate->m_engineSound.m_byte00;
    m_sounds[0] = static_cast<ISound*>(engineTemplate->createSoundFromTemplate("Idle", engine)); // [CHOSEN, not recovered] implicit string construction and static cast
    m_sounds[1] = static_cast<ISound*>(engineTemplate->createSoundFromTemplate("Rpm1", engine)); // [CHOSEN, not recovered] implicit string construction and static cast
    m_sounds[2] = static_cast<ISound*>(engineTemplate->createSoundFromTemplate("Rpm2", engine)); // [CHOSEN, not recovered] implicit string construction and static cast
    m_sounds[3] = static_cast<ISound*>(engineTemplate->createSoundFromTemplate("Load", engine)); // [CHOSEN, not recovered] implicit string construction and static cast
    if (m_sounds[1]) // [CHOSEN, not recovered] use implicit pointer test
        m_sounds[1]->getTemplate()->setStopType(0);
    if (m_sounds[2]) // [CHOSEN, not recovered] use implicit pointer test
        m_sounds[2]->getTemplate()->setStopType(0);
    for (int i = 0; i <= 3; ++i) // [CHOSEN, not recovered] loop form follows destructor
    {
        if (m_sounds[i]) // [CHOSEN, not recovered] nest setup under positive sound test
        {
            if (i != 3) // [CHOSEN, not recovered] skip evaluator setup for Load
            {
                m_evaluators[i].m_sound = m_sounds[i];
                m_evaluators[i].m_scale = 1.0f;
                m_sounds[i]->setVolumeEvaluator(&m_evaluators[i], &m_values[i]);
                m_sounds[i]->setPitchEvaluator(0, &m_values[i]);
            }
            m_sounds[i]->setParent(this);
        }
    }
}

 
EngineSound::~EngineSound()
{
    for (int i = 0; i <= 3; ++i)
        if (m_sounds[i])
            m_sounds[i]->release();                                                    
}

const Mat4& EngineSound::getTransform()          { return m_root->getAbsoluteTransformation(); }    
const Vec3* EngineSound::getVelocity()     { return &m_velocity; }

 
void EngineSound::initTemplates(world::EngineTemplate* t) // [CHOSEN, not recovered] parameter t, placement for register allocation
{
    SoundObjectTemplate* s = static_cast<SoundObjectTemplate*>(t->addSoundTemplate("Idle")); // [CHOSEN, not recovered] local s, static cast, implicit string
    s->impl()->setIs3dSound(true); // [CHOSEN, not recovered] call through local s
    s->impl()->setMinDistance(3.0f); // [CHOSEN, not recovered] call through local s
    s->impl()->setLoopCount(0); // [CHOSEN, not recovered] call through local s
    s->impl()->setStopType(2); // [CHOSEN, not recovered] call through local s

    s = static_cast<SoundObjectTemplate*>(t->addSoundTemplate("Rpm1")); // [CHOSEN, not recovered] reuse s, static cast, implicit string
    s->impl()->setIs3dSound(true); // [CHOSEN, not recovered] call through local s
    s->impl()->setMinDistance(3.0f); // [CHOSEN, not recovered] call through local s
    s->impl()->setLoopCount(0); // [CHOSEN, not recovered] call through local s
    s->impl()->setStopType(0); // [CHOSEN, not recovered] call through local s

    s = static_cast<SoundObjectTemplate*>(t->addSoundTemplate("Rpm2")); // [CHOSEN, not recovered] reuse s, static cast, implicit string
    s->impl()->setIs3dSound(true); // [CHOSEN, not recovered] call through local s
    s->impl()->setMinDistance(3.0f); // [CHOSEN, not recovered] call through local s
    s->impl()->setLoopCount(0); // [CHOSEN, not recovered] call through local s
    s->impl()->setStopType(0); // [CHOSEN, not recovered] call through local s

    s = static_cast<SoundObjectTemplate*>(t->addSoundTemplate("Load")); // [CHOSEN, not recovered] reuse s, static cast, implicit string
    s->impl()->setIs3dSound(true); // [CHOSEN, not recovered] call through local s
    s->impl()->setMinDistance(1.0f); // [CHOSEN, not recovered] call through local s
    s->impl()->setLoopCount(1); // [CHOSEN, not recovered] call through local s
    s->impl()->setStopType(1); // [CHOSEN, not recovered] call through local s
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
            const unsigned int newFlags = notLocal ? (flags & ~0x200u) : (flags | 0x200u);
            m_sounds[0]->setSoundFlags(newFlags);
            m_sounds[0]->setVolumeEvaluator(&m_evaluators[0], &m_values[0]);           
            m_sounds[0]->setPitchEvaluator(0, &m_values[0]);                           
        }
        for (int i = 0; i <= 3; ++i)
        {
            m_velocity.set(0.0f, 0.0f, 0.0f);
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

void EngineSound::setVelocity(const Vec3& velocity)      { m_velocity.set(velocity.x, velocity.y, velocity.z); }


 
 

#if DEDICATED && !defined(_MSC_VER)
void EngineSound::update(bool engineOn, float input, int material)
#else
float EngineSound::update(bool engineOn, float input, int material)
#endif
{
    float value;
    if (m_newStyleAudio)
    {
        const float throttle = engineOn ? 1.0f : 0.0f;
        m_load += clampValue(throttle * input - m_load, -0.2f, 0.2f);
        float rpm1 = clampValue(1.0f - m_load, 0.0f, 1.0f);
        m_evaluators[1].m_scale = rpm1;                                                
        float rpm2 = clampValue(m_load, 0.0f, 1.0f);
        m_evaluators[2].m_scale = rpm2;                                                
        value = clampValue(updateAudioRpm(engineOn, input, material) / 1.1f, 0.0f, 1.0f);
    }
    else
    {
        m_rpm = *m_rpmSource;
        value = std::fabs(*m_rpmSource / 1.2f);
    }
    if (std::fabs(value) < 0.000099999997f)
        value = 0.0f;
    m_values[0] = m_values[2] = m_values[1] = value;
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
        const float minNoise = *g_wheelRotationFactor * (0.1f * m_template->m_materialTweak) // [CHOSEN, not recovered] local name, limit written out
                             * (6.5f / (rpm * 5.0f + 1.0f)) * -0.30000001f; // [CHOSEN, not recovered] factor order
        const float maxNoise = *g_wheelRotationFactor * (0.1f * m_template->m_materialTweak) // [CHOSEN, not recovered] local name, limit written out
                             * (6.5f / (rpm * 5.0f + 1.0f)); // [CHOSEN, not recovered] factor order
        const float maxDelay = vectorLength(m_velocity) / 30.0f * 23.0f + 2.0f; // [CHOSEN, not recovered] local name and helper call
        m_noiseRpm = randomRange(Rand, minNoise, maxNoise); // [CHOSEN, not recovered] helper call
        m_noiseCountdown = static_cast<int>(randomRange(Rand, 0.0f, maxDelay)); // [CHOSEN, not recovered] helper call
        if (material < 0 && engineOn && material != -2) // [CHOSEN, not recovered] noise logic guessed, function not exact
            m_noiseRpm += 0.30000001f; // [CHOSEN, not recovered] noise logic guessed, function not exact
#else
        const float amount = (0.1f * m_template->m_materialTweak)
                           * (6.5f / (rpm * 5.0f + 1.0f)) * *g_wheelRotationFactor;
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
    --m_noiseCountdown; // [CHOSEN, not recovered] noise logic guessed, function not exact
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
                                      *g_smoothTime, 0.033333335f)));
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
                                  *g_smoothTime, 0.033333335f));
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

void EngineSound::resetAudioRpm() // [CHOSEN, not recovered] moved intact to preserve serializer registers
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

}  
}  

/* RECON: second source of this file record */ #include "Sound/EngineSoundTemplate.cpp"
