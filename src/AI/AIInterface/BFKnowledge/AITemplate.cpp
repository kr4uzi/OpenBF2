/* RECON: partial 33:4387 */ #line 1 "AI/AIInterface/BFKnowledge/AITemplate.cpp"
 

#include "AITemplate.h"

#include "AIObjectPrimaryReal.h"
#include "AIObjectPrimaryShared.h"
#include "AIObjectSecondaryReal.h"
#include "AIObjectSecondaryShared.h"
#include "AITemplatePhysical.h"
#include "AITemplatePlugIn.h"
#include "IAIObjectPlugIn.h"
#include "BFGame.h"                                    
#include "InformationType.h"

#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../../Core/Ids.h"                         
#include "../../../Game/Objects/IObject.h"             

namespace dice {
namespace hfe {
namespace ai {

 
AITemplate::AITemplate(int types, float degeneration, float allowedTimeDiff, float basicTemp,
                       bool commonKnowledge, const std::string& name)
    : m_types(types), m_degeneration(degeneration),
      m_allowedTimeDiff(allowedTimeDiff), m_basicTemp(basicTemp),
      m_commonKnowledge(commonKnowledge), m_secondary(false), m_initialized(false), m_name(name)
{
     
     
    m_plugInMask = 0;
    m_plugIns = 0;
}

 
AITemplate::AITemplate(const std::string& name)
    : m_plugIns(0), m_plugInMask(0), m_types(0), m_degeneration(0.0f), m_allowedTimeDiff(0.0f),
      m_basicTemp(0.0f), m_commonKnowledge(false), m_secondary(false), m_initialized(false),
      m_name(name), m_wreckTemplate(0)
{
}

 
 
AITemplate::~AITemplate()
{
    if (m_wreckTemplate)
    {
        delete m_wreckTemplate->m_plugIns[4];
        delete m_wreckTemplate;
    }
    if (m_plugIns)
        delete[] m_plugIns;
}

 
void AITemplate::initFromObject(world::IObject* object)
/* RECON: unverified 33:15580 */ {
    if (!m_initialized &&
        !static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->getIsPrecaching())     
    {
        if (object->queryInterface(world::IID_ISoldier))
            m_types |= 1 << ITSoldier;
        else
            m_types &= ~(1 << ITSoldier);
        m_initialized = true;
    }
}

 
 
IAIObject* AITemplate::createObject(int side, world::IObject* object)
/* RECON: different 33:17898 */ {
    IAIObject* aiObject;
    if (!m_secondary)
    {
        if (m_commonKnowledge)
            aiObject = checkPointer(new AIObjectPrimaryShared(this, side, object));
        else
            aiObject = checkPointer(new AIObjectPrimaryReal(this, side, object));
    }
    else
    {
        if (m_commonKnowledge)
            aiObject = checkPointer(new AIObjectSecondaryShared(this, side, object));
        else
            aiObject = checkPointer(new AIObjectSecondaryReal(this, side, object));
    }

    if (m_plugIns)
    {
        for (int i = 0; i < 6; ++i)
        {
            if (m_plugIns[i])
                aiObject->addPlugIn(m_plugIns[i]->createPlugIn(aiObject, this));
        }
    }
    return aiObject;
}

 
 
void AITemplate::addPlugIn(AITemplatePlugIn* plugIn)
/* RECON: different 33:27922 */ {
    if (!m_plugIns)
    {
        m_plugIns = checkPointer(new AITemplatePlugIn*[6]);
        for (int i = 0; i <= 5; ++i)
            m_plugIns[i] = 0;
    }

    if (m_plugIns[plugIn->getId()])
        delete m_plugIns[plugIn->getId()];

    m_plugIns[plugIn->getId()] = plugIn;
    m_plugInMask |= 1 << plugIn->getId();
}

 
static int stub_6(int*) /* RECON: stub 33:27922 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; a[9] = 0; stub_6(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_6(a); } return x+y+z; }  
bool AITemplate::isArmament() const { return m_plugIns[0] != 0; }
bool AITemplate::isCover() const    { return m_plugIns[2] != 0; }
bool AITemplate::isPhysical() const { return m_plugIns[4] != 0; }
bool AITemplate::isMobile() const   { return m_plugIns[3] != 0; }
bool AITemplate::isUnit() const     { return m_plugIns[5] != 0; }

 
bool AITemplate::createWreckTemplate()
/* RECON: different 33:16156 */ {
    if (!(m_types & (1 << ITHasWreck)))
        return false;

    m_wreckTemplate = checkPointer(new AITemplate(m_name + "_wreck"));
    m_wreckTemplate->m_types |= 1 << ITObstacle;
    m_wreckTemplate->m_degeneration = 20.0f;
    m_wreckTemplate->m_basicTemp = 1.0f;
    m_wreckTemplate->m_commonKnowledge = true;
    m_wreckTemplate->m_allowedTimeDiff = 10.0f;

    AITemplatePhysical* const physical = checkPointer(new AITemplatePhysical);
    physical->m_strType = static_cast<AITemplatePhysical*>(m_plugIns[4])->m_strType;
    m_wreckTemplate->addPlugIn(physical);
    return true;
}

}  
}  
}  
