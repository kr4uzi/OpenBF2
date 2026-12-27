/* RECON: partial 33:2294 */ #line 1 "Game/Objects/Weapons/AmmoComponents/DefaultAmmoComp.cpp"
 
 
#include <iostream>
#include "DefaultAmmoComp.h"

#include <sstream>

#include "../../DefaultAmmoCompTemplate.h"
#include "../../IObjectComponent.h"
#include "../../../../Core/Debug.h"
#include "../../../../Core/Ids.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace hfe {
namespace world {

 
 
DefaultAmmoComp::DefaultAmmoComp(DefaultAmmoCompTemplate* objectTemplate)
    : AmmoComp(objectTemplate)
    , m_refCount(1)
    , m_defaultTemplate(objectTemplate)
{
}

 
DefaultAmmoComp::~DefaultAmmoComp() {}

void DefaultAmmoComp::addRef() { ++m_refCount; }
int  DefaultAmmoComp::getRef() { return m_refCount; }

 
 
 
int DefaultAmmoComp::release()
{
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

 
 
 
void* DefaultAmmoComp::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<IObjectComponent*>(static_cast<const IObjectComponent*>(this));
    if (iid == IID_IObjectComponent)
        return const_cast<IObjectComponent*>(static_cast<const IObjectComponent*>(this));
    if (iid == IID_IWeaponComp)
        return const_cast<IWeaponComp*>(static_cast<const IWeaponComp*>(this));
    const IWeaponAmmoComp* const ammo = static_cast<const IWeaponAmmoComp*>(this);
    return (iid == IID_IWeaponAmmoComp) ? const_cast<IWeaponAmmoComp*>(ammo) : 0;
}

 
DefaultAmmoCompTemplate::DefaultAmmoCompTemplate()
    : AmmoCompTemplate()
    , m_refCount(1)
{
}

void DefaultAmmoCompTemplate::addRef() { ++m_refCount; }
int  DefaultAmmoCompTemplate::getRef() { return m_refCount; }

int DefaultAmmoCompTemplate::release()
/* RECON: different 33:50134 */ {
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

 
 
 
void* DefaultAmmoCompTemplate::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return static_cast<IWeaponCompTemplate*>(const_cast<DefaultAmmoCompTemplate*>(this));
    if (iid == IID_IObjectTemplateComponent)
        return static_cast<IWeaponCompTemplate*>(const_cast<DefaultAmmoCompTemplate*>(this));
    if (iid == IID_IWeaponCompTemplate)
        return static_cast<IWeaponCompTemplate*>(const_cast<DefaultAmmoCompTemplate*>(this));
    return (iid == io::IID_IConsoleSaveable) ?
        static_cast<io::IConsoleSaveable*>(const_cast<DefaultAmmoCompTemplate*>(this)) : 0;
}

unsigned int DefaultAmmoCompTemplate::getClassID() const
{
    return CID_DefaultAmmoCompTemplate;
}

void* DefaultAmmoCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_DefaultAmmoCompTemplate)
        return this;
    return (classId == CID_AmmoCompTemplate) ? this : 0;
}

 
 
 
IObjectComponent* DefaultAmmoCompTemplate::createComponent()
{
    return new DefaultAmmoComp(this);
}

 
 
 
bool DefaultAmmoCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (!AmmoCompTemplate::makeScript(stream))
        return false;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

}  
}  
}  
