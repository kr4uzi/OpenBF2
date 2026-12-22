/* RECON: partial 33:1987 */ #line 1 "Game/Objects/Fx/TrailSystem.cpp"
 
#include "TrailSystem.h"
#include "ParticleSystemTemplates.h"
#include "../../../Core/ClassManager.h"
#include "../../../Core/Ids.h"
#include "../../../Geom/ParticleSystem/ParticleSystemManager.h"

namespace dice { namespace hfe {
extern ClassManager* classManager;
namespace world {

 
TrailSystem::TrailSystem(const TrailSystemTemplate* objectTemplate)
    : ParticleSystemBase(objectTemplate)
/* RECON: unverified 33:19227 33:42351 */ {
    geom::IParticleSystemManager* manager = geom::asParticleSystemManager(
        classManager->getSingleton(std::string("ParticleSystemManager")));
    if (manager)
        m_instance = manager->createInstance(objectTemplate->m_impl);
}

 
TrailSystem::~TrailSystem() {}

 
unsigned int TrailSystem::getClassID() const { return CID_TrailSystem; }



} } }
