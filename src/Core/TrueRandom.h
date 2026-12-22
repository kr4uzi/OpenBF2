#line 1 "Core/TrueRandom.h"
 
#ifndef CORE_TRUERANDOM_H
#define CORE_TRUERANDOM_H

namespace dice { namespace hfe {

 
namespace TrueRandom {
    void init();
     
    bool random(unsigned char* bytes, int count);
    float random();
     
    bool doIt(float probability);
    int between(int minimum, int maximum);
    float between(float minimum, float maximum);
}

} }
#endif
