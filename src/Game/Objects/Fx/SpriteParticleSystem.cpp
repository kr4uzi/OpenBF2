/* RECON: partial 33:1975 */ #line 1 "Game/Objects/Fx/SpriteParticleSystem.cpp"
#include <iostream>
#include "SpriteParticleSystem.h"
#include "ParticleSystemTemplates.h"
#include "../../../Core/ClassManager.h"
#include "../../../Core/Ids.h"
#include "../../../Geom/ParticleSystem/ParticleSystemManager.h"

namespace dice { namespace hfe {
extern ClassManager* classManager;
namespace world {

 
SpriteParticleSystem::SpriteParticleSystem(const SpriteParticleSystemTemplate* objectTemplate)
    : ParticleSystemBase(objectTemplate)
{
    geom::IParticleSystemManager* manager = geom::asParticleSystemManager(
        classManager->getSingleton(std::string("ParticleSystemManager")));
    if (manager)
        m_instance = manager->createInstance(objectTemplate->m_impl);
}

 
SpriteParticleSystem::~SpriteParticleSystem() {}

 
unsigned int SpriteParticleSystem::getClassID() const { return CID_SpriteParticleSystem; }



} } }
