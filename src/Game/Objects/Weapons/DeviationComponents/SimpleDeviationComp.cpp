/* RECON: partial 33:2325 */ #line 1 "Game/Objects/Weapons/DeviationComponents/SimpleDeviationComp.cpp"
 
 
 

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
    SimpleDeviationComp* const self = const_cast<SimpleDeviationComp*>(this);
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(self);
    if (iid == IID_IWeaponComp || iid == IID_IWeaponDeviationComp)
        return static_cast<IWeaponDeviationComp*>(self);
    return 0;
}

unsigned int SimpleDeviationComp::getInterfaceID() const
{
    return IID_IWeaponDeviationComp;
}

void SimpleDeviationComp::updateComponent(float, unsigned int)
{
}

 
 
 
void SimpleDeviationComp::updateDeviation(io::PlayerInput, bool, bool firing)
/* RECON: different 33:31372 */ {
    (void)getRootParent(m_initObject);

    if (!firing)
    {
        m_fireDeviation -= m_simpleTemplate->getFireDevSub();
        if (m_fireDeviation < 0.0f)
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
/* RECON: different 33:17544 */ {
    return m_simpleTemplate->getFireDevMax() + m_simpleTemplate->getMinDev();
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
    SimpleDeviationCompTemplate* const self =
        const_cast<SimpleDeviationCompTemplate*>(this);
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent
        || iid == IID_IWeaponCompTemplate)
        return static_cast<IWeaponCompTemplate*>(self);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(self);
    return 0;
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
/* RECON: different 33:26886 */ {
    if (classId == CID_SimpleDeviationCompTemplate || classId == CID_DeviationCompTemplate)
        return this;
    return 0;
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
