/* RECON: partial 33:3406 */ #include "../IO/Input/Input.h"
#include <iostream>
#include "PhysicsNodeManager.h"

#include "IPhysicsNode.h"
#include "BasicPhysicsSystem.h"
#include "CollisionManager.h"
#include "LatencyCompensation.h"
#include "../Core/Ids.h"
#include "../Game/Objects/IObject.h"
#include "../Game/Objects/ObjectLayoutAccess.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace world {
PhysicsNodeManager::PhysicsNodeManager()
    : m_refCount(1)
    , m_physicsNodeList()
    , m_updateCount(0)
{
}

PhysicsNodeManager::~PhysicsNodeManager()
{
}

void PhysicsNodeManager::addPhysicsNode(IPhysicsNode* node)
/* RECON: different 33:12731 */ /* recon:slot_33_12731 */ {
    if (!node)
        return;
    if (node->m_listPosition != m_physicsNodeList.end())
        return;
    if (!node->getIsMobile())
        return;

    m_physicsNodeList.insert(m_physicsNodeList.begin(), node);
    node->m_listPosition = m_physicsNodeList.begin();
    node->reset(true);
} /* end:slot_33_12731 */

void PhysicsNodeManager::removePhysicsNode(IPhysicsNode* node)
/* recon:slot_33_16549 */ {
    if (!node)
        return;
    if (node->m_listPosition == m_physicsNodeList.end())
        return;

    m_physicsNodeList.erase(node->m_listPosition);
    node->m_listPosition = m_physicsNodeList.end();
} /* end:slot_33_16549 */

void PhysicsNodeManager::postFrameUpdate()
/* RECON: unverified 33:21781 */ /* recon:slot_33_21781 */ {
    typedef object_detail::LayoutAccess L;
    const bool latency = LatencyCompensation::m_isEnabled;
    std::list<IPhysicsNode*>::iterator it;
    for (it = m_physicsNodeList.begin(); it != m_physicsNodeList.end(); ++it)
    {
        IPhysicsNode* n = *it;
        if (L::flags(n->getObject()) & 1)
            continue;
        if (latency)
            n->updateLatencyState();
        n->postFrameUpdate();
    }
    collisionManager->postFrameUpdate();
} /* end:slot_33_21781 */

void PhysicsNodeManager::update(float deltaTime, int  , IPhysicsNode* node)
/* RECON: different 33:52760 */ /* recon:slot_33_52760 */ {
    typedef object_detail::LayoutAccess L;
    ++m_updateCount;
    static_cast<IPhysicsSystem*>(basicPhysicsSystem)->update(deltaTime);

    if (node)
    {
        if (L::flags(node->getObject()) & 1)
            return;
        if (!node->getEnabled())
            return;
        node->updatePhysics(deltaTime);
        return;
    }
    for (std::list<IPhysicsNode*>::iterator it = m_physicsNodeList.begin();
         it != m_physicsNodeList.end(); ++it)
    {
        IPhysicsNode* n = *it;
        IObject* object = n->getObject();
        if (L::flags(getRootParent(object)) & 1)
            continue;
        if (L::flags(object) & 1)
            continue;
        if (n->getHasSeparatePhysicsUpdate())
            continue;
        if (!n->getEnabled())
            continue;
        n->updatePhysics(deltaTime);
    }
} /* end:slot_33_52760 */

std::string PhysicsNodeManager::listProperties()
/* recon:slot_33_56529 */ {
    return std::string();
} /* end:slot_33_56529 */
}
}
}
