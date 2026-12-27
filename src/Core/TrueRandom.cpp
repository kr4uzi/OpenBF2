/* RECON: partial 33:3781 */ #line 1 "Core/TrueRandom.cpp"
#include "TrueRandom.h"

#include <cstdlib>
#include <ctime>

namespace dice { namespace hfe {

 
bool trueRandom_initialized = false;

 
void TrueRandom::init()
/* RECON: different 33:60277 */ {
    std::srand(static_cast<unsigned int>(std::time(0)));
    trueRandom_initialized = true;
}

 
bool TrueRandom::random(unsigned char* bytes, int count)
{
    if (count > 0) {
        int remaining = count;
        do {
            *bytes++ = static_cast<unsigned char>(between(0, 255));
        } while (--remaining);
    }
    return true;
}

 
float TrueRandom::random()
/* RECON: different 33:25248 */ {
    if (trueRandom_initialized == false)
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
    return minimum + static_cast<int>(random() * difference);
}

 
float TrueRandom::between(float minimum, float maximum)
{
    const float difference = maximum - minimum;
    return random() * difference + minimum;
}

} }
