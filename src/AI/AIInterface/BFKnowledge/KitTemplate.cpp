/* RECON: partial 33:4416 */ #line 1 "AI/AIInterface/BFKnowledge/KitTemplate.cpp"
#include <iostream>
#include "KitTemplate.h"
#include "IAIObjectPlugIn.h"                 

namespace dice { namespace hfe { namespace ai {

 
 
IKitTemplate::IKitTemplate() {}

 
 
IKitTemplate::~IKitTemplate() {}

 
 
KitTemplate::KitTemplate(KitType type)
    : m_type(type), m_initialized(false)
{
    m_strategicStrengths = new int[2];
    m_battleStrengths = new int[6];
    for (int i = 0; i < 6; ++i)
        m_battleStrengths[i] = 0;
    m_strategicStrengths[0] = 0;
    m_strategicStrengths[1] = 0;
}

 
KitTemplate::~KitTemplate()
{
    delete[] m_strategicStrengths;
    delete[] m_battleStrengths;
}

 
void KitTemplate::setStrategicStrength(int index, int strength)
/* RECON: different 33:64652 */ {
    m_strategicStrengths[index] = strength;
}

 
const int* KitTemplate::getStrategicStrengths() const
{
    return m_strategicStrengths;
}

 
int KitTemplate::getStrategicStrength(int index) const
{
    return m_strategicStrengths[index];
}

 
void KitTemplate::setBattleStrength(int index, int strength)
/* RECON: different 33:58931 */ {
    m_battleStrengths[index] = strength;
}

 
const int* KitTemplate::getBattleStrengths() const
{
    return m_battleStrengths;
}

 
int KitTemplate::getBattleStrength(int index) const
{
    return m_battleStrengths[index];
}

 
KitType KitTemplate::getType() const
{
    return m_type;
}

 
 
 
 
 
void KitTemplate::initFromObject(IAIObject* object)
{
    int scratch[84];
    IAIObjectUnit* const unit = static_cast<IAIObjectUnit*>(object->getPlugIn(AIOFUnit));
    for (int i = 0; i <= 5; ++i)
        m_battleStrengths[i] = unit->getBattleStrength(i);
    m_initialized = true;
}

} } }
