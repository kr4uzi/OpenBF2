/* RECON: partial 33:1945 */ #line 1 "Game/Objects/Fx/ParticleSystemBase.cpp"
#include <iostream>
#include "ParticleSystemBase.h"
#include "ParticleSystemTemplates.h"
#include "EffectBundle.h"
#include "../../../Core/ClassManager.h"
#include "../../../Core/Ids.h"
#include "../../../Geom/ParticleSystem/ParticleSystemManager.h"

namespace dice { namespace hfe {
extern ClassManager* classManager;
namespace world {

 
ParticleSystemBase::ParticleSystemBase(const ParticleSystemTemplateBase* objectTemplate)
    : Object(objectTemplate), m_instance(0)
{
    Object::updateFlags(0x1802, 0);
}

 
ParticleSystemBase::~ParticleSystemBase() {}

 
void ParticleSystemBase::init() { Object::init(); }

 
void ParticleSystemBase::destroy(bool force)
/* RECON: different 33:53472 */ {
    if (m_instance)
    {
        if (m_parent && m_parent->getTemplate()->getClassID() == CID_EffectBundleTemplate)
        {
             
             
            static_cast<EffectBundle*>(m_parent)->removeParticleSystemInstance(m_instance);
        }
        else
        {
            geom::IParticleSystemManager* manager = static_cast<geom::IParticleSystemManager*>(
                classManager->getSingleton(std::string("ParticleSystemManager")));
            if (manager) manager->removeInstance(m_instance);
        }
    }
    Object::destroy(force);
}

 
bool ParticleSystemBase::makeScript(io::IStream* stream) { return Object::makeScript(stream) != false; }

 
void ParticleSystemBase::handleUpdate(float, unsigned int)
{
    if (m_instance)
    {
        const Mat4& transform = getRelativeTransformation();
        m_instance->reserved14(&transform);
    }
}

 
void ParticleSystemBase::handleMessage(TemplateMessage message, IPlayer*, bool)
/* RECON: different 33:27132 */ {
    if (m_instance && !m_parent)
    {
        switch (message)
        {
        case 64:
            updateFlags(0, 1);
            m_instance->reserved03(false);
            break;
        case 65:
            updateFlags(1, 0);
            m_instance->reserved04();
            break;
        }
    }
}

 
void ParticleSystemBase::handleVisualUpdate(float, float)
{
    if (m_instance)
    {
        const Mat4& transform = getRelativeTransformation();
        m_instance->reserved14(&transform);
    }
}

 
float ParticleSystemBase::getVisualBoundingRadius() const
/* RECON: different 33:15800 */ {
    if (m_flags & 1)
        return 0.0f;
    if (!m_instance)
        return 0.0f;
    if (m_instance->reserved05())
        return 0.0f;
    return m_instance->reserved38();
}

 
geom::IParticleSystemInstance* ParticleSystemBase::getParticleSystemInstance() { return m_instance; }
} } }
