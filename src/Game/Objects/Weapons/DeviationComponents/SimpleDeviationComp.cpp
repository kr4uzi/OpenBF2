/* RECON: partial 33:2325 */ #line 1 "Game/Objects/Weapons/DeviationComponents/SimpleDeviationComp.cpp"
 
 
 
#include <iostream>
#include "SimpleDeviationComp.h"

#include <sstream>
#include <string>

#include "../GenericFireArm.h"
#include "../../IObject.h"
#include "../../IPlayer.h"
#include "../../../../Core/Ids.h"
#include "../../../../IO/Stream/IStream.h"

namespace dice {
namespace hfe {
namespace world {

const Vec3 zeroVec(0.0f, 0.0f, 0.0f);

SimpleDeviationComp::SimpleDeviationComp(SimpleDeviationCompTemplate* objectTemplate)
    : DeviationComp(objectTemplate)
    , m_simpleRefCount(1)
    , m_simpleRandom()
    , m_aiDeviation(0.0f)
    , m_simpleTemplate(objectTemplate)
{
}

 
SimpleDeviationComp::~SimpleDeviationComp()
{
}

void SimpleDeviationComp::addRef() { ++m_simpleRefCount; }
int SimpleDeviationComp::getRef() { return m_simpleRefCount; }

int SimpleDeviationComp::release()
{
    int remaining = m_simpleRefCount; --remaining; m_simpleRefCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

void* SimpleDeviationComp::queryInterface(unsigned int iid) const
/* RECON: different 33:41020 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(const_cast<SimpleDeviationComp*>(this));
    if (iid == IID_IWeaponComp)
        return static_cast<IWeaponDeviationComp*>(const_cast<SimpleDeviationComp*>(this));
    return iid == IID_IWeaponDeviationComp
        ? static_cast<IWeaponDeviationComp*>(const_cast<SimpleDeviationComp*>(this)) : 0;
}

unsigned int SimpleDeviationComp::getInterfaceID() const
{
    return IID_IWeaponDeviationComp;
}

void SimpleDeviationComp::updateComponent(float, unsigned int)
{
}

 
 
 
void SimpleDeviationComp::updateDeviation(io::PlayerInput, bool, bool firing)
{
    (void)getRootParent(m_initObject);

    if (!firing)
    {
        float dev = m_fireDeviation;
        dev -= m_simpleTemplate->getFireDevSub();
        m_fireDeviation = dev;
        if (dev < 0.0f)
            m_fireDeviation = 0.0f;
    }

    m_deviation = m_fireDeviation + m_simpleTemplate->getMinDev();
    if (m_initObject)
    {
        IPlayer* const player = firearm()->getPlayer();
        if (player && player->getIsAIPlayer())
            m_deviation += m_aiDeviation;
    }
}

float SimpleDeviationComp::getMaxDeviation() const
{
    return m_simpleTemplate->getMinDev() + m_simpleTemplate->getFireDevMax();
}

void SimpleDeviationComp::setAIDeviation(float deviation)
{
    m_aiDeviation = deviation;
}

SimpleDeviationCompTemplate::SimpleDeviationCompTemplate()
    : DeviationCompTemplate()
    , m_simpleRefCount(1)
{
}

void SimpleDeviationCompTemplate::addRef() { ++m_simpleRefCount; }
int SimpleDeviationCompTemplate::getRef() { return m_simpleRefCount; }

int SimpleDeviationCompTemplate::release()
{
    int remaining = m_simpleRefCount; --remaining; m_simpleRefCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

void* SimpleDeviationCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:51427 */ {
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent
        || iid == IID_IWeaponCompTemplate)
        return static_cast<IWeaponCompTemplate*>(const_cast<SimpleDeviationCompTemplate*>(this));
    return iid == io::IID_IConsoleSaveable
        ? static_cast<io::IConsoleSaveable*>(const_cast<SimpleDeviationCompTemplate*>(this)) : 0;
}

unsigned int SimpleDeviationCompTemplate::getClassID() const
{
    return CID_SimpleDeviationCompTemplate;
}

unsigned int SimpleDeviationCompTemplate::getInterfaceID()
{
    return IID_IWeaponDeviationCompTemplate;
}

IObjectComponent* SimpleDeviationCompTemplate::createComponent()
{
    return new SimpleDeviationComp(this);
}

void SimpleDeviationCompTemplate::objectCreated(IObject*) {}
void SimpleDeviationCompTemplate::objectDestroyed(IObject*) {}
void SimpleDeviationCompTemplate::setTemplate(IObjectTemplate*) {}

void* SimpleDeviationCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_SimpleDeviationCompTemplate)
        return this;
    return classId == CID_DeviationCompTemplate ? this : 0;
}

 
SimpleDeviationCompTemplate::~SimpleDeviationCompTemplate()
/* RECON: different 33:17574 33:55832 */ {
}

 
 
bool SimpleDeviationCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (!DeviationCompTemplate::makeScript(stream))
        return false;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

}  
}  
}  
