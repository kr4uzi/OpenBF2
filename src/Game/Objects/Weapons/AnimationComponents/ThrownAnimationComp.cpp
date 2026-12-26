/* RECON: partial 33:2451 */ #line 1 "Game/Objects/Weapons/AnimationComponents/ThrownAnimationComp.cpp"
 
 
 
#include <iostream>
#include "ThrownAnimationComp.h"

#include <sstream>
#include <string>

#include "../../../../Animation/BoneAnimation/AnimationSystem.h"
#include "../../../../Core/Ids.h"
#include "../../../../IO/Stream/IStream.h"

namespace dice {
namespace hfe {
namespace world {

ThrownAnimationComp::ThrownAnimationComp(ThrownAnimationCompTemplate* objectTemplate)
    : AnimationComp(objectTemplate)
    , m_thrownRefCount(1)
    , m_throwStarted(false)
    , m_thrownTemplate(objectTemplate)
{
}

 
ThrownAnimationComp::~ThrownAnimationComp()
{
}

void ThrownAnimationComp::addRef() { ++m_thrownRefCount; }
int ThrownAnimationComp::getRef() { return m_thrownRefCount; }

int ThrownAnimationComp::release()
{
    int remaining = m_thrownRefCount; --remaining; m_thrownRefCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* ThrownAnimationComp::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return static_cast<IObjectComponent*>(const_cast<ThrownAnimationComp*>(this));
    if (iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(const_cast<ThrownAnimationComp*>(this));
    if (iid == IID_IWeaponComp)
        return static_cast<IWeaponAnimationComp*>(const_cast<ThrownAnimationComp*>(this));
    return (iid == IID_IWeaponAnimationComp)
        ? static_cast<IWeaponAnimationComp*>(const_cast<ThrownAnimationComp*>(this))
        : 0;
}

unsigned int ThrownAnimationComp::getInterfaceID() const
{
    return IID_IWeaponAnimationComp;
}

void ThrownAnimationComp::updateOnFiring(FireState state)
{
    if (!m_activeAnimationSystem)
        return;

    if (static_cast<int>(state) == 2)
    {
        if (!m_throwStarted)
            m_activeAnimationSystem->setTriggerOnceMessage(16);
        m_throwStarted = true;
    }

    if (m_throwStarted)
        m_activeAnimationSystem->clearTriggerMessage(8);
    else
        m_activeAnimationSystem->setTriggerMessage(8);
}

void ThrownAnimationComp::postFire(WeaponFireEvent& event)
{
    if (!m_activeAnimationSystem)
        return;

     
     
    if (event.fireStrength < 0.050000001f)
        m_activeAnimationSystem->setTriggerOnceMessage(4u);
    else
        m_activeAnimationSystem->setTriggerOnceMessage(1u);
}

void ThrownAnimationComp::reload(ReloadState state)
{
    if (m_activeAnimationSystem && static_cast<int>(state) != 0)
    {
        m_activeAnimationSystem->disable(false);
        m_activeAnimationSystem->setTriggerOnceMessage(2);
        m_throwStarted = false;
    }
}

void ThrownAnimationComp::enable()
{
    m_throwStarted = false;
}

void ThrownAnimationComp::disable()
{
    if (m_activeAnimationSystem)
        m_activeAnimationSystem->disable(false);
    m_activeAnimationSystem = 0;
}

bool ThrownAnimationComp::getSignalDelayShiftStarted() const
{
    return false;
}

void ThrownAnimationComp::updateOnZooming(int)
{
}

void ThrownAnimationComp::setAmmoLeft(int)
{
}

ThrownAnimationCompTemplate::ThrownAnimationCompTemplate()
    : AnimationCompTemplate()
    , m_refCount(1)
{
}

void ThrownAnimationCompTemplate::addRef() { ++m_refCount; }
int ThrownAnimationCompTemplate::getRef() { return m_refCount; }

int ThrownAnimationCompTemplate::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        operator delete(this);
    return remaining;
}

void* ThrownAnimationCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:11767 */ {
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent || iid == IID_IWeaponCompTemplate)
        return static_cast<IWeaponCompTemplate*>(const_cast<ThrownAnimationCompTemplate*>(this));
    return (iid == io::IID_IConsoleSaveable)
        ? static_cast<io::IConsoleSaveable*>(const_cast<ThrownAnimationCompTemplate*>(this))
        : 0;
}

unsigned int ThrownAnimationCompTemplate::getClassID() const
{
    return CID_ThrownAnimationCompTemplate;
}

IObjectComponent* ThrownAnimationCompTemplate::createComponent()
{
    return new ThrownAnimationComp(this);
}

void* ThrownAnimationCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_ThrownAnimationCompTemplate)
        return this;
    return (classId == CID_AnimationCompTemplate) ? this : 0;
}

bool ThrownAnimationCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:32366 */ {
    if (!AnimationCompTemplate::makeScript(stream))
        return false;

    std::ostringstream script;
    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

}  
}  
}  
