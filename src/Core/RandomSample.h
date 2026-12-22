/* RECON: partial */ #line 1 "Core/RandomSample.h"
 
#ifndef CORE_RANDOMSAMPLE_H
#define CORE_RANDOMSAMPLE_H
#include "Random.h"
#include "../Platform/X87Compat.h"

namespace dice { namespace hfe {
#if DEDICATED
 
 
typedef float RandomSample;
float randomNormalExtended(Random& random);
inline RandomSample normalSample(Random& random, float value, float variation)
/* RECON: unverified */ {
     
     
    return ((((randomNormalExtended(random))*((variation))))+((value)));
}
#else
typedef float RandomSample;
inline RandomSample normalSample(Random& random, float value, float variation)
/* RECON: unverified */ {
    return value + random.getNormal() * variation;
}
#endif
} }
#endif
