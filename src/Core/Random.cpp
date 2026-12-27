/* RECON: partial 33:3912 */ #line 1 "Core/Random.cpp"
 

 
 
#include <iostream>

#include "Random.h"

#include <istream>
#include <ostream>
#include <sstream>
#include <string>

namespace dice {
namespace hfe {

 
 
Random Rand;

#if !defined(BF2_IMAGE_AIDLL)
 
 

 
 
std::ostream& operator<<(std::ostream& stream, ContRandDist distribution)
/* RECON: different 33:38056 */ {
    switch (distribution)
    {
    case CRD_NONE:
    default:
        stream << "CRD_NONE";
        break;
    case CRD_NORMAL:
        stream << "CRD_NORMAL";
        break;
    case CRD_EXPONENTIAL:
        stream << "CRD_EXPONENTIAL";
        break;
    case CRD_UNIFORM:
        stream << "CRD_UNIFORM";
        break;
    }
    return stream;
}

 
 
std::ostream& operator<<(std::ostream& stream, const RandomDistribution& distribution)
/* RECON: different 33:65814 */ {
    ContRandDist type = distribution.distribution;
    bool relative = distribution.relative;
    stream << type << '/'
           << distribution.value << '/'
           << distribution.variation << '/'
           << relative;
    return stream;
}

 
std::ostream& operator<<(std::ostream& stream, RandomDistribution& distribution)
/* RECON: different 33:61270 */ {
    ContRandDist type = distribution.distribution;
    bool relative = distribution.relative;
    stream << type << '/'
           << distribution.value << '/'
           << distribution.variation << '/'
           << relative;
    return stream;
}

 
 
std::istream& operator>>(std::istream& stream, ContRandDist& distribution)
{
    std::string value;
    stream >> value;

    distribution = CRD_NONE;
    if (value == "CRD_NONE")
        distribution = CRD_NONE;
    else if (value == "CRD_UNIFORM")
        distribution = CRD_UNIFORM;
    else if (value == "CRD_EXPONENTIAL")
        distribution = CRD_EXPONENTIAL;
    else if (value == "CRD_NORMAL")
        distribution = CRD_NORMAL;

    return stream;
}

 
 
std::istream& operator>>(std::istream& stream, RandomDistribution& distribution)
/* RECON: different 33:59968 */ {
    char distributionText[64];
    stream.getline(distributionText, 64, '/');

    const std::string text(distributionText);
    std::istringstream distributionStream(text);
    distributionStream >> distribution.distribution;

    char separator;
    stream >> distribution.value
           >> separator
           >> distribution.variation
           >> separator
           >> distribution.relative;
    return stream;
}

#endif

}  
}  
