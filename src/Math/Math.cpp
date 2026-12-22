/* RECON: partial 33:3825 */ #line 1 "Math/Math.cpp"
 

 
#include <iostream>

#include "Math.h"
#include "ProportionalArithmetic.h"

#include <cmath>

namespace dice {
namespace hfe {

#if !DEDICATED
 
int signedModulo(int value, int divisor)
/* RECON: unverified */ {
    return value < 0 ? value % divisor + divisor : value % divisor;
}
#endif

 
 
bool initMath()
{
    return true;
}


 
 
void closeMath()
{
}

 
PController::PController() { init(0, 0.0f); }
 
 
PController::PController(const float* target, float rate) { init(target, rate); }

 
void PController::init(const float* target, float rate)
{
    m_target = target;
    m_rate = rate;
    m_value = target ? *target : 0.0f;
}

 
 
 
 
 
void PController::update(int steps)
/* RECON: different 33:43223 */ {
#if DEDICATED && !defined(_MSC_VER) && !defined(BF2_IMAGE_AIDLL)
    if (m_target) proportional_arithmetic::step(*m_target,m_rate,steps,m_value);
#else
    if (!m_target)
        return;
    const float error = *m_target - m_value;
    if (std::fabs(error) < 0.0000099999997f)
        return;

    float change;
    if (error > 0.0f)
    {
#if !DEDICATED
         
        change = static_cast<float>(static_cast<double>(steps) * m_rate) * error;
#elif defined(_WIN32)
        change = static_cast<float>(static_cast<double>(steps) * m_rate * error);
#else
        change = static_cast<float>(steps) * error * m_rate;
#endif
        if (change > error) change = error;
    }
    else if (error < 0.0f)
    {
#if !DEDICATED
         
        change = static_cast<float>(static_cast<double>(steps) * m_rate) * error;
#elif defined(_WIN32)
        change = static_cast<float>(static_cast<double>(steps) * m_rate * error);
#else
        change = static_cast<float>(steps) * error * m_rate;
#endif
        if (!(error < change)) change = error;
    }
    else
        return;

    m_value += change;
    if (std::fabs(m_value) < 0.000099999997f)
        m_value = 0.0f;
#endif
}

 
#if !defined(BF2_IMAGE_AIDLL)
SmoothingResult smooth_in_out(float current, float target, float* velocity, float smoothTime, float dt)
/* RECON: different 33:33092 */ {
#if DEDICATED && !defined(_MSC_VER)
    return smoothing_arithmetic::step(current,target,velocity,smoothTime,dt);
#else
    const float omega = 2.0f / smoothTime;
    const float x = omega * dt;
    const float exp = 1.0f / (1.0f + x + 0.47999999f * x * x + 0.235f * x * x * x);
    float change = current - target;
    if (std::fabs(change) < 0.000099999997f)
        change = 0.0f;
    const float temp = (*velocity + omega * change) * dt;
    *velocity = (*velocity - omega * temp) * exp;
    if (std::fabs(*velocity) < 0.000099999997f)
        *velocity = 0.0f;
    return target + (change + temp) * exp;
#endif
}
#endif

}  
}  
