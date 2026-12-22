#line 1 "Sound/EngineSoundTemplate.h"
 

#ifndef SOUND_ENGINESOUNDTEMPLATE_H      
#define SOUND_ENGINESOUNDTEMPLATE_H

#include <iosfwd>

namespace dice {
namespace hfe {

class EngineSoundTemplate
{
public:
    EngineSoundTemplate();                           
                                                     
    void reset();                                    
    void serialize(std::ostream& stream);

    unsigned char m_byte00;                          
    unsigned char m_byte01;                          
    float m_swayFrequencyFirst;                      
    float m_swayFrequencyLast;                       
    float m_swayAmplitudeFirst;                      
    float m_swayAmplitudeLast;                       
    float m_swayTimeFirst;                           
    float m_swayTimeLast;                            
    float m_materialTweak;                           
};

}  
}  

#endif
