/* RECON: partial 33:4137 */ #line 1 "Sound/WheelSound.cpp"
 
#include <iostream>
#include "WheelSound.h"

#include <cmath>
#include <cstdio>
#include <string>

#include "NullSound.h"                                    
#include "ObjectSoundNode.h"                              
#include "SoundObjectTemplate.h"                          
#include "../Game/Objects/Game/Spring.h"                  
#include "../Game/Objects/IObject.h"                      
#include "../Game/Objects/TemplateLeaves.h"               

namespace dice {
namespace hfe {

const Mat4& ObjectSoundNodeFixed::getTransform()
{
    if (m_object)
        return m_object->getAbsoluteTransformation();
    return *static_cast<const Mat4*>(0);
}
const Vec3* ObjectSoundNodeFixed::getVelocity()   { return 0; }

inline float clamp(float value, float low, float high)
/* RECON: unverified */ {
    return value < low ? low : (value > high ? high : value);
}

 
WheelSound::WheelSound(const world::SpringTemplate* springTemplate, world::Spring* spring)
{
    m_spring = spring;                                                                 
    m_node = new ObjectSoundNodeFixed(spring);                                         
    m_value = 0.0f;                                                                    
    {
        char debugName[320];
        if (0)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
            std::sprintf(debugName, "%s(%d): %s %p", __FILE__, __LINE__, "Rotation", spring);
    }
    m_sound = static_cast<ISound*>(springTemplate->createSoundFromTemplate(std::string("Rotation"), spring));    
    const float* value = &m_value;
    if (m_sound)
        m_sound->setParent(m_node);                                                    
    if (m_sound)
        m_sound->setVolumeEvaluator(0, value);
    if (m_sound)
        m_sound->setPitchEvaluator(0, value);
}

WheelSound::~WheelSound()
/* RECON: different 33:13053 33:65504 */ {
    if (m_sound)
        m_sound->release();                                                            
    delete m_node;                                                                     
}

 
void WheelSound::update(float)
{
    if (!m_sound)
        return;
    m_value = clamp(std::fabs(0.057295777f * m_spring->m_rotationSpeed), 0.0f, 1.0f);
    if (m_sound->isPlaying())                                                          
    {
        if (m_value < 0.02f)
            m_sound->stop();                                                           
    }
    else if (m_value > 0.050000001f)
    {
        m_sound->play();                                                               
    }
}

 
void WheelSound::initTemplates(world::SpringTemplate* t, unsigned int)
{
    SoundObjectTemplate* s =
        static_cast<SoundObjectTemplate*>(t->addSoundTemplate("Rotation"));
    s->impl()->setIs3dSound(true);       
    s->impl()->setLoopCount(0);          
}

}  
}  
