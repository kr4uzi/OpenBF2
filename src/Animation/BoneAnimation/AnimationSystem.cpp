/* RECON: partial 33:3154 */ #line 1 "Animation/BoneAnimation/AnimationSystem.cpp"
#include <iostream>
#include "AnimationSystem.h"

#include <cmath>                           
#include <cstring>                         
#include <sstream>

#include "../../Core/Debug.h"
#include "../../Core/EventManager.h"       
#include "../../Core/LoadStat.h"           
#include "../../IO/File/File.h"            
#include "../../IO/Console/Console.h"      
#include "../../IO/Stream/IStream.h"       

#include "Bundle.h"                        
#include "CameraSpring.h"                  
#include "Trigger.h"
#include "BundlePlayer.h"                  
#include "Skeleton.h"                      
#include "../../Game/Utility/Vars.h"       
#include <cfloat>                          
#include "TriggerManager.h"                
#include "../../Core/System.h"             
#include "AnimationManager.h"
#include "ValueHolder.h"                   

namespace {
int*   const anim_skipSync  = dice::hfe::Vars::getInt("anim_skipSync", 0);
float* const anim_smoothSet = dice::hfe::Vars::getFloat("anim_smoothSet", 10.0f);
}

namespace dice {
namespace anim {

 
void smoothSet(float& value, float target, float step)
{
    if (target > value)
    {
        value += step;
        if (value > target)
            value = target;
    }
    else if (value > target)
    {
        value -= step;
        if (target > value)
            value = target;
    }
}

AnimationSystemTemplateManager* animationSystemTemplateManager = 0;
 
float AnimationSystemTemplate::globalTimeModifier = 1.0f;


namespace {

}  


 
static int stub_1(int*) /* RECON: stub */ { int a[40]; a[0] = 0; stub_1(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_1(a); } return x+y+z; }
IAnimationSystemTemplate::IAnimationSystemTemplate()
{
}

IAnimationSystemTemplate::~IAnimationSystemTemplate()
{
}

IAnimationSystemTemplateManager::IAnimationSystemTemplateManager()
{
}

IAnimationSystemTemplateManager::~IAnimationSystemTemplateManager()
{
}

IAnimationSystem::IAnimationSystem()
{
}

IAnimationSystem::~IAnimationSystem()
{
}


 

AnimationSystemTemplateManager::AnimationSystemTemplateManager()
    : m_deferLoading(true)                     
    , m_active(0)                              
    , m_playbackModifier(1.0f)                 
/* RECON: different 33:63063 */ {
    if (m_deferLoading
        && !hfe::eventManager->registerEventHandler(hfe::ECCore, this, 0))
    {
        hfe::Debug(hfe::DEBUGTYPE_6, "Animation/BoneAnimation/AnimationSystem.cpp", 85)
            << "Failed to register AnimationSystemTemplateManager as event handler for ECCore.";
    }
}

AnimationSystemTemplateManager::~AnimationSystemTemplateManager()
{
    if (m_deferLoading
        && !hfe::eventManager->unregisterEventHandler(hfe::ECCore, this))
    {
        if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
            hfe::Debug(hfe::DEBUGTYPE_6, "Animation/BoneAnimation/AnimationSystem.cpp", 95)
                << "Failed to unregister AnimationSystemTemplateManager as event handler for ECCore.";
    }

    for (std::map<std::string, AnimationSystemTemplate*, hfe::NoCaseStringCompare>::iterator it =
             m_templates.begin(); it != m_templates.end(); ++it)
    {
        delete it->second;
    }
    m_templates.clear();
}


 

void AnimationSystemTemplateManager::handleEvent(hfe::EventCategory category, unsigned int id,
                                                 hfe::EventNode*  , void*  )
/* RECON: different 33:43437 */ {
    if (category != hfe::ECCore || id != 3)       
        return;

    hfe::NextLoadPart part;
    part.steps = static_cast<int>(m_templates.size());
    part.weight = 0.1f;
    part.name = "AnimationSystems";
    hfe::eventManager->postEvent(hfe::ECCore, 4, &part, 0.0f);
    hfe::eventManager->postEvent(hfe::ECHud, 7,
                                 const_cast<char*>("Loading AnimationSystems.."), 0.0f);

    std::map<std::string, AnimationSystemTemplate*, hfe::NoCaseStringCompare>::iterator it;
    for (it = m_templates.begin(); it != m_templates.end(); ++it)
    {
        if (!it->second->loadScript(it->first))
        {
            if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
                hfe::Debug(hfe::DEBUGTYPE_6, "Animation/BoneAnimation/AnimationSystem.cpp", __LINE__)
                    << "Failed to load AnimationSystemTemplate.";
        }
    }

    hfe::NextLoadPart animPart;
    animPart.steps = animationManager->getNumAnimationsToLoad();
    animPart.weight = 0.5f;
    animPart.name = "Animations";
    hfe::eventManager->postEvent(hfe::ECCore, 4, &animPart, 0.0f);
    hfe::eventManager->postEvent(hfe::ECHud, 7,
                                 const_cast<char*>("Loading Animations.."), 0.0f);

    animationManager->postLoad();

    for (it = m_templates.begin(); it != m_templates.end(); ++it)
    {
         
         
         
        it->second->m_bundleManager->postLoad();
    }
}

 
void AnimationSystemTemplateManager::hide()
{
    setActive(0);                              
    valueHolderManager->setActive(0);
     
    animationManager->setActiveAnimation(0);
}


 

void AnimationSystemTemplateManager::create(const std::string& path)
/* RECON: different 33:15465 */ {
    static const char* const kStubLine = "animationSystem.createTrigger Trigger completeTree";

    hfe::io::File file;
    file.open(path, static_cast<hfe::io::IFileSystem::FileMode>(0),
              hfe::io::IFileSystem::FILEACCESS_2, 0);

    hfe::io::IStream* stream = file.getStream();
    stream->write(kStubLine, static_cast<unsigned int>(strlen(kStubLine)));

    file.close();
}

AnimationSystemTemplate* AnimationSystemTemplateManager::load(const std::string& name)
{
    std::map<std::string, AnimationSystemTemplate*, hfe::NoCaseStringCompare>::iterator it;
    it = m_templates.find(name);
    AnimationSystemTemplate* templ;
    if (it != m_templates.end())
    {
        templ = it->second;
    }
    else
    {
        templ = new AnimationSystemTemplate();
        if (!m_deferLoading && !templ->loadScript(name))
        {
            if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
            {
                static const std::string context;
                hfe::Debug(hfe::DEBUGTYPE_6, "Animation/BoneAnimation/AnimationSystem.cpp", __LINE__)
                    << "Failed to load AnimationSystemTemplate." << context;
            }
            delete templ;
            return 0;
        }
        m_templates.insert(std::make_pair(name, templ));
    }

    templ->addRef();
    return templ;
}
bool AnimationSystemTemplate::getUseCameraSpring() { return m_cameraSpring != 0; }

 
 
 
 
 
int AnimationSystemTemplateManager::release(IAnimationSystemTemplate* templ)
{
    if (!templ)
        return 0;

    const int remaining = templ->release();    
    if (remaining == 0)
    {
        for (std::map<std::string, AnimationSystemTemplate*, hfe::NoCaseStringCompare>::iterator it =
                 m_templates.begin(); it != m_templates.end(); ++it)
        {
            if (it->second == templ)           
            {
                m_templates.erase(it);
                break;
            }
        }
    }

    setActive(0);                              
    return remaining;
}

 
void AnimationSystemTemplateManager::setActiveSystem(const std::string& name)
/* RECON: different 33:41174 */ {
    std::map<std::string, AnimationSystemTemplate*, hfe::NoCaseStringCompare>::iterator it;
    it = m_templates.find(name);
    setActive(it != m_templates.end() ? it->second : 0);
}


 
 
 

const std::string& AnimationSystemTemplateManager::getPath(const IAnimationSystemTemplate* templ) const
/* RECON: different 33:19240 */ {
    if (templ)
    {
        std::map<std::string, AnimationSystemTemplate*, hfe::NoCaseStringCompare>::const_iterator it =
            m_templates.begin();
        for (; it != m_templates.end(); ++it)
        {
            if (it->second == templ)
                return it->first;
        }
    }

    static const std::string emptyString;
    return emptyString;
}


 

const std::string& AnimationSystemTemplateManager::getActiveSystem() const
/* RECON: different 33:60736 */ {
    if (m_active)
    {
        std::map<std::string, AnimationSystemTemplate*, hfe::NoCaseStringCompare>::const_iterator it;
        for (it = m_templates.begin(); it != m_templates.end(); ++it)
        {
            if (it->second == m_active)
                return it->first;
        }
    }

    static const std::string emptyString;
    return emptyString;
}


 
 

AnimationSystemTemplate::AnimationSystemTemplate()
    : IAnimationSystemTemplate()
    , m_triggerManager(0)
    , m_bundleManager(0)
    , m_cameraSpring(0)
    , m_refCount(0)                        
{
     
}


 

AnimationSystemTemplate::~AnimationSystemTemplate()
{
    delete m_triggerManager;                   
    delete m_bundleManager;
     
    operator delete(m_cameraSpring);
}

void AnimationSystemTemplate::saveActive()
{
    save(getPath());
}


 

 
void AnimationSystemTemplate::save(const std::string& path)
{
    hfe::io::File file;
    file.open(path, static_cast<hfe::io::IFileSystem::FileMode>(0),
              hfe::io::IFileSystem::FILEACCESS_2, 0);
    hfe::io::IStream* stream = file.getStream();

    if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        hfe::Debug(hfe::DEBUGTYPE_6, "Animation/BoneAnimation/AnimationSystem.cpp", __LINE__)
            << "Failed to save AnimationSystemTemplate.";

    if (m_cameraSpring)
        m_cameraSpring->makeScript(stream);
    m_bundleManager->makeScript(stream);                   
    m_triggerManager->makeScript(stream);                  

    file.close();
}


 

bool AnimationSystemTemplate::loadScript(const std::string& path)
/* RECON: different 33:33953 */ {
    if (m_bundleManager)
        return false;                          

     
     
    valueHolderManager->loadValueHolders();

    m_bundleManager  = new BundleManager(this);       
    m_triggerManager = new TriggerManager(this);      

    const bool wasRelative = hfe::io::mainConsole->getUseRelativePaths();
    hfe::io::mainConsole->setUseRelativePaths(false);

     
    bool wasUnregistered = false;
    if (getPath().empty())
    {
        wasUnregistered = true;
        animationSystemTemplateManager->setActive(this);
    }

    const bool ok = hfe::io::mainConsole->run(path, "", "", "", "", "", "", "",
                                              "", hfe::io::Console::ignoredString_);

    if (wasUnregistered)
        animationSystemTemplateManager->hide();        

    if (ok)
        m_triggerManager->setPriosForTriggers();

    hfe::io::mainConsole->setUseRelativePaths(wasRelative);
    return ok;
}


 
 

const std::string& AnimationSystemTemplate::getPath() const
{
    return animationSystemTemplateManager->getPath(this);
}


 

void AnimationSystemTemplate::reloadScript()
{
    delete m_triggerManager;
    delete m_bundleManager;

    m_bundleManager  = new BundleManager(this);
    m_triggerManager = new TriggerManager(this);

    const std::string& path = getPath();
    if (!path.empty())
        loadScript(path);
}

 
 
 
void AnimationSystemTemplate::setUseCameraSpring(bool use)
{
    if (use)
    {
        if (!m_cameraSpring)
            m_cameraSpring = new CameraSpring();    
    }
    else if (m_cameraSpring)
    {
        operator delete(m_cameraSpring);
        m_cameraSpring = 0;
    }
}


 

void AnimationSystemTemplate::addRef()
{
    ++m_refCount;
}

int AnimationSystemTemplate::release()
{
    const int remaining = --m_refCount;
    if (remaining == 0)
        delete this;                           
    return remaining;
}

AnimationSystem* AnimationSystemTemplate::makeInstance()
{
    return new AnimationSystem(*this);      
}
CameraSpring* AnimationSystemTemplate::getCameraSpring() const { return m_cameraSpring; }
void  AnimationSystemTemplateManager::setActive(AnimationSystemTemplate* t) { m_active = t; }
AnimationSystemTemplate* AnimationSystemTemplateManager::getActive() const  { return m_active; }


 

void  AnimationSystemTemplateManager::setPlaybackModifier(float m) { m_playbackModifier = m; }


 

float AnimationSystemTemplateManager::getPlaybackModifier() const { return m_playbackModifier; }


 

namespace {

 
 
float signOf(float v)
/* RECON: unverified */ {
    float sign = 1.0f;
    if (v <= 0.0f)
    {
        sign = -1.0f;
        if (v >= 0.0f)
            sign = 0.0f;
    }
    return sign;
}
}  


 

 
std::string AnimationSystemTemplateManager::list()
{
    std::stringstream output;
    std::map<std::string, AnimationSystemTemplate*, hfe::NoCaseStringCompare>::iterator it;
    for (it = m_templates.begin(); it != m_templates.end(); ++it)
        output << it->first << "\n";
    return output.str();
}

 
 
AnimationSystem::AnimationSystem(AnimationSystemTemplate& templ)
    : m_triggerPose(0)
    , m_triggerMessages(0)
    , m_lastTriggerMessages(0)
    , m_triggerOnceMessages(0)
    , m_movement(0.0f, 0.0f, 0.0f)
    , m_movementSpeed(0.0f)
    , m_movementRate(0.0f, 0.0f, 0.0f)
    , m_look(0.0f, 0.0f, 0.0f)
    , m_idleTime(0.0f)
    , m_postIdleTime(0.0f)
    , m_movementPhase(0.0f)
    , m_template(&templ)                   
    , m_activeTrigger(0)
    , m_postRootTrigger(0)
    , m_inPostTrigger(false)
    , m_startupPending(true)               
    , m_locked(false)
    , m_playing(false)
    , m_fadeInTime(0.0f)
    , m_weight(1.0f)                       
    , m_fadeInFrom(0)
    , m_needsInit(true)                    
    , m_reenableTime(-1.0)
/* RECON: different 33:25385 33:50432 */ {
    m_templateAgain = &templ;
    m_forceTimeSet = false;
}


 

AnimationSystem::~AnimationSystem()
{
    std::list<BundlePlayer*>::iterator it;
    for (it = m_players.begin(); it != m_players.end(); ++it)
        releaseBundlePlayer(*it);
}

AnimationSystemTemplate* AnimationSystem::getTemplate() /* RECON: unverified */ { return m_templateAgain; }


 

void AnimationSystem::init()
/* RECON: different 33:41165 */ {
    m_needsInit = false;
    m_postRootTrigger = m_template->getTriggerManager()->getTriggerByName(std::string("postRoot"), false);
}


 

void AnimationSystem::disable(bool disable_)
{
    if (disable_)
    {
        m_reenableTime = hfe::g_system->getExactTime() + 0.3;    
        return;
    }
    stopAllPlaying();
    reset();                               
}

 
 
void AnimationSystem::reset()
{
    stopAllPlaying();

    m_startupPending      = true;
    m_weight              = 1.0f;
    m_playing             = false;
    m_activeTrigger       = 0;
    m_locked              = false;
    m_fadeInFrom          = 0;
    m_fadeInTime          = 0.0f;
    m_idleTime            = 0.0f;
    m_postIdleTime        = 0.0f;
    m_triggerOnceMessages = 0;
    m_triggerMessages     = 0;
    m_lastTriggerMessages = 0;
}

 
BundlePlayer* AnimationSystem::createBundlePlayer(Bundle* bundle, Trigger* trigger)
{
    return new BundlePlayer(*bundle, *trigger);
}

 
 
void AnimationSystem::releaseBundlePlayer(BundlePlayer* player)
{
    if (player)
        delete player;
}


 

void AnimationSystem::stopAllPlaying()
{
    std::list<BundlePlayer*>::iterator it;
    for (it = m_players.begin(); it != m_players.end(); ++it)
        releaseBundlePlayer(*it);
    m_players.clear();
}


 

void AnimationSystem::setFadeInTime(Trigger* trigger)
{
    if (m_fadeInFrom == trigger)
        return;

    m_fadeInFrom = trigger;
    m_fadeInTime = trigger->fadeInTime;
}

 
float AnimationSystem::getIdleTime() const
{
    return m_inPostTrigger ? m_postIdleTime : m_idleTime;
}

 
void AnimationSystem::applyOnSkeleton(Skeleton* skeleton, bool postTrigger)
/* RECON: different 33:22739 */ {
    skeleton->m_float00 = m_weight;                   

    std::list<BundlePlayer*>::iterator it;
    for (it = m_players.begin(); it != m_players.end(); ++it)
    {
        if ((*it)->m_isPostTrigger == postTrigger)
            (*it)->applyAnimations(skeleton);
    }
}
void AnimationSystem::update(hfe::world::IObject* object, float dt)
/* RECON: different 33:32433 */ {
    if (m_needsInit)
        init();

    if (m_reenableTime >= 0.0)
    {
        const float now = static_cast<float>(hfe::g_system->getExactTime());
        if (now > m_reenableTime)
        {
            m_reenableTime = -1.0;
            stopAllPlaying();
            reset();                           
        }
        else
            m_reenableTime = -1.0;             
    }

    bool messagesChanged = false;
    if (!m_locked)
    {
        Trigger* active = m_activeTrigger;
        if (!active && !m_playing)
        {
            if (m_startupPending)
            {
                m_startupPending = false;
                Trigger* const startup =
                    m_template->getTriggerManager()->getTriggerByName(std::string("startup"), true);
                if (startup)
                {
                    startup->update(*this);
                    m_playing = true;
                }
                active = m_activeTrigger;
            }
            if (!active)
            {
                m_activeTrigger =
                    m_template->getTriggerManager()->getTriggerByName(std::string("root"), true);
                active = m_activeTrigger;
            }
        }

        const unsigned int messages = m_triggerMessages | m_triggerOnceMessages;
        messagesChanged = (m_lastTriggerMessages != messages);
        m_triggerMessages = messages;
        if (active)
            active->update(*this);
        if (m_postRootTrigger)
        {
            m_inPostTrigger = true;
            m_postRootTrigger->update(*this);
            m_inPostTrigger = false;
        }
        const unsigned int once = m_triggerOnceMessages;
        m_triggerOnceMessages = 0;
        m_triggerMessages = m_triggerMessages & ~once;
        m_lastTriggerMessages = m_triggerMessages;
    }

    m_weight = 1.0f;
    if (m_playing)
    {
        m_fadeInTime = 0.0f;
    }
    else if (m_fadeInTime > 0.0f && m_fadeInFrom)
    {
        m_fadeInTime = m_fadeInTime - dt;
        if (!(m_fadeInTime > 0.0f))
            m_fadeInTime = 0.0f;
        m_weight = 1.0f - m_fadeInTime / m_fadeInFrom->fadeInTime;
    }

    int ordinaryCount = 0;
    int postCount = 0;
    for (std::list<BundlePlayer*>::iterator it = m_players.begin(); it != m_players.end(); )
    {
        std::list<BundlePlayer*>::iterator next = it;
        ++next;
        BundlePlayer* const player = *it;

        if (player->m_isPostTrigger)
            ++postCount;
        else
            ++ordinaryCount;

        if (m_playing && player->isFadingOut())
            m_playing = false;

        if (m_forceTimeSet)
        {
            player->m_forceTime = m_forceTime;
            player->m_forceTimeSet = true;
        }

        Trigger* const trigger = player->m_trigger;
        const bool alive = player->update(object, dt);

        bool drop;
        if (!alive)
            drop = true;
        else if (trigger->m_underIdle)
            drop = messagesChanged || next != m_players.end();
        else
            drop = false;

        if (drop)
        {
            if (trigger->m_underIdle)
                m_fadeInFrom = 0;
            m_players.erase(it);
            releaseBundlePlayer(player);
            m_playing = false;
        }
        else
        {
            const Bundle* const bundle = player->m_bundle;
            if (bundle->isLooping || bundle->m_hasLoopingAnimation)
                player->setIsPlaying(false);
        }
        it = next;
    }

    if (ordinaryCount == 1)
        m_idleTime = m_idleTime + dt;
    else
        m_idleTime = 0.0f;
    if (postCount == 1)
        m_postIdleTime = m_postIdleTime + dt;
    else
        m_postIdleTime = 0.0f;
}
void AnimationSystem::syncMovementAnimations(const IAnimationSystem* other)
/* RECON: different 33:29915 */ {
    if (*anim_skipSync)
        return;

    const AnimationSystem* const source = static_cast<const AnimationSystem*>(other);
    float time = -1.0f;
    std::list<BundlePlayer*>::iterator mine = m_players.begin();
    for (std::list<BundlePlayer*>::const_iterator theirs = source->m_players.begin();
         theirs != source->m_players.end(); ++theirs)
    {
        if ((*theirs)->m_isMovement)
        {
            time = (*theirs)->m_time;
            for (; mine != m_players.end(); ++mine)
            {
                if ((*mine)->m_isMovement)
                {
                    (*mine)->m_time = time;
                    ++mine;
                    break;
                }
            }
        }
    }

    if (time < 0.0f)
        return;

    for (; mine != m_players.end(); ++mine)
    {
        if ((*mine)->m_isMovement)
            (*mine)->m_time = time;
    }
}

 
 
void AnimationSystem::getPlayingAnimationLength(float& length, float& time, bool movementOnly)
{
    length = -1.0f;
    time   = -1.0f;

    BundlePlayer* playing = 0;
    std::list<BundlePlayer*>::reverse_iterator it;
    for (it = m_players.rbegin(); it != m_players.rend(); ++it)
    {
        BundlePlayer* const player = *it;
        if (!movementOnly || player->m_isMovement)
        {
            playing = player;
            break;
        }
    }

    if (!playing)
        return;

    const float speed = playing->m_speed;
    if (speed > 0.0f)
    {
        length = playing->m_bundle->length * speed;
        time   = speed * playing->m_time;
    }
    else
    {
         
         
        const Bundle* const bundle = playing->m_bundle;
        const float scale = fabsf(speed);
        length = bundle->length * scale;
        time   = length - scale * playing->m_time;
    }
}
float AnimationSystem::getForceTime()        /* RECON: unverified */ { return m_forceTime; }


 
 
 

void AnimationSystem::setActiveTrigger(const std::string& name, bool lock)
/* RECON: different 33:31711 */ {
    if (m_locked)
        return;

    Trigger* trigger = m_template->getTriggerManager()->getTriggerByName(name, false);
    if (!trigger)
        return;

    stopAllPlaying();
    m_activeTrigger = trigger;
    m_locked = lock;
}


 

bool AnimationSystem::playTrigger(const std::string& name, bool exclusive)
/* RECON: different 33:54181 */ {
    if (m_locked)
        return false;

    Trigger* trigger = m_template->getTriggerManager()->getTriggerByName(name, false);
    if (!trigger)
        return false;

    if (exclusive)
        stopAllPlaying();

    trigger->update(*this);                
    m_playing = true;
    m_locked = exclusive;
    return true;
}

bool AnimationSystem::playPostTrigger(const std::string& name, bool exclusive)
/* RECON: different 33:40036 */ {
    if (m_locked || m_playing)
        return false;

    Trigger* trigger = m_template->getTriggerManager()->getTriggerByName(name, false);
    if (!trigger)
        return false;

    m_inPostTrigger = true;
    trigger->update(*this);                
    m_inPostTrigger = false;
    m_locked = exclusive;
    return true;
}

 
 
void AnimationSystem::setTriggerPose(unsigned int pose)
/* RECON: different 33:45249 */ {
    const unsigned int current = m_triggerPose;
    if (pose == current)
        return;

    Trigger* trigger = 0;
    if (pose == 2)
    {
        const char* name;
        if (m_movementSpeed <= 2.0f)
            name = "stillToProne";
        else if (m_movement.z < -0.5f)
            name = "backwardToProne";
        else if (m_movement.x > 0.5f)
            name = "rightToProne";
        else if (m_movement.x < -0.5f)
            name = "leftToProne";
        else
            name = "forwardToProne";
        trigger = m_template->getTriggerManager()->getTriggerByName(std::string(name), true);
    }
    if (current == 2)
        trigger = m_template->getTriggerManager()->getTriggerByName(std::string("fromProne"), true);

    if (trigger)
    {
        stopAllPlaying();
        trigger->update(*this);                              
    }
    m_triggerPose = pose;
}


 

void AnimationSystem::setTriggerMovement(float dt, const hfe::Vec3& direction, float speed,
                                         const hfe::Vec3& look)
/* RECON: different 33:47740 */ {
    if (dt <= 0.0f)
    {
        m_movementSpeed = speed;
        m_look = look;
        m_movement = direction;
        return;
    }

    const float invDt = 1.0f / dt;
    const float previousX = m_movement.x * m_movementSpeed;
    const float previousY = m_movement.y * m_movementSpeed;
    const float previousZ = m_movementSpeed * m_movement.z;

    const float x = direction.x;
    const float z = direction.z;
    bool smooth = false;
    if ((x != 0.0f || z != 0.0f) && speed != 0.0f)
    {
        bool sameForward = true;
        if (fabsf(z) > 0.9f)
            sameForward = (signOf(z) == signOf(m_movement.z));
        if (sameForward)
        {
            if (fabsf(x) > 0.9f && signOf(x) != signOf(m_movement.x))
                smooth = false;
            else
                smooth = true;
        }
    }

    if (smooth)
    {
        const float rate = dt * *anim_smoothSet;
        float blend = 0.0f;
        if (rate >= 0.0f)
        {
            blend = rate;
            if (rate > 1.0f)
                blend = 1.0f;
        }
        const float keep = 1.0f - blend;
        float newZ = blend * z + keep * m_movement.z;
        float newX = x * blend + m_movement.x * keep;
        const float lengthSq = newZ * newZ + newX * newX;
        if (fabsf(lengthSq - 1.0f) >= FLT_EPSILON)
        {
            if (fabsf(lengthSq) >= 1.4210855e-14f)            
            {
                const float inv = 1.0f / sqrtf(lengthSq);
                newX = newX * inv;
                newZ = inv * newZ;
            }
            else
            {
                newX = 0.0f;
                newZ = 0.0f;
            }
        }
        m_movement.x = newX;
        m_movement.y = direction.y;
        m_movement.z = newZ;
    }
    else
    {
        m_movement.x = x;
        m_movement.z = z;
        m_movement.y = direction.y;
    }

    m_movementSpeed = speed;
    m_look = look;
    m_movementRate.z = (previousZ - speed * m_movement.z) * invDt;
    m_movementRate.y = (previousY - speed * m_movement.y) * invDt;
    m_movementRate.x = (previousX - speed * m_movement.x) * invDt;
}


 
 
static int stub_57(int*) /* RECON: stub 33:47740 */ { int a[40]; stub_57(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_57(a); } return x+y+z; }
BundlePlayer* AnimationSystem::playBundle(Trigger* trigger, Bundle* bundle, int prio,
                                          float parameter, float speed)
{
    if (prio > 9000)
        stopAllPlaying();

    BundlePlayer* player = 0;
    std::list<BundlePlayer*>::iterator insertAt = m_players.end();
    for (std::list<BundlePlayer*>::iterator it = m_players.begin(); it != m_players.end(); ++it)
    {
        BundlePlayer* const candidate = *it;
        const int candidatePrio = candidate->m_prio;
        if (bundle == candidate->m_bundle)
        {
            player = candidate;
            break;
        }
        if (candidatePrio > prio)
        {
            insertAt = it;
            break;
        }
    }

    if (!player)
    {
        player = createBundlePlayer(bundle, trigger);
        if (insertAt == m_players.end())
            m_players.push_back(player);
        else
            m_players.insert(insertAt, player);
    }

    player->setParameters(parameter, speed);
    player->setIsPlaying(true);
    player->m_prio = prio;                                     
    player->m_isPostTrigger = m_inPostTrigger;                 
    return player;
}


 

void AnimationSystem::copyStateToSystem(IAnimationSystem* other, bool copyPose)
{
    const AnimationSystem* const source = static_cast<const AnimationSystem*>(other);
    m_triggerMessages     = source->m_triggerMessages;
    m_triggerOnceMessages = source->m_triggerOnceMessages;
    if (copyPose)
        other->setTriggerPose(m_triggerPose);
    other->setTriggerMovement(-1.0f, m_movement, m_movementSpeed, m_look);
}


 

void AnimationSystem::setTriggerMessage(unsigned int mask)     /* RECON: different 33:61481 */ { const unsigned int messages = m_triggerMessages; m_triggerMessages = messages | mask; }


 
 

void AnimationSystem::setTriggerOnceMessage(unsigned int mask) /* RECON: different 33:40273 */ { const unsigned int messages = m_triggerOnceMessages; m_triggerOnceMessages = messages | mask; }


 
 

void AnimationSystem::clearTriggerMessage(unsigned int mask)   /* RECON: different 33:18638 */ { const unsigned int messages = m_triggerMessages; m_triggerMessages = messages & ~mask; }

 
void  AnimationSystem::setForceTime(float t) { m_forceTime = t; m_forceTimeSet = true; }

}  
}  
/* RECON: missing 33:59004 dice::anim::AnimationSystem::getTemplate */
/* RECON: missing 33:67415 dice::anim::AnimationSystem::getForceTime */
