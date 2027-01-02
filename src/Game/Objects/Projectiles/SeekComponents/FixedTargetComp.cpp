/* RECON: partial 33:2562 */ #line 1 "Game/Objects/Projectiles/SeekComponents/FixedTargetComp.cpp"
 
#include <iostream>
#include "FixedTargetComp.h"
#include "../../TickConversion.h"

#include <cstdlib>
#include <new>
#include <sstream>
#include <string>

#include "../ProjectileCompTemplates.h"
#include "../../Game/TargetObject.h"
#include "../../IObject.h"
#include "../../../IGameLogic.h"                  
#include "../../../../Core/Ids.h"
#include "../../../../Core/StringUtil.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"

namespace dice {
namespace hfe {

const std::string defaultSquadNames[] = {
    "Unassigned",
    "Alpha",
    "Bravo",
    "Charlie",
    "Delta",
    "Echo",
    "Foxtrot",
    "Gamma",
    "Hotel",
    "India",
    "Juliet",
    "Kilo",
    "Lima",
    "Mike",
    "November",
    "Oscar",
    "Papa",
    "Quebec",
    "Romeo",
    "Sierra",
    "Tango",
    "Uniform",
    "Victor",
    "Whiskey",
    "Xray",
    "Yankee",
    "Zulu"
};

namespace world {

 
 
 
FixedTargetComp::FixedTargetComp(FixedTargetCompTemplate* objectTemplate)
    : m_refCount(1)
    , m_targetObject()
    , m_template(objectTemplate)
/* RECON: different 33:24511 33:43940 */ {
    ProjectileComp::m_refCount = 1;
    m_object = 0;
    m_initObject = 0;
}

 
 
 
FixedTargetComp::~FixedTargetComp() /* RECON: different 33:47211 33:49274 33:53206 */ {}

void FixedTargetComp::addRef() { ++m_refCount; }
int FixedTargetComp::getRef() { return m_refCount; }

int FixedTargetComp::release()
{
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0)
    {
        if (this)
            delete this;
    }
    return remaining;
}

void* FixedTargetComp::queryInterface(unsigned int iid) const
/* RECON: different 33:34251 */ {
    FixedTargetComp* const self = const_cast<FixedTargetComp*>(this);
    if (iid == IID_IBase)
        return static_cast<IObjectComponent*>(self);
    if (iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(self);
    if (iid == IID_IProjectileComp)
        return static_cast<IProjectileSeekComp*>(self);
    return iid == IID_IProjectileSeekComp ? static_cast<IProjectileSeekComp*>(self) : 0;
}

unsigned int FixedTargetComp::getInterfaceID() const
{
    return IID_IProjectileSeekComp;
}

bool FixedTargetComp::hasUpdate() const
{
    return true;
}

 
 
void FixedTargetComp::updateComponent(float, unsigned int)
{
    const unsigned int launchTick = static_cast<unsigned int>(
        static_cast<GenericProjectile*>(m_initObject)->m_dword1BC);
    const unsigned int delay = static_cast<unsigned int>(m_template->getTrackingDelayTick());
    if (launchTick + delay <= static_cast<unsigned int>(WorldPref::getTickCount()))
        checkTarget();
}

void FixedTargetComp::activate()
{
    m_targetObject = WeakPtr<IObject>();
}

 
 
void FixedTargetComp::setTargetObject(IObject* target, bool)
{
    if (target)
        m_targetObject = target->getWeakPtr();
    else
        m_targetObject = WeakPtr<IObject>();
}

IObject* FixedTargetComp::getTargetObject() const
{
    return m_targetObject.get();
}

int FixedTargetComp::getTrackingDelayTick() const
{
    return m_template->getTrackingDelayTick();
}

float FixedTargetComp::getMaxTargetDistance() const
{
    return 9999.0f;
}

float FixedTargetComp::getMaxTargetAngle() const
{
    return 0.78539818525314331055f;  
}

TargetType FixedTargetComp::getTargetType() const
{
    return m_template->getTargetType();
}

 
void FixedTargetComp::checkTarget()
{
    TargetObject* const target = static_cast<TargetObject*>(m_targetObject.get());
    if (target && !target->getTargetActive())
        m_targetObject = WeakPtr<IObject>();
}

 
 
 
bool FixedTargetCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    script << "ObjectTemplate.seek.targetType " << m_targetType << std::endl;
    script << "ObjectTemplate.seek.trackingDelay " << m_trackingDelay << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

std::istream& operator>>(std::istream& stream, TargetType& type)
{
    std::string token; // [CHOSEN, not recovered] local name guessed
    stream >> token;
    std::ostringstream normalized; // [CHOSEN, not recovered] local name guessed
    if (token.length() == 1)
    {
        normalized << static_cast<TargetType>(std::atoi(token.c_str()));
        token = normalized.str();
    }

    if (equalsIgnoreCase(token, "TTNone"))
        type = static_cast<TargetType>(0);
    else if (equalsIgnoreCase(token, "TTHeat"))
        type = static_cast<TargetType>(2);
    else if (equalsIgnoreCase(token, "TTLaser"))
        type = static_cast<TargetType>(1);
    else if (equalsIgnoreCase(token, "TTUnique"))
        type = static_cast<TargetType>(3);
    else // [CHOSEN, not recovered] removed diagnostic, text guessed
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Unknown target type: " << token; // [CHOSEN, not recovered] removed diagnostic, text guessed
    return stream;
}

std::ostream& operator<<(std::ostream& stream, TargetType type)
/* RECON: different 33:57276 */ {
    switch (static_cast<int>(type))
    {
    case 0: stream << "TTNone";   break;
    case 1: stream << "TTLaser";  break;
    case 2: stream << "TTHeat";   break;
    case 3: stream << "TTUnique"; break;
    default:                       break;
    }
    return stream;
}

 
 
FixedTargetCompTemplate::FixedTargetCompTemplate()
    : m_refCount(1)
    , m_targetType(static_cast<TargetType>(2))
{
    setTrackingDelay(0.0f);
}

void FixedTargetCompTemplate::addRef() { ++m_refCount; }
int FixedTargetCompTemplate::getRef() { return m_refCount; }

int FixedTargetCompTemplate::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        ::operator delete(this);
    return remaining;
}

void* FixedTargetCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:43060 */ {
    FixedTargetCompTemplate* const self = const_cast<FixedTargetCompTemplate*>(this);
    if (iid == IID_IBase)
        return static_cast<IObjectTemplateComponent*>(self);
    if (iid == IID_IObjectTemplateComponent)
        return static_cast<IObjectTemplateComponent*>(self);
    if (iid == IID_IProjectileCompTemplate)
        return static_cast<IObjectTemplateComponent*>(self);
    return iid == io::IID_IConsoleSaveable ? static_cast<io::IConsoleSaveable*>(self) : 0;
}

unsigned int FixedTargetCompTemplate::getClassID() const
{
    return CID_FixedTargetCompTemplate;
}

unsigned int FixedTargetCompTemplate::getInterfaceID()
{
    return IID_IProjectileSeekCompTemplate;
}

IObjectComponent* FixedTargetCompTemplate::createComponent()
{
    return new FixedTargetComp(this);
}

void FixedTargetCompTemplate::objectCreated(IObject*) {}
void FixedTargetCompTemplate::objectDestroyed(IObject*) {}
void FixedTargetCompTemplate::setTemplate(IObjectTemplate*) {}

void* FixedTargetCompTemplate::queryImplementation(unsigned int classId)
{
    return classId == getClassID() ? this : 0;
}

void FixedTargetCompTemplate::setTrackingDelay(float seconds)
{
     
    m_trackingDelay = seconds;
    m_trackingDelayTick = tick_conversion::unspilled(seconds);
}

}  
}  
}  
/* RECON: missing 33:32030 dice::hfe::world::IProjectileSeekComp::~IProjectileSeekComp */
/* RECON: missing 33:41839 dice::hfe::world::IProjectileSeekComp::~IProjectileSeekComp */
