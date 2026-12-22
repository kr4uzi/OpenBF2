/* RECON: partial 33:4329 */ #line 1 "AI/AIInterface/BFKnowledge/AITemplatePhysical.cpp"
 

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

 
 
IAIObjectPlugIn* AITemplatePhysical::createPlugIn(IAIObject* object, AITemplate*  )
/* RECON: different 33:64718 */ {
    return checkPointer(new AIObjectPhysical(object, this));
}

 
void AITemplatePhysical::initFromObject(IAIObject* object)
/* RECON: different 33:36901 */ {
    if (m_initialized ||
        static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->getIsPrecaching())      
        return;

    world::IArmorGLComp* armor = 0;
    for (world::IObject* o = object->getObject(); o; o = o->getParent())
    {
        armor = static_cast<world::IArmorGLComp*>(o->getArmorComponent());           
        if (armor)
            break;
    }
    if (armor)
    {
        if (object->isOfType(ITObstacle))                                            
            m_maxHealth = armor->getMaxWreckHitPoints();                             
        else
            m_maxHealth = armor->getMaxHitPoints();                                  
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
        Vec3 size;                                                                   
        size.x = box->m_max.x - box->m_min.x;
        size.y = box->m_max.y - box->m_min.y;
        size.z = box->m_max.z - box->m_min.z;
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
