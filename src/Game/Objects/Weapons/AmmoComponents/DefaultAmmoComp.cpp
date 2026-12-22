/* RECON: partial 33:2294 */ #line 1 "Game/Objects/Weapons/AmmoComponents/DefaultAmmoComp.cpp"
 
 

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
/* RECON: different 33:46715 */ {
    const int remaining = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = remaining;
    if (last && this)
        delete this;
    return remaining;
}

 
 
 
void* DefaultAmmoComp::queryInterface(unsigned int iid) const
/* RECON: different 33:58129 */ {
    DefaultAmmoComp* const self = const_cast<DefaultAmmoComp*>(this);

    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(self);
    if (iid == IID_IWeaponComp || iid == IID_IWeaponAmmoComp)
        return static_cast<IWeaponAmmoComp*>(self);
    return 0;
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
    const int remaining = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = remaining;
    if (last && this)
        delete this;
    return remaining;
}

 
 
 
void* DefaultAmmoCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:57351 */ {
    DefaultAmmoCompTemplate* const self = const_cast<DefaultAmmoCompTemplate*>(this);

    if (iid == IID_IBase ||
        iid == IID_IObjectTemplateComponent ||
        iid == IID_IWeaponCompTemplate)
    {
        return static_cast<IWeaponCompTemplate*>(self);
    }
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(self);
    return 0;
}

unsigned int DefaultAmmoCompTemplate::getClassID() const
{
    return CID_DefaultAmmoCompTemplate;
}

void* DefaultAmmoCompTemplate::queryImplementation(unsigned int classId)
/* RECON: different 33:56011 */ {
    if (classId == CID_DefaultAmmoCompTemplate || classId == CID_AmmoCompTemplate)
        return this;
    return 0;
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
