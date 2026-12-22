/* RECON: partial */ #line 1 "Core/OverTimeDistribution.h"
 
 
 
 
 
 

#ifndef CORE_OVERTIMEDISTRIBUTION_H      
#define CORE_OVERTIMEDISTRIBUTION_H

#include <iosfwd>

namespace dice {
namespace hfe {

class OverTimeDistribution
{
public:
     
    explicit OverTimeDistribution(float defaultValue = 1.0f);

#if !DEDICATED
     
    void reset();
     
    void setKeyAndGenerate(int index, float value);
#endif

    void generateDistribution();                     

     
     
    void setKey(int index, float value)
    /* RECON: unverified */ {
        m_samples[index] = value;
        m_authored[index >> 5] |= (1u << (index & 31));
    }

    int          m_field00;                          
                                                     
    float        m_samples[102];                     
    unsigned int m_authored[4];                      
};                                                   

std::ostream& operator<<(std::ostream&, const OverTimeDistribution&);
std::istream& operator>>(std::istream&, OverTimeDistribution&);

}  
}  

#endif
