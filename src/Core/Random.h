#ifndef CORE_RANDOM_H
#define CORE_RANDOM_H

#include <iosfwd>

namespace dice {
namespace hfe {

enum ContRandDist
{
    CRD_NONE        = 0,
    CRD_UNIFORM     = 1,
    CRD_EXPONENTIAL = 2,
    CRD_NORMAL      = 3
};

class Random
{
public:
    Random() : m_seed(0x759DC150u) {}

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
    {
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

typedef char check_sizeof_Random_____4[(sizeof(Random) == 4) ? 1 : -1];
typedef char check_sizeof_RandomDistribution_____0x14[(sizeof(RandomDistribution) == 0x14) ? 1 : -1];

extern Random Rand;

}
}

#endif
