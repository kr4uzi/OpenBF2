#line 1 "Core/TrueRandom.cpp"
#include "TrueRandom.h"

#include <cstdlib>
#include <ctime>

namespace dice { namespace hfe {

 
static bool trueRandom_initialized = false;

 
void TrueRandom::init()
{
    std::srand(static_cast<unsigned int>(std::time(0)));
    trueRandom_initialized = true;
}

 
bool TrueRandom::random(unsigned char* bytes, int count)
{
    for (int i = 0; i < count; ++i)
        bytes[i] = static_cast<unsigned char>(between(0, 255));
    return true;
}

 
float TrueRandom::random()
{
    if (!trueRandom_initialized)
        init();
    return static_cast<float>(std::rand()) * (1.0f / static_cast<float>(RAND_MAX));
}

 
bool TrueRandom::doIt(float probability)
{
    if (probability <= 0.00001f)
        return false;
    return probability >= random();
}

 
int TrueRandom::between(int minimum, int maximum)
{
    const float difference = static_cast<float>(maximum - minimum);
    return static_cast<int>(random() * difference) + minimum;
}

 
float TrueRandom::between(float minimum, float maximum)
{
    const float difference = maximum - minimum;
    return random() * difference + minimum;
}

} }
