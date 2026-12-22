/* RECON: partial */ #line 1 "Core/Flag32Bits.h"
 
 
 

#ifndef CORE_FLAG32BITS_H      
#define CORE_FLAG32BITS_H

namespace dice {
namespace hfe {

template <typename T>
struct Flag32Bits
{
    unsigned int set;                                 
    unsigned int clear;                               

    Flag32Bits() : set(0), clear(0) /* RECON: unverified */ {}

     
    explicit Flag32Bits(int bit)
    /* RECON: unverified */ {
        const unsigned int mask = 1u << bit;
        set = 0;
        clear = 0;
        if (usedFlags() & mask)
        {
            *static_cast<volatile int*>(0) = 0;       
            return;
        }
        set = mask;
        usedFlags() |= mask;
    }

     
    unsigned int apply(unsigned int word) const     /* RECON: unverified */ { return (word | set) & ~clear; }
    bool test(unsigned int word) const               /* RECON: unverified */ { return (set & word) == set && (clear & ~word) == clear; }

private:
    static unsigned int& usedFlags()                  
    /* RECON: unverified */ {                                                 
        static unsigned int s_usedFlags = 0;
        return s_usedFlags;
    }
};

}  
}  

#endif  
