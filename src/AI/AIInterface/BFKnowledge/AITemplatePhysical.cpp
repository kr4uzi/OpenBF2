/* RECON: partial 33:4329 */ #line 1 "AI/AIInterface/BFKnowledge/AITemplatePhysical.cpp"
 
#include <iostream>
#include "AITemplatePhysical.h"

#include "AIObjectPhysical.h"
#include "BFGame.h"                                           
#include "IAIObject.h"

#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

#include "../../../Core/Ids.h"
#include "../../../Game/Objects/DestroyableObjectTemplate.h"  
#include "../../../Game/Objects/GameLogicComp/IArmorGLComp.h"
#include "../../../Game/Objects/IObject.h"
#include "../../../Game/Objects/IObjectTemplate.h"
#include "../../../Game/Objects/ObjectLayoutAccess.h"         
#include "../../../Math/LocalBoundingBox.h"
#include "../../../Physics/ICollisionMesh.h"
#include "../../../Physics/IPhysicsNode.h"

namespace dice {
namespace hfe {
namespace ai {

 
AITemplatePhysical::AITemplatePhysical(float maxHealth, float mass, float volume,
                                       float bestArmour, int strType)
    : m_maxHealth(maxHealth), m_mass(mass), m_volume(volume), m_bestArmour(bestArmour),
      m_radius(0.0f), m_strType(strType), m_initialized(false), m_affectsPathfinding(false)
{
}

 
AITemplatePhysical::AITemplatePhysical()
    : m_maxHealth(0.0f), m_mass(0.0f), m_volume(0.0f), m_bestArmour(0.0f), m_radius(0.0f),
      m_strType(0), m_initialized(false), m_affectsPathfinding(false)
{
}

 
AITemplatePhysical::~AITemplatePhysical()
/* RECON: different 33:21830 33:26610 33:47041 */ {
}

 
static int stub_3(int*) /* RECON: stub 33:47041 */ { int a[40]; a[0] = 0; stub_3(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_3(a); } return x+y+z; }  
IAIObjectPlugIn* AITemplatePhysical::createPlugIn(IAIObject* object, AITemplate*  )
{
    return checkPointer(new AIObjectPhysical(object, this));
}

 
static inline world::IArmorGLComp* findArmor(world::IObject* object)
/* RECON: unverified */ {
    for (; object; object = object->getParent())
    {
        world::IArmorGLComp* armor =
            static_cast<world::IArmorGLComp*>(object->getArmorComponent());
        if (armor)
            return armor;
    }
    return 0;
}

void AITemplatePhysical::initFromObject(IAIObject* object)
/* RECON: different 33:36901 */ {
    if (m_initialized ||
        static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->getIsPrecaching())      
        return;

    world::IArmorGLComp* armor = findArmor(object->getObject());
    if (armor)
    {
        if (!object->isOfType(ITObstacle))
            m_maxHealth = armor->getMaxHitPoints();
        else
            m_maxHealth = armor->getMaxWreckHitPoints();
    }
    else
    {
        m_maxHealth = 1000000.0f;
    }

    world::IPhysicsNode* const physics = static_cast<world::IPhysicsNode*>(
        object->getObject()->queryComponent(world::IID_IPhysicsNode, world::IID_IPhysicsNode));
    if (physics)
        m_mass = physics->getMass();                                                 

    if (object->getObject()->hasCollisionLod(1) == 1)                                
    {
        world::ICollisionMesh* const mesh = static_cast<world::ICollisionMesh*>(
            world::object_detail::LayoutAccess::collisionMesh(object->getObject()));    
        const LocalBoundingBox* const box = mesh->getBoundingBox(1);                 
        const Vec3& min = box->m_min;
        const Vec3& max = box->m_max;
        const Vec3 size(max.x - min.x, max.y - min.y, max.z - min.z);
        static_cast<void>(size);
        m_volume = 1.0f;
        m_radius = mesh->getBoundingRadius(1);                                       
    }

    if (object->getObject()->getTemplate()->getClassID() == world::CID_DestroyableObjectTemplate)
        m_affectsPathfinding = static_cast<const world::DestroyableObjectTemplate*>(
                                   object->getObject()->getTemplate())->usedByAi;
    m_initialized = true;
}

 
int AITemplatePhysical::getId()
{
    return 4;
}

}  
}  
}  
