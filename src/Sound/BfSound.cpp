/* RECON: partial 33:3982 */ #line 1 "Sound/BfSound.cpp"

 
 


#include "BfSound.h"
#include "SoundObjectTemplate.h"
#include "../Core/ConsoleObjectMacro.h"
#include "../Game/Utility/Vars.h"
#include "../Scene/Object/ObjectTemplateUtil.h"       
#if !DEDICATED
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include "SoundEngine/BfSoundEngine.h"                
#include "../Core/ClassManager.h"
#include "../Core/Debug.h"
#include "../Core/EventManager.h"
#include "../Core/Ids.h"                              
#include "../Core/IProfilerClient.h"
#include "../Core/LoadStat.h"                         
#include "../Core/SmartItf.h"                         
#include "../Core/StringUtil.h"                       
#include "../Core/System.h"
#include "../Game/Objects/ICameraObject.h"
#include "../GeomMisc/DebugCircleDrawer.h"               
#include "../GeomMisc/DebugLineDrawer.h"
#include "../GeomMisc/DebugTextWriter.h"
#include "../RendMisc/IRenderer.h"
#include "../RendMisc/IRenderView.h"
#include "../Game/Objects/IObject.h"
#include "../Game/Objects/IObjectTemplate.h"
#include "../Game/Objects/ObjectLayoutAccess.h"     
#include "../Game/Objects/IPlayer.h"
#include "../IO/Console/Console.h"
#include "../IO/File/FileManager.h"
#include "../IO/Stream/IStream.h"
#include "../Physics/IPhysicsNode.h"
#include "../Scene/Object/ObjectManager.h"
#include "../Scene/Object/ObjectPredicator.h"
#include "../Scene/Object/PlayerManager.h"
#include "../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#endif

namespace {
 
float toMB(unsigned int bytes)
/* RECON: unverified */ {
    return static_cast<float>(bytes) * 0.00000095367431640625f;
}

 
const char* qualityToString(dice::hfe::SoundQuality quality)
/* RECON: unverified */ {
    if (quality == 0) return "High";
    if (quality == 1) return "Medium";
    if (quality == 2) return "Low";
    return "Unknown";
}
}

namespace dice {
namespace hfe {

 
IBfSound*     g_bfSound     = 0;
ISoundEngine* g_soundEngine = 0;

 
ISoundTemplate* getActiveSoundObjectTemplate()
{
    SoundObjectTemplate* value = static_cast<SoundObjectTemplate*>(world::getActiveTemplate(9986001u));
    return value ? value->impl() : 0;
}

 
ISoundEngine* getSoundEngineAccess()
/* RECON: unverified 33:59057 */ {
    return g_bfSound ? g_bfSound->engine() : 0;
}

 
 
int BfSoundNull::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0)
        delete this;
    return r;
}


 
 

namespace {
float* s_listenerRadius            = Vars::getFloat("sound-listener-radius",          0.2f);
float* s_obstructionMax            = Vars::getFloat("sound-obstruction-max",          0.8f);
float* s_obstructionRadius         = Vars::getFloat("sound-obstruction-radius",       2.0f);
int*   s_obstructionOpt0           = Vars::getInt  ("sound-obstruction-opt0",         1);
int*   s_obstructionOpt1           = Vars::getInt  ("sound-obstruction-opt1",         1);
int*   s_obstructionDisable        = Vars::getInt  ("sound-obstruction-disable",      0);
int*   s_obstructionReuseFrames    = Vars::getInt  ("sound-obstruction-reuse-frames", 0);
int*   s_obstructionMaxReuseFrames = Vars::getInt  ("sound-obstruction-max-reuse-frames", 15);
int*   s_optLateLoading            = Vars::getInt  ("opt-late-loading",               0);
}  

#if !DEDICATED

 

namespace {

inline Vec3  vec3(float x, float y, float z) /* RECON: unverified */ { Vec3 v; v.x = x; v.y = y; v.z = z; return v; }
inline float lengthSq(const Vec3& v)         /* RECON: unverified */ { return v.x * v.x + v.y * v.y + v.z * v.z; }
inline float length(const Vec3& v)           /* RECON: unverified */ { return sqrtf(lengthSq(v)); }
inline Vec3  operator+(const Vec3& a, const Vec3& b) /* RECON: unverified */ { return vec3(a.x + b.x, a.y + b.y, a.z + b.z); }
inline Vec3  operator-(const Vec3& a, const Vec3& b) /* RECON: unverified */ { return vec3(a.x - b.x, a.y - b.y, a.z - b.z); }
inline Vec3  operator*(const Vec3& a, float s)       /* RECON: unverified */ { return vec3(a.x * s, a.y * s, a.z * s); }
inline Vec3  cross(const Vec3& a, const Vec3& b)      
/* RECON: unverified */ {
    return vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
 
 
inline int normalise(Vec3& v)
/* RECON: unverified */ {
    const float lenSq = lengthSq(v);
    if (fabsf(lenSq - 1.0f) >= 1.1920929e-7f)
    {
        if (fabsf(lenSq) < 1.1920929e-7f)
        {
            v = vec3(0.0f, 0.0f, 0.0f);
            return -20001;
        }
        const float s = 1.0f / sqrtf(lenSq);
        v.x *= s; v.y *= s; v.z *= s;
    }
    return 0;
}
 
inline float clampf(float value, float low, float high)
/* RECON: unverified */ {
    float v = value;
    if (value >= high)
        v = high;
    if (v < low)
        return low;
    return v;
}


 
class SoundObstructionPredicator : public world::ObjectPredicator      
{
public:
    explicit SoundObstructionPredicator(world::IObject* ignoreRoot) : m_ignoreRoot(ignoreRoot) /* RECON: unverified */ {}
     
    virtual bool predicate(world::IObject* object)
    /* RECON: unverified */ {
        return object->getTemplate()->getClassID() != world::CID_SoldierTemplate
            && (object->getFlags() & world::IObject::OFHasCollision) != 0
            && m_ignoreRoot != world::getRootParent(object);
    }
     
    virtual unsigned int getFlags() const /* RECON: unverified */ { return 256; }
    virtual bool performCulling(world::IObject*) /* RECON: unverified */ { return true; }
    virtual bool predicateSurface(int) /* RECON: unverified */ { return true; }
    world::IObject* m_ignoreRoot;                                        
};

 
 
float computeListenerReverb(const Vec3& position)                        
/* RECON: unverified */ {
    world::ObjectFlagPredicatorEx predicator(0x1000100u, 8u);
    world::IObject* hitObject = 0;
    Vec3 hitPoint  = vec3(0.0f, 0.0f, 0.0f);
    Vec3 hitNormal = vec3(0.0f, 0.0f, 0.0f);
    int  hitPart   = 0;
    const float* rayLength = Vars::getFloat("sound-raylength", 15.0f);

    Vec3 from = vec3(position.x + 0.4f, position.y, position.z + 0.3f);
    Vec3 dir  = vec3(0.0f, *rayLength, 0.0f);
    if (!world::objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart, from, dir,
                                             &predicator, false, true, false, true, 0))
        return 0.0f;
    const float ceiling1 = hitPoint.y - position.y;

    from = vec3(position.x - 0.4f, position.y, position.z - 0.3f);
    if (!world::objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart, from, dir,
                                             &predicator, false, true, false, true, 0))
        return 0.0f;
    const float ceiling = (hitPoint.y - position.y + ceiling1) * 0.5f;

    dir = vec3(0.0f, -*rayLength, 0.0f);
    if (!world::objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart, position, dir,
                                             &predicator, false, true, false, true, 0))
        return 0.0f;
    const float height = position.y - hitPoint.y + ceiling;

    const float maxReverb = clampf(*Vars::getFloat("sound-maxreverb", 0.5f), 0.0f, 1.0f);
    const float steepness = clampf(*Vars::getFloat("sound-reverb-steepness", 0.98f), 0.0f, 1.0f);
    const float h         = clampf(height, 0.0f, *rayLength);
    return maxReverb * h / ((1.0f - steepness) * *rayLength + steepness * h);
}

}  


 


 
 
BfSound::BfSound()
    : m_refCount(1),
      m_showStats(false),
      m_showSoundSources(false),
      m_muteCount(0),
      m_savedMasterVolume(0.0f),
      m_windSound(0),
      m_windFactor(0.0f),
      m_windParam(0.0f),
      m_windPlaying(false),
      m_windOn(false),
      m_forceUpdate(false)
/* RECON: unverified */ {
    m_tinnitus.state   = 0;
    m_tinnitus.attack  = 0.5f;
    m_tinnitus.hold    = 2.0f;
    m_tinnitus.release = 2.0f;
    m_tinnitus.volume  = 0.8f;
    m_listenerMatrix   = Mat4::getIdentity();
    m_listenerVelocity = vec3(0.0f, 0.0f, 0.0f);
    for (int g = 0; g < 8; ++g)
    {
        m_groups[g].volume  = 1.0f;
        m_groups[g].current = 1.0f;
        m_groups[g].target  = 1.0f;
    }
    for (int s = 0; s < 4; ++s)
        m_muteStates[s] = false;
}

 
 
 
 
BfSound::~BfSound()
/* RECON: unverified */ {
    g_system->storeAndTurnOffFPUExceptions();
    if (g_soundEngine)
    {
        g_soundEngine->setSoundFileIO(0);
        g_soundEngine->setSoundTrace(0);
    }
    for (unsigned int i = 0; i < m_sounds.size(); ++i)
        if (m_sounds[i])
            m_sounds[i]->release();
    m_menuSounds.clear();                     
    m_soundIds.clear();
    eventManager->unregisterEventHandler(ECCore, this);
    eventManager->unregisterEventHandler(ECSound, this);
    g_system->restoreFPUExceptions();
}

 
 
 
 
void BfSound::init()
/* RECON: unverified */ {
    g_system->storeAndTurnOffFPUExceptions();
    eventManager->registerEvent(ECSound, 6000, std::string("drawSoundDebugPrimitives"));
    if (!eventManager->registerEventHandler(ECCore, this, 0))
    {
        Debug(DebugTypeError, "Sound/BfSound.cpp", 311, "")
            << "Failed to register BfSound as event handler for ECCore.";
        g_system->restoreFPUExceptions();
        return;
    }
    if (!eventManager->registerEventHandler(ECSound, this, 0))
    {
        Debug(DebugTypeError, "Sound/BfSound.cpp", 317, "")
            << "Failed to register BfSound as event handler for ECSound.";
        g_system->restoreFPUExceptions();
        return;
    }
    engine()->setSoundFileIO(this);
    engine()->setSoundTrace(this);
    engine()->setProfilerClient(profilerClient);
    engine()->setListenerReverb(0.0f);
    engine()->setProperty("soundfile-use-usagerefcount", 1.0f);
    if (*s_optLateLoading)
        engine()->setInteractiveMode(true);
    g_system->restoreFPUExceptions();
}

 
void  BfSound::addRef()  /* RECON: unverified */ { ++m_refCount; }
int   BfSound::getRef()  /* RECON: unverified */ { return m_refCount; }
 
int   BfSound::release()
/* RECON: unverified */ {
    const int r = --m_refCount;
    if (r == 0)
        delete this;                                                     
    return r;
}
 
 
void* BfSound::queryInterface(unsigned int iid) const
/* RECON: unverified */ {
    if (iid == 1)
        return const_cast<BfSound*>(this);
    return iid == 9985003u ? const_cast<BfSound*>(this) : 0;
}


 


 
 
 
 
 
 
 
 
void BfSound::update(int steps)
/* RECON: unverified */ {
    g_system->storeAndTurnOffFPUExceptions();
    if (steps <= 0 && !m_forceUpdate)
    {
        g_system->restoreFPUExceptions();
        return;
    }
    Vec3 velocity = vec3(0.0f, 0.0f, 0.0f);
    Mat4 listener = Mat4::getIdentity();
    bool windActive = false;
    world::IPlayer* player = world::playerManager->getLocalHumanPlayer();
    if (player)
    {
        world::ICameraObject* camera = player->getCamera();
        if (camera)
            listener = camera->getTransformation(0.0f);
        if (player->hasFirstPersonView())
        {
            world::IObject* vehicle = player->getVehicle();
            if (vehicle)
            {
                world::IObject* root = world::getRootParent(vehicle);
                world::IPhysicsNode* node = static_cast<world::IPhysicsNode*>(    
                    world::object_detail::LayoutAccess::physicsNode(root));
                if (node)
                {
                    velocity   = node->getPositionalSpeed();
                    windActive = true;
                }
                m_ignoreObject = world::getRootParent(vehicle)->getWeakPtr();
            }
        }
    }
    update(steps, listener, velocity, windActive);
    g_system->restoreFPUExceptions();
}

 
 
 
 
 
void BfSound::update(int steps, const Mat4& listener, const Vec3& velocity, bool windActive)
/* RECON: unverified */ {
    g_system->storeAndTurnOffFPUExceptions();
    if (steps > 0 || m_forceUpdate)
    {
        updateWind(windActive);
        updateGroups();
        m_listenerVelocity = velocity;
        m_listenerMatrix   = listener;
        const Vec3* translation = reinterpret_cast<const Vec3*>(&m_listenerMatrix.m[12]);
        ISoundEngine* e = engine();
        e->setListenerReverb(computeListenerReverb(*translation));
        engine()->setListenerPosition(translation);
        engine()->setListenerOrientation(reinterpret_cast<const Vec3*>(&m_listenerMatrix.m[8]),
                                         reinterpret_cast<const Vec3*>(&m_listenerMatrix.m[4]));
        engine()->setListenerVelocity(&m_listenerVelocity);
        engine()->update(m_forceUpdate ? 1 : steps);
        if (m_forceUpdate && fabsf(m_groups[0].target - m_groups[0].current) <= 1.1920929e-7f)
            m_forceUpdate = false;
    }
    g_system->restoreFPUExceptions();
}

 
 
 
 
void BfSound::updateWind(bool active)
/* RECON: unverified */ {
    if (!m_windSound)
        return;
    m_windParam = clampf(length(m_listenerVelocity) / m_windFactor, 0.0f, 1.0f);
    if (active)
    {
        if (m_windOn != m_windPlaying)
        {
            if (m_windOn)
                m_windSound->play();
            else
                m_windSound->stop();
            m_windPlaying = m_windOn;
        }
    }
    else
    {
        if (m_windPlaying)
            m_windSound->stop();
        m_windPlaying = false;
    }
}

 
 
 
 
 
 
 
void BfSound::updateGroups()
/* RECON: unverified */ {
    const bool s0 = m_muteStates[0], s1 = m_muteStates[1], s2 = m_muteStates[2], s3 = m_muteStates[3];
    m_groups[0].target = (s2 || s1) ? 0.0f : s3 ? 0.125f : s0 ? 0.25f : 1.0f;
    m_groups[1].target = s1 ? 0.0f : s0 ? 0.25f : 1.0f;
    m_groups[2].target = (s2 || s1) ? 0.0f : s0 ? 0.25f : 1.0f;
    m_groups[3].target = s1 ? 0.0f : s0 ? 0.25f : 1.0f;
    for (int g = 0; g < 8; ++g)
    {
        VolumeGroup& group = m_groups[g];
        const float current = group.current;
        const float target  = group.target;
        if (current <= target)
        {
            if (current < target)
            {
                float next = current + 0.06666667f;
                if (target < next)
                    next = target;
                group.current = next;
            }
        }
        else
        {
            float next = current - 0.06666667f;
            if (target >= next)
                next = target;
            group.current = next;
        }
        engine()->setVolumeForGroup(g, group.volume * group.current);
    }
    m_muteStates[3] = false;
    m_muteStates[0] = false;
}


 


 
 
 
ISound* BfSound::createSound(ISoundTemplate* t, world::IObject* object)
/* RECON: unverified */ {
    g_system->storeAndTurnOffFPUExceptions();
    ISound* s = t->createSound();
    s->setUserData(0, object);
    s->setUserData(1, 0);
    s->setUserData(2, 0);
    if (t->getIs3dSound())
        s->setObstructionEvaluator(this);
    g_system->restoreFPUExceptions();
    return s;
}

 
void BfSound::loadSoundFiles()
/* RECON: unverified */ {
    g_system->storeAndTurnOffFPUExceptions();
    engine()->loadSoundFiles();
    g_system->restoreFPUExceptions();
}

 
ISoundEngine* BfSound::engine() const /* RECON: unverified */ { return g_soundEngine; }

 
void BfSound::playSound(int id)
/* RECON: unverified */ {
    ISound* s = getSound(id);
    if (s)
        s->play();
}
 
void BfSound::stopSound(int id)
/* RECON: unverified */ {
    ISound* s = getSound(id);
    if (s)
        s->stop();
}
 
void BfSound::playSound(const std::string& name) /* RECON: unverified */ { playSound(getSoundId(name)); }
 
void BfSound::stopSound(const std::string& name) /* RECON: unverified */ { stopSound(getSoundId(name)); }

 
int BfSound::getSoundId(const std::string& name) const
/* RECON: unverified */ {
    std::map<std::string, int>::const_iterator it = m_soundIds.find(name);
    if (it == m_soundIds.end())
        return -1;
    return it->second;
}

 
 
ISound* BfSound::getSound(int id) const
/* RECON: unverified */ {
    if (id == -1)
        return 0;
    if (id < 0x1000000)
        return m_sounds[id];
    return m_menuSounds[id - 0x1000000];
}
 
ISound* BfSound::getSound(const std::string& name) const /* RECON: unverified */ { return getSound(getSoundId(name)); }

 
 
 
 
 
void BfSound::addSound(const std::string& name)
/* RECON: unverified */ {
    world::IObjectTemplate* t =
        world::objectTemplateManager->createTemplate(9986001u, std::string("S_Game_") + name);
    ISoundObjectTemplate* soundTemplate = static_cast<SoundObjectTemplate*>(t);
    ISound* sound = 0;
    if (soundTemplate->impl())
        sound = soundTemplate->impl()->createSound();
    std::map<std::string, int>::iterator it = m_soundIds.find(name);
    if (it == m_soundIds.end())
    {
        m_soundIds[name] = static_cast<int>(m_sounds.size());
        m_sounds.push_back(sound);
    }
    else
    {
        const int id = it->second;
        if (m_sounds[id])
            m_sounds[id]->release();
        m_sounds[id] = sound;
    }
}

 
 
 
void BfSound::addMenuSound(const std::string& name, const std::string& file, float volume, bool loop)
/* RECON: unverified */ {
    ISoundTemplate* t = engine()->createTemplate();
    if (!t)
        return;
    setTemplateFilenames(t, file);
    t->setVolume(volume);
    t->setIs3dSound(false);
    t->setLoopCount(loop ? 0u : 1u);
    t->setStopType(0);
    t->setFlags(t->getFlags() | 1u);
    t->setIsUsed();
    t->setVolumeGroup(3);
    ISound* sound = t->createSound();
    t->release();
    std::map<std::string, int>::iterator it = m_soundIds.find(name);
    if (it == m_soundIds.end())
    {
        m_soundIds[name] = static_cast<int>(m_menuSounds.size()) + 0x1000000;
        m_menuSounds.push_back(sound);
    }
    else
    {
        const int index = it->second - 0x1000000;
        if (m_menuSounds[index])
            m_menuSounds[index]->release();
        m_menuSounds[index] = sound;
    }
}

 
 
int BfSound::initialize(int quality, const std::string& provider, int voices)
/* RECON: unverified */ {
    g_system->storeAndTurnOffFPUExceptions();
    int q = quality;
    if (quality < 0)
        q = 0;
    else if (quality > 2)
        q = 2;
    m_providerName = provider;
    const int result = engine()->initialize(static_cast<SoundQuality>(q), m_providerName.c_str(), voices);
    g_system->restoreFPUExceptions();
    return result;
}

 
int BfSound::qualityLevel() const /* RECON: unverified */ { return engine()->getQualityLevel(); }

 
 
 
void BfSound::addTrigger(const std::string& name)
/* RECON: unverified */ {
    if (engine()->getQualityLevel() != 2 || engine()->numTriggers() <= 0)
    {
        world::IObjectTemplate* t = world::objectTemplateManager->getTemplate(name, 9986001u);
        if (t)
        {
            ISoundObjectTemplate* soundTemplate = static_cast<SoundObjectTemplate*>(t);
            soundTemplate->setIsUsed();
            engine()->addTrigger(soundTemplate->impl());
        }
    }
}

 
void BfSound::removeTrigger(SoundObjectTemplate* t)
/* RECON: unverified */ {
    engine()->removeTrigger(static_cast<ISoundObjectTemplate*>(t)->impl());
}

void* BfSound::getTriggerList() /* RECON: unverified */ { return 0; }

 
void BfSound::setProperty(const std::string& name, float value)
/* RECON: unverified */ {
    engine()->setProperty(name.c_str(), value);
}

 
std::string BfSound::getProperty(const std::string& name) const
/* RECON: unverified */ {
    const float value = engine()->getProperty(name.c_str());
    std::stringstream out;
    out << value;
    return out.str();
}

 
void BfSound::setReverb(const std::string& name)
/* RECON: unverified */ {
    engine()->setReverb(name.c_str());
}

 
 
 
 
void BfSound::tinnitusSetup(const std::string& names, float attack, float hold, float release,
                            float volume)
/* RECON: unverified */ {
    g_system->storeAndTurnOffFPUExceptions();
    if (engine())
    {
        std::vector<const char*> pieces;
        std::string scratch;
        parseTemplateFilenames(&pieces, &scratch, names);
        engine()->setTinnitusSound(pieces.empty() ? 0 : &pieces[0], static_cast<int>(pieces.size()));
        m_tinnitus.attack  = attack;
        m_tinnitus.hold    = hold;
        m_tinnitus.state   = 0;
        m_tinnitus.release = release;
        m_tinnitus.volume  = volume;
    }
    g_system->restoreFPUExceptions();
}

void* BfSound::getTinnitusSetup() const /* RECON: unverified */ { return const_cast<TinnitusSetup*>(&m_tinnitus); }

 
void BfSound::startTinnitus()
/* RECON: unverified */ {
    g_system->storeAndTurnOffFPUExceptions();
    if (engine())
        engine()->startTinnitus(m_tinnitus.attack, m_tinnitus.hold, m_tinnitus.release,
                                m_tinnitus.volume, 0);
    m_tinnitus.state = 1;
    g_system->restoreFPUExceptions();
}
 
void BfSound::stopTinnitus()
/* RECON: unverified */ {
    g_system->storeAndTurnOffFPUExceptions();
    if (engine())
        engine()->stopTinnitus(true);
    m_tinnitus.state = 2;
    g_system->restoreFPUExceptions();
}
 
 
void BfSound::startManDown()
/* RECON: unverified */ {
    g_system->storeAndTurnOffFPUExceptions();
    if (engine())
        engine()->startTinnitus(m_tinnitus.attack, -1.0f, m_tinnitus.release, m_tinnitus.volume, 1);
    m_tinnitus.state = 1;
    g_system->restoreFPUExceptions();
}
 
void BfSound::stopManDown()
/* RECON: unverified */ {
    g_system->storeAndTurnOffFPUExceptions();
    if (engine())
        engine()->stopTinnitus(false);
    m_tinnitus.state = 2;
    g_system->restoreFPUExceptions();
}

 
 
 
void BfSound::windSetup(const std::string& name, float factor)
/* RECON: unverified */ {
    if (factor < 1.0f)
        factor = 1.0f;
    world::IObjectTemplate* t = world::objectTemplateManager->getTemplate(name, 9986001u);
    if (!t)
        return;
    ISoundObjectTemplate* soundTemplate = static_cast<SoundObjectTemplate*>(t);
    soundTemplate->setIsUsed();
    if (m_windSound)
    {
        m_windSound->release();
        m_windSound = 0;
    }
    m_windSound = soundTemplate->impl()->createSound();
    m_windParam = 0.0f;
    m_windSound->setVolumeEvaluator(0, &m_windParam);
    m_windSound->setPitchEvaluator(0, &m_windParam);
    m_windFactor  = factor;
    m_windOn      = false;
    m_windPlaying = false;
}

 
void BfSound::startWind()                                                
/* RECON: unverified */ {
    if (engine()->getQualityLevel() != 2)
        m_windOn = true;
}
 
void BfSound::stopWind() /* RECON: unverified */ { m_windOn = false; }

 
bool BfSound::isOutdoors(const Vec3& position)
/* RECON: unverified */ {
    return computeListenerReverb(position) == 0.0f;
}

void BfSound::setShowStats(bool b)               /* RECON: unverified */ { m_showStats = b; }
 
bool BfSound::getShowStats() const               /* RECON: unverified */ { return m_showStats; }
 
void BfSound::setShowSoundSources(bool b)        /* RECON: unverified */ { m_showSoundSources = b; }
 
bool BfSound::getShowSoundSources() const        /* RECON: unverified */ { return m_showSoundSources; }

 
 
 
void BfSound::mute()
/* RECON: unverified */ {
    if (m_muteCount == 0)
    {
        m_savedMasterVolume = engine()->getMasterVolume();
        engine()->setMasterVolume(0.0f);
    }
    ++m_muteCount;
}
 
void BfSound::unmute()
/* RECON: unverified */ {
    if (m_muteCount-- == 1)
        engine()->setMasterVolume(m_savedMasterVolume);
}

 
void BfSound::setVolumeForGroup(int group, float volume)
/* RECON: unverified */ {
    if (group >= 0 && group < 8)
        m_groups[group].volume = clampf(volume, 0.0f, 1.0f);
}
 
float BfSound::getVolumeForGroup(int group) const                        
/* RECON: unverified */ {
    if (static_cast<unsigned int>(group) >= 8u)
        return 1.0f;
    return m_groups[group].volume;
}

 
void BfSound::setMuteState(MuteState state, bool b)                      
/* RECON: unverified */ {
    m_muteStates[state] = b;
}

 
 
std::string BfSound::getAllSoundTemplates() const
/* RECON: unverified */ {
    std::ostringstream out;
    std::list<world::IObjectTemplate*>* templates = world::objectTemplateManager->getGlobalTemplateList();
    for (std::list<world::IObjectTemplate*>::iterator it = templates->begin(); it != templates->end(); ++it)
    {
        if ((*it)->getClassID() == 9986001u)
            out << (*it)->getName() << '\n';
    }
    return out.str();
}

 
 
void BfSound::tweakTemplate(const std::string& name, float volume, float pitch, float minDistance,
                            float halfVolumeDistance, float reverbLevel, float soundRadius)
/* RECON: unverified */ {
    world::IObjectTemplate* t = world::objectTemplateManager->getTemplate(name, 9986001u);
    if (t)
        static_cast<SoundObjectTemplate*>(t)->tweak(volume, pitch, minDistance, halfVolumeDistance,
                                                    reverbLevel, soundRadius);
}

 
 
bool BfSound::loadMusic(const std::string& name)
/* RECON: unverified */ {
    if (name == "")
        return engine()->loadMusic(0);
    return engine()->loadMusic(name.c_str());
}

 
void BfSound::setForceUpdate()           /* RECON: unverified */ { m_forceUpdate = true; }
 
bool BfSound::getForceUpdate() const     /* RECON: unverified */ { return m_forceUpdate; }


 
 

 
void* BfSound::open(const char* name)
/* RECON: unverified */ {
    return io::fileManager->open(std::string(name), io::FILEMODE_READ, static_cast<io::FileAccess>(0), 0);
}
 
int BfSound::close(void* handle)
/* RECON: unverified */ {
    return static_cast<io::IStream*>(handle)->release();
}
 
 
 
 
int BfSound::seek(void* handle, int offset, int origin)
/* RECON: unverified */ {
    io::INonlinearStream* stream = static_cast<io::INonlinearStream*>(static_cast<io::IStream*>(handle));
    if (!stream)
        return 0;
    if (origin == 0)
        stream->seek(io::SEEKORIGIN_BEGIN, offset);
    else if (origin == 1)
        stream->seek(io::SEEKORIGIN_CURRENT, offset);
    else if (origin == 2)
        stream->seek(io::SEEKORIGIN_END, offset);
    return stream->getPosition();
}
 
int BfSound::read(void* handle, void* buffer, int bytes)
/* RECON: unverified */ {
    return static_cast<int>(static_cast<io::IStream*>(handle)->read(buffer, bytes));
}


 
 

 
void BfSound::handleEvent(EventCategory category, unsigned int id, EventNode*  , void* data)
/* RECON: unverified */ {
    if (category == ECSound)
    {
        if (id == 6000)
        {
            drawStats();
            drawSoundSources();
        }
        else
        {
            Debug(DebugTypeError, "Sound/BfSound.cpp", 993, "") << "Unknown ECSound event: " << id;
        }
        return;
    }
    if (category != ECCore)
        return;
    if (id == 3)                                     
    {
        loadGameSounds();
         
        std::string& out = io::Console::ignoredString_;
        io::mainConsole->run(std::string("Common/Sound/AudioTweak.con"), std::string(), std::string(),
                             std::string(), std::string(), std::string(), std::string(),
                             std::string(), std::string(), out);
        int fileCount = 0;
        g_soundEngine->getSoundFiles(&fileCount);
        NextLoadPart part;
        part.steps  = fileCount;
        part.weight = 1.0f;
        part.name   = "Sounds";
        eventManager->postEvent(ECCore, 4, &part, 0.0f);    
        g_soundEngine->loadSoundFiles();
    }
    else if (id == 9)                                
    {
        typedef std::vector<std::pair<std::string, std::string> > InfoRows;
        InfoRows& rows = *static_cast<InfoRows*>(data);
        rows.push_back(std::make_pair(std::string("- Sound -"), std::string("")));
        rows.push_back(std::make_pair(std::string("Initialized"),
                                      std::string(engine()->isInitialized() ? "Yes" : "No")));
        if (engine()->isInitialized())
        {
            const SoundStats* stats = static_cast<const SoundStats*>(engine()->getStats());
            rows.push_back(std::make_pair(std::string("Provider"), std::string(stats->providerInfo)));
            rows.push_back(std::make_pair(std::string("MaxVoices"), formatString("%d", stats->maxVoices)));
            rows.push_back(std::make_pair(std::string("Quality"),
                                          formatString("%d", engine()->getQualityLevel())));
        }
    }
}

 
 
 
 
void BfSound::loadGameSounds()
/* RECON: unverified */ {
    eventManager->postEvent(ECHud, 7, const_cast<char*>("Loading Sounds.."), 0.0f);
    m_sounds.reserve(64);
     
    std::string& out = io::Console::ignoredString_;
    io::mainConsole->run(std::string("Common/Sound/GameSounds.con"), std::string(), std::string(),
                         std::string(), std::string(), std::string(), std::string(), std::string(),
                         std::string(), out);
    io::mainConsole->run(std::string("Common/Sound/ModGameSounds.con"), std::string(), std::string(),
                         std::string(), std::string(), std::string(), std::string(), std::string(),
                         std::string(), out);
    for (unsigned int i = 0; i < m_sounds.size(); ++i)
        if (m_sounds[i])
            m_sounds[i]->getTemplate()->setIsUsed();
}

 
 
 
void BfSound::drawStats()
/* RECON: unverified */ {
    if (!m_showStats || !io::mainConsole || io::mainConsole->getConsoleActive())
        return;
    const SoundStats* stats = static_cast<const SoundStats*>(g_bfSound->engine()->getStats());
    std::vector<std::string> lines;
    lines.reserve(32);
    if (stats)
    {
        lines.push_back(formatString("Provider            : %s", stats->providerInfo));
        lines.push_back(formatString("Quality Level       : %s", qualityToString(static_cast<SoundQuality>(engine()->getQualityLevel()))));
        lines.push_back(formatString("Playing samples     : %u", stats->playing));
        lines.push_back(formatString("Active samples      : %u", stats->waiting));
        lines.push_back(formatString("Inactive samples    : %u", stats->delayed));
        lines.push_back(formatString("Allocated voices    : %u", stats->sources));
        lines.push_back(formatString("Max voices          : %u", stats->maxVoices));
        lines.push_back(formatString("#Static buffers     : %u", stats->alBuffers));
        lines.push_back(formatString("Static buf mem MB   : %f", stats->loadedSampleBytes * 0.00000095367432));
        lines.push_back(formatString("#Streaming buffers  : %u", stats->streamingBuffers));
        lines.push_back(formatString("Streaming sys mem MB: %f", stats->streamedBytes * 0.00000095367432));
        lines.push_back(formatString("Streaming buf mem MB: %f", stats->streamingBufferBytes * 0.00000095367432));
        lines.push_back(formatString("Total buffer mem MB : %f",
                                     (stats->streamingBufferBytes + stats->loadedSampleBytes) * 0.00000095367432));
        lines.push_back(formatString("Loaded samples      : %u", stats->loadedFiles));
        lines.push_back(formatString("#Sounds             : %u", stats->sounds));
        lines.push_back(formatString("#Samples            : %u", stats->samples));
        lines.push_back(formatString("Master volume       : %f", engine()->getMasterVolume()));
        lines.push_back(formatString("Effects volume      : %f", engine()->getVolumeForGroup(0)));
        lines.push_back(formatString("Music volume        : %f", engine()->getVolumeForGroup(1)));
        lines.push_back(formatString("Doppler effect      : %f", engine()->getDopplerEffect()));
        lines.push_back(formatString("Interactive Mode    : %s", engine()->getInteractiveMode() ? "Yes" : "No"));
        const Vec3* listener = engine()->getListenerPosition();
        lines.push_back(formatString("Listener position   : %f/%f/%f", listener->x, listener->y, listener->z));
        lines.push_back(formatString("Listener reverb     : %f", engine()->getListenerReverb()));
         
    }
    else
    {
        lines.push_back(std::string("No stats available."));
    }
    geom::IDebugTextWriter* writer =
        static_cast<geom::IDebugTextWriter*>(classManager->getSingleton(std::string("DebugTextWriterFixed")));
    writer->queueGroupColoured(1, 1, 0xFF000000u, lines, 0, 0, 0);
    writer->queueGroupColoured(0, 0, 0xFF00FF00u, lines, 0, 0, 0);
}

namespace {

 
 
void transformRow(float* v, const Mat4& m)
/* RECON: unverified */ {
    const float x = v[0], y = v[1], z = v[2], w = v[3];
    v[0] = x * m.m[0] + w * m.m[12] + y * m.m[4] + z * m.m[8];
    v[1] = x * m.m[1] + w * m.m[13] + y * m.m[5] + z * m.m[9];
    v[2] = x * m.m[2] + w * m.m[14] + y * m.m[6] + z * m.m[10];
    v[3] = w * m.m[15] + y * m.m[7] + z * m.m[11] + x * m.m[3];
}

}  

 
 
 
 
 
 
 
void BfSound::drawSoundSources()
/* RECON: unverified */ {
    if (!m_showSoundSources)
        return;
    int count = 0;
    const PlayingSampleInfo* sample = engine()->queryPlayingSamples(&count);
    geom::IDebugCircleDrawer* circleDrawer =
        static_cast<geom::IDebugCircleDrawer*>(classManager->getSingleton(std::string("DebugCircleDrawer")));
    geom::IDebugLineDrawer* lineDrawer =
        static_cast<geom::IDebugLineDrawer*>(classManager->getSingleton(std::string("DebugLineDrawer")));
    geom::IDebugTextWriter* textWriter =
        static_cast<geom::IDebugTextWriter*>(classManager->getSingleton(std::string("DebugTextWriter")));
    dx9rend::IRenderer* renderer =
        static_cast<dx9rend::IRenderer*>(classManager->getSingleton(std::string("Renderer")));
    for (int i = 0; i < count; ++i, ++sample)
    {
        const float x = sample->position.x;
        const float y = sample->position.y;
        const float z = sample->position.z;

        float clip[4] = { x, y, z, 1.0f };
        transformRow(clip, *renderer->getRenderView()->getInverseViewMatrixPtr());    
        transformRow(clip, *renderer->getRenderView()->getProjectionMatrixPtr());     
        const float w = clip[3];
        if (clip[0] >= -w && clip[0] < w && clip[1] >= -w && clip[1] < w && clip[2] >= 0.0f && clip[2] < w)
        {
            const float* viewport = renderer->getRenderView()->getViewport();         
            const float inverseW = 1.0f / w;
            const int sx = static_cast<int>((clip[0] * inverseW + 1.0f) * viewport[2] * 0.5f);
            const int sy = static_cast<int>((1.0f - clip[1] * inverseW) * viewport[3] * 0.5f);
            std::vector<std::string> lines;
            char text[400];
            std::sprintf(text, "O: %.2f", static_cast<double>(sample->obstruction));
            lines.push_back(std::string(text));
            std::sprintf(text, "V: %.2f", static_cast<double>(sample->volume));
            lines.push_back(std::string(text));
            std::sprintf(text, "P: %.2f", static_cast<double>(sample->pitch));
            lines.push_back(std::string(text));
            textWriter->queueGroupColoured(sx + 2, sy + 2, 0xFF000000u, lines, 0, 0, 0);
            textWriter->queueGroupColoured(sx + 1, sy + 1, 0xFFFFFFFFu, lines, 0, 0, 0);
        }

        lineDrawer->drawD3dxLine(x - 0.2f, y, z, x + 0.2f, y, z, 0xFF0000FFu, 1.0f);
        lineDrawer->drawD3dxLine(x, y - 0.2f, z, x, y + 0.2f, z, 0xFF0000FFu, 1.0f);
        lineDrawer->drawD3dxLine(x, y, z - 0.2f, x, y, z + 0.2f, 0xFF0000FFu, 1.0f);

        Vec3 up;
        up.x = 0.0f; up.y = 1.0f; up.z = 0.0f;
        circleDrawer->drawCircle(up, sample->position, sample->minDistance, 0xFF0000FFu, false, 0xFF);
        const float outer = sample->maxDistance > 0.0f ? sample->maxDistance
                                                       : sample->minDistance + sample->minDistance;
        circleDrawer->drawCircle(up, sample->position, outer, 0xFF00FF00u, false, 0xFF);

        const Vec3 v = sample->velocity;
        if (v.x * v.x + v.z * v.z + v.y * v.y > 0.1f)
            lineDrawer->drawD3dxLine(x, y, z, x + v.x, y + v.y, z + v.z, 0xFFFF0000u, 1.0f);
    }
}


 

 
 
float BfSound::evaluate(ISound* sound, const Vec3* position)
/* RECON: unverified */ {
    if (*s_obstructionDisable)
        return 0.0f;
    Vec3 from[3];
    Vec3 dir[3];
    for (int r = 0; r < 3; ++r)
    {
        from[r] = vec3(0.0f, 0.0f, 0.0f);
        dir[r]  = vec3(0.0f, 0.0f, 0.0f);
    }
    const Vec3* listener = engine()->getListenerPosition();
    dir[0] = *position - *listener;
    float radius = sound->getTemplate()->getRadius();
    if (radius <= 0.0f)
        radius = 0.05f;
    const float distance = sqrtf(lengthSq(dir[0])) - radius - *s_listenerRadius;
    if (distance <= 0.0f)
        return 0.0f;

    if (*s_obstructionOpt1)
    {
        const unsigned int cached = static_cast<unsigned int>(reinterpret_cast<size_t>(sound->getUserData(2)));
        if (cached && (cached >> 16))
        {
            const unsigned int next = (((cached >> 16) - 1) << 16) | (cached & 0xFFFFu);
            sound->setUserData(2, reinterpret_cast<void*>(static_cast<size_t>(next)));
            return static_cast<float>(next & 0xFFFFu) * 1.5259022e-05f;     
        }
    }
    sound->setUserData(2, 0);

    Vec3 n = dir[0];
    normalise(n);
    listener = engine()->getListenerPosition();
    from[0] = *listener + n * *s_listenerRadius;
    const float reach = radius + *s_listenerRadius;
    dir[0] = dir[0] - n * reach;
    Vec3 up = (fabsf(n.y) >= 0.99f) ? vec3(1.0f, 0.0f, 0.0f) : vec3(0.0f, 1.0f, 0.0f);
    const Vec3 right = cross(up, n);
    up = cross(n, right);
    listener = engine()->getListenerPosition();
    from[1] = *listener + right * *s_listenerRadius;
    dir[1]  = (*position + right * radius) - from[1];
    listener = engine()->getListenerPosition();
    from[2] = *listener + up * *s_listenerRadius;
    dir[2]  = (*position + up * radius) - from[2];

    world::IObject* hitObject = 0;
    Vec3 hitPoint[3];
    for (int r = 0; r < 3; ++r)
        hitPoint[r] = vec3(0.0f, 0.0f, 0.0f);
    Vec3 hitNormal = vec3(0.0f, 0.0f, 0.0f);
    int  hitPart   = 0;
    const unsigned int start =
        *s_obstructionOpt0 ? static_cast<unsigned int>(reinterpret_cast<size_t>(sound->getUserData(1))) : 0u;
    const bool near = distance <= 40.0f;
    const unsigned int rayCount = near ? 3u : 1u;
    SoundObstructionPredicator predicator(m_ignoreObject.get());
    unsigned int i = (rayCount > 1u) ? start : 0u;
    const unsigned int end = start + rayCount;
    unsigned int ray = 0;
    for (; i < end; ++i)
    {
        ray = i % rayCount;
        if (!world::objectManager->intersectLine(hitObject, hitPoint[ray], hitNormal, hitPart,
                                                 from[ray], dir[ray], &predicator,
                                                 near, true, false, true, 0))
        {
            sound->setUserData(1, reinterpret_cast<void*>(static_cast<size_t>(ray)));
            break;
        }
    }

    float obstruction = 0.0f;
    if (i == end)
    {
        world::IObject* owner = static_cast<world::IObject*>(sound->getUserData(0));
        if (!owner || world::getRootParent(owner) != world::getRootParent(hitObject))
        {
            const float blocked   = length(hitPoint[0] - from[0]);
            const float invRadius = 1.0f / *s_obstructionRadius;
            const float remaining = (distance - blocked) * invRadius;
            const float a1 = atan2f(blocked * invRadius, 1.0f);
            const float a2 = atan2f(remaining, 1.0f);
            obstruction = clampf((1.0f - (a1 + a2) * 0.31830987f) * *s_obstructionMax, 0.0f, 1.0f);
        }
    }
    if (*s_obstructionOpt1)
    {
        float d = distance;
        if (d >= 1000.0f)
            d = 1000.0f;
        const unsigned int frames = static_cast<unsigned int>(static_cast<int>(expf(d * 0.01f + 1.0f)));
        unsigned int reuse = frames + static_cast<unsigned int>(*s_obstructionReuseFrames);
        if (reuse > static_cast<unsigned int>(*s_obstructionMaxReuseFrames))
            reuse = static_cast<unsigned int>(*s_obstructionMaxReuseFrames);
        const unsigned int packed =
            (reuse << 16) | (static_cast<unsigned int>(static_cast<int>(obstruction * 65535.0f)) & 0xFFFFu);
        sound->setUserData(2, reinterpret_cast<void*>(static_cast<size_t>(packed)));
    }
    return obstruction;
}
#endif  


 

namespace {

const char* const kBfSoundConsoleTag = "sound.bfsound";      

 
 
inline SoundObjectTemplate* activeSoundTemplate()
/* RECON: unverified */ {
    return static_cast<SoundObjectTemplate*>(world::getActiveTemplate(9986001u));
}
inline ISoundObjectTemplate* soundTemplate() /* RECON: unverified */ { return activeSoundTemplate(); }
inline ISoundTemplate*       soundImpl()     /* RECON: unverified */ { return getActiveSoundObjectTemplate(); }

}  

BF2_CONSOLE_OBJECT("ObjectTemplate", 2, 17)
 
 
 
BF2_CONSOLE_PROPERTY_FN_VALUE(soundFilename, std::string, soundTemplate() != 0,
                        soundTemplate()->getFilename(), soundTemplate()->setFilename, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_VALUE(volumeEnvelope, std::string, soundTemplate() != 0,
                        soundTemplate()->getVolumeEnvelope(), soundTemplate()->setVolumeEnvelope, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_VALUE(pitchEnvelope, std::string, soundTemplate() != 0,
                        soundTemplate()->getPitchEnvelope(), soundTemplate()->setPitchEnvelope, kBfSoundConsoleTag)
 
 
BF2_CONSOLE_PROPERTY_FN_RANGED_T(loopCount, int, soundTemplate() != 0,
                        soundTemplate()->getLoopCount(), soundTemplate()->setLoopCount, 0, 100000, 1, kBfSoundConsoleTag)
 
 
 
 
BF2_CONSOLE_PROPERTY_FN_RANGED_ORDERED_T(minDistance, float, soundTemplate() != 0,
                        soundTemplate()->getMinDistance(), soundTemplate()->setMinDistance, 0.01f, 30000.0f, 0.5f, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_RANGED_ORDERED_T(halfVolumeDistance, float, soundTemplate() != 0,
                        soundTemplate()->getHalfVolumeDistance(), soundTemplate()->setHalfVolumeDistance, 0.0f, 30000.0f, 1.0f, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_RANGED_ORDERED_T(volume, float, soundTemplate() != 0,
                        soundTemplate()->getVolume(), soundTemplate()->setVolume, 0.0f, 1.0f, 0.01f, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_RANGED_ORDERED_T(pitch, float, soundTemplate() != 0,
                        soundTemplate()->getPitch(), soundTemplate()->setPitch, 0.2f, 5.0f, 0.01f, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_RANGED_ORDERED_T(reverbLevel, float, soundTemplate() != 0,
                        soundTemplate()->getReverbLevel(), soundTemplate()->setReverbLevel, 0.0f, 1.0f, 0.01f, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN(soundRadius, float, soundTemplate() != 0,
                        soundTemplate()->getSoundRadius(), soundTemplate()->setSoundRadius, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN(lowSamples, int, soundTemplate() != 0,
                        soundTemplate()->getLowSamples(), soundTemplate()->setLowSamples, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN(mediumSamples, int, soundTemplate() != 0,
                        soundTemplate()->getMediumSamples(), soundTemplate()->setMediumSamples, kBfSoundConsoleTag)
 
BF2_CONSOLE_PROPERTY_FN(is3dSound, bool, soundTemplate() != 0 && soundImpl() != 0,
                        soundImpl()->getIs3dSound(), soundImpl()->setIs3dSound, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN(stopType, int, soundTemplate() != 0 && soundImpl() != 0,
                        soundImpl()->getStopType(), soundImpl()->setStopType, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_RANGED_T(pan, float, soundTemplate() != 0 && soundImpl() != 0,
                        soundImpl()->getPan(), soundImpl()->setPan, 0.0f, 1.0f, 0.01f, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN(position, Vec3, soundTemplate() != 0 && soundImpl() != 0,
                        soundImpl()->getPosition(), soundImpl()->setPosition, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN(coneDirection, Vec3, soundTemplate() != 0 && soundImpl() != 0,
                        soundImpl()->getDirection(), soundImpl()->setDirection, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_RANGED_T(coneInnerAngle, float, soundTemplate() != 0 && soundImpl() != 0,
                        soundImpl()->getConeInnerAngle(), soundImpl()->setConeInnerAngle, 0.0f, 360.0f, 1.0f, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_RANGED_T(coneOuterAngle, float, soundTemplate() != 0 && soundImpl() != 0,
                        soundImpl()->getConeOuterAngle(), soundImpl()->setConeOuterAngle, 0.0f, 360.0f, 1.0f, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_RANGED_T(coneOuterVolume, float, soundTemplate() != 0 && soundImpl() != 0,
                        soundImpl()->getConeOuterVolume(), soundImpl()->setConeOuterVolume, 0.0f, 1.0f, 0.01f, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_RANGED_T(globalEffectLevel, float, soundTemplate() != 0 && soundImpl() != 0,
                        soundImpl()->getGlobalEffectLevel(), soundImpl()->setGlobalEffectLevel, 0.0f, 1.0f, 0.01f, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN(volumeGroup, int, soundTemplate() != 0 && soundImpl() != 0,
                        soundImpl()->getVolumeGroup(), soundImpl()->setVolumeGroup, kBfSoundConsoleTag)

 
 
namespace /* RECON: unverified */ {

inline bool facadeActive() { return g_bfSound != 0; }
inline bool engineActive() { return getSoundEngineAccess() != 0; }

void consoleRemoveAllTriggers()                              { getSoundEngineAccess()->removeAllTriggers(); }
void consoleAddSound(const std::string& name)                { g_bfSound->addSound(name); }
void consolePlaySound(const std::string& name)               { g_bfSound->playSound(name); }
void consoleStopSound(const std::string& name)               { g_bfSound->stopSound(name); }
void consoleAddTrigger(const std::string& name)              { g_bfSound->addTrigger(name); }
void consoleSetReverb(const std::string& name)               { g_bfSound->setReverb(name); }
void consoleSetProperty(const std::string& name, float v)    { g_bfSound->setProperty(name, v); }
void consoleWindSetup(const std::string& name, float factor) { g_bfSound->windSetup(name, factor); }
void consoleSetVolumeForGroup(int group, float volume)       { g_bfSound->setVolumeForGroup(group, volume); }
std::string consoleGetAllSoundTemplates()                    { return g_bfSound->getAllSoundTemplates(); }
void consoleTinnitusSetup(const std::string& names, float attack, float hold, float release, float volume)
{
    g_bfSound->tinnitusSetup(names, attack, hold, release, volume);
}

 
 
 
class SoundConsoleBinding : public ConsoleObjectBaseImpl
{
protected:
    SoundConsoleBinding(const char* function, int minArgs, int maxArgs, const char* returnType)
    {
        m_objectName     = consoleDefaultName();
        m_access         = consoleDefaultAccess();
        m_category       = consoleDefaultCategory();
        m_functionName   = function;
        m_type           = 0;
        m_minNoArgs      = minArgs;
        m_maxNoArgs      = maxArgs;
        m_returnType     = returnType;
        m_hasReturnValue = false;
        m_isDynamic      = false;
    }
    void arguments(const char* a0, const char* a1 = 0, const char* a2 = 0, const char* a3 = 0,
                   const char* a4 = 0, const char* a5 = 0, const char* a6 = 0)
    {
        const char* types[7] = { a0, a1, a2, a3, a4, a5, a6 };
        int n = 0;
        for (; n < 7 && types[n]; ++n)
        {
            m_argTypes[n] = types[n];
            m_argNeedsConversion[n] = (std::string(types[n]) == "std::string") ? 0 : -1;
        }
        consoleBindingList(kBfSoundConsoleTag).push_back(this);
    }
public:
    virtual bool isObjectActive() const { return facadeActive(); }
    BF2_CC_NO_RETURN_AS_STRING
    BF2_CC_COMMON_HOOKS
};

 
class SoundInitializeBinding : public SoundConsoleBinding
{
public:
    SoundInitializeBinding() : SoundConsoleBinding("initialize", 3, 3, "SoundInitResult")
    { arguments("int", "std::string", "int"); }
    virtual void executeObjectMethod()
    {
        if (m_argCount != 3) return;
        const int quality = BF2_CC_ARG(int, 0);
        const std::string provider = BF2_CC_ARG(std::string, 1);
        const int voices = BF2_CC_ARG(int, 2);
        m_hasReturnValue = false;
        g_bfSound->initialize(quality, provider, voices);
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        BF2_CC_CONVERT(int, 1)
        BF2_CC_CONVERT(std::string, 2)
        BF2_CC_CONVERT(int, 3)
    }
};

 
class SoundAddMenuSoundBinding : public SoundConsoleBinding
{
public:
    SoundAddMenuSoundBinding() : SoundConsoleBinding("addMenuSound", 2, 4, "void")
    { arguments("std::string", "std::string", "float", "bool"); }
    virtual void executeObjectMethod()
    {
        if (m_argCount < 2 || m_argCount > 4) return;
        const std::string name = BF2_CC_ARG(std::string, 0);
        const std::string filename = BF2_CC_ARG(std::string, 1);
        const float volume = m_argCount >= 3 ? BF2_CC_ARG(float, 2) : 1.0f;
        const bool loop = m_argCount == 4 ? BF2_CC_ARG(bool, 3) : false;
        m_hasReturnValue = false;
        g_bfSound->addMenuSound(name, filename, volume, loop);
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        BF2_CC_CONVERT(std::string, 1)
        BF2_CC_CONVERT(std::string, 2)
        BF2_CC_CONVERT(float, 3)
        BF2_CC_CONVERT(bool, 4)
    }
};

 
class SoundGetPropertyBinding : public SoundConsoleBinding
{
public:
    SoundGetPropertyBinding() : SoundConsoleBinding("getProperty", 1, 1, "std::string")
    { arguments("std::string"); }
    virtual void executeObjectMethod()
    {
        if (m_argCount != 1) return;
        const std::string name = BF2_CC_ARG(std::string, 0);
        m_hasReturnValue = false;
        g_bfSound->getProperty(name);
    }
    virtual void setArgFromString(int index, const std::string& value) { BF2_CC_CONVERT(std::string, 1) }
};

 
class SoundTweakTemplateBinding : public SoundConsoleBinding
{
public:
    SoundTweakTemplateBinding() : SoundConsoleBinding("tweakTemplate", 7, 7, "void")
    { arguments("std::string", "float", "float", "float", "float", "float", "float"); }
    virtual void executeObjectMethod()
    {
        if (m_argCount != 7) return;
        const std::string name = BF2_CC_ARG(std::string, 0);
        const float volume = BF2_CC_ARG(float, 1);
        const float pitch = BF2_CC_ARG(float, 2);
        const float minDistance = BF2_CC_ARG(float, 3);
        const float halfVolumeDistance = BF2_CC_ARG(float, 4);
        const float reverbLevel = BF2_CC_ARG(float, 5);
        const float soundRadius = BF2_CC_ARG(float, 6);
        m_hasReturnValue = false;
        g_bfSound->tweakTemplate(name, volume, pitch, minDistance, halfVolumeDistance, reverbLevel, soundRadius);
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        BF2_CC_CONVERT(std::string, 1)
        BF2_CC_CONVERT(float, 2)
        BF2_CC_CONVERT(float, 3)
        BF2_CC_CONVERT(float, 4)
        BF2_CC_CONVERT(float, 5)
        BF2_CC_CONVERT(float, 6)
        BF2_CC_CONVERT(float, 7)
    }
};

 
class SoundLoadMusicBinding : public SoundConsoleBinding
{
public:
    SoundLoadMusicBinding() : SoundConsoleBinding("loadMusic", 1, 1, "bool") { arguments("std::string"); }
    virtual void executeObjectMethod()
    {
        if (m_argCount != 1) return;
        const std::string filename = BF2_CC_ARG(std::string, 0);
        m_hasReturnValue = false;
        g_bfSound->loadMusic(filename);
    }
    virtual void setArgFromString(int index, const std::string& value) { BF2_CC_CONVERT(std::string, 1) }
};

 
class SoundPlayMusicBinding : public SoundConsoleBinding
{
public:
    SoundPlayMusicBinding() : SoundConsoleBinding("playMusic", 0, 0, "bool")
    { consoleBindingList(kBfSoundConsoleTag).push_back(this); }
    virtual bool isObjectActive() const { return engineActive(); }
    virtual void executeObjectMethod()
    {
        if (m_argCount != 0) return;
        m_hasReturnValue = false;
        getSoundEngineAccess()->playMusic();
    }
    virtual void setArgFromString(int, const std::string&) {}
};

 
class SoundStopMusicBinding : public SoundConsoleBinding
{
public:
    SoundStopMusicBinding() : SoundConsoleBinding("stopMusic", 1, 1, "bool") { arguments("float"); }
    virtual bool isObjectActive() const { return engineActive(); }
    virtual void executeObjectMethod()
    {
        if (m_argCount != 1) return;
        const float fade = BF2_CC_ARG(float, 0);
        m_hasReturnValue = false;
        getSoundEngineAccess()->stopMusic(fade);
    }
    virtual void setArgFromString(int index, const std::string& value) { BF2_CC_CONVERT(float, 1) }
};

 
class SoundGetVolumeForGroupBinding : public SoundConsoleBinding
{
public:
    SoundGetVolumeForGroupBinding() : SoundConsoleBinding("getVolumeForGroup", 1, 1, "float")
    { arguments("int"); }
    virtual void executeObjectMethod()
    {
        if (m_argCount != 1) return;
        m_hasReturnValue = false;
        g_bfSound->getVolumeForGroup(BF2_CC_ARG(int, 0));
    }
    virtual void setArgFromString(int index, const std::string& value) { BF2_CC_CONVERT(int, 1) }
};

}
 
BF2_CONSOLE_OBJECT("Sound", 2, 17)
BF2_CONSOLE_PROPERTY_FN_VALUE(masterVolume, float, engineActive(),
                        getSoundEngineAccess()->getMasterVolume(), getSoundEngineAccess()->setMasterVolume, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_VALUE(listenerReverb, float, engineActive(),
                        getSoundEngineAccess()->getListenerReverb(), getSoundEngineAccess()->setListenerReverb, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_VALUE(dopplerEffect, float, engineActive(),
                        getSoundEngineAccess()->getDopplerEffect(), getSoundEngineAccess()->setDopplerEffect, kBfSoundConsoleTag)
BF2_CONSOLE_METHOD_0_ACTIVE(removeAllTriggers, consoleRemoveAllTriggers, engineActive(), kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_VALUE(interactiveMode, bool, engineActive(),
                        getSoundEngineAccess()->getInteractiveMode(), getSoundEngineAccess()->setInteractiveMode, kBfSoundConsoleTag)
namespace /* RECON: unverified */ { SoundInitializeBinding s_soundInitializeBinding; }
BF2_CONSOLE_METHOD_1_VALUE_ACTIVE(addSound, consoleAddSound, facadeActive(), std::string, kBfSoundConsoleTag)
namespace /* RECON: unverified */ { SoundAddMenuSoundBinding s_soundAddMenuSoundBinding; }
BF2_CONSOLE_METHOD_1_VALUE_ACTIVE(playSound, consolePlaySound, facadeActive(), std::string, kBfSoundConsoleTag)
BF2_CONSOLE_METHOD_1_VALUE_ACTIVE(stopSound, consoleStopSound, facadeActive(), std::string, kBfSoundConsoleTag)
BF2_CONSOLE_METHOD_5_VALUE_ACTIVE(tinnitusSetup, consoleTinnitusSetup, facadeActive(), std::string, float, float, float, float, kBfSoundConsoleTag)
BF2_CONSOLE_METHOD_2_VALUE_ACTIVE(windSetup, consoleWindSetup, facadeActive(), std::string, float, kBfSoundConsoleTag)
BF2_CONSOLE_METHOD_1_VALUE_ACTIVE(addTrigger, consoleAddTrigger, facadeActive(), std::string, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_VALUE(showStats, bool, facadeActive(),
                        g_bfSound->getShowStats(), g_bfSound->setShowStats, kBfSoundConsoleTag)
BF2_CONSOLE_PROPERTY_FN_VALUE(showSoundSources, bool, facadeActive(),
                        g_bfSound->getShowSoundSources(), g_bfSound->setShowSoundSources, kBfSoundConsoleTag)
BF2_CONSOLE_METHOD_2_VALUE_ACTIVE(setProperty, consoleSetProperty, facadeActive(), std::string, float, kBfSoundConsoleTag)
namespace /* RECON: unverified */ { SoundGetPropertyBinding s_soundGetPropertyBinding; }
BF2_CONSOLE_METHOD_1_VALUE_ACTIVE(setReverb, consoleSetReverb, facadeActive(), std::string, kBfSoundConsoleTag)
BF2_CONSOLE_METHOD_0_RET_ACTIVE(getAllSoundTemplates, consoleGetAllSoundTemplates, std::string, facadeActive(), kBfSoundConsoleTag)
namespace /* RECON: unverified */ { SoundTweakTemplateBinding s_soundTweakTemplateBinding; }
namespace { SoundLoadMusicBinding s_soundLoadMusicBinding; }
namespace { SoundPlayMusicBinding s_soundPlayMusicBinding; }
namespace { SoundStopMusicBinding s_soundStopMusicBinding; }
BF2_CONSOLE_METHOD_2_ACTIVE(setVolumeForGroup, consoleSetVolumeForGroup, facadeActive(), int, float, kBfSoundConsoleTag)
namespace /* RECON: unverified */ { SoundGetVolumeForGroupBinding s_soundGetVolumeForGroupBinding; }
ConsoleObjectList& bfSoundConsoleObjects() /* RECON: unverified */ { return consoleBindingList(kBfSoundConsoleTag); }

}  
}  

 
BF2_CONSOLE_OBJECT("Sound", 2, 17)
/* RECON: missing 33:10380 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass131::getObjectRangeAsString */
/* RECON: missing 33:10795 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass144::getObjectRangeAsString */
/* RECON: missing 33:11088 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass132::~ConsoleClass132 */
/* RECON: missing 33:11307 dice::hfe::NullSound::play */
/* RECON: missing 33:11357 dice::hfe::NullSoundEngine::addTrigger */
/* RECON: missing 33:11411 dice::hfe::NullSound::playSample */
/* RECON: missing 33:11414 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass165::isObjectActive */
/* RECON: missing 33:11485 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass169::getObjectRange */
/* RECON: missing 33:11545 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass135::~ConsoleClass135 */
/* RECON: missing 33:11626 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass161::~ConsoleClass161 */
/* RECON: missing 33:11635 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass166::~ConsoleClass166 */
/* RECON: missing 33:11750 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass138::checkObjectRange */
/* RECON: missing 33:11900 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass131::~ConsoleClass131 */
/* RECON: missing 33:12073 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass182::getObjectRangeAsString */
/* RECON: missing 33:12085 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass163::isObjectActive */
/* RECON: missing 33:12137 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass137::checkObjectRange */
/* RECON: missing 33:12190 dice::hfe::NullSoundTemplate::setConeOuterAngle */
/* RECON: missing 33:12302 dice::hfe::NullSoundTemplate::setVolumeEnvelope */
/* RECON: missing 33:12478 dice::hfe::BfSoundModule::release */
/* RECON: missing 33:12480 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass179::getObjectRange */
/* RECON: missing 33:12534 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass163::checkObjectRange */
/* RECON: missing 33:12666 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass138::isObjectActive */
/* RECON: missing 33:12703 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass182::objectHasRange */
/* RECON: missing 33:13021 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass131::isObjectActive */
/* RECON: missing 33:13065 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass175::executeObjectMethod */
/* RECON: missing 33:13084 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass160::~ConsoleClass160 */
/* RECON: missing 33:13282 dice::hfe::NullSoundTemplate::getRadius */
/* RECON: missing 33:13328 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass176::objectHasRange */
/* RECON: missing 33:13365 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass131::objectHasRange */
/* RECON: missing 33:13371 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass173::getReturnValueAsString */
/* RECON: missing 33:13680 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass163::~ConsoleClass163 */
/* RECON: missing 33:13862 dice::hfe::NullSoundTemplate::setReverbLevel */
/* RECON: missing 33:13981 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass145::objectHasRange */
/* RECON: missing 33:14216 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass170::getReturnValueAsString */
/* RECON: missing 33:14374 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass150::~ConsoleClass150 */
/* RECON: missing 33:14391 dice::hfe::NullSoundEngine::setDopplerEffect */
/* RECON: missing 33:14462 dice::hfe::NullSoundEngine::getVolumeForGroup */
/* RECON: missing 33:14599 dice::hfe::NullSoundEngine::setListenerPosition */
/* RECON: missing 33:14661 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass173::isObjectActive */
/* RECON: missing 33:14701 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass177::isObjectActive */
/* RECON: missing 33:14923 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass163::setArgFromString */
/* RECON: missing 33:14940 dice::hfe::NullSoundEngine::get3dProviders */
/* RECON: missing 33:15107 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass145::~ConsoleClass145 */
/* RECON: missing 33:15146 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass128::getReturnValueAsString */
/* RECON: missing 33:15262 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass182::getObjectRange */
/* RECON: missing 33:15460 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass132::getObjectRangeAsString */
/* RECON: missing 33:15544 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass177::objectHasRange */
/* RECON: missing 33:15703 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass144::getReturnValueAsString */
/* RECON: missing 33:15753 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass176::getObjectRange */
/* RECON: missing 33:15810 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass165::executeObjectMethod */
/* RECON: missing 33:15901 dice::hfe::NullSoundEngine::setVolumeForGroup */
/* RECON: missing 33:15969 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass144::setArgFromString */
/* RECON: missing 33:16000 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass146::isObjectActive */
/* RECON: missing 33:16124 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass179::~ConsoleClass179 */
/* RECON: missing 33:16298 dice::hfe::NullSoundTemplate::setMaxSamples */
/* RECON: missing 33:16624 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass181::getReturnValueAsString */
/* RECON: missing 33:16706 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass182::executeObjectMethod */
/* RECON: missing 33:16710 dice::hfe::NullSoundEngine::removeAllTriggers */
/* RECON: missing 33:16717 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass176::executeObjectMethod */
/* RECON: missing 33:16763 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass174::~ConsoleClass174 */
/* RECON: missing 33:17120 dice::hfe::NullSound::playSampleAt */
/* RECON: missing 33:17133 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass135::~ConsoleClass135 */
/* RECON: missing 33:17283 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass162::getObjectRange */
/* RECON: missing 33:17368 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass145::checkObjectRange */
/* RECON: missing 33:17431 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass162::setArgFromString */
/* RECON: missing 33:17526 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass184::executeObjectMethod */
/* RECON: missing 33:17527 dice::hfe::NullSoundTemplate::getMinDistance */
/* RECON: missing 33:17564 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass162::executeObjectMethod */
/* RECON: missing 33:17580 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass143::isObjectActive */
/* RECON: missing 33:17605 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass147::executeObjectMethod */
/* RECON: missing 33:17840 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass137::getObjectRangeAsString */
/* RECON: missing 33:17849 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass151::~ConsoleClass151 */
/* RECON: missing 33:17856 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass130::checkObjectRange */
/* RECON: missing 33:17912 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass165::getReturnValueAsString */
/* RECON: missing 33:17985 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass147::getObjectRange */
/* RECON: missing 33:18064 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass179::~ConsoleClass179 */
/* RECON: missing 33:18092 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass177::setArgFromString */
/* RECON: missing 33:18237 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass162::objectHasRange */
/* RECON: missing 33:18289 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass178::getReturnValueAsString */
/* RECON: missing 33:18378 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass149::~ConsoleClass149 */
/* RECON: missing 33:18470 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass137::getReturnValueAsString */
/* RECON: missing 33:18717 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass172::getObjectRange */
/* RECON: missing 33:18881 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass180::objectHasRange */
/* RECON: missing 33:18957 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass161::isObjectActive */
/* RECON: missing 33:18995 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass165::checkObjectRange */
/* RECON: missing 33:19030 dice::hfe::NullSoundEngine::setSoundTrace */
/* RECON: missing 33:19213 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass163::~ConsoleClass163 */
/* RECON: missing 33:19503 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass129::getReturnValueAsString */
/* RECON: missing 33:19681 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass145::getReturnValueAsString */
/* RECON: missing 33:19774 dice::hfe::NullSoundEngine::getStats */
/* RECON: missing 33:19854 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass134::getObjectRange */
/* RECON: missing 33:19914 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass146::checkObjectRange */
/* RECON: missing 33:19921 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass161::executeObjectMethod */
/* RECON: missing 33:20108 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass177::executeObjectMethod */
/* RECON: missing 33:20202 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass145::~ConsoleClass145 */
/* RECON: missing 33:20365 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass180::getReturnValueAsString */
/* RECON: missing 33:20539 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass127::executeObjectMethod */
/* RECON: missing 33:20571 dice::hfe::NullSoundEngine::loadSoundFiles */
/* RECON: missing 33:20853 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass136::isObjectActive */
/* RECON: missing 33:21032 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass144::~ConsoleClass144 */
/* RECON: missing 33:21114 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass159::getObjectRange */
/* RECON: missing 33:21210 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass167::objectHasRange */
/* RECON: missing 33:21237 dice::hfe::NullSoundEngine::stopTinnitus */
/* RECON: missing 33:21386 dice::hfe::NullSoundTemplate::getVolume */
/* RECON: missing 33:21699 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass136::checkObjectRange */
/* RECON: missing 33:21759 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass150::objectHasRange */
/* RECON: missing 33:21767 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass178::checkObjectRange */
/* RECON: missing 33:21786 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass135::getReturnValueAsString */
/* RECON: missing 33:21856 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass183::setArgFromString */
/* RECON: missing 33:21872 _ZSt24__uninitialized_copy_auxIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe16SingletonRegInfoESt6vectorIS4_SaIS4_EEEES9_ET0_T_SB_SA_12__false_type */
/* RECON: missing 33:21919 dice::hfe::NullSound::stop */
/* RECON: missing 33:21940 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass179::getObjectRangeAsString */
/* RECON: missing 33:21965 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass148::isObjectActive */
/* RECON: missing 33:22639 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass170::getObjectRangeAsString */
/* RECON: missing 33:22641 dice::hfe::NullSoundTemplate::setConeOuterVolume */
/* RECON: missing 33:22727 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass169::executeObjectMethod */
/* RECON: missing 33:22731 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass170::setArgFromString */
/* RECON: missing 33:22960 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass161::getObjectRangeAsString */
/* RECON: missing 33:22977 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass181::executeObjectMethod */
/* RECON: missing 33:23038 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass150::~ConsoleClass150 */
/* RECON: missing 33:23043 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass175::~ConsoleClass175 */
/* RECON: missing 33:23168 dice::hfe::NullSound::isPlaying */
/* RECON: missing 33:23199 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass134::executeObjectMethod */
/* RECON: missing 33:23280 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass183::getObjectRange */
/* RECON: missing 33:23356 dice::hfe::NullSoundTemplate::getVolumeEnvelope */
/* RECON: missing 33:23416 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass127::setArgFromString */
/* RECON: missing 33:23482 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass151::~ConsoleClass151 */
/* RECON: missing 33:23633 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass175::checkObjectRange */
/* RECON: missing 33:23639 dice::hfe::NullSound::getUserData */
/* RECON: missing 33:23670 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass137::getObjectRange */
/* RECON: missing 33:23672 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass142::~ConsoleClass142 */
/* RECON: missing 33:23752 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass159::~ConsoleClass159 */
/* RECON: missing 33:23774 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass130::executeObjectMethod */
/* RECON: missing 33:23998 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass138::objectHasRange */
/* RECON: missing 33:23999 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass148::objectHasRange */
/* RECON: missing 33:24082 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass174::getReturnValueAsString */
/* RECON: missing 33:24096 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass132::getObjectDeltaAsString */
/* RECON: missing 33:24138 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass178::setArgFromString */
/* RECON: missing 33:24143 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass132::getObjectRange */
/* RECON: missing 33:24158 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass171::getObjectRangeAsString */
/* RECON: missing 33:24252 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass142::setArgFromString */
/* RECON: missing 33:24369 dice::hfe::NullSound::addRef */
/* RECON: missing 33:24409 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass167::setArgFromString */
/* RECON: missing 33:24472 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass167::~ConsoleClass167 */
/* RECON: missing 33:24877 dice::hfe::NullSoundEngine::stopAllSamples */
/* RECON: missing 33:24934 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass151::getObjectRangeAsString */
/* RECON: missing 33:24963 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass133::objectHasRange */
/* RECON: missing 33:25005 dice::hfe::NullSoundTemplate::getConeOuterVolume */
/* RECON: missing 33:25014 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass146::getObjectRangeAsString */
/* RECON: missing 33:25057 dice::hfe::NullSound::getParent */
/* RECON: missing 33:25117 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass146::~ConsoleClass146 */
/* RECON: missing 33:25122 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass143::~ConsoleClass143 */
/* RECON: missing 33:25584 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass151::objectHasRange */
/* RECON: missing 33:25619 dice::hfe::NullSound::getVolumeEvaluator */
/* RECON: missing 33:25640 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass138::getObjectRange */
/* RECON: missing 33:25649 dice::hfe::NullSoundEngine::getIsUnderwater */
/* RECON: missing 33:25678 dice::hfe::NullSound::playAt */
/* RECON: missing 33:25837 dice::hfe::BfSoundModule::queryInterface */
/* RECON: missing 33:26303 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass144::~ConsoleClass144 */
/* RECON: missing 33:26315 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass177::~ConsoleClass177 */
/* RECON: missing 33:26457 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass170::isObjectActive */
/* RECON: missing 33:26463 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass151::getObjectRange */
/* RECON: missing 33:26500 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass148::checkObjectRange */
/* RECON: missing 33:26579 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass165::~ConsoleClass165 */
/* RECON: missing 33:26611 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass184::isObjectActive */
/* RECON: missing 33:26672 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass130::isObjectActive */
/* RECON: missing 33:26857 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass178::~ConsoleClass178 */
/* RECON: missing 33:26891 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass135::objectHasRange */
/* RECON: missing 33:27067 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass173::~ConsoleClass173 */
/* RECON: missing 33:27112 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass130::getReturnValueAsString */
/* RECON: missing 33:27259 _ZNSt6vectorIN4dice3hfe16SingletonRegInfoESaIS2_EE13_M_insert_auxEN9__gnu_cxx17__normal_iteratorIPS2_S4_EERKS2_ */
/* RECON: missing 33:27314 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass161::checkObjectRange */
/* RECON: missing 33:27424 dice::hfe::NullSoundTemplate::setFilename */
/* RECON: missing 33:27443 dice::hfe::NullSoundTemplate::checkSampleAvailable */
/* RECON: missing 33:27514 dice::hfe::NullSoundEngine::setIsUnderwater */
/* RECON: missing 33:27566 dice::hfe::NullSoundEngine::setInteractiveMode */
/* RECON: missing 33:27594 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass175::objectHasRange */
/* RECON: missing 33:27667 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass180::getObjectRange */
/* RECON: missing 33:27873 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass128::getObjectRange */
/* RECON: missing 33:28034 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass147::objectHasRange */
/* RECON: missing 33:28090 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass142::getObjectRange */
/* RECON: missing 33:28155 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass163::objectHasRange */
/* RECON: missing 33:28210 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass137::executeObjectMethod */
/* RECON: missing 33:28273 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass160::getReturnValueAsString */
/* RECON: missing 33:28335 dice::hfe::NullSoundTemplate::setRadius */
/* RECON: missing 33:28428 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass171::getReturnValueAsString */
/* RECON: missing 33:28609 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass130::getObjectRange */
/* RECON: missing 33:28614 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass136::~ConsoleClass136 */
/* RECON: missing 33:28621 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass159::getObjectRangeAsString */
/* RECON: missing 33:28701 dice::hfe::NullSoundTemplate::createSound */
/* RECON: missing 33:28882 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass174::executeObjectMethod */
/* RECON: missing 33:28949 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass180::~ConsoleClass180 */
/* RECON: missing 33:28994 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass163::getObjectRange */
/* RECON: missing 33:29166 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass134::getObjectDeltaAsString */
/* RECON: missing 33:29231 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass171::setArgFromString */
/* RECON: missing 33:29302 dice::hfe::NullSoundEngine::setListenerReverb */
/* RECON: missing 33:29376 dice::hfe::NullSound::playSample */
/* RECON: missing 33:29554 dice::hfe::NullSoundEngine::setProfilerClient */
/* RECON: missing 33:29667 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass184::getReturnValueAsString */
/* RECON: missing 33:29857 dice::hfe::NullSound::getSoundFlags */
/* RECON: missing 33:29956 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass172::getObjectRangeAsString */
/* RECON: missing 33:30026 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass149::getObjectDeltaAsString */
/* RECON: missing 33:30042 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass180::checkObjectRange */
/* RECON: missing 33:30140 dice::hfe::NullSoundEngine::loadMusic */
/* RECON: missing 33:30255 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass132::objectHasRange */
/* RECON: missing 33:30288 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass131::getReturnValueAsString */
/* RECON: missing 33:30299 dice::hfe::NullSoundTemplate::NullSoundTemplate */
/* RECON: missing 33:30320 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass143::getReturnValueAsString */
/* RECON: missing 33:30385 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass169::getObjectRangeAsString */
/* RECON: missing 33:30427 dice::hfe::NullSoundTemplate::getPosition */
/* RECON: missing 33:30473 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass168::getReturnValueAsString */
/* RECON: missing 33:30793 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass143::setArgFromString */
/* RECON: missing 33:30948 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass168::executeObjectMethod */
/* RECON: missing 33:31035 dice::hfe::NullSoundTemplate::setPosition */
/* RECON: missing 33:31188 dice::hfe::NullSoundEngine::shutdown */
/* RECON: missing 33:31209 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass149::checkObjectRange */
/* RECON: missing 33:31309 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass170::executeObjectMethod */
/* RECON: missing 33:31324 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass160::isObjectActive */
/* RECON: missing 33:31555 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass129::checkObjectRange */
/* RECON: missing 33:31611 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass147::getObjectRangeAsString */
/* RECON: missing 33:31671 dice::hfe::NullSound::setObstructionEvaluator */
/* RECON: missing 33:31807 dice::hfe::NullSoundTemplate::getVolumeEvaluator */
/* RECON: missing 33:31855 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass150::getReturnValueAsString */
/* RECON: missing 33:31992 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass136::getObjectRange */
/* RECON: missing 33:32047 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass168::setArgFromString */
/* RECON: missing 33:32238 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass136::getObjectRangeAsString */
/* RECON: missing 33:32282 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass137::~ConsoleClass137 */
/* RECON: missing 33:32303 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass165::~ConsoleClass165 */
/* RECON: missing 33:32309 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass127::getObjectRangeAsString */
/* RECON: missing 33:32392 dice::hfe::NullSoundTemplate::getFilename */
/* RECON: missing 33:32452 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass182::setArgFromString */
/* RECON: missing 33:32643 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass181::getObjectRangeAsString */
/* RECON: missing 33:32692 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass181::checkObjectRange */
/* RECON: missing 33:32809 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass129::~ConsoleClass129 */
/* RECON: missing 33:32853 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass135::executeObjectMethod */
/* RECON: missing 33:32866 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass127::isObjectActive */
/* RECON: missing 33:33053 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass128::getObjectRangeAsString */
/* RECON: missing 33:33057 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass142::~ConsoleClass142 */
/* RECON: missing 33:33077 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass172::setArgFromString */
/* RECON: missing 33:33171 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass172::~ConsoleClass172 */
/* RECON: missing 33:33175 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass183::getReturnValueAsString */
/* RECON: missing 33:33252 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass167::executeObjectMethod */
/* RECON: missing 33:33392 dice::hfe::NullSoundTemplate::getIs3dSound */
/* RECON: missing 33:33487 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass166::setArgFromString */
/* RECON: missing 33:33489 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass136::setArgFromString */
/* RECON: missing 33:33552 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass148::getReturnValueAsString */
/* RECON: missing 33:33568 dice::hfe::NullSoundEngine::setSoundFileIO */
/* RECON: missing 33:33825 dice::hfe::NullSoundEngine::getListenerReverb */
/* RECON: missing 33:33874 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass136::getReturnValueAsString */
/* RECON: missing 33:33914 dice::hfe::NullSoundEngine::setTinnitusSound */
/* RECON: missing 33:34081 dice::hfe::NullSoundTemplate::getDirection */
/* RECON: missing 33:34218 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass174::checkObjectRange */
/* RECON: missing 33:34279 _ZNSt6vectorIN4dice3hfe12ClassRegInfoESaIS2_EE13_M_insert_auxEN9__gnu_cxx17__normal_iteratorIPS2_S4_EERKS2_ */
/* RECON: missing 33:34286 dice::hfe::NullSoundEngine::NullSoundEngine */
/* RECON: missing 33:34539 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass176::isObjectActive */
/* RECON: missing 33:34653 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass171::executeObjectMethod */
/* RECON: missing 33:34700 dice::hfe::NullSoundTemplate::setVolume */
/* RECON: missing 33:34729 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass137::setArgFromString */
/* RECON: missing 33:34817 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass130::getObjectRangeAsString */
/* RECON: missing 33:35083 dice::hfe::NullSoundTemplate::setPitchEnvelope */
/* RECON: missing 33:35184 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass149::objectHasRange */
/* RECON: missing 33:35228 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass145::getObjectRange */
/* RECON: missing 33:35265 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass130::setArgFromString */
/* RECON: missing 33:35397 dice::hfe::NullSoundTemplate::getFilenames */
/* RECON: missing 33:35456 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass183::objectHasRange */
/* RECON: missing 33:35571 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass166::getReturnValueAsString */
/* RECON: missing 33:35875 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass127::getReturnValueAsString */
/* RECON: missing 33:35936 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass138::setArgFromString */
/* RECON: missing 33:35991 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass146::getReturnValueAsString */
/* RECON: missing 33:36135 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass128::isObjectActive */
/* RECON: missing 33:36413 dice::hfe::NullSoundTemplate::setPan */
/* RECON: missing 33:36480 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass173::~ConsoleClass173 */
/* RECON: missing 33:36526 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass177::getObjectRange */
/* RECON: missing 33:36548 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass179::objectHasRange */
/* RECON: missing 33:36557 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass160::setArgFromString */
/* RECON: missing 33:36582 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass135::getObjectRangeAsString */
/* RECON: missing 33:36596 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass179::checkObjectRange */
/* RECON: missing 33:36634 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass166::~ConsoleClass166 */
/* RECON: missing 33:36673 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass161::setArgFromString */
/* RECON: missing 33:36836 dice::hfe::BfSoundModule::getRef */
/* RECON: missing 33:36868 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass162::getObjectRangeAsString */
/* RECON: missing 33:36874 dice::hfe::NullSound::playAt */
/* RECON: missing 33:36907 dice::hfe::NullSoundTemplate::addRef */
/* RECON: missing 33:36924 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass135::setArgFromString */
/* RECON: missing 33:37005 dice::hfe::NullSoundTemplate::setFilenames */
/* RECON: missing 33:37019 dice::hfe::NullSoundEngine::setReverb */
/* RECON: missing 33:37030 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass134::setArgFromString */
/* RECON: missing 33:37197 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass169::objectHasRange */
/* RECON: missing 33:37200 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass147::isObjectActive */
/* RECON: missing 33:37219 dice::hfe::NullSoundEngine::startTinnitus */
/* RECON: missing 33:37269 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass142::checkObjectRange */
/* RECON: missing 33:37317 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass137::isObjectActive */
/* RECON: missing 33:37320 dice::hfe::NullSoundEngine::setListenerVelocity */
/* RECON: missing 33:37401 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass148::getObjectRange */
/* RECON: missing 33:37412 dice::hfe::NullSoundEngine::playMusic */
/* RECON: missing 33:37573 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass171::objectHasRange */
/* RECON: missing 33:37806 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass180::~ConsoleClass180 */
/* RECON: missing 33:37846 dice::hfe::NullSoundTemplate::getStopType */
/* RECON: missing 33:37882 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass176::~ConsoleClass176 */
/* RECON: missing 33:37913 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass179::executeObjectMethod */
/* RECON: missing 33:37962 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass132::~ConsoleClass132 */
/* RECON: missing 33:38048 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass132::getReturnValueAsString */
/* RECON: missing 33:38116 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass160::~ConsoleClass160 */
/* RECON: missing 33:38195 dice::hfe::ClassFactory */
/* RECON: missing 33:38236 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass168::getObjectRange */
/* RECON: missing 33:38285 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass130::~ConsoleClass130 */
/* RECON: missing 33:38352 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass150::isObjectActive */
/* RECON: missing 33:38366 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass176::setArgFromString */
/* RECON: missing 33:38393 dice::hfe::NullSoundEngine::update */
/* RECON: missing 33:38518 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass178::getObjectRange */
/* RECON: missing 33:38598 dice::hfe::NullSoundTemplate::getConeInnerAngle */
/* RECON: missing 33:38756 dice::hfe::NullSoundEngine::setSWReverb */
/* RECON: missing 33:38780 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass147::~ConsoleClass147 */
/* RECON: missing 33:38784 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass148::~ConsoleClass148 */
/* RECON: missing 33:38833 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass165::setArgFromString */
/* RECON: missing 33:38890 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass184::~ConsoleClass184 */
/* RECON: missing 33:39187 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass133::getObjectRangeAsString */
/* RECON: missing 33:39440 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass175::setArgFromString */
/* RECON: missing 33:39489 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass169::setArgFromString */
/* RECON: missing 33:39631 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass174::getObjectRange */
/* RECON: missing 33:39719 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass137::objectHasRange */
/* RECON: missing 33:39761 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass129::setArgFromString */
/* RECON: missing 33:39789 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass160::getObjectRangeAsString */
/* RECON: missing 33:39793 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass175::getReturnValueAsString */
/* RECON: missing 33:39836 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass160::getObjectRange */
/* RECON: missing 33:39907 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass168::~ConsoleClass168 */
/* RECON: missing 33:39940 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass149::getObjectRange */
/* RECON: missing 33:40041 _ZSt24__uninitialized_copy_auxIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe12ClassRegInfoESt6vectorIS4_SaIS4_EEEES9_ET0_T_SB_SA_12__false_type */
/* RECON: missing 33:40044 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass128::setArgFromString */
/* RECON: missing 33:40096 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass143::getObjectRange */
/* RECON: missing 33:40151 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass131::executeObjectMethod */
/* RECON: missing 33:40178 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass182::checkObjectRange */
/* RECON: missing 33:40185 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass174::~ConsoleClass174 */
/* RECON: missing 33:40270 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass135::getObjectDeltaAsString */
/* RECON: missing 33:40313 dice::hfe::NullSoundEngine::isInitialized */
/* RECON: missing 33:40392 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass174::isObjectActive */
/* RECON: missing 33:40438 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass170::checkObjectRange */
/* RECON: missing 33:40498 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass138::executeObjectMethod */
/* RECON: missing 33:40693 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass133::executeObjectMethod */
/* RECON: missing 33:40709 dice::hfe::NullSoundTemplate::getVolumeGroup */
/* RECON: missing 33:41048 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass181::~ConsoleClass181 */
/* RECON: missing 33:41104 dice::hfe::NullSoundTemplate::getGlobalEffectLevel */
/* RECON: missing 33:41321 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass178::executeObjectMethod */
/* RECON: missing 33:41448 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass171::getObjectRange */
/* RECON: missing 33:41501 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass144::objectHasRange */
/* RECON: missing 33:41619 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass133::checkObjectRange */
/* RECON: missing 33:41671 dice::hfe::NullSound::release */
/* RECON: missing 33:41794 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass170::objectHasRange */
/* RECON: missing 33:41833 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass129::executeObjectMethod */
/* RECON: missing 33:41892 dice::hfe::NullSound::getPitchEvaluator */
/* RECON: missing 33:41893 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass151::isObjectActive */
/* RECON: missing 33:41945 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass127::objectHasRange */
/* RECON: missing 33:42021 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass136::executeObjectMethod */
/* RECON: missing 33:42049 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass170::getObjectRange */
/* RECON: missing 33:42242 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass184::objectHasRange */
/* RECON: missing 33:42249 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass159::checkObjectRange */
/* RECON: missing 33:42273 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass151::executeObjectMethod */
/* RECON: missing 33:42300 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass131::getObjectRange */
/* RECON: missing 33:42383 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass169::~ConsoleClass169 */
/* RECON: missing 33:42396 dice::hfe::NullSoundTemplate::getMaxSamples */
/* RECON: missing 33:42506 dice::hfe::NullSoundTemplate::setVolumeGroup */
/* RECON: missing 33:42546 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass175::isObjectActive */
/* RECON: missing 33:42771 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass132::executeObjectMethod */
/* RECON: missing 33:42870 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass143::checkObjectRange */
/* RECON: missing 33:42897 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass176::getObjectRangeAsString */
/* RECON: missing 33:43209 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass171::~ConsoleClass171 */
/* RECON: missing 33:43350 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass166::isObjectActive */
/* RECON: missing 33:43367 dice::hfe::NullSoundTemplate::getPitch */
/* RECON: missing 33:43399 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass166::checkObjectRange */
/* RECON: missing 33:43650 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass172::checkObjectRange */
/* RECON: missing 33:43799 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass136::objectHasRange */
/* RECON: missing 33:43952 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass160::objectHasRange */
/* RECON: missing 33:44037 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass165::objectHasRange */
/* RECON: missing 33:44051 dice::hfe::NullSoundEngine::createTemplate */
/* RECON: missing 33:44123 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass147::~ConsoleClass147 */
/* RECON: missing 33:44209 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass181::setArgFromString */
/* RECON: missing 33:44310 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass168::~ConsoleClass168 */
/* RECON: missing 33:44317 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass163::executeObjectMethod */
/* RECON: missing 33:44368 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass168::getObjectRangeAsString */
/* RECON: missing 33:44386 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass142::executeObjectMethod */
/* RECON: missing 33:44430 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass146::objectHasRange */
/* RECON: missing 33:44519 dice::hfe::NullSoundTemplate::setHalfVolumeDistance */
/* RECON: missing 33:44619 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass148::getObjectDeltaAsString */
/* RECON: missing 33:44658 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass147::getObjectDeltaAsString */
/* RECON: missing 33:44695 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass182::~ConsoleClass182 */
/* RECON: missing 33:44780 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass176::checkObjectRange */
/* RECON: missing 33:44875 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass149::executeObjectMethod */
/* RECON: missing 33:45029 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass143::objectHasRange */
/* RECON: missing 33:45085 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass166::objectHasRange */
/* RECON: missing 33:45093 dice::hfe::NullSoundTemplate::setLoopCount */
/* RECON: missing 33:45483 dice::hfe::NullSoundEngine::stopMusic */
/* RECON: missing 33:45519 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass127::~ConsoleClass127 */
/* RECON: missing 33:45663 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass150::setArgFromString */
/* RECON: missing 33:45678 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass144::getObjectDeltaAsString */
/* RECON: missing 33:45869 dice::hfe::NullSound::setUserData */
/* RECON: missing 33:45889 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass147::setArgFromString */
/* RECON: missing 33:46020 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass181::getObjectRange */
/* RECON: missing 33:46031 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass132::setArgFromString */
/* RECON: missing 33:46068 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass159::getReturnValueAsString */
/* RECON: missing 33:46136 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass163::getReturnValueAsString */
/* RECON: missing 33:46206 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass131::~ConsoleClass131 */
/* RECON: missing 33:46286 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass180::setArgFromString */
/* RECON: missing 33:46365 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass175::getObjectRangeAsString */
/* RECON: missing 33:46378 dice::hfe::NullSoundTemplate::setDirection */
/* RECON: missing 33:46452 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass138::getObjectRangeAsString */
/* RECON: missing 33:46540 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass134::getObjectRangeAsString */
/* RECON: missing 33:46752 dice::hfe::NullSound::setVolumeEvaluator */
/* RECON: missing 33:46800 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass151::checkObjectRange */
/* RECON: missing 33:46939 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass184::getObjectRange */
/* RECON: missing 33:46942 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass183::isObjectActive */
/* RECON: missing 33:46989 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass171::checkObjectRange */
/* RECON: missing 33:46995 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass169::getReturnValueAsString */
/* RECON: missing 33:47005 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass173::objectHasRange */
/* RECON: missing 33:47101 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass178::isObjectActive */
/* RECON: missing 33:47268 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass146::getObjectRange */
/* RECON: missing 33:47349 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass142::getReturnValueAsString */
/* RECON: missing 33:47363 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass148::setArgFromString */
/* RECON: missing 33:47399 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass149::~ConsoleClass149 */
/* RECON: missing 33:47414 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass172::getReturnValueAsString */
/* RECON: missing 33:47547 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass129::getObjectRangeAsString */
/* RECON: missing 33:47641 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass150::getObjectRangeAsString */
/* RECON: missing 33:47670 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass169::~ConsoleClass169 */
/* RECON: missing 33:47789 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass129::getObjectRange */
/* RECON: missing 33:47809 dice::hfe::NullSoundEngine::getDopplerEffect */
/* RECON: missing 33:47811 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass148::~ConsoleClass148 */
/* RECON: missing 33:47822 dice::hfe::NullSoundEngine::getProperty */
/* RECON: missing 33:47855 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass163::getObjectRangeAsString */
/* RECON: missing 33:47937 dice::hfe::NullSoundEngine::setProperty */
/* RECON: missing 33:48423 dice::hfe::NullSound::setSoundFlags */
/* RECON: missing 33:48566 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass147::getReturnValueAsString */
/* RECON: missing 33:48590 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass159::objectHasRange */
/* RECON: missing 33:48741 dice::hfe::NullSoundEngine::setListenerOrientation */
/* RECON: missing 33:48793 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass134::isObjectActive */
/* RECON: missing 33:48857 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass177::checkObjectRange */
/* RECON: missing 33:48873 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass178::getObjectRangeAsString */
/* RECON: missing 33:49021 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass167::getReturnValueAsString */
/* RECON: missing 33:49164 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass143::~ConsoleClass143 */
/* RECON: missing 33:49329 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass149::setArgFromString */
/* RECON: missing 33:49363 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass144::executeObjectMethod */
/* RECON: missing 33:49411 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass160::checkObjectRange */
/* RECON: missing 33:49458 dice::hfe::NullSoundTemplate::getFlags */
/* RECON: missing 33:49461 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass145::setArgFromString */
/* RECON: missing 33:49740 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass173::setArgFromString */
/* RECON: missing 33:49761 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass131::getObjectDeltaAsString */
/* RECON: missing 33:49776 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass144::isObjectActive */
/* RECON: missing 33:49963 dice::hfe::NullSoundEngine::getEaxVersion */
/* RECON: missing 33:49983 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass181::~ConsoleClass181 */
/* RECON: missing 33:49997 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass168::isObjectActive */
/* RECON: missing 33:50149 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass177::getObjectRangeAsString */
/* RECON: missing 33:50174 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass138::~ConsoleClass138 */
/* RECON: missing 33:50300 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass183::executeObjectMethod */
/* RECON: missing 33:50302 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass165::getObjectRangeAsString */
/* RECON: missing 33:50366 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass182::~ConsoleClass182 */
/* RECON: missing 33:50522 dice::hfe::NullSoundEngine::getQualityLevel */
/* RECON: missing 33:50552 dice::hfe::NullSoundEngine::queryPlayingSamples */
/* RECON: missing 33:50629 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass169::checkObjectRange */
/* RECON: missing 33:50718 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass167::getObjectRange */
/* RECON: missing 33:50753 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass176::~ConsoleClass176 */
/* RECON: missing 33:50913 dice::hfe::NullSoundTemplate::getPitchEvaluator */
/* RECON: missing 33:51081 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass146::setArgFromString */
/* RECON: missing 33:51114 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass183::getObjectRangeAsString */
/* RECON: missing 33:51220 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass145::executeObjectMethod */
/* RECON: missing 33:51373 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass180::isObjectActive */
/* RECON: missing 33:51390 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass160::executeObjectMethod */
/* RECON: missing 33:51474 dice::hfe::NullSound::setPitchEvaluator */
/* RECON: missing 33:51589 _ZNSt10_List_baseIPN4dice3hfe13ConsoleObjectESaIS3_EE7__clearEv */
/* RECON: missing 33:51591 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass161::getObjectRange */
/* RECON: missing 33:51747 dice::hfe::NullSound::play */
/* RECON: missing 33:51754 dice::hfe::NullSound::forceStop */
/* RECON: missing 33:51835 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass133::getObjectRange */
/* RECON: missing 33:51902 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass151::setArgFromString */
/* RECON: missing 33:51923 dice::hfe::NullSoundTemplate::getLoopCount */
/* RECON: missing 33:52045 dice::hfe::NullSound::getObstructionEvaluator */
/* RECON: missing 33:52063 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass130::objectHasRange */
/* RECON: missing 33:52097 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass179::getReturnValueAsString */
/* RECON: missing 33:52137 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass172::objectHasRange */
/* RECON: missing 33:52223 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass170::~ConsoleClass170 */
/* RECON: missing 33:52343 dice::hfe::NullSoundTemplate::setGlobalEffectLevel */
/* RECON: missing 33:52404 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass181::isObjectActive */
/* RECON: missing 33:52447 dice::hfe::NullSound::setParent */
/* RECON: missing 33:52453 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass166::executeObjectMethod */
/* RECON: missing 33:52472 dice::hfe::NullSoundEngine::setMasterVolume */
/* RECON: missing 33:52499 dice::hfe::NullSoundEngine::stopAmbient */
/* RECON: missing 33:52501 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass184::setArgFromString */
/* RECON: missing 33:52629 dice::hfe::NullSoundEngine::getListenerOrientationFacing */
/* RECON: missing 33:52745 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass138::getReturnValueAsString */
/* RECON: missing 33:53088 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass171::~ConsoleClass171 */
/* RECON: missing 33:53205 dice::hfe::NullSoundTemplate::getConeOuterAngle */
/* RECON: missing 33:53328 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass149::isObjectActive */
/* RECON: missing 33:53329 dice::hfe::NullSoundEngine::setUnderwaterOcclusion */
/* RECON: missing 33:53520 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass131::checkObjectRange */
/* RECON: missing 33:53682 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass180::executeObjectMethod */
/* RECON: missing 33:53721 dice::hfe::NullSoundEngine::getListenerOrientationUp */
/* RECON: missing 33:53766 dice::hfe::NullSoundEngine::initialize */
/* RECON: missing 33:54015 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass183::~ConsoleClass183 */
/* RECON: missing 33:54023 dice::hfe::NullSoundTemplate::getPan */
/* RECON: missing 33:54239 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass170::~ConsoleClass170 */
/* RECON: missing 33:54352 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass148::executeObjectMethod */
/* RECON: missing 33:54432 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass132::checkObjectRange */
/* RECON: missing 33:54459 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass175::~ConsoleClass175 */
/* RECON: missing 33:54473 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass182::getReturnValueAsString */
/* RECON: missing 33:54568 dice::hfe::NullSound::getTemplate */
/* RECON: missing 33:54918 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass127::checkObjectRange */
/* RECON: missing 33:54956 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass172::executeObjectMethod */
/* RECON: missing 33:55191 dice::hfe::NullSoundEngine::playAmbient */
/* RECON: missing 33:55422 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass169::isObjectActive */
/* RECON: missing 33:55449 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass162::isObjectActive */
/* RECON: missing 33:55523 dice::hfe::NullSoundEngine::getListenerVelocity */
/* RECON: missing 33:55564 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass173::getObjectRange */
/* RECON: missing 33:55649 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass151::getReturnValueAsString */
/* RECON: missing 33:55909 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass136::~ConsoleClass136 */
/* RECON: missing 33:56055 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass144::checkObjectRange */
/* RECON: missing 33:56316 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass137::~ConsoleClass137 */
/* RECON: missing 33:56318 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass172::~ConsoleClass172 */
/* RECON: missing 33:56358 dice::hfe::NullSoundEngine::getUnderwaterOcclusion */
/* RECON: missing 33:56445 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass182::isObjectActive */
/* RECON: missing 33:56574 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass134::objectHasRange */
/* RECON: missing 33:56752 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass134::~ConsoleClass134 */
/* RECON: missing 33:56754 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass142::isObjectActive */
/* RECON: missing 33:56865 dice::hfe::NullSound::playSampleAt */
/* RECON: missing 33:56922 dice::hfe::NullSoundEngine::getTrigger */
/* RECON: missing 33:56964 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass146::executeObjectMethod */
/* RECON: missing 33:57042 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass135::isObjectActive */
/* RECON: missing 33:57231 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass142::objectHasRange */
/* RECON: missing 33:57372 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass173::checkObjectRange */
/* RECON: missing 33:57551 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass129::objectHasRange */
/* RECON: missing 33:57584 dice::hfe::NullSoundTemplate::setFlags */
/* RECON: missing 33:57594 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass167::isObjectActive */
/* RECON: missing 33:57668 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass162::getReturnValueAsString */
/* RECON: missing 33:57735 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass177::~ConsoleClass177 */
/* RECON: missing 33:57811 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass133::setArgFromString */
/* RECON: missing 33:57846 dice::hfe::NullSoundEngine::getListenerPosition */
/* RECON: missing 33:57848 dice::hfe::NullSoundTemplate::setPitch */
/* RECON: missing 33:58541 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass150::getObjectDeltaAsString */
/* RECON: missing 33:58627 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass180::getObjectRangeAsString */
/* RECON: missing 33:58701 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass150::checkObjectRange */
/* RECON: missing 33:58751 dice::hfe::BfSoundModule::addRef */
/* RECON: missing 33:58840 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass176::getReturnValueAsString */
/* RECON: missing 33:58843 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass162::~ConsoleClass162 */
/* RECON: missing 33:58872 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass128::~ConsoleClass128 */
/* RECON: missing 33:58923 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass183::checkObjectRange */
/* RECON: missing 33:59052 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass138::~ConsoleClass138 */
/* RECON: missing 33:59215 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass143::getObjectRangeAsString */
/* RECON: missing 33:59276 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass133::getReturnValueAsString */
/* RECON: missing 33:59282 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass173::executeObjectMethod */
/* RECON: missing 33:59449 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass128::executeObjectMethod */
/* RECON: missing 33:59876 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass174::objectHasRange */
/* RECON: missing 33:60110 dice::hfe::NullSoundTemplate::setIsUsed */
/* RECON: missing 33:60252 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass135::getObjectRange */
/* RECON: missing 33:60448 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass133::getObjectDeltaAsString */
/* RECON: missing 33:60546 dice::hfe::NullSound::getIs1PSound */
/* RECON: missing 33:60553 dice::hfe::NullSoundTemplate::setConeInnerAngle */
/* RECON: missing 33:60594 dice::hfe::NullSoundTemplate::setMinDistance */
/* RECON: missing 33:60771 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass150::getObjectRange */
/* RECON: missing 33:60839 dice::hfe::NullSound::setIs1PSound */
/* RECON: missing 33:60937 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass162::checkObjectRange */
/* RECON: missing 33:61030 dice::hfe::NullSoundTemplate::getHalfVolumeDistance */
/* RECON: missing 33:61263 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass145::getObjectRangeAsString */
/* RECON: missing 33:61320 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass166::getObjectRangeAsString */
/* RECON: missing 33:61325 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass178::~ConsoleClass178 */
/* RECON: missing 33:61339 dice::hfe::NullSoundEngine::getSoundFiles */
/* RECON: missing 33:61424 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass167::getObjectRangeAsString */
/* RECON: missing 33:61577 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass142::getObjectRangeAsString */
/* RECON: missing 33:61598 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass144::getObjectRange */
/* RECON: missing 33:61719 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass168::checkObjectRange */
/* RECON: missing 33:61748 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass128::objectHasRange */
/* RECON: missing 33:61777 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass148::getObjectRangeAsString */
/* RECON: missing 33:61849 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass168::objectHasRange */
/* RECON: missing 33:62074 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass134::getReturnValueAsString */
/* RECON: missing 33:62087 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass161::getReturnValueAsString */
/* RECON: missing 33:62301 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass174::getObjectRangeAsString */
/* RECON: missing 33:62439 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass179::setArgFromString */
/* RECON: missing 33:62603 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass132::isObjectActive */
/* RECON: missing 33:62664 dice::hfe::NullSoundTemplate::getReverbLevel */
/* RECON: missing 33:62888 dice::hfe::NullSoundEngine::numTriggers */
/* RECON: missing 33:62998 dice::hfe::NullSoundTemplate::release */
/* RECON: missing 33:63013 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass167::checkObjectRange */
/* RECON: missing 33:63344 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass183::~ConsoleClass183 */
/* RECON: missing 33:63433 dice::hfe::NullSoundEngine::getMasterVolume */
/* RECON: missing 33:63450 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass127::getObjectRange */
/* RECON: missing 33:63522 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass159::~ConsoleClass159 */
/* RECON: missing 33:63644 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass159::setArgFromString */
/* RECON: missing 33:63699 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass146::~ConsoleClass146 */
/* RECON: missing 33:63745 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass128::checkObjectRange */
/* RECON: missing 33:63923 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass173::getObjectRangeAsString */
/* RECON: missing 33:63930 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass127::~ConsoleClass127 */
/* RECON: missing 33:64334 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass150::executeObjectMethod */
/* RECON: missing 33:64374 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass184::~ConsoleClass184 */
/* RECON: missing 33:64595 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass131::setArgFromString */
/* RECON: missing 33:64619 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass135::checkObjectRange */
/* RECON: missing 33:64707 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass134::checkObjectRange */
/* RECON: missing 33:64710 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass178::objectHasRange */
/* RECON: missing 33:64741 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass171::isObjectActive */
/* RECON: missing 33:64825 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass166::getObjectRange */
/* RECON: missing 33:64868 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass133::isObjectActive */
/* RECON: missing 33:64944 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass179::isObjectActive */
/* RECON: missing 33:65137 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass181::objectHasRange */
/* RECON: missing 33:65179 dice::hfe::NullSound::NullSound */
/* RECON: missing 33:65289 dice::hfe::NullSoundTemplate::setStopType */
/* RECON: missing 33:65324 dice::hfe::NullSoundTemplate::getPitchEnvelope */
/* RECON: missing 33:65351 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass129::~ConsoleClass129 */
/* RECON: missing 33:65532 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass133::~ConsoleClass133 */
/* RECON: missing 33:65576 dice::hfe::NullSoundTemplate::setIs3dSound */
/* RECON: missing 33:65597 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass129::isObjectActive */
/* RECON: missing 33:65666 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass159::isObjectActive */
/* RECON: missing 33:65896 dice::hfe::NullSoundEngine::getInteractiveMode */
/* RECON: missing 33:65915 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass147::checkObjectRange */
/* RECON: missing 33:65955 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass134::~ConsoleClass134 */
/* RECON: missing 33:65966 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass184::getObjectRangeAsString */
/* RECON: missing 33:66088 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass175::getObjectRange */
/* RECON: missing 33:66182 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass167::~ConsoleClass167 */
/* RECON: missing 33:66214 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass130::getObjectDeltaAsString */
/* RECON: missing 33:66313 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass149::getObjectRangeAsString */
/* RECON: missing 33:66353 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass177::getReturnValueAsString */
/* RECON: missing 33:66418 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass161::objectHasRange */
/* RECON: missing 33:66547 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass130::~ConsoleClass130 */
/* RECON: missing 33:66816 dice::hfe::NullSoundEngine::setTrigger */
/* RECON: missing 33:66878 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass143::executeObjectMethod */
/* RECON: missing 33:67083 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass149::getReturnValueAsString */
/* RECON: missing 33:67150 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass159::executeObjectMethod */
/* RECON: missing 33:67346 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass145::isObjectActive */
/* RECON: missing 33:67448 dice::hfe::NullSound::getSampleInfo */
/* RECON: missing 33:67533 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass184::checkObjectRange */
/* RECON: missing 33:67541 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass133::~ConsoleClass133 */
/* RECON: missing 33:67586 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass161::~ConsoleClass161 */
/* RECON: missing 33:67738 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass174::setArgFromString */
/* RECON: missing 33:67915 dice::hfe::NullSoundEngine::removeTrigger */
/* RECON: missing 33:67991 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass165::getObjectRange */
/* RECON: missing 33:67998 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass162::~ConsoleClass162 */
/* RECON: missing 33:67999 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass172::isObjectActive */
/* RECON: missing 33:68045 dice::hfe::_GLOBAL__N_Sound_BfSound.cppJ2xb8c::ConsoleClass128::~ConsoleClass128 */
