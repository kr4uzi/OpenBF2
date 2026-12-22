/* RECON: partial 33:2013 */ #line 1 "Game/Objects/GameLogicComp/AbilityGLCompTemplate.cpp"
 

#include "../AbilityGLCompTemplate.h"

#include "AbilityGLComp.h"
#include "../../../Core/Ids.h"
#include "../../../IO/Stream/IStream.h"
#include <sstream>

namespace dice {
namespace hfe {
namespace world {

 
 
 
 
 
AbilityGLCompTemplate::AbilityGLCompTemplate()
    : m_refCount(1)
    , m_needsBuild(true)
{
    m_info.hasHealingAbility   = false;
    m_info.hasRepairingAbility = false;
    m_info.hasAmmoAbility      = false;
    m_info.radarRadius         = 0;
}

 
 
 
AbilityGLCompTemplate::~AbilityGLCompTemplate()
/* RECON: different 33:13747 33:37016 33:48827 */ {
}

 
 
void AbilityGLCompTemplate::addRef()  { ++m_refCount; }
int  AbilityGLCompTemplate::getRef()  { return m_refCount; }

int AbilityGLCompTemplate::release()
/* RECON: different 33:46779 */ {
    const int remaining = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = remaining;
    if (last && this)
        delete this;
    return remaining;
}

 
 
void* AbilityGLCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:27889 */ {
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent || iid == IID_IAbilityGLCompTemplate)
        return const_cast<AbilityGLCompTemplate*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<AbilityGLCompTemplate*>(this));
    return 0;
}

unsigned int AbilityGLCompTemplate::getClassID() const  { return CID_AbilityGLCompTemplate; }    
unsigned int AbilityGLCompTemplate::getInterfaceID()    { return IID_IAbilityGLCompTemplate; }   

 
 
void* AbilityGLCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == getClassID())
        return this;
    return 0;
}

 
 
 
 
IObjectComponent* AbilityGLCompTemplate::createComponent()
{
    if (m_needsBuild)
        m_needsBuild = false;
    return new AbilityGLComp(this);
}

 
void AbilityGLCompTemplate::objectCreated(IObject*)          {}
void AbilityGLCompTemplate::objectDestroyed(IObject*)        {}
void AbilityGLCompTemplate::setTemplate(IObjectTemplate*)    {}

 
void AbilityGLCompTemplate::setHasHealingAbility(bool v)    { m_info.hasHealingAbility = v; }
bool AbilityGLCompTemplate::getHasHealingAbility()          { return m_info.hasHealingAbility; }
void AbilityGLCompTemplate::setHasRepairingAbility(bool v)  { m_info.hasRepairingAbility = v; }
bool AbilityGLCompTemplate::getHasRepairingAbility()        { return m_info.hasRepairingAbility; }
void AbilityGLCompTemplate::setHasAmmoAbility(bool v)       { m_info.hasAmmoAbility = v; }
bool AbilityGLCompTemplate::getHasAmmoAbility()             { return m_info.hasAmmoAbility; }
void AbilityGLCompTemplate::setRadarRadius(int v)           { m_info.radarRadius = v; }
int  AbilityGLCompTemplate::getRadarRadius()                { return m_info.radarRadius; }

 
bool AbilityGLCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream out;
    if (m_info.hasHealingAbility) out << "ObjectTemplate.Ability.hasHealingAbility " << m_info.hasHealingAbility << std::endl;
    if (m_info.hasRepairingAbility) out << "ObjectTemplate.Ability.hasRepairingAbility " << m_info.hasRepairingAbility << std::endl;
    if (m_info.hasAmmoAbility) out << "ObjectTemplate.Ability.hasAmmoAbility " << m_info.hasAmmoAbility << std::endl;
    if (m_info.radarRadius) out << "ObjectTemplate.Ability.radarRadius " << m_info.radarRadius << std::endl;
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

}  
}  
}  
