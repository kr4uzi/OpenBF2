/* RECON: partial 33:4387 */ #include "../../../IO/Input/Input.h"
#include <iostream>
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
namespace world {
static const Vec3 zeroVec;
}

namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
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
/* RECON: different 33:15580 */ /* recon:slot_33_15580 */ {
    if (!m_initialized &&
        !static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->getIsPrecaching())
    {
        if (object->queryInterface(world::IID_ISoldier))
            m_types |= 1 << ITSoldier;
        else
            m_types &= ~(1 << ITSoldier);
        m_initialized = true;
    }
} /* end:slot_33_15580 */

IAIObject* AITemplate::createObject(int side, world::IObject* object)
/* RECON: different 33:17898 */ /* recon:slot_33_17898 */ {
    IAIObject* aiObject;
    if (m_secondary)
    {
        if (m_commonKnowledge)
            aiObject = checkPointer(new AIObjectSecondaryShared(this, side, object));
        else
            aiObject = checkPointer(new AIObjectSecondaryReal(this, side, object));
    }
    else if (m_commonKnowledge)
    {
        aiObject = checkPointer(new AIObjectPrimaryShared(this, side, object));
    }
    else
    {
        aiObject = checkPointer(new AIObjectPrimaryReal(this, side, object));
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
} /* end:slot_33_17898 */

void AITemplate::addPlugIn(AITemplatePlugIn* plugIn)
/* RECON: different 33:27922 */ /* recon:slot_33_27922 */ {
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
} /* end:slot_33_27922 */

bool AITemplate::isArmament() const /* recon:slot_33_20217 */ { return m_plugIns[0] != 0; } /* end:slot_33_20217 */
bool AITemplate::isCover() const    /* recon:slot_33_56311 */ { return m_plugIns[2] != 0; } /* end:slot_33_56311 */
bool AITemplate::isPhysical() const /* RECON: different 33:50803 */ /* recon:slot_33_50803 */ { return m_plugIns[4] != 0; } /* end:slot_33_50803 */
bool AITemplate::isMobile() const   /* RECON: different 33:13152 */ /* recon:slot_33_13152 */ { return m_plugIns[3] != 0; } /* end:slot_33_13152 */
bool AITemplate::isUnit() const     /* recon:slot_33_41096 */ { return m_plugIns[5] != 0; } /* end:slot_33_41096 */

bool AITemplate::createWreckTemplate()
/* RECON: different 33:16156 */ /* recon:slot_33_16156 */ {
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
} /* end:slot_33_16156 */
}
}
}
