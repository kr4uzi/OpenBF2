/* RECON: partial 33:3264 */ #line 1 "Animation/BoneAnimation/Trigger.cpp"
 
#include <iostream>
#include "Trigger.h"
#include "../../Platform/X87Compat.h"
#include <cstdint>
#include <cstring>

#include "AnimationSystem.h"
#include "Bundle.h"
#include "TriggerManager.h"
#include "ValueHolder.h"
#include "BundlePlayer.h"
#include "../../Game/Utility/Vars.h"       
#include <cmath>                           
#include <cstdlib>                         
#include <sstream>
#include "../../IO/Stream/IStream.h"
#include "../../Platform/MsvcRand.h"   

namespace dice {
namespace anim {


 

}
}

namespace {
float* const anim_test             = dice::hfe::Vars::getFloat("anim_test", 0.25f);
float* const anim_startLeftOffset  = dice::hfe::Vars::getFloat("anim_startLeftOffset", 0.2f);
float* const anim_startRightOffset = dice::hfe::Vars::getFloat("anim_startRightOffset", 0.7f);

inline float clampValue(float value, float low, float high)
/* RECON: unverified */ {
    return value < low ? low : (value > high ? high : value);
}

inline dice::hfe::Vec3 scaledMovement(const dice::hfe::Vec3& movement, float speed)
/* RECON: unverified */ {
    return dice::hfe::Vec3(movement.x * speed, movement.y * speed, movement.z * speed);
}
}  

namespace dice {
namespace anim {


 

Trigger::Trigger()
    : m_prio(0)
    , fadeInTime(0.0f)
    , m_isChild(false)
    , m_underIdle(false)
    , m_alreadySaved(false)
{
}


 

Trigger::~Trigger()
{
}

void Trigger::readBinary(hfe::io::IStream*  )  { }
void Trigger::addChild(Trigger* child)
{
    m_children.push_back(child);
    child->m_isChild = true;

    if (getType() == TRIGGERTYPE_IDLE || m_underIdle)
        child->m_underIdle = true;                  
}
void Trigger::addChild(const std::string& name)
/* RECON: different 33:45892 */ {
    AnimationSystemTemplate* templ = animationSystemTemplateManager->getActive();
    Trigger* child = templ->getTriggerManager()->getTriggerByName(name, false);
    if (child)
        addChild(child);                            
}
void Trigger::removeChild(const std::string& name)
/* RECON: different 33:66436 */ {
    AnimationSystemTemplate* templ = animationSystemTemplateManager->getActive();
    Trigger* child = templ->getTriggerManager()->getTriggerByName(name, false);
    if (child)
        removeChildByPtr(child);                    
}

 
void Trigger::removeChildByPtr(Trigger* child)
/* RECON: different 33:16993 */ {
    if (!child)
        return;

    for (std::vector<Trigger*>::iterator it = m_children.begin(); it != m_children.end(); ++it)
    {
        if (*it == child)
        {
            child->m_isChild = false;               
            m_children.erase(it);
            return;
        }
    }
}
void Trigger::writeBinary(hfe::io::IStream*  ) /* RECON: unverified */ { }

 
void Trigger::addBundle(Bundle* bundle)
{
    m_bundles.push_back(bundle);
}


 

void Trigger::addBundle(const std::string& name)
/* RECON: different 33:46120 */ {
    AnimationSystemTemplate* templ = animationSystemTemplateManager->getActive();
    Bundle* bundle = templ->getBundleManager()->getBundleByName(name);
    if (bundle)
        addBundle(bundle);                          
}


 

void Trigger::removeBundle(const std::string& name)
/* RECON: different 33:18678 */ {
    AnimationSystemTemplate* templ = animationSystemTemplateManager->getActive();
    Bundle* bundle = templ->getBundleManager()->getBundleByName(name);
    if (bundle)
        removeBundleByPtr(bundle);                  
}

void Trigger::removeBundleByPtr(Bundle* bundle)
{
    for (std::vector<Bundle*>::iterator it = m_bundles.begin(); it != m_bundles.end(); ++it)
    {
        if (bundle == *it)
        {
            m_bundles.erase(it);
            return;
        }
    }
}

 
 
 
 
void Trigger::applyAnimations(AnimationSystem& system)
/* RECON: different 33:28014 */ {
    for (std::vector<Bundle*>::iterator it = m_bundles.begin(); it != m_bundles.end(); ++it)
    {
        Bundle* bundle = *it;
        system.playBundle(this, bundle, m_prio, -1.0f, 1.0f);
    }
}

 
IdleTrigger::IdleTrigger()
    : m_idleTimeMin(5.0f)
    , m_idleTimeMax(10.0f)
    , m_nextIdleTime(5.0f)
{
}

bool Trigger::getAlreadySaved() const        { return m_alreadySaved; }

void Trigger::setAlreadySaved(bool saved)    { m_alreadySaved = saved; }

 
Trigger::TriggerType Trigger::getType() const { return TRIGGERTYPE_BASE; }   


 

std::string Trigger::getTypeName() const     { return std::string("Trigger"); }

 
void Trigger::activate() { }
Trigger::TriggerType PoseTrigger::getType() const   { return TRIGGERTYPE_POSE; }
std::string PoseTrigger::getTypeName() const        { return std::string("PoseTrigger"); }
Trigger::TriggerType RandomTrigger::getType() const { return TRIGGERTYPE_RANDOM; }

 
std::string RandomTrigger::getTypeName() const      { return std::string("RandomTrigger"); }
Trigger::TriggerType IdleTrigger::getType() const { return TRIGGERTYPE_IDLE; }
#if !DEDICATED
 
 
void IdleTrigger::setIdleTime(const hfe::Vec2& value)
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float maximum = (value.y);
    uint32_t minimum;
    std::memcpy(&minimum, &value.x, sizeof(minimum));
    m_idleTimeMax = ((float)(maximum));
    std::memcpy(&m_idleTimeMin, &minimum, sizeof(minimum));
    std::memcpy(&m_nextIdleTime, &value.x, sizeof(m_nextIdleTime));
}
#endif
bool Trigger::update(AnimationSystem& system)
{
    if (fadeInTime > 0.0f)
        system.setFadeInTime(this);

    for (std::vector<Trigger*>::iterator it = m_children.begin(); it != m_children.end(); ++it)
    {
        if (!(*it)->update(system))                      
            return false;
    }
    applyAnimations(system);                             
    return true;
}

bool PoseTrigger::update(AnimationSystem& system)
{
    if (!m_children.empty())
    {
        unsigned int index = system.m_triggerPose;                           
        const unsigned int count = static_cast<unsigned int>(m_children.size());
        if (index >= count)
            index = count - 1;
        if (!m_children[index]->update(system))
            return false;
    }
    Trigger::applyAnimations(system);
    return true;
}
void RandomTrigger::applyAnimations(AnimationSystem& system)
{
    if (m_bundles.empty())
        return;
    const unsigned int pick = static_cast<unsigned int>(bf2crt::rand()) % static_cast<unsigned int>(m_bundles.size());
    system.playBundle(this, m_bundles[pick], m_prio, -1.0f, 1.0f);
}
bool IdleTrigger::update(AnimationSystem& system)
/* RECON: different 33:11431 */ {
    const float idle = system.getIdleTime();
    if (idle == 0.0f || m_idleTimeMin >= m_idleTimeMax)
        return true;

    if (m_nextIdleTime > system.getIdleTime() || system.getIdleTime() > m_idleTimeMax)
        return true;

    m_nextIdleTime = static_cast<float>(bf2crt::rand() % 100) / 100.0f * (m_idleTimeMax - m_idleTimeMin)
                   + m_idleTimeMin;
    if (!m_bundles.empty())
    {
        const unsigned int pick =
            static_cast<unsigned int>(bf2crt::rand()) % static_cast<unsigned int>(m_bundles.size());
        system.playBundle(this, m_bundles[pick], m_prio, -1.0f, 1.0f);
    }
    return Trigger::update(system);
}

 
MessageTrigger::MessageTrigger()
    : m_message(0)
{
}

void MessageTrigger::addBundle(Bundle* bundle)
{
    Trigger::addBundle(bundle);
}

bool MessageTrigger::update(AnimationSystem& system)
/* RECON: different 33:12298 */ {
    const int message = m_message;
    if (message != 0 && (system.m_triggerMessages & message) == 0)
        return true;
    else
        return Trigger::update(system);
    return true;
}
bool SwitchMessageTrigger::update(AnimationSystem& system)
/* RECON: different 33:43462 */ {
    if (!m_children.empty())
    {
        const unsigned int count = static_cast<unsigned int>(m_children.size());
        unsigned int index = 0;
        if ((m_message & system.m_triggerMessages) == 0)
        {
            if (count >= 2)
                index = 1;
        }
        if (!m_children[index]->update(system))
            return false;
    }
    if (!m_bundles.empty())
    {
        const int now = m_message & system.m_triggerMessages;
        if (now != (m_message & system.m_lastTriggerMessages))
        {
            float speed = -1.0f;
            if (now)
                speed = 1.0f;
            system.playBundle(this, m_bundles[0], 10000, 1.0f, speed);
        }
    }
    return true;
}
MovementTrigger::MovementTrigger()
    : m_valueHolder(0)
    , m_triggerOnAcceleration(false)
    , m_useDirection(false)
{
}


 

void MovementTrigger::activate()
{
    if (m_valueHolder)
        valueHolderManager->setActive(m_valueHolder);    
}

 
 
void MovementTrigger::setValueHolder(const std::string& name)
/* RECON: different 33:46645 */ {
    m_valueHolder = valueHolderManager->get(name);
}

 
const std::string& MovementTrigger::getValueHolder() const
{
    return valueHolderManager->findName(m_valueHolder);
}

void MovementTrigger::clearValueHolder()                    { m_valueHolder = 0; }
bool MovementTrigger::update(AnimationSystem& system)
/* RECON: different 33:56847 */ {
    if (m_valueHolder && m_valueHolder->passOnMessage)
    {
        if (!(system.m_triggerMessages & m_valueHolder->passOnMessage))
            return true;
    }

    if (m_valueHolder && m_valueHolder->stopOnMessage)
    {
        if (system.m_triggerMessages & m_valueHolder->stopOnMessage)
            return true;
    }

    if (isWithinRange(system.m_movementSpeed))
        return Trigger::update(system);
    return true;
}
std::string IdleTrigger::getTypeName() const      { return std::string("IdleTrigger"); }
static int stub_40(int*) /* RECON: stub 33:48403 */ { int a[40]; a[0] = 0; stub_40(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_40(a); } return x+y+z; } Trigger::TriggerType MessageTrigger::getType() const { return TRIGGERTYPE_MESSAGE; }
std::string MessageTrigger::getTypeName() const      { return std::string("MessageTrigger"); }

std::string SwitchMessageTrigger::getTypeName() const { return std::string("SwitchMessageTrigger"); }
Trigger::TriggerType MovementTrigger::getType() const { return TRIGGERTYPE_MOVEMENT; }
std::string MovementTrigger::getTypeName() const      { return std::string("MovementTrigger"); }
void MovementTrigger::setTriggerOnAcceleration(bool on)     { m_triggerOnAcceleration = on; }
bool MovementTrigger::getTriggerOnAcceleration() const      { return m_triggerOnAcceleration; }


 

void MovementTrigger::setUseDirection(bool on)              { m_useDirection = on; }

 
 
bool MovementTrigger::getUseDirection() const               { return m_useDirection; }

 
std::string ForwardTrigger::getTypeName() const    { return std::string("ForwardTrigger"); }


 
 

std::string SideTrigger::getTypeName() const       { return std::string("SideTrigger"); }

 
std::string UpTrigger::getTypeName() const         { return std::string("UpTrigger"); }


 
 

std::string TurnTrigger::getTypeName() const       { return std::string("TurnTrigger"); }


 
 

bool MovementTrigger::isWithinRange(float value) const
/* RECON: unverified */ {
    const ValueHolder* const holder = m_valueHolder;
    if (holder)
    {
        float high = holder->max;
        if (holder->min != high)
        {
            float low;
            if (holder->min < 0.0f)
            {
                low = holder->max;
                high = holder->min;
            }
            else
                low = holder->min;
            if (low > value || value > high)
                return false;
        }
    }
    return true;
}


 
 

std::string LookAroundTrigger::getTypeName() const { return std::string("LookAroundTrigger"); }


 

void MovementTrigger::applyAnimations(AnimationSystem& system)
/* RECON: different 33:30806 */ {
    if (m_bundles.empty())
        return;

    const ValueHolder* const holder = m_valueHolder;
    if (!holder && m_bundles.size() == 2)
    {
        const float threshold = *anim_test;
        Bundle* pick;
        if (threshold > system.m_movementPhase)
        {
            system.m_movementPhase = *anim_startLeftOffset;
            pick = m_bundles[0];
        }
        else if (system.m_movementPhase <= 1.0f - threshold)
        {
            system.m_movementPhase = *anim_startRightOffset;
            pick = m_bundles[1];
        }
        else
        {
            system.m_movementPhase = *anim_startLeftOffset;
            pick = m_bundles[0];
        }
        system.playBundle(this, pick, m_prio, -1.0f, 1.0f);
        return;
    }

    float speed = 1.0f;
    if (holder && holder->normal != 0.0f)
        speed = system.m_movementSpeed / holder->normal;

    BundlePlayer* const player = system.playBundle(this, m_bundles[0], m_prio, -1.0f, speed);
    if (player->m_bundle->isLooping)
        player->m_isMovement = true;

    int animationCount = 0;
    const Bundle* const bundle = m_bundles[0];
    for (Bundle::AnimationList::const_iterator it = bundle->m_animations.begin();
         it != bundle->m_animations.end(); ++it)
        ++animationCount;

    if (animationCount == 4)
    {
        float forward = fabsf(system.m_movement.z);                           
        if (forward < -1.0f)
            forward = -1.0f;
        else if (forward > 1.0f)
            forward = 1.0f;
#if DEDICATED && !defined(_MSC_VER)
         
        const float blend = ((float)(((asinf(forward))*((0.63661975f)))));  
#else
        const float blend = asinf(forward) * 0.63661975f;
#endif
        const bool backward = system.m_movement.z < -0.01f;
        const int side = (system.m_movement.x < 0.01f ? 1 : 0) + 2;            
        if (player->m_blendIndexA == -1)
            player->m_time = system.m_movementPhase * player->m_bundle->length;
        player->setBlendAnimations(blend, side, backward ? 1 : 0);

        const float sideComponent = system.m_movement.x;
        system.m_movementPhase = player->m_time / player->m_bundle->length;
        if (sideComponent < -0.5f)
            system.m_movementPhase = *anim_startRightOffset;
        else if (sideComponent > 0.5f)
            system.m_movementPhase = *anim_startLeftOffset;
    }
}

static int stub_56(int*) /* RECON: stub 33:14044 */ { int a[40]; stub_56(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_56(a); } return x+y+z; }  
void Trigger::makeScript(hfe::io::IStream* stream)
{
    m_alreadySaved = true;
    std::ostringstream output;
    TriggerManager* const triggers = animationSystemTemplateManager->getActive()->getTriggerManager();
    BundleManager* const bundles = animationSystemTemplateManager->getActive()->getBundleManager();
    const std::string& name = triggers->getName(this);
    output << "animationSystem.createTrigger " << getTypeName() << " " << name << std::endl;
    if (fadeInTime > 0.0f) output << "animationTrigger.fadeInTime " << fadeInTime << std::endl;
    for (__typeof__(m_children.begin()) it = m_children.begin(); it != m_children.end(); ++it)
        output << "animationTrigger.addChild " << triggers->getName(*it) << std::endl;
    for (__typeof__(m_bundles.begin()) it = m_bundles.begin(); it != m_bundles.end(); ++it)
        output << "animationTrigger.addBundle " << bundles->getBundleName(*it) << std::endl;
    const std::string text = output.str();
    stream->write(text.c_str(), static_cast<unsigned int>(text.size()));
}

std::string Trigger::listBundles() const
{
    std::stringstream output;
    for (std::vector<Bundle*>::const_iterator it = m_bundles.begin(); it != m_bundles.end(); ++it)
    {
        Bundle* bundle = *it;
        output << animationSystemTemplateManager->getActive()->getBundleManager()->getBundleName(bundle) << "\n";
    }
    return output.str();
}

 
 
void IdleTrigger::makeScript(hfe::io::IStream* stream)
/* RECON: different 33:58023 */ {
    Trigger::makeScript(stream);
    std::ostringstream output;
    std::ostream& line = output << "animationTrigger.idleTime ";
    line << m_idleTimeMin << '/';
    line << m_idleTimeMax << std::endl;
    const std::string text = output.str();
    stream->write(text.c_str(), static_cast<unsigned int>(text.size()));
}

void MessageTrigger::makeScript(hfe::io::IStream* stream)
{
    Trigger::makeScript(stream);
    std::ostringstream output;
    output << "animationTrigger.message " << m_message << std::endl;
    const std::string text = output.str();
    stream->write(text.c_str(), static_cast<unsigned int>(text.size()));
}

static int stub_60(int*) /* RECON: stub 33:51038 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; stub_60(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_60(a); } return x+y+z; }  
void MovementTrigger::makeScript(hfe::io::IStream* stream)
{
    Trigger::makeScript(stream);
    std::ostringstream output;
    if (m_valueHolder)
    {
        output << "animationTrigger.valueHolder " << getValueHolder() << std::endl;
        if (m_triggerOnAcceleration)
            output << "animationTrigger.triggerOnAcceleration " << m_triggerOnAcceleration << std::endl;
    }
    if (m_useDirection) output << "animationTrigger.useDirection 1" << std::endl;
    const std::string text = output.str();
    stream->write(text.c_str(), static_cast<unsigned int>(text.size()));
}

void ForwardTrigger::applyAnimations(AnimationSystem& system)
/* RECON: different 33:11332 */ {
    if (m_bundles.empty())
        return;
    const ValueHolder* const holder = m_valueHolder;
    float speed = 1.0f;
    if (holder && holder->normal != 0.0f)
        speed = system.m_movementSpeed / holder->normal;
    for (std::vector<Bundle*>::iterator it = m_bundles.begin(); it != m_bundles.end(); ++it)
    {
        BundlePlayer* const player = system.playBundle(this, *it, m_prio, -1.0f, speed);
        if (player->m_bundle->isLooping)
            player->m_isMovement = true;
    }
}

 
bool ForwardTrigger::update(AnimationSystem& system)
/* RECON: different 33:11061 */ {
    hfe::Vec3 value = scaledMovement(system.m_movement, system.m_movementSpeed);
    if (m_triggerOnAcceleration)
        value = system.m_movementRate;
    if (isWithinRange(value.z))
        return Trigger::update(system);
    return true;
}

void SideTrigger::applyAnimations(AnimationSystem& system)
/* RECON: different 33:57275 */ {
    if (m_bundles.empty())
        return;
    const ValueHolder* const holder = m_valueHolder;
    float speed = 1.0f;
    if (holder && holder->normal != 0.0f)
        speed = system.m_movementSpeed / holder->normal;
    if (m_useDirection)
        speed = speed * system.m_movement.y;                                  
    for (std::vector<Bundle*>::iterator it = m_bundles.begin(); it != m_bundles.end(); it++)
    {
        BundlePlayer* const player = system.playBundle(this, *it, m_prio, -1.0f, speed);
        if (player->m_bundle->isLooping)
            player->m_isMovement = true;
    }
}

 
bool SideTrigger::update(AnimationSystem& system)
{
    float value;
    if (m_triggerOnAcceleration)
        value = system.m_movementRate.x;                                      
    else
        value = system.m_movement.x * system.m_movementSpeed;
    if (m_useDirection)
        value = fabsf(value);
    if (isWithinRange(value))
        return Trigger::update(system);
    return true;
}

void UpTrigger::applyAnimations(AnimationSystem& system)
/* RECON: different 33:18285 */ {
    if (m_bundles.empty())
        return;
    const ValueHolder* const holder = m_valueHolder;
    float speed = 1.0f;
    if (holder && holder->normal > 0.0f)
        speed = fabsf(system.m_movement.y / holder->normal);
    if (m_useDirection)
    {
        float sign;
        if (system.m_movement.y > 0.0f)
            sign = 1.0f;
        else
            sign = (system.m_movement.y < 0.0f) ? -1.0f : 0.0f;
        speed = speed * sign;
    }
    for (std::vector<Bundle*>::iterator it = m_bundles.begin(); it != m_bundles.end(); it++)
    {
        BundlePlayer* const player = system.playBundle(this, *it, m_prio, -1.0f, speed);
        if (player->m_bundle->isLooping)
            player->m_isMovement = true;
    }
}

 
bool UpTrigger::update(AnimationSystem& system)
{
    float value;
    if (m_triggerOnAcceleration)
        value = system.m_movementRate.y;                                      
    else
        value = system.m_movement.y;                                          
    if (m_useDirection)
        value = fabsf(value);
    if (isWithinRange(value))
        return Trigger::update(system);
    return true;
}

 
void TurnTrigger::applyAnimations(AnimationSystem& system)
/* RECON: different 33:58318 */ {
    if (m_bundles.empty())
        return;
    const ValueHolder* const holder = m_valueHolder;
    float speed = 1.0f;
    if (holder && holder->normal != 0.0f)
        speed = fabsf(system.m_look.y) / holder->normal;
    for (std::vector<Bundle*>::iterator it = m_bundles.begin(); it != m_bundles.end(); ++it)
        system.playBundle(this, *it, m_prio, -1.0f, speed);
    system.m_movementPhase = *anim_startLeftOffset;
}

 
bool TurnTrigger::update(AnimationSystem& system)
{
    if (isWithinRange(system.m_look.y))                                       
        return Trigger::update(system);
    return true;
}

 
bool LookAroundTrigger::update(AnimationSystem& system)
{
    return Trigger::update(system);
}

 
 
void LookAroundTrigger::applyAnimations(AnimationSystem& system)
{
    if (m_bundles.empty())
        return;
    const float yaw = clampValue(system.m_look.x, -1.0f, 1.0f);
    const float pitch = clampValue(system.m_look.y, -1.0f, 1.0f);
    const float speed = pitch * 0.5f + 0.5f;
    const float blend = yaw * 0.5f + 0.5f;
    for (std::vector<Bundle*>::iterator it = m_bundles.begin(); it != m_bundles.end(); ++it)
    {
        Bundle* bundle = *it;
        BundlePlayer* const player = system.playBundle(this, bundle, m_prio, -1.0f, speed);
        player->setBlendAnimations(blend, 0, 1);
    }
}

}  
}  
