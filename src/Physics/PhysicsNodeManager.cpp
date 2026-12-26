/* RECON: partial 33:3406 */ #line 1 "Physics/PhysicsNodeManager.cpp"
 
 
 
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
namespace world {

IPhysicsNodeManager::~IPhysicsNodeManager()
{
}

PhysicsNodeManager::PhysicsNodeManager()
    : m_refCount(1)           
    , m_physicsNodeList()
    , m_updateCount(0)
/* RECON: different 33:54809 33:63216 */ {
}

 
 
PhysicsNodeManager::~PhysicsNodeManager()
{
}

 

 
 
void PhysicsNodeManager::addRef()
{
    ++m_refCount;
}


int PhysicsNodeManager::getRef()
{
    return m_refCount;
}


 
 
int PhysicsNodeManager::release()
{
    int count = m_refCount; --count; m_refCount = count;
    if (count == 0 && this != 0)
        delete this;
    return count;
}

 
void* PhysicsNodeManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<PhysicsNodeManager*>(this);
    if (iid == IID_IPhysicsNodeManager)
        return const_cast<PhysicsNodeManager*>(this);
    return 0;
}

 
 
std::list<IPhysicsNode*>& PhysicsNodeManager::getPhysicsNodeList()
{
    return m_physicsNodeList;
}

 
 
void PhysicsNodeManager::addPhysicsNode(IPhysicsNode* node)
/* RECON: different 33:12731 */ {
    if (!node)
        return;
    if (node->m_listPosition != m_physicsNodeList.end())     
        return;
    if (!node->getIsMobile())                                
        return;

    m_physicsNodeList.insert(m_physicsNodeList.begin(), node);    
    node->m_listPosition = m_physicsNodeList.begin();
    node->reset(true);
}

 
 
 
 

 
 
 
void PhysicsNodeManager::removePhysicsNode(IPhysicsNode* node)
{
    if (!node)
        return;
    if (node->m_listPosition == m_physicsNodeList.end())     
        return;

    m_physicsNodeList.erase(node->m_listPosition);
    node->m_listPosition = m_physicsNodeList.end();
}

 
 
 
void PhysicsNodeManager::update(float deltaTime, int  , IPhysicsNode* node)
/* RECON: different 33:52760 */ {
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
}

 
 
void PhysicsNodeManager::postFrameUpdate()
/* RECON: different 33:21781 */ {
    typedef object_detail::LayoutAccess L;
    const bool latency = LatencyCompensation::m_isEnabled;       
    for (std::list<IPhysicsNode*>::iterator it = m_physicsNodeList.begin();
         it != m_physicsNodeList.end(); ++it)
    {
        IPhysicsNode* n = *it;
        if (L::flags(n->getObject()) & 1)                        
            continue;
        if (latency)
            n->updateLatencyState();                             
        n->postFrameUpdate();                                    
    }
    collisionManager->postFrameUpdate();                         
}

 
std::string PhysicsNodeManager::listProperties()
{
    return std::string();
}

 
int PhysicsNodeManager::getUpdateCount()
{
    return m_updateCount;
}

}  
}  
}  

 
 
