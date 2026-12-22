/* RECON: partial */ #line 1 "Core/Random.h"
 
 

#ifndef CORE_RANDOM_H
#define CORE_RANDOM_H

#include <iosfwd>

namespace dice {
namespace hfe {

 
 

#ifndef ENUMDEF_ContRandDist
#define ENUMDEF_ContRandDist
enum ContRandDist {
    CRD_NONE        = 0,
    CRD_UNIFORM     = 1,
    CRD_EXPONENTIAL = 2,
    CRD_NORMAL      = 3
};
#endif


class Random
{
public:
    Random() : m_seed(0x759DC150u) /* RECON: unverified */ {}

    unsigned int getRaw();
    float getNormal();

    unsigned int m_seed;
};

struct RandomDistribution
{
    RandomDistribution()
        : distribution(static_cast<ContRandDist>(0))
        , value(1.0f)
        , variation(0.0f)
        , relative(false)
        , random()
    /* RECON: unverified */ {
    }

    ContRandDist distribution;                  
    float value;                                
    float variation;                            
    bool relative;                              
    Random random;                              
};

 
 
std::ostream& operator<<(std::ostream& stream, ContRandDist distribution);
std::ostream& operator<<(std::ostream& stream, const RandomDistribution& distribution);
std::ostream& operator<<(std::ostream& stream, RandomDistribution& distribution);
std::istream& operator>>(std::istream& stream, ContRandDist& distribution);
std::istream& operator>>(std::istream& stream, RandomDistribution& distribution);





 
 
extern Random Rand;

}  
}  

#endif  
