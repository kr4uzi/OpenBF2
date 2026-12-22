/* RECON: partial 33:4200 */ #line 1 "AI/AIInterface/BFKnowledge/BFPhysics.cpp"
 

#include "BFPhysics.h"

#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../../Core/ClassManager.h"
#include "../../../Physics/BasicPhysicsSystem.h"    

namespace dice {
namespace hfe {

extern ClassManager* classManager;

namespace ai {

 
 
IAIPhysics::IAIPhysics()
/* RECON: different 33:27843 33:33210 */ {
    if (!CommonSingletonServer::m_iaiPhysics)
        classManager->registerSimpleSingleton(std::string("IAIPhysics"), this);
}

 
 
IAIPhysics::~IAIPhysics()
/* RECON: unverified 33:19784 33:21362 33:65580 */ {
    if (CommonSingletonServer::m_iaiPhysics == this)
        classManager->unregisterSimpleSingleton(std::string("IAIPhysics"));
}

 
BFPhysics::BFPhysics()
{
}

 
BFPhysics::~BFPhysics()
{
}

 
 
 
float BFPhysics::getGravity() const
/* RECON: unverified 33:20885 */ {
    return static_cast<world::IPhysicsSystem*>(world::basicPhysicsSystem)->getGravity();
}

}  
}  
}  
