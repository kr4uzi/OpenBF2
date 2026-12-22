/* RECON: partial 33:1923 */ #line 1 "Game/Objects/Fx/NonScreenAlignedParticleSystem.cpp"
 
#include "NonScreenAlignedParticleSystem.h"
#include "ParticleSystemTemplates.h"
#include "../../../Core/ClassManager.h"
#include "../../../Core/Ids.h"
#include "../../../Geom/ParticleSystem/ParticleSystemManager.h"

namespace dice { namespace hfe {
extern ClassManager* classManager;
namespace world {

 
NonScreenAlignedParticleSystem::NonScreenAlignedParticleSystem(const NonScreenAlignedParticleSystemTemplate* objectTemplate)
    : ParticleSystemBase(objectTemplate)
/* RECON: unverified 33:13969 33:36357 */ {
    geom::IParticleSystemManager* manager = geom::asParticleSystemManager(
        classManager->getSingleton(std::string("ParticleSystemManager")));
    if (manager)
        m_instance = manager->createInstance(objectTemplate->m_impl);
}

 
NonScreenAlignedParticleSystem::~NonScreenAlignedParticleSystem() {}

 
unsigned int NonScreenAlignedParticleSystem::getClassID() const { return CID_NonScreenAlignedParticleSystem; }



} } }
