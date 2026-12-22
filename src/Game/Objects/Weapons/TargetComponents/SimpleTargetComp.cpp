/* RECON: partial 33:2423 */ #line 1 "Game/Objects/Weapons/TargetComponents/SimpleTargetComp.cpp"
 
 
 

#include "SimpleTargetComp.h"
#include "../../../../Platform/X87Compat.h"

#include <cmath>
#include <sstream>

#include "../GenericFireArm.h"
#include "../../IObject.h"
#include "../../Projectiles/GenericProjectile.h"
#include "../../../../Core/Ids.h"
#include "../../../../IO/Stream/IStream.h"

namespace dice {
namespace hfe {
namespace world {

SimpleTargetComp::SimpleTargetComp(SimpleTargetCompTemplate* objectTemplate)
    : TargetComp(objectTemplate)
    , m_leafRefCount(1)
    , m_simpleTemplate(objectTemplate)
{
}

 
SimpleTargetComp::~SimpleTargetComp()
{
}

void SimpleTargetComp::addRef() { ++m_leafRefCount; }
int SimpleTargetComp::getRef() { return m_leafRefCount; }

int SimpleTargetComp::release()
{
    int remaining = m_leafRefCount; --remaining; m_leafRefCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* SimpleTargetComp::queryInterface(unsigned int iid) const
/* RECON: different 33:18335 */ {
    SimpleTargetComp* const self = const_cast<SimpleTargetComp*>(this);
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return self;
    if (iid == IID_IWeaponComp || iid == IID_IWeaponTargetComp)
        return static_cast<IWeaponTargetComp*>(self);
    return 0;
}

unsigned int SimpleTargetComp::getInterfaceID() const
{
    return IID_IWeaponTargetComp;
}

bool SimpleTargetComp::busy()
{
    return false;
}

void SimpleTargetComp::setTargetObject(IObject* target)
/* RECON: different 33:28285 */ {
    m_targetObject = target ? target->getWeakPtr() : WeakPtr<IObject>();
}

void SimpleTargetComp::postFire(WeaponFireEvent& event)
/* RECON: different 33:60522 */ {
    TargetComp::postFire(event);
    if (event.projectile)
    {
        event.projectile->queryInterface(IID_IProjectileObject);
        static_cast<GenericProjectile*>(event.projectile)->setTargetObject(getTargetObject());
    }
}

float SimpleTargetComp::getDynamicVelocity() const
/* RECON: different 33:24329 */ {
    if (!m_simpleTemplate->getUseDynamicVelocity())
        return -1.0f;

    IObject* const target = getTargetObject();
    if (!target)
        return -1.0f;

    const Vec3& targetPosition = target->getAbsolutePosition();
    const Vec3& weaponPosition = firearm()->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const float x = (((targetPosition.x))-((weaponPosition.x)));
    const float y = (((targetPosition.y))-((weaponPosition.y)));
    const float z = (((targetPosition.z))-((weaponPosition.z)));
    const float squared = ((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
    float distance = sqrtf(squared);
    if (((distance)!=(distance))) distance = (std::sqrt(((float)(squared))));
    float root = sqrtf(distance);
    if (((root)!=(root))) root = (std::sqrt(((float)(distance))));
    const float value = ((root)*((m_simpleTemplate->getVelocityModifier())));
    const float maximum = m_simpleTemplate->getMaxVelocity();
    if (!((value)>((maximum))))
    {
        const float minimum = m_simpleTemplate->getMinVelocity();
        return ((float)((((minimum))>(value)) ? (minimum) : value));
    }
    return maximum;
#else
    const float x = targetPosition.x - weaponPosition.x;
    const float y = targetPosition.y - weaponPosition.y;
    const float z = targetPosition.z - weaponPosition.z;
    const float value = static_cast<float>(std::sqrt(std::sqrt(x * x + y * y + z * z)))
        * m_simpleTemplate->getVelocityModifier();

     
     
    const float maximum = m_simpleTemplate->getMaxVelocity();
    if (value <= maximum)
    {
        const float minimum = m_simpleTemplate->getMinVelocity();
        if (minimum <= value)
            return value;
        return minimum;
    }
    return maximum;
#endif
}

SimpleTargetCompTemplate::SimpleTargetCompTemplate()
    : TargetCompTemplate()
    , m_leafRefCount(1)
    , m_useDynamicVelocity(false)
    , m_minVelocity(0.0f)
    , m_maxVelocity(1000.0f)
    , m_velocityModifier(1.0f)
{
}

void SimpleTargetCompTemplate::addRef() { ++m_leafRefCount; }
int SimpleTargetCompTemplate::getRef() { return m_leafRefCount; }

int SimpleTargetCompTemplate::release()
/* RECON: different 33:59489 */ {
    int remaining = m_leafRefCount; --remaining; m_leafRefCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

void* SimpleTargetCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:63320 */ {
    SimpleTargetCompTemplate* const self = const_cast<SimpleTargetCompTemplate*>(this);
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent || iid == IID_IWeaponCompTemplate)
        return static_cast<IObjectTemplateComponent*>(self);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(self);
    return 0;
}

unsigned int SimpleTargetCompTemplate::getClassID() const
{
    return CID_SimpleTargetCompTemplate;
}

IObjectComponent* SimpleTargetCompTemplate::createComponent()
{
    return new SimpleTargetComp(this);
}

void* SimpleTargetCompTemplate::queryImplementation(unsigned int classId)
/* RECON: different 33:62750 */ {
    if (classId == CID_SimpleTargetCompTemplate || classId == CID_TargetCompTemplate)
        return this;
    return 0;
}

bool SimpleTargetCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:37336 */ {
    if (!TargetCompTemplate::makeScript(stream))
        return false;

    std::ostringstream script;
    if (m_useDynamicVelocity)
    {
        script << "ObjectTemplate.target.useDynamicVelocity " << m_useDynamicVelocity << std::endl;
        script << "ObjectTemplate.target.minVelocity " << m_minVelocity << std::endl;
        script << "ObjectTemplate.target.maxVelocity " << m_maxVelocity << std::endl;
        script << "ObjectTemplate.target.velocityModifier " << m_velocityModifier << std::endl;
    }

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

}  
}  
}  
