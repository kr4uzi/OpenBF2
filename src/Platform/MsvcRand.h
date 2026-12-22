/* RECON: partial */ #line 1 "Platform/MsvcRand.h"
 
 
 
 
 
 
 
 
 
 
 
 
#ifndef BF2_PLATFORM_MSVCRAND_H
#define BF2_PLATFORM_MSVCRAND_H

#include <cstdlib>

namespace bf2crt {

#if defined(_WIN32) || (defined(DEDICATED) && DEDICATED)
const int kRandMax = RAND_MAX;
inline int  rand()                 /* RECON: unverified */ { return std::rand(); }
inline void srand(unsigned int s)  /* RECON: unverified */ { std::srand(s); }
#else
const int kRandMax = 0x7FFF;
inline unsigned int& randState()
/* RECON: unverified */ {
    static __thread unsigned int state = 1u;
    return state;
}
inline int rand()
/* RECON: unverified */ {
    unsigned int& s = randState();
    s = s * 214013u + 2531011u;
    return (int) ((s >> 16) & 0x7FFFu);
}
inline void srand(unsigned int seed) /* RECON: unverified */ { randState() = seed; }
#endif

}  

#endif  
