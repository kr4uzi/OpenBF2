#line 1 "Sound/EngineSound.cpp"
 

#include "EngineSoundTemplate.h"

#include "../Game/Utility/Vars.h"
#include <ostream>

namespace dice {
namespace hfe {

 
void EngineSoundTemplate::serialize(std::ostream& stream)
{
    if (m_byte00)
        stream << "ObjectTemplate.audio.newStyleAudio 1" << std::endl;
    if (m_byte01)
        stream << "ObjectTemplate.audio.transformationRelativeRoot 1" << std::endl;
}

 
EngineSoundTemplate::EngineSoundTemplate()
{
    m_byte00 = 0;
    m_byte01 = 0;
    reset();
}


 

void EngineSoundTemplate::reset()
{
    m_swayFrequencyFirst = *Vars::getFloat("engine-audio-sway-frequency-first", 80.0f);
    m_swayFrequencyLast  = *Vars::getFloat("engine-audio-sway-frequency-last",  35.0f);
    m_swayAmplitudeFirst = *Vars::getFloat("engine-audio-sway-amplitude-first", 0.05f);
    m_swayAmplitudeLast  = *Vars::getFloat("engine-audio-sway-amplitude-last",  0.01f);
     
     
    m_swayTimeFirst      = *Vars::getFloat("engine-audio-sway-time-first",      0.7f);
    m_swayTimeLast       = *Vars::getFloat("engine-audio-sway-time-last",       0.7f);
    m_materialTweak      = *Vars::getFloat("engine-audio-material-tweak",       10.0f);
}

}  
}  
