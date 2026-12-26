/* RECON: partial 33:4340 */ #line 1 "AI/AIInterface/BFKnowledge/BFTimer.cpp"
 

#include "BFTimer.h"

#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../../Core/ClassManager.h"
#include "../../../Core/System.h"    
#if defined(_WIN32)
#include <windows.h>                 
#else
#include <sys/time.h>                
#endif

namespace dice {
namespace hfe {

extern ClassManager* classManager;

namespace ai {

 
 
IBFTimer::IBFTimer()
/* RECON: different 33:48936 33:63428 */ {
    if (!CommonSingletonServer::m_iBFTimer)
        classManager->registerSimpleSingleton(std::string("IBFTimer"), this);
}

 
 
IBFTimer::~IBFTimer()
{
    if (CommonSingletonServer::m_iBFTimer == this)
        classManager->unregisterSimpleSingleton(std::string("IBFTimer"));
}

static int stub_2(int*) /* RECON: stub */ { int a[40]; stub_2(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_2(a); } return x+y+z; }  
BFTimer::BFTimer()
{
    BFTimerWallClock* const clock = new BFTimerWallClock;
#if defined(_WIN32)
    bfTimerNow(clock);
#else
    ::gettimeofday(reinterpret_cast<struct timeval*>(clock), 0);
#endif
    m_wallClock = clock;
    reset();
}

 
 
 
 
BFTimer::~BFTimer()
{
    delete m_wallClock;
}


 

 
 
 
double BFTimer::getGameTime() const
{
    return WorldPref::getWorldTime();
}

 
 
double BFTimer::getTimeIncrease() const
{
    return WorldPref::getTickTime();
}

 
 
UpdateTimeScalar BFTimer::getUpdateTime() const
/* RECON: different 33:47764 */ {
    BFTimerWallClock now;
    bfTimerNow(&now);
#if DEDICATED && !defined(_MSC_VER)
     
    const float seconds = (now.tv_sec)
        + (now.tv_usec) * (1e-6);
    const float origin = (m_wallClock->tv_sec)
        + (m_wallClock->tv_usec) * (1e-6);
    return static_cast<UpdateTimeScalar>(seconds - origin);
#else
    return (now.tv_sec + now.tv_usec * 1e-6)
         - (m_wallClock->tv_sec + m_wallClock->tv_usec * 1e-6);
#endif
}

 
 
void BFTimer::setPause(bool paused)
{
    if (paused)
        pause();
    else
        unpause();
}

 
 
bool BFTimer::getPause()
{
    return m_paused;
}

 
 
void BFTimer::pause()
{
    m_paused = true;
}

 
void BFTimer::unpause()
{
    m_paused = false;
}

 
 
 
void BFTimer::reset()
/* RECON: different 33:15101 */ {
    m_paused = false;
    m_resetMark = 0.0;
    bfTimerNow(m_wallClock);
}

 
double BFTimer::getWallClockTime() const
{
    return g_system->getWallClockTime();
}
}  
}  
}  

 
 
 
namespace dice {
namespace hfe {
namespace ai {

void bfTimerNow(BFTimerWallClock* out)
/* RECON: unverified */ {
#if defined(_WIN32)
    FILETIME ft;
    ::GetSystemTimeAsFileTime(&ft);

    unsigned long long ticks = (static_cast<unsigned long long>(ft.dwHighDateTime) << 32)
                             | ft.dwLowDateTime;              
    ticks -= 116444736000000000ULL;                           

    out->tv_sec  = static_cast<long>(ticks / 10000000ULL);
    out->tv_usec = static_cast<long>((ticks % 10000000ULL) / 10ULL);
#else
     
     
     
    struct timeval now;
    ::gettimeofday(&now, 0);
    out->tv_sec  = static_cast<long>(now.tv_sec);
    out->tv_usec = static_cast<long>(now.tv_usec);
#endif
}

}  
}  
}  
