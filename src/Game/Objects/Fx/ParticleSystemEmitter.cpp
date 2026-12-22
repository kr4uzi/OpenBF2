/* RECON: partial 33:1951 */ #line 1 "Game/Objects/Fx/ParticleSystemEmitter.cpp"
 
#include "ParticleSystemEmitter.h"
#include "ParticleSystemTemplates.h"
#include "../../../Core/ClassManager.h"
#include "../../../Core/Ids.h"
#include "../../../Geom/ParticleSystem/ParticleSystemManager.h"

namespace dice { namespace hfe {
extern ClassManager* classManager;
namespace world {

 
ParticleSystemEmitter::ParticleSystemEmitter(const ParticleSystemEmitterTemplate* objectTemplate)
    : ParticleSystemBase(objectTemplate)
/* RECON: unverified 33:17597 33:32490 */ {
    geom::IParticleSystemManager* manager = geom::asParticleSystemManager(
        classManager->getSingleton(std::string("ParticleSystemManager")));
    if (manager)
        m_instance = manager->createInstance(objectTemplate->m_impl);
}

 
ParticleSystemEmitter::~ParticleSystemEmitter() {}

 
unsigned int ParticleSystemEmitter::getClassID() const { return CID_ParticleSystemEmitter; }



} } }
