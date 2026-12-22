/* RECON: partial 33:4137 */ #line 1 "Sound/WheelSound.cpp"
 

#include "WheelSound.h"

#include <cmath>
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
/* RECON: different 33:13882 */ {
    static const Mat4 s_zero = Mat4();                                                 
    if (m_object)
        return m_object->getAbsoluteTransformation();                                  
    return s_zero;
}
const Vec3* ObjectSoundNodeFixed::getVelocity()   { return 0; }

 
WheelSound::WheelSound(const world::SpringTemplate* springTemplate, world::Spring* spring)
/* RECON: different 33:22178 33:53298 */ {
    m_spring = spring;                                                                 
    m_node = new ObjectSoundNodeFixed(spring);                                         
    m_value = 0.0f;                                                                    
    m_sound = static_cast<ISound*>(springTemplate->createSoundFromTemplate(std::string("Rotation"), spring));    
    if (m_sound)
    {
        m_sound->setParent(m_node);                                                    
        m_sound->setVolumeEvaluator(0, &m_value);                                      
        m_sound->setPitchEvaluator(0, &m_value);                                       
    }
}

WheelSound::~WheelSound()
/* RECON: different 33:13053 33:65504 */ {
    if (m_sound)
        m_sound->release();                                                            
    delete m_node;                                                                     
}

 
void WheelSound::update(float)
/* RECON: different 33:26936 */ {
    if (!m_sound)
        return;
    float v = std::fabs(0.057295777f * m_spring->m_rotationSpeed);                     
    if (v < 0.0f)      v = 0.0f;
    else if (v > 1.0f) v = 1.0f;
    m_value = v;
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
