/* RECON: partial 33:9995 */ #line 1 "Physics/ModulePhysics.cpp"
 
#include "ModulePhysics.h"
#include "PhysicsNodeManager.h"
#include "ResponsePhysicsManager.h"
#include "HeightmapCluster.h"
#include "CollisionManager.h"
#include "CollisionMeshTemplate.h"
#include "../Core/ClassManager.h"
#include "../Core/Ids.h"
#include "../IO/Console/Console.h"

namespace dice { namespace hfe {
extern ClassManager* classManager;
namespace world {
extern PhysicsNodeManager* physicsNodeManager;
extern ResponsePhysicsManager* responsePhysicsManager;
extern IBase* heightmapCluster;

 
 
 
 
void heightmapCluster_create(const std::string& className)
/* RECON: different 33:14249 */ {
    std::string base;
    base = std::string(className, 0, className.rfind("Editable"));
    unsigned int cid;
    if (classManager->getClassID("dice.hfe.world." + base, cid))
    {
        SingletonRegInfo info={"HeightmapCluster", &heightmapCluster, IID_IHeightmapCluster, cid, 2};
        classManager->registerSingleton(info);
    }
}

 
IHeightmap* getActiveHeightmap()
/* RECON: unverified 33:45062 */ {
    return heightmapCluster
        ? static_cast<IHeightmapCluster*>(heightmapCluster)->getActiveHeightmap() : 0;
}

 
void collisionManager_createTemplate(const std::string& name)
/* RECON: different 33:14931 */ {
    CollisionMeshTemplate* const value = collisionManager->getCollisionMeshTemplate(name);
    if (value)
        value->m_directory = io::mainConsole->getWorkingPath() + std::string("Meshes/");
    else
        collisionManager->create(name);
}

 
void setPhysicsNodeManager(unsigned int classId)
/* RECON: unverified 33:39848 */ {
    if (physicsNodeManager)
    {
        physicsNodeManager->release();
        physicsNodeManager = 0;
    }
    physicsNodeManager = static_cast<PhysicsNodeManager*>(
        classManager->createInstance(classId, IID_IPhysicsNodeManager, 0));
}

 
void setResponsePhysicsManager(unsigned int classId)
/* RECON: different 33:23679 */ {
    if (responsePhysicsManager)
    {
        responsePhysicsManager->release();
        responsePhysicsManager = 0;
    }
    responsePhysicsManager = static_cast<ResponsePhysicsManager*>(
        classManager->createInstance(classId, IID_IResponsePhysicsManager, 0));
}

} } }
