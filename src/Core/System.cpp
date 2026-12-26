/* RECON: partial 33:3946 */ #line 1 "Core/System.cpp"
 
 
 
 
 

#include "System.h"
#include "SystemInfo.h"
#include "StringUtil.h"
#include "../Math/EventValueArithmetic.h"
#include "../Platform/ObjectTickLibrary.h"
#include "Ids.h"         
                         

#if defined(_WIN32)
#include <windows.h>     
#include <intrin.h>      
#include <dbghelp.h>
#include <process.h>
#include <algorithm>
#include <deque>
#else
#include <sys/time.h>    
#include <time.h>        
#include <errno.h>
#include <string.h>      
#endif

namespace dice {
namespace hfe {

}
}

namespace {
 
unsigned long long g_startTime;
unsigned long long g_frequency;
unsigned long long g_oldTime;
unsigned long long g_simTimeTicks;
unsigned long long g_simTimeFraction;
unsigned long long g_deltaFraction;

 
 
inline unsigned long long rdtsc()
/* RECON: unverified */ {
#if defined(_WIN32)
    return __rdtsc();
#elif defined(__aarch64__)
     
     
    unsigned long long count;
    __asm__ __volatile__("mrs %0, cntvct_el0" : "=r"(count));
    return count;
#else
    unsigned int lo, hi;
    __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
    return ((unsigned long long)hi << 32) | lo;
#endif
}

 
 
long long getCurrentTime()
/* RECON: different 33:40196 */ {
#if defined(_WIN32)
     
     
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return counter.QuadPart;
#else
    static long long old;        
    static timeval tv;           

    if (gettimeofday(&tv, 0) == -1)                      
    {
         
         
         
        char buffer[256];
        char message[336];
        strerror_r(errno, buffer, 256);
    }
    old = tv.tv_sec * 1000000LL + tv.tv_usec;
    return old;
#endif
}

}  

namespace dice {
namespace hfe {

 
 
System::System()
    : m_refCount(1)              
    , m_simulationRate(100)      
    , m_exactTime(0.0)           
    , m_cpuTicksPerSecond(0)     
    , m_useFpuExceptions(0)             
    , m_fpuErrorCount(0)         
    , m_unknown24(0)             
{
     
}

 
 
 
System::~System()
{
}

#if defined(_WIN32)
namespace {
 
CRITICAL_SECTION* g_crashDumpLock;
std::deque<std::string> g_crashDumpAsserts;
std::string g_crashDumpInformation;

struct CrashDumpArguments {
    const wchar_t* fileName;
    DWORD threadId;
    EXCEPTION_POINTERS* exception;
    MINIDUMP_TYPE type;
};

 
unsigned __stdcall writeCrashDumpThread(void* opaque)
/* RECON: unverified */ {
    if (!g_crashDumpLock) {
        g_crashDumpLock = new CRITICAL_SECTION;
        InitializeCriticalSection(g_crashDumpLock);
    }
    const CrashDumpArguments& args = *static_cast<CrashDumpArguments*>(opaque);
    const std::wstring path = std::wstring(L"\\\\?\\") + args.fileName;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, 0,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (file != INVALID_HANDLE_VALUE) {
        EnterCriticalSection(g_crashDumpLock);
        MINIDUMP_EXCEPTION_INFORMATION exception = {};
        if (args.exception) {
            exception.ThreadId = args.threadId;
            exception.ExceptionPointers = args.exception;
            exception.ClientPointers = TRUE;
        }
         
        std::string text = formatString(
            "Battlefield2 MiniDump. Address: %p (In Windbg type: .ecxr)",
            exception.ExceptionPointers->ExceptionRecord->ExceptionAddress);
        text += '\n';
        text += g_crashDumpInformation;
        text += "ASSERT INFORMATION:\n";
        text += "[...]\n";
         
        std::reverse(g_crashDumpAsserts.begin(), g_crashDumpAsserts.end());
        for (__typeof__((g_crashDumpAsserts).begin()) ir2_3237=(g_crashDumpAsserts).begin(), er2_3237=(g_crashDumpAsserts).end(); ir2_3237!=er2_3237; ++ir2_3237) if (bool fr2_3237=false) {} else for (const std::string& entry=*ir2_3237; !fr2_3237; fr2_3237=true)
            text += entry;
        text += "[EOF]";
        MINIDUMP_USER_STREAM stream = {};
        stream.Type = CommentStreamA;
        stream.BufferSize = static_cast<ULONG>(text.size() + 1);
        stream.Buffer = const_cast<char*>(text.c_str());
        MINIDUMP_USER_STREAM_INFORMATION streams = { 1, &stream };
        const DWORD processId = GetCurrentProcessId();
        const HANDLE process = GetCurrentProcess();
        MiniDumpWriteDump(process, processId, file, args.type, &exception, &streams, 0);
        LeaveCriticalSection(g_crashDumpLock);
        DeleteCriticalSection(g_crashDumpLock);
         
         
        g_crashDumpLock = 0;
        CloseHandle(file);
    }
    return 1;
}
}  

 
void addCrashDumpAssertInfo(const std::string& entry)
/* RECON: unverified */ {
    g_crashDumpAsserts.push_front(entry);
    if (g_crashDumpAsserts.size() > 4)
        g_crashDumpAsserts.resize(4);
}

 
 
void writeCrashDump(EXCEPTION_POINTERS* exception, const wchar_t* fileName)
/* RECON: unverified */ {
    DeleteFileW(fileName);
    CrashDumpArguments args;
    args.type = MiniDumpWithProcessThreadData;  
    args.exception = exception;
    args.threadId = GetCurrentThreadId();
    args.fileName = fileName;
    unsigned threadId;
    const uintptr_t thread = _beginthreadex(0, 0, &writeCrashDumpThread, &args, 0, &threadId);
     
    if (thread != static_cast<uintptr_t>(-1)) {
        WaitForSingleObject(reinterpret_cast<HANDLE>(thread), INFINITE);
        CloseHandle(reinterpret_cast<HANDLE>(thread));
    }
}

 
 
 
 
 
const wchar_t* crashDumpTargetName(const wchar_t* baseFileName)
/* RECON: unverified */ {
    std::wstring dateTime = toWideString(systemInfo()->getDateTimeString());
    for (std::wstring::size_type i = dateTime.find(L":", 1);
         i != std::wstring::npos; i = dateTime.find(L":", i + 1))
        dateTime[i] = L'.';
    for (std::wstring::size_type i = dateTime.find(L" ", 1);
         i != std::wstring::npos; i = dateTime.find(L" ", i + 1))
        dateTime[i] = L'_';

    static std::wstring fileName(baseFileName);
    const std::wstring::size_type dot = fileName.rfind(L".");
    fileName = fileName.substr(0, dot) + L"_" + dateTime + L"." + fileName.substr(dot + 1);
    return fileName.c_str();
}
#endif

 
 
void System::resetExactTime()
/* RECON: different 33:49636 */ {
    g_startTime = getCurrentTime();      
#if defined(_WIN32)
     
     
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    g_frequency = static_cast<unsigned long long>(frequency.QuadPart);
#else
    g_frequency = 1000000;               
#endif
    g_oldTime   = g_startTime;           
    g_simTimeTicks    = 0;
    g_simTimeFraction = 0;
    g_deltaFraction   = 0;
    m_exactTime = 0.0;                   

    if (m_cpuTicksPerSecond == 0)        
    {
         
         
        unsigned long long start = rdtsc();
        double endTime = getWallClockTime() + 1.0;           
        while (endTime > getWallClockTime())                 
        {
        }
        m_cpuTicksPerSecond = rdtsc() - start;
        unsigned long long callStart = rdtsc();
        getWallClockTime();                                  
        m_cpuTicksPerSecond -= rdtsc() - callStart;          
    }
}

 
void System::advanceExactTime()
/* RECON: different 33:47225 */ {
    long long currentTime = getCurrentTime();
    unsigned long long timeDelta =
        (unsigned long long)currentTime - g_oldTime;         
    g_oldTime = (unsigned long long)currentTime;

     
     
    unsigned long long acc =
        g_simTimeFraction + timeDelta * m_simulationRate;    

    g_simTimeTicks += acc / 100;         
    g_simTimeFraction = acc % 100;       

     
    m_exactTime = (double)g_simTimeTicks / (double)g_frequency;    
}

 
 
void System::advanceExactTime(unsigned int deltaMicroSeconds)    
/* RECON: different 33:34326 */ {
     
     
    unsigned long long delta =
        g_deltaFraction + g_frequency * deltaMicroSeconds;   

    g_deltaFraction = delta % 1000000;                       
    unsigned long long deltaTicks = delta / 1000000;         
    g_oldTime += deltaTicks;                                 

    unsigned long long acc =
        g_simTimeFraction + deltaTicks * m_simulationRate;   

    g_simTimeTicks += acc / 100;         
    g_simTimeFraction = acc % 100;       

    m_exactTime = (double)g_simTimeTicks / (double)g_frequency;
}

 
 
double System::getExactTime()
{
    return m_exactTime;
}

 
 
 
double System::getWallClockTime()
/* RECON: different 33:31870 */ {
    return (double)((unsigned long long)getCurrentTime() - g_startTime)    
           / (double)g_frequency;                                           
}

#if DEDICATED && !defined(_MSC_VER)
bf2x87::BF2_X87_LIBRARY_RESULT System::getWallClockTimeExtended()
/* RECON: unverified */ {
    return bf2x87::wallClockQuotient(
        static_cast<unsigned long long>(getCurrentTime()) - g_startTime, g_frequency);
}
#endif

 
 
static int stub_14(int*) /* RECON: stub 33:31870 */ { int a[40]; stub_14(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_14(a); } return x+y+z; }  
void System::sleep(int milliSeconds)
{
#if defined(_WIN32)
     
    Sleep(milliSeconds);
#else
    timespec* remaining = 0;
    timespec requestedTime;
    requestedTime.tv_sec  = milliSeconds / 1000;               
    requestedTime.tv_nsec = (milliSeconds % 1000) * 1000000;
    nanosleep(&requestedTime, remaining);
#endif
}

 
void System::setSimulationRate(int rate)
{
    m_simulationRate = rate;
}


 
int System::getSimulationRate()
{
    return m_simulationRate;
}

 
 
 
void System::increaseFpuErrorCount() { ++m_fpuErrorCount; }

 
int  System::getFpuErrorCount()      { return m_fpuErrorCount; }
 
 
void System::resetFpuErrorCount()    { m_fpuErrorCount = 0; }
 
 
void System::storeAndTurnOffFPUExceptions() {}

 
 
void System::restoreFPUExceptions()         {}
void System::addRef()
{
    ++m_refCount;
}

 
 
int System::getRef()
{
    return m_refCount;
}


int System::release()
{
    int refs = m_refCount; --refs; m_refCount = refs;
    if (refs == 0)
        delete this;
    return refs;
}

 
void* System::queryInterface(unsigned int iid) const
{
    return iid == IID_IBase ? (void*)const_cast<System*>(this) : 0;
}

 
 
float System::getSimulationRatio()
{
    return getSimulationRate() / 100.0f;
}

 
void System::setUseSeh(bool useSeh)
/* RECON: unverified */ {
    m_unknown24 = useSeh;
}

namespace WorldPref
{
 
float mWorldMapSizeX = 4096.0f;
float mWorldMapSizeZ = 4096.0f;
int mWorldMapIntSizeX = 4096;
int mWorldMapIntSizeZ = 4096;
double mFrameTime = 0.0;
double mWorldTime = 0.0;

 
void setWorldMapSizeX(float size)
{
#if DEDICATED && !defined(_MSC_VER)
    const int integerSize = event_arithmetic::mapSize(size);
    mWorldMapSizeX = size;
    mWorldMapIntSizeX = integerSize;
#else
    mWorldMapSizeX = size;
    mWorldMapIntSizeX = static_cast<int>(size);
#endif
}
void setWorldMapSizeZ(float size)
{
#if DEDICATED && !defined(_MSC_VER)
    const int integerSize = event_arithmetic::mapSize(size);
    mWorldMapSizeZ = size;
    mWorldMapIntSizeZ = integerSize;
#else
    mWorldMapSizeZ = size;
    mWorldMapIntSizeZ = static_cast<int>(size);
#endif
}
float getWorldMapSizeX() { return mWorldMapSizeX; }
float getWorldMapSizeZ() { return mWorldMapSizeZ; }
int getWorldMapIntSizeX() { return mWorldMapIntSizeX; }
int getWorldMapIntSizeZ() { return mWorldMapIntSizeZ; }

 
double getWorldTime()
{
     
     
    return mWorldTime;
}
double getFrameTime() { return mFrameTime; }

void advanceTime(double time)
{
    if (time < 0.0)
        return;
    mFrameTime = time;
    mWorldTime += time;
}

 
unsigned int mTickCount = 0;            

 
int getTickCount()
{
    return static_cast<int>(mTickCount);
}

 
double mTickTime = 1.0 / 30.0;          

 
 
void resetWorldTime(double time)
{
    mWorldTime = time;
}

 
 
void incTickCount(unsigned int count)
{
    mTickCount += count;
    const double ticks = static_cast<double>(mTickCount);
    resetWorldTime(getTickTime() * ticks);
}

 
double getTickTime()
{
    return mTickTime;
}

 
 
 
void resetTickCount(unsigned int count)
{
    mTickCount = count;
    const double ticks = static_cast<double>(mTickCount);
    resetWorldTime(getTickTime() * ticks);
}

 
 
void advanceTickCount(unsigned int delta)
/* RECON: unverified */ {
    mTickCount += delta;
    resetWorldTime(static_cast<double>(mTickCount) * mTickTime);
}
}  

}  
}  
