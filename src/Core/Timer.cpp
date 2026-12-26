/* RECON: partial 33:3955 */ #line 1 "Core/Timer.cpp"
 
 
 
 
 
 

#include "Timer.h"

#if defined(_WIN32)
#  include <windows.h>
#else
#  include <sys/time.h>
#endif

namespace dice {
namespace hfe {

 
 
PerformanceCounter::PerformanceCounter()
{
}

 
 
long long PerformanceCounter::getFrequency()
{
#if defined(_WIN32)
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    return frequency.QuadPart;
#else
    return 1000000;
#endif
}

 
 
long long PerformanceCounter::getCount()
{
#if defined(_WIN32)
    LARGE_INTEGER count;
    QueryPerformanceCounter(&count);
    return count.QuadPart;
#else
    struct timeval now;
    now.tv_sec = 0;
    now.tv_usec = 0;
    gettimeofday(&now, 0);
    return 1000000LL * now.tv_sec + now.tv_usec;
#endif
}

 
 
Timer::Timer()
/* RECON: different 33:39377 33:60238 */ {
    m_secondsPerCount = 1.0 / static_cast<double>(getFrequency());
    reset(0.0);
}

 
 
void Timer::reset(double seconds)
{
    m_lastCount = getCount();
    m_accumCount = (long long)(seconds / m_secondsPerCount);
    update();
}

 
 
void Timer::update()
{
    long long count = getCount();
    long long delta = count - m_lastCount;
    m_lastCount = count;
    long long accum = m_accumCount + delta;
    m_accumCount = accum;
    m_deltaTime = (double)delta * m_secondsPerCount;
    m_time = (double)accum * m_secondsPerCount;
}

double Timer::getDeltaTime() const
/* RECON: unverified */ {
    return m_deltaTime;
}

 
 
double Timer::getTime() const
/* RECON: unverified */ {
    return m_time;
}

}  
}  
