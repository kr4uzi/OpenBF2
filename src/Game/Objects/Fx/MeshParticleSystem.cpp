#line 1 "Game/Objects/Fx/MeshParticleSystem.cpp"
 
#include "MeshParticleSystem.h"
#include "ParticleSystemTemplates.h"
#include "../../../Core/ClassManager.h"
#include "../../../Core/Ids.h"
#include "../../../Geom/ParticleSystem/ParticleSystemManager.h"

namespace dice { namespace hfe {
extern ClassManager* classManager;
namespace world {

 
MeshParticleSystem::MeshParticleSystem(const MeshParticleSystemTemplate* objectTemplate)
    : ParticleSystemBase(objectTemplate)
{
    geom::IParticleSystemManager* manager = geom::asParticleSystemManager(
        classManager->getSingleton(std::string("ParticleSystemManager")));
    if (manager)
        m_instance = manager->createInstance(objectTemplate->m_impl);
}

 
MeshParticleSystem::~MeshParticleSystem() {}

 
unsigned int MeshParticleSystem::getClassID() const { return CID_MeshParticleSystem; }



} } }
