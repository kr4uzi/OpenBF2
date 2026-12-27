/* RECON: partial 33:3343 */ #line 1 "Physics/IPhysicsNode.cpp"
 

#include "IPhysicsNode.h"

#include <cstdlib>                      
#if defined(_MSC_VER)
#include <intrin.h>
#endif

#include "PhysicsNodeManager.h"         

namespace dice {
namespace hfe {
namespace world {

extern PhysicsNodeManager* physicsNodeManager;    

 
 
IPhysicsNode::IPhysicsNode()
{
    m_listPosition = physicsNodeManager->getPhysicsNodeList().end();
}

 
 
 
IPhysicsNode::~IPhysicsNode()
{
    if (m_listPosition != physicsNodeManager->getPhysicsNodeList().end())
    {
        char debugBuffer[320];
#if defined(_MSC_VER)
        __debugbreak();
#else
        abort();
#endif
    }
}

}  
}  
}  
