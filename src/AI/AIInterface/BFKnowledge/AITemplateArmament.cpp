/* RECON: partial 33:4256 */ #line 1 "AI/AIInterface/BFKnowledge/AITemplateArmament.cpp"
 

#include "AITemplateArmament.h"

#include <vector>

#include "AIObjectArmament.h"
#include "BFGame.h"                                           

#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

#include "../../../Core/Ids.h"
#include "../../../Game/Objects/IObject.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

namespace dice {
namespace hfe {
namespace ai {

 
AITemplateArmament::AITemplateArmament()
    : m_initialized(false), m_isAntiAircraft(0)
{
}

 
AITemplateArmament::~AITemplateArmament()
/* RECON: different 33:34266 33:44663 33:61271 */ {
}

 
 
IAIObjectPlugIn* AITemplateArmament::createPlugIn(IAIObject* object, AITemplate*  )
/* RECON: different 33:16405 */ {
    return checkPointer(new AIObjectArmament(object, this));
}

 
int AITemplateArmament::getId()
{
    return 0;
}

 
void AITemplateArmament::initFromObject(world::IObject* object)
/* RECON: unverified 33:44023 */ {
    if (!m_initialized &&
        !static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->getIsPrecaching())     
    {
        traverseObjects(object);
        m_initialized = true;
    }
}

 
 
 
 
void AITemplateArmament::traverseObjects(world::IObject* object)
/* RECON: different 33:41171 */ {
    if (!object->queryInterface(world::IID_IObject))
        return;

    if (object->queryInterface(world::IID_IPlayerControlObject))
    {
        world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
            object->queryInterface(world::IID_IPlayerControlObject));
         
         
        const std::vector<world::IObject*>& weapons =
            *static_cast<const std::vector<world::IObject*>*>(pco->getWeapons());
        int primaryCount[3] = { 0, 0, 0 };
        int secondaryCount[3] = { 0, 0, 0 };
        int otherCount[3] = { 0, 0, 0 };
        for (std::vector<world::IObject*>::const_iterator it = weapons.begin(); it != weapons.end(); ++it)
            (*it)->queryComponent(IID_IWeapon, IID_IWeapon);                            
    }

    for (world::IObject* child = object->getChild(); child; child = child->getSibling())
        traverseObjects(child);
}

}  
}  
}  
