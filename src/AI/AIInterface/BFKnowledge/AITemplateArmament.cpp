/* RECON: partial 33:4256 */ #line 1 "AI/AIInterface/BFKnowledge/AITemplateArmament.cpp"
 
#include <iostream>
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

 
static int stub_2(int*) /* RECON: stub 33:61271 */ { int a[40]; a[0] = 0; stub_2(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_2(a); } return x+y+z; }  
IAIObjectPlugIn* AITemplateArmament::createPlugIn(IAIObject* object, AITemplate*  )
{
    return checkPointer(new AIObjectArmament(object, this));
}

 
void AITemplateArmament::initFromObject(world::IObject* object)
{
    if (!m_initialized &&
        !static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->getIsPrecaching())     
    {
        traverseObjects(object);
        m_initialized = true;
    }
}

 
void AITemplateArmament::traverseObjects(world::IObject* object)
{
    if (!object->queryInterface(world::IID_IObject))
        return;

    if (object->queryInterface(world::IID_IPlayerControlObject))
    {
        world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
            object->queryInterface(world::IID_IPlayerControlObject));
         
         
        const std::vector<world::IObject*>& weapons =
            *static_cast<const std::vector<world::IObject*>*>(pco->getWeapons());
        float primaryCount[3];
        float secondaryCount[3];
        float otherCount[3];
        primaryCount[0] = 0.0f;
        primaryCount[1] = 0.0f;
        primaryCount[2] = 0.0f;
        secondaryCount[0] = 0.0f;
        secondaryCount[1] = 0.0f;
        secondaryCount[2] = 0.0f;
        otherCount[0] = 0.0f;
        otherCount[1] = 0.0f;
        otherCount[2] = 0.0f;
        for (std::vector<world::IObject*>::const_iterator it = weapons.begin(); it != weapons.end(); ++it)
            (*it)->queryComponent(IID_IWeapon, IID_IWeapon);                            
    }

    for (world::IObject* child = object->getChild(); child; child = child->getSibling())
        traverseObjects(child);
}

 
 
 
 
int AITemplateArmament::getId()
{
    return 0;
}

}  
}  
}  
