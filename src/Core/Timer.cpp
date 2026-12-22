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
/* RECON: different 33:40135 */ {
#if defined(_WIN32)
    LARGE_INTEGER count;
    QueryPerformanceCounter(&count);
    return count.QuadPart;
#else
    struct timeval now;
    now.tv_sec = 0;
    now.tv_usec = 0;
    gettimeofday(&now, 0);
    return now.tv_usec + 1000000LL * now.tv_sec;
#endif
}

 
 
Timer::Timer()
    : m_lastCount(0)
    , m_accumCount(0)
    , m_deltaTime(0.0)
    , m_time(0.0)
    , m_secondsPerCount(0.0)
/* RECON: different 33:39377 33:60238 */ {
    m_secondsPerCount = 1.0 / static_cast<double>(getFrequency());
    reset(0.0);
}

 
 
void Timer::reset(double seconds)
/* RECON: different 33:60465 */ {
    m_lastCount = getCount();
    m_accumCount = (unsigned int)(int)(seconds / m_secondsPerCount);
    update();
}

 
 
void Timer::update()
/* RECON: different 33:54356 */ {
    long long count = getCount();
    long long delta = count - m_lastCount;
    double scale = m_secondsPerCount;
    m_lastCount = count;
    m_accumCount += delta;
    m_deltaTime = (double)(int)delta * scale;
    m_time = (double)(int)m_accumCount * scale;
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
