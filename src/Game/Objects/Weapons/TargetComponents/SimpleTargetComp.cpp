/* RECON: partial 33:2423 */ #line 1 "Game/Objects/Weapons/TargetComponents/SimpleTargetComp.cpp"
 
 
 
#include <iostream>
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
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return const_cast<SimpleTargetComp*>(this);
    if (iid == IID_IWeaponComp)
        return static_cast<IWeaponTargetComp*>(const_cast<SimpleTargetComp*>(this));
    if (iid == IID_IWeaponTargetComp)
        return static_cast<IWeaponTargetComp*>(const_cast<SimpleTargetComp*>(this));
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
{
    if (target)
        m_targetObject = target->getWeakPtr();
    else
        m_targetObject = WeakPtr<IObject>();
}

void SimpleTargetComp::postFire(WeaponFireEvent& event)
{
    TargetComp::postFire(event);
    if (event.projectile)
    {
        IProjectileObject* projectile =
            static_cast<IProjectileObject*>(event.projectile->queryInterface(IID_IProjectileObject));
        projectile->setTargetObject(m_targetObject.get());
    }
}

float SimpleTargetComp::getDynamicVelocity() const
/* RECON: different 33:24329 */ {
    if (!m_simpleTemplate->getUseDynamicVelocity())
        return -1.0f;

    if (!m_targetObject.get())
        return -1.0f;

    const Vec3& targetPosition = m_targetObject.get()->getAbsolutePosition();
    const Vec3& weaponPosition = firearm()->getAbsolutePosition();
    const Vec3 delta(targetPosition.x - weaponPosition.x,
                     targetPosition.y - weaponPosition.y,
                     targetPosition.z - weaponPosition.z);
    const float distance = std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    const float value = std::sqrt(distance) * m_simpleTemplate->getVelocityModifier();
    const float maximum = m_simpleTemplate->getMaxVelocity();
    if (!(value > maximum))
    {
        const float minimum = m_simpleTemplate->getMinVelocity();
        return minimum > value ? minimum : value;
    }
    return maximum;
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
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* SimpleTargetCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:63320 */ {
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent || iid == IID_IWeaponCompTemplate)
        return static_cast<IObjectTemplateComponent*>(const_cast<SimpleTargetCompTemplate*>(this));
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<SimpleTargetCompTemplate*>(this));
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
{
    if (classId == CID_SimpleTargetCompTemplate)
        return this;
    return classId == CID_TargetCompTemplate ? this : 0;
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
