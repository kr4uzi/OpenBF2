/* RECON: partial 33:3910 */ #line 1 "Core/Profiler.cpp"
 
 
 

#include "Profiler.h"

#include "Ids.h"             
#include "StringUtil.h"      
#include "System.h"          
#include "SystemInfo.h"
#include "ReportFormatter.h"
#include "EventManager.h"
#include "../IO/File/FileManager.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <vector>
#if defined(_MSC_VER)
#include <intrin.h>
#endif
#if defined(_WIN32)
#include <windows.h>
#endif

namespace dice {
namespace hfe {

const char* noProfilingDataAvail = "No profiling data available\n";

namespace {
#if defined(_WIN32)
 
unsigned int profilerControlThread = 0;
#endif
inline unsigned long long profilerTicks()
/* RECON: unverified */ {
#if defined(_MSC_VER)
    return __rdtsc();
#elif defined(__i386__) || defined(__x86_64__)
    unsigned int low, high;
    __asm__ __volatile__("rdtsc" : "=a"(low), "=d"(high));
    return (static_cast<unsigned long long>(high) << 32) | low;
#elif defined(__aarch64__)
     
    unsigned long long ticks;
    __asm__ __volatile__("mrs %0, cntvct_el0" : "=r"(ticks));
    return ticks;
#else
     
     
    std::fprintf(stderr, "[FRONTIER] dice::hfe::Profiler::doCalibration platform counter\n");
    std::fflush(stderr);
    std::abort();
#endif
}

 
inline unsigned long long profilerValue(unsigned int low, unsigned int high)
/* RECON: unverified */ {
    return (static_cast<unsigned long long>(high) << 32) | low;
}
}  

 
const char* globalTimerName = "GlobalTimer";         

 
static int stub_2(int*) /* RECON: stub 33:49904 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_2(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_2(a); } return x+y+z; }  
Profiler::Profiler(bool enable)
    : m_refCount(1)                      
                                         
                                         
    , m_currentThread(0)                 
    , m_field1114(0)                     
    , m_field1118(0)                     
    , m_field111C(0)                     
    , m_field1120(m_enable)              
    , m_field1124(0)                     
    , m_field1128(0)                     
    , m_calibrationResult(0)             
    , m_calibrationIterations(10)        
    , m_enableVTune(false)               
    , m_numTimers(0)                     
    , m_field1144(0)                     
    , m_field1148(0)                     
    , m_enablePageFaults(false)          
    , m_field114D(false)                 
                                         
    , m_reportFormatter(0)               
    , m_xmlFormatter(new XmlReportFormatter())        
    , m_plainFormatter(new PlainReportFormatter())    
{
    m_rootTimer = new Timer();                           

    m_enable = enable;                                   

     
    for (int i = 0; i <= 31; ++i)
    {
        m_currentTimer[i]   = 0;
        m_currentTimerId[i] = 1024;
    }

     
     
    m_currentTimer[m_currentThread]   = m_rootTimer;
    m_currentTimerId[m_currentThread] = 1024;

    m_timerInfo[0].name = globalTimerName;
    ++m_numTimers;

     
     
    g_system->resetExactTime();
}

 
Profiler::~Profiler()
{
}

 
 
void Profiler::addRef()
{
    ++m_refCount;
}

 

 
int Profiler::getRef()
{
    return m_refCount;
}


int Profiler::release()
{
    int refs = m_refCount; --refs; m_refCount = refs;
    if (refs == 0)
        delete this;
    return refs;
}


 
void* Profiler::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<Profiler*>(this);

    if (iid == IID_IProfilerClient)
        return const_cast<Profiler*>(this);

    return 0;
}

 
 
 

 
 

 
IBase* Profiler::create(unsigned int iid, IBase* outer)
{
    if (outer)
        return 0;

    Profiler* self = new Profiler(false);

    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();

    return result;
}

 

void Profiler::startGlobalTimer()                        
{
#if defined(_WIN32)
     
    profilerControlThread = ::GetCurrentThreadId();
    if (m_field1120)
    {
         
         
        std::fprintf(stderr, "[FRONTIER] dice::hfe::Profiler::startGlobalTimer enabled instrumentation\n");
        std::fflush(stderr);
        std::abort();
    }
    m_enable = m_field1120;
#endif
}

void Profiler::stopGlobalTimer()                         
{
#if defined(_WIN32)
     
    if (m_enable)
    {
         
         
        std::fprintf(stderr, "[FRONTIER] dice::hfe::Profiler::stopGlobalTimer enabled instrumentation\n");
        std::fflush(stderr);
        std::abort();
    }
#endif
}

 
void Profiler::startTimer(unsigned int& id, const char* name, float guardTime)
{
#if defined(_WIN32)
    if (::GetCurrentThreadId() != profilerControlThread)
        return;
    if (id == 1024 && name)
        id = createNewTimerId(name);
    Timer* const parent = m_currentTimer[m_currentThread];
    Timer* timer = parent->m_children[id];
    if (!timer)
    {
        timer = new Timer(id, guardTime);
        parent->m_children[id] = timer;
    }
    if (m_field1144)
        ++m_field1144;
    else
    {
        if (m_enablePageFaults)
            timer->m_field38 = systemInfo()->getNumberOfPageFaults();
        const unsigned long long ticks = profilerTicks();
        ++timer->m_field2C;
        timer->m_field00 = static_cast<unsigned int>(ticks);
        timer->m_field04 = static_cast<unsigned int>(ticks >> 32);
        if (m_currentThread >= 31)
            __debugbreak();
        ++m_currentThread;
        m_currentTimer[m_currentThread] = timer;
        m_currentTimerId[m_currentThread] = id;
        if (!m_timerInfo[id].enabled)
            ++m_field1144;
    }
     
     
    timer->m_totalBytesSnapshot = 0;
    timer->m_accumulatedBytesSnapshot = 0;
    timer->m_totalCallsSnapshot = 0;
    timer->m_accumulatedCallsSnapshot = 0;
#else
    (void)id; (void)name; (void)guardTime;
#endif
}

 
void Profiler::stopTimer(unsigned int id)
{
#if defined(_WIN32)
    if (id == 1024 || ::GetCurrentThreadId() != profilerControlThread || !m_currentThread)
        return;
    if (static_cast<int>(m_field1144) > 1)
    {
        --m_field1144;
        return;
    }
    m_field1144 = 0;
    Timer* const timer = m_currentTimer[m_currentThread];
    m_currentTimerId[m_currentThread] = 1024;
    if (m_enablePageFaults)
        timer->m_field3C += systemInfo()->getNumberOfPageFaults() - timer->m_field38;
    const unsigned long long elapsed = profilerTicks() - profilerValue(timer->m_field00, timer->m_field04);
    const unsigned long long total = profilerValue(timer->m_field08, timer->m_field0C) + elapsed;
    timer->m_field08 = static_cast<unsigned int>(total);
    timer->m_field0C = static_cast<unsigned int>(total >> 32);
    unsigned long long minimum = profilerValue(timer->m_field10, timer->m_field14);
    if (minimum >= elapsed)
        minimum = elapsed;
    timer->m_field10 = static_cast<unsigned int>(minimum);
    timer->m_field14 = static_cast<unsigned int>(minimum >> 32);
    unsigned long long maximum = profilerValue(timer->m_field18, timer->m_field1C);
    if (maximum <= elapsed)
        maximum = elapsed;
    timer->m_field18 = static_cast<unsigned int>(maximum);
    timer->m_field1C = static_cast<unsigned int>(maximum >> 32);
    if (!(timer->m_field2C & 0x20))
    {
        const unsigned long long average = profilerValue(timer->m_field20, timer->m_field24) + maximum;
        timer->m_field20 = static_cast<unsigned int>(average);
        timer->m_field24 = static_cast<unsigned int>(average >> 32);
        ++timer->m_field28;
        timer->m_field18 = 0;
        timer->m_field1C = 0;
    }
    --m_currentThread;
    timer->m_totalBytesDelta -= timer->m_totalBytesSnapshot;
    timer->m_accumulatedBytesDelta -= static_cast<unsigned int>(timer->m_accumulatedBytesSnapshot);
    timer->m_totalCallsDelta -= timer->m_totalCallsSnapshot;
    timer->m_accumulatedCallsDelta -= timer->m_accumulatedCallsSnapshot;
#else
    (void)id;
#endif
}

 
 
unsigned int Profiler::createNewTimerId(const char* name)
{
    char nameScratch[336];
    for (unsigned int i = 0; i < m_numTimers; ++i)
    {
        if (compareIgnoreCase(m_timerInfo[i].name, name) == 0)
            return i;
    }

    unsigned int id = m_numTimers;
    m_numTimers = id + 1;
    m_timerInfo[id].name = name;
    return id;
}

 
void Profiler::getTimerIdByName(const char* name, unsigned int& id)
{
    (void)name; (void)id;
}

 
 
void Profiler::setEnable(bool enable)
{
    (void)enable;
}

 
 
void Profiler::setEnableVTune(bool enable)
{
    m_enableVTune = enable;
}

bool Profiler::getEnableVTune()
{
    return m_enableVTune;
}

void Profiler::getTimers(Timer* timer, std::map<unsigned long long, unsigned int>& out)
{                                                        
    (void)timer; (void)out;
}

 
unsigned long long Profiler::internalReport(Timer* timer, float totalTime, std::string indent,
                                            bool showAll, unsigned int depth, bool leaf)
{
    (void)timer; (void)totalTime; (void)indent; (void)showAll; (void)depth; (void)leaf;
    return 0;
}

 
 
std::string Profiler::reportGuards()
{
    return std::string("Currently disabled. Will fix on demand. -JonasK");
}


bool Profiler::applyCalibrationOnTimers(Timer* timer)
{
    (void)timer;
    return false;
}


bool Profiler::reportFile(const std::string& fileName, float totalTime, unsigned int depth,
                          bool showAll)
{
    (void)fileName; (void)totalTime; (void)depth; (void)showAll;
    return true;
}

 
void Profiler::clearTimers()                             
{
}

 
 
 
void Profiler::enableTimer(unsigned int id)              
{
    (void)id;
}

 
 
void Profiler::disableTimer(unsigned int id)             
{
    (void)id;
}

void Profiler::pauseVTune(bool pause)
{
    (void)pause;
}

 
 
void Profiler::enableVTuneForTimer(unsigned int id)      
{
    (void)id;
}

void Profiler::disableVTuneForTimer(unsigned int id)     
{
    (void)id;
}

Profiler::Timer* Profiler::findTimer(Timer* root, unsigned int id)
{
    (void)root; (void)id;
    return 0;
}

float Profiler::getGuardTimeForTimer(unsigned int id)
{
    (void)id;
    return 0.0f;
}

void Profiler::setGuardTimeForTimer(unsigned int id, float guardTime)
{                                                        
    (void)id; (void)guardTime;
}

void Profiler::enableGraphForTimer(unsigned int id, float a, float b, float c, float d)
{                                                        
    (void)id; (void)a; (void)b; (void)c; (void)d;
}

 
void Profiler::disableGraphForTimer(unsigned int id)     
{
    (void)id;
}

 
 
unsigned int Profiler::getIdFromName(const std::string& name)
{
    (void)name;
    return 1024;
}

void Profiler::enableTimerFromName(const std::string& name)
{
    enableTimer(getIdFromName(name));
}

void Profiler::disableTimerFromName(const std::string& name)
{
    disableTimer(getIdFromName(name));
}

void Profiler::enableVTuneForTimerFromName(const std::string& name)
{
    enableVTuneForTimer(getIdFromName(name));
}

 

 
 
 
void Profiler::disableVTuneForTimerFromName(const std::string& name)
{
    disableVTuneForTimer(getIdFromName(name));
}

 
 
 
std::string Profiler::listTimers()
{
    return std::string("");
}

void Profiler::enableAllTimers()                         
{
}

void Profiler::disableAllTimers()                        
{
}

void Profiler::registerThread(unsigned int a, unsigned int b, const std::string& name)
{
    (void)a; (void)b; (void)name;
}

 
void Profiler::unregisterThread(unsigned int id)         
{
    (void)id;
}

std::string Profiler::reportPerTimer()
{
    return std::string("");
}
static int stub_45(int*) /* RECON: stub 33:38089 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_45(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_45(a); } return x+y+z; }
bool Profiler::getEnable()
{
    return m_enable;
}

bool Profiler::getEnablePageFaults() const               
{
    return m_enablePageFaults;
}

 
 
 
void Profiler::setEnablePageFaults(bool enable)          
{
    m_enablePageFaults = enable;
}

bool Profiler::reportToFile(const std::string& fileName)
{
    return reportFile(fileName, 0.0f, 32, true);
}

 
 
     

Profiler::Timer::Timer(unsigned int id, float guardTime)
    : m_field00(0)
    , m_field04(0)
    , m_field08(0)
    , m_field0C(0)
    , m_field10(-1)
    , m_field14(0)
    , m_field18(0)
    , m_field1C(0)
    , m_field20(0)
    , m_field24(0)
    , m_field28(0)
    , m_field2C(0)
    , m_id(id)                                           
    , m_guardTime(guardTime)                             
    , m_field38(0)
    , m_field3C(0)
    , m_field68(10.0f)
{
    for (unsigned int i = 0; i < 512; ++i)
        m_children[i] = 0;

    clear();
}

 

 
Profiler::Timer::Timer()
    : m_field00(0)
    , m_field04(0)
    , m_field08(0)
    , m_field0C(0)
    , m_field10(-1)
    , m_field14(0)
    , m_field18(0)
    , m_field1C(0)
    , m_field20(0)
    , m_field24(0)
    , m_field28(0)
    , m_field2C(0)
    , m_id(0)
    , m_guardTime(0.0f)
    , m_field68(10.0f)
{
    for (unsigned int i = 0; i < 512; ++i)
        m_children[i] = 0;

    clear();                                             
}

 
 
Profiler::Timer::~Timer()
{
    for (unsigned int i = 0; i < 512; ++i)
    {
        if (m_children[i])
            delete m_children[i];
    }
}

 
void Profiler::Timer::clear()
{
    m_field3C = 0;
    m_field08 = 0;
    m_field0C = 0;
    m_field2C = 0;
    m_field10 = -1;
    m_field14 = 0;
    m_field18 = 0;
    m_field1C = 0;
    m_field20 = 0;
    m_field24 = 0;
    m_field28 = 0;
    m_totalBytesDelta = 0;
    m_accumulatedBytesDelta = 0;
    m_totalCallsDelta = 0;
    m_accumulatedCallsDelta = 0;

    for (unsigned int i = 0; i < 512; ++i)
    {
        if (m_children[i])
            m_children[i]->clear();
    }
}

 
 
Profiler::TimerInfo::TimerInfo()
    : name(0)
    , enabled(true)
    , vtune(false)
{
}

 
 
void Profiler::doCalibration()
/* RECON: different 33:17983 */ {
    if (m_calibrationResult)
        return;
    g_system->getWallClockTime();
    unsigned long long start = 0;
    const unsigned long long limit = m_calibrationIterations + 1;
    for (unsigned long long i = 0; i < limit; ++i) {
        if (i == 1)
            start = profilerTicks();
    }
    m_calibrationResult = profilerTicks() - start;
}

 
 
void Profiler::testCalibration(int iterations)
/* RECON: different 33:11163 */ {
    const unsigned long long interval = g_system->m_cpuTicksPerSecond / 1000;
    for (int i = 0; i < iterations; ++i) {
        const unsigned long long end = profilerTicks() + interval;
        while (profilerTicks() <= end) {}
    }
}

 
bool Profiler::reportFileGuards()
{
    std::string fileName;
    int index = 1;
    do {
        fileName = formatString("ProfilerGuard%02d.txt", index++);
    } while (io::fileManager->fileExists(fileName));
    const std::string report = reportGuards();
    return io::fileManager->writeFile(fileName, report.c_str(),
                                     static_cast<unsigned int>(report.size()), true);
}

 
void Profiler::reportSummary()
{
    if (m_field1114 && *reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field08) > 0) {
        double seconds;
        Timer* timer = m_rootTimer;
        const double minTime = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&timer->m_field10)) /
                                static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0;
        double maxTime = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&timer->m_field18)) /
                          static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0;
        if (timer->m_field28)
            maxTime = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&timer->m_field20) / timer->m_field28) /
                       static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0;
        seconds = ((static_cast<double>(*reinterpret_cast<const unsigned long long*>(&timer->m_field08)) /
                    static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0) / 1000.0;
        const double averageFps = static_cast<double>(m_field1114) / seconds;
        const double minFps = 1000.0 / maxTime;
        const double maxFps = 1000.0 / minTime;
        const double ticksPerFrame = static_cast<double>(m_field1118) / m_field1114;
        double overhead = static_cast<double>((*reinterpret_cast<const unsigned long long*>(&m_field1124) * 1000) /
                                               m_calibrationIterations);
        overhead = (overhead / static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0;
        m_reportFormatter->infoNode("Time spent per complete scope profiler start/stop (microsecs)", overhead);
        overhead = static_cast<double>((m_calibrationResult * 1000) / m_calibrationIterations);
        overhead = (overhead / static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0;
        m_reportFormatter->infoNode("Time spent per profiler start/stop (microsecs)", overhead);
        m_reportFormatter->infoNode("------------------", "");
        m_reportFormatter->infoNode("PageFaults total: ", static_cast<double>(m_rootTimer->m_field3C));
        m_reportFormatter->infoNode("PageFaults/Sec:   ", static_cast<double>(m_rootTimer->m_field3C) / seconds);
        m_reportFormatter->infoNode("Frames:           ", static_cast<double>(m_field1114));
        m_reportFormatter->infoNode("NumTicksPerFrame: ", ticksPerFrame);
        m_reportFormatter->infoNode("Seconds:          ", seconds);
        m_reportFormatter->infoNode("------------------", "");
        m_reportFormatter->infoNode("Average fps:      ", averageFps);
        m_reportFormatter->infoNode("Min     fps:      ", minFps);
        m_reportFormatter->infoNode("Max     fps:      ", maxFps);
        m_reportFormatter->infoNode("------------------", "");
        m_reportFormatter->infoNode("Average ms/frame: ", (seconds * 1000.0) / m_field1114);
        m_reportFormatter->infoNode("Min     ms/frame: ", minTime);
        m_reportFormatter->infoNode("Max     ms/frame: ", maxTime);
        m_reportFormatter->infoNode("------------------", "");
    } else {
        m_field1114 = 1;
    }

    if (eventManager) {
        std::vector<std::pair<std::string, std::string> > info;
        eventManager->postEvent(static_cast<EventCategory>(5), 9, &info, 0.0f);
        for (unsigned int i = 0; i < info.size(); ++i)
            m_reportFormatter->infoNode(std::string(info[i].first.c_str()),
                                        std::string(info[i].second.c_str()));
    }
}

 
void Profiler::reportProcessAndThreads()
{
    m_reportFormatter->beginThreads();
    ReportThreadInfo info;
    info.name = "Process";
    info.id = 0;
    float time = static_cast<float>(m_processTime1168 / 10000);
    const unsigned int frameCount = m_field1114;
     
    const float frames = static_cast<float>(frameCount);
    info.kernelTime = time / frames;
    info.kernelTimeMin = static_cast<float>(m_processTime1178 / 10000);
    info.kernelTimeMax = static_cast<float>(m_processTime1188 / 10000);
    time = static_cast<float>(m_processTime1170 / 10000);
    info.userTime = time / frames;
    info.userTimeMin = static_cast<float>(m_processTime1180 / 10000);
    info.userTimeMax = static_cast<float>(m_processTime1190 / 10000);
    m_reportFormatter->reportThread(info);
    std::set<int> reported;
    std::map<unsigned int, ThreadInfo>::iterator it = m_threads.begin();
    for (; it != m_threads.end(); ++it) {
        ThreadInfo& thread = it->second;
        if (thread.m_name != "UnknownThread") {
            info.name = thread.m_name.c_str();
            info.id = thread.m_id;
            time = static_cast<float>(thread.m_time18 / 10000);
            const unsigned int threadFrameCount = m_field1114;
            const float threadFrames = static_cast<float>(threadFrameCount);
            info.kernelTime = time / threadFrames;
            info.kernelTimeMin = static_cast<float>(thread.m_time28 / 10000);
            info.kernelTimeMax = static_cast<float>(thread.m_time38 / 10000);
            time = static_cast<float>(thread.m_time20 / 10000);
            info.userTime = time / threadFrames;
            info.userTimeMin = static_cast<float>(thread.m_time30 / 10000);
            info.userTimeMax = static_cast<float>(thread.m_time40 / 10000);
            m_reportFormatter->reportThread(info);
            reported.insert(thread.m_id);
        }
    }
    for (it = m_threads.begin(); it != m_threads.end(); ++it) {
        ThreadInfo& thread = it->second;
        if (reported.find(thread.m_id) == reported.end() && thread.m_name == "UnknownThread") {
            info.name = thread.m_name.c_str();
            info.id = thread.m_id;
            time = static_cast<float>(thread.m_time18 / 10000);
            const unsigned int threadFrameCount = m_field1114;
            const float threadFrames = static_cast<float>(threadFrameCount);
            info.kernelTime = time / threadFrames;
            info.kernelTimeMin = static_cast<float>(thread.m_time28 / 10000);
            info.kernelTimeMax = static_cast<float>(thread.m_time38 / 10000);
            time = static_cast<float>(thread.m_time20 / 10000);
            info.userTime = time / threadFrames;
            info.userTimeMin = static_cast<float>(thread.m_time30 / 10000);
            info.userTimeMax = static_cast<float>(thread.m_time40 / 10000);
            m_reportFormatter->reportThread(info);
        }
    }
    m_reportFormatter->endThreads();
}

 
void Profiler::reportCounters(float totalTime, unsigned int depth, bool perFrame)
{
    double divisor = ((static_cast<double>(*reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field08)) /  // [CHOSEN, not recovered] cast; member probably 64-bit in header
                       static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0) / 1000.0;
    if (perFrame)
        divisor = static_cast<double>(m_field1114);
    const double inverseDivisor = 1.0 / divisor;
    double inverseTicks = 0.0;
    if (m_field1118)
        inverseTicks = 1.0 / static_cast<double>(m_field1118);
    ReportTimerInfo info;
    std::memset(&info, 0, sizeof(info));
    info.name = "Global Timer";
    info.pageFaults = m_rootTimer->m_field3C;
    info.timePerFrame = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field08)) /  // [CHOSEN, not recovered] cast; member probably 64-bit in header
                         static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0 * inverseDivisor;
    info.timePerTick = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field08)) /  // [CHOSEN, not recovered] cast; member probably 64-bit in header
                        static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0 * inverseTicks;
    info.timePerCall = ((static_cast<double>(*reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field08)) /  // [CHOSEN, not recovered] cast; member probably 64-bit in header
                         static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0) / m_rootTimer->m_field2C;
    info.callsPerTick = static_cast<double>(m_rootTimer->m_field2C) * inverseTicks;
    info.callsPerFrame = static_cast<double>(m_rootTimer->m_field2C) * inverseDivisor;
    const double minTime = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field10)) /  // [CHOSEN, not recovered] cast; member probably 64-bit in header
                            static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0;
    double maxTime = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field18)) /  // [CHOSEN, not recovered] cast; member probably 64-bit in header
                      static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0;
    if (m_rootTimer->m_field28)
        maxTime = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field20) / m_rootTimer->m_field28) /  // [CHOSEN, not recovered] cast; member probably 64-bit in header
                   static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0;
    info.minTime = minTime;
    info.maxTime = maxTime;
    const unsigned int frames = m_field1114;
    info.allocationCalls = static_cast<double>(static_cast<int>(m_rootTimer->m_accumulatedCallsDelta)) / frames;
    info.allocatedMemory = static_cast<double>(static_cast<int>(m_rootTimer->m_accumulatedBytesDelta)) / frames;
    info.allocationCallIncrease = static_cast<double>(static_cast<int>(m_rootTimer->m_totalCallsDelta)) / frames;
    info.allocatedMemoryIncrease = static_cast<double>(static_cast<int>(m_rootTimer->m_totalBytesDelta)) / frames;
    info.globalPercent = 100.0;
    m_reportFormatter->beginNode(info);
    const unsigned long long sum = internalReport(m_rootTimer, totalTime, std::string(""), perFrame, depth, false);
    if (sum > 0 && *reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field08) > 0) {  // [CHOSEN, not recovered] cast; member probably 64-bit in header
        double percent = static_cast<double>((sum * 100) /
            *reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field08));  // [CHOSEN, not recovered] cast; member probably 64-bit in header
        if (percent > 100.0)
            percent = 100.0;
        m_reportFormatter->reportCounterSummary("Global Timer", 0, percent);
    }
    m_reportFormatter->endNode();
}

 
void Profiler::internalReportPerTimer()  // [CHOSEN, not recovered] position in file chosen by register state
{
    const double inverseFrames = 1.0 / static_cast<double>(m_field1114);
    double inverseTicks = 0.0;
    if (m_field1118)
        inverseTicks = 1.0 / static_cast<double>(m_field1118);
    Timer* timer = m_rootTimer;
    const double minTime = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&timer->m_field10)) /
                            static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0;
    double maxTime = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&timer->m_field18)) /
                      static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0;
    if (timer->m_field28)
        maxTime = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&timer->m_field20) / timer->m_field28) /
                   static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0;
    ReportTimerInfo info;
    std::memset(&info, 0, sizeof(info));
    info.name = "Global Timer";
    info.pageFaults = m_rootTimer->m_field3C;
    info.timePerCall = ((static_cast<double>(*reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field08)) /
                         static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0) / m_rootTimer->m_field2C;
    info.timePerFrame = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field08)) /
                         static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0 * inverseFrames;
    info.callsPerFrame = static_cast<double>(m_rootTimer->m_field2C) * inverseFrames;
    info.callsPerTick = static_cast<double>(m_rootTimer->m_field2C) * inverseTicks;
    info.maxTime = maxTime;
    info.minTime = minTime;
    m_reportFormatter->beginNode(info);
    m_reportFormatter->endNode();
    for (int id = 0; id < 512; ++id) {
        Timer sum;
        if (m_rootTimer->m_children)
            sumTimer(m_rootTimer->m_children, &sum, id);
        if (*reinterpret_cast<const unsigned long long*>(&sum.m_field08) > 0) {
            const double minTime = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&sum.m_field10)) /
                                    static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0;
            double maxTime = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&sum.m_field18)) /
                              static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0;
            if (sum.m_field28)
                maxTime = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&sum.m_field20) / sum.m_field28) /
                           static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0;
            std::memset(&info, 0, sizeof(info));
            info.id = id;
            info.name = m_timerInfo[id].name;
            info.pageFaults = sum.m_field3C;
            info.timePerTick = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&sum.m_field08)) /
                                static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0 * inverseTicks;
            info.callsPerTick = inverseTicks * static_cast<double>(sum.m_field2C);
            info.timePerFrame = (static_cast<double>(*reinterpret_cast<const unsigned long long*>(&sum.m_field08)) /
                                 static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0 * inverseFrames;
            info.callsPerFrame = inverseFrames * static_cast<double>(sum.m_field2C);
            info.globalPercent = (((static_cast<double>(*reinterpret_cast<const unsigned long long*>(&sum.m_field08)) /
                                    static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0) /
                                  ((static_cast<double>(*reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field08)) /
                                    static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0)) * 100.0;
            info.maxTime = maxTime;
            info.minTime = minTime;
            info.timePerCall = ((static_cast<double>(*reinterpret_cast<const unsigned long long*>(&sum.m_field08)) /
                                 static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0) / sum.m_field2C;
            const double frames = static_cast<double>(m_field1114);
            info.allocationCalls = static_cast<double>(static_cast<int>(sum.m_accumulatedCallsDelta)) / frames;
            info.allocatedMemory = static_cast<double>(static_cast<int>(sum.m_accumulatedBytesDelta)) / frames;
            info.allocationCallIncrease = static_cast<double>(static_cast<int>(sum.m_totalCallsDelta)) / frames;
            info.allocatedMemoryIncrease = static_cast<double>(static_cast<int>(sum.m_totalBytesDelta)) / frames;
            m_reportFormatter->beginNode(info);
            m_reportFormatter->endNode();
        }
    }
}

void Profiler::sumTimer(Timer** children, Timer* sum, int id)  // [CHOSEN, not recovered] position in file chosen by register state
{
#if defined(_WIN32)
    if (children[id])
    {
        const unsigned long long elapsed = profilerValue(sum->m_field08, sum->m_field0C)
            + profilerValue(children[id]->m_field08, children[id]->m_field0C);
        sum->m_field08 = static_cast<unsigned int>(elapsed);
        sum->m_field0C = static_cast<unsigned int>(elapsed >> 32);
        sum->m_field2C += children[id]->m_field2C;
        sum->m_field3C += children[id]->m_field3C;
        if (profilerValue(sum->m_field10, sum->m_field14) >=
            profilerValue(children[id]->m_field10, children[id]->m_field14))
        {
            sum->m_field10 = children[id]->m_field10;
            sum->m_field14 = children[id]->m_field14;
        }
        if (profilerValue(sum->m_field18, sum->m_field1C) <=
            profilerValue(children[id]->m_field18, children[id]->m_field1C))
        {
            sum->m_field18 = children[id]->m_field18;
            sum->m_field1C = children[id]->m_field1C;
        }
        sum->m_field28 = 0;
        sum->m_accumulatedCallsDelta += children[id]->m_accumulatedCallsDelta;
        sum->m_accumulatedBytesDelta += children[id]->m_accumulatedBytesDelta;
        sum->m_totalCallsDelta += children[id]->m_totalCallsDelta;
        sum->m_totalBytesDelta += children[id]->m_totalBytesDelta;
    }
    for (int i = 0; i < 512; ++i)
    {
        if (children[i] && children[i]->m_children)
            sumTimer(children[i]->m_children, sum, id);
    }
#else
    (void)children; (void)sum; (void)id;
#endif
}


std::string Profiler::generateReport(float totalTime, unsigned int depth, bool xml)
{
    if (xml)
        m_reportFormatter = m_xmlFormatter;
    else
        m_reportFormatter = m_plainFormatter;

    if (!m_rootTimer->m_field2C)
        return std::string(noProfilingDataAvail);

    m_reportFormatter->beginReport();
    m_reportFormatter->beginHeader("Summary", "");
    reportSummary();
    m_reportFormatter->endHeader();
    m_reportFormatter->beginHeader("Profile per Frame", "");
    reportCounters(totalTime, depth, true);
    m_reportFormatter->endHeader();
    m_reportFormatter->beginHeader("Report per Timer", "");
    internalReportPerTimer();
    m_reportFormatter->endHeader();
    m_reportFormatter->beginHeader("Process and Threads", "");
    reportProcessAndThreads();
    m_reportFormatter->endHeader();
    m_reportFormatter->endReport();
    return m_reportFormatter->getReport();
}

 
bool Profiler::reportFile(float totalTime, unsigned int depth, bool showAll)
{
    std::string fileName;
    int fps = 0;
    if (*reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field08) > 0) {  // [CHOSEN, not recovered] cast; member probably 64-bit in header
        const double seconds = ((static_cast<double>(*reinterpret_cast<const unsigned long long*>(&m_rootTimer->m_field08)) /  // [CHOSEN, not recovered] cast; member probably 64-bit in header
                                 static_cast<double>(g_system->m_cpuTicksPerSecond)) * 1000.0) / 1000.0;
        fps = static_cast<int>(static_cast<double>(m_field1114) / seconds);
    }
    std::string date = systemInfo()->getDateTimeString();
    std::string::size_type pos; // [CHOSEN, not recovered] digit filter loop form chosen
    while ((pos = date.find_first_not_of("0123456789")) != std::string::npos) // [CHOSEN, not recovered] digit filter loop form chosen
        date.erase(pos, 1); // [CHOSEN, not recovered] digit filter loop form chosen
    int index = 0;
    do {
        if (index == 0)
            fileName = formatString("%sProfile%d_%s_fps%d.txt", "Logs/profiler/", 3153,
                                    date.c_str(), fps);
        else
            fileName = formatString("%sProfile%d_%s_fps%d_%d.txt", "Logs/profiler/", 3153,
                                    date.c_str(), fps, index);
        ++index;
    } while (io::fileManager->fileExists(fileName));
    return reportFile(fileName, totalTime, depth, showAll);
}

 
void Profiler::drawGraph()                               
{
}

}  
}  
