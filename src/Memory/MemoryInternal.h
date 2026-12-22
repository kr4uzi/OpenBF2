/* RECON: partial */ #line 1 "Memory/MemoryInternal.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#ifndef BF2_MEMORY_MEMORYINTERNAL_H
#define BF2_MEMORY_MEMORYINTERNAL_H

#include <cstddef>

#if defined(_WIN32)
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#else
#  include <pthread.h>
#endif

#include "Memory.h"

 
 
 
 
#ifndef BF2_MEMORY_PASSTHROUGH
#  if defined(__SANITIZE_ADDRESS__)
#    define BF2_MEMORY_PASSTHROUGH 1
#  elif defined(__has_feature)
#    if __has_feature(address_sanitizer)
#      define BF2_MEMORY_PASSTHROUGH 1
#    endif
#  endif
#endif
#ifndef BF2_MEMORY_PASSTHROUGH
#  define BF2_MEMORY_PASSTHROUGH 0
#endif

namespace dice {
namespace hfe {
namespace memory {

 
 
 

#if defined(_M_IX86) || defined(__i386__)
 
const unsigned int kHeaderSize = 4;
 
const int kPoolAlignment = 4;
#else
 
 
 
const unsigned int kHeaderSize = 16;
const int kPoolAlignment = 16;
#endif

#if defined(_WIN32)
typedef DWORD ThreadId;
inline ThreadId currentThreadId() /* RECON: unverified */ { return GetCurrentThreadId(); }
#elif defined(__linux__)
 
 
typedef pthread_t ThreadId;
ThreadId currentThreadId();
#else
 
typedef unsigned long long ThreadId;
ThreadId currentThreadId();
#endif

 
#if defined(_WIN32)
#  define BF2_MEMORY_TEXT_WRITE "wt"
#else
 
#  define BF2_MEMORY_TEXT_WRITE "w"
#endif

 
 
 

class Mutex
{
public:
    Mutex();
    ~Mutex();
    void lock();
    void unlock();

private:
#if defined(_WIN32)
    CRITICAL_SECTION* m_section;
#else
    pthread_mutex_t* m_section;
#endif
};

 
class Event
{
public:
    Event();
    ~Event();
    void signal();
     
    bool wait(unsigned int milliseconds);

private:
#if defined(_WIN32)
    HANDLE* m_handle;
#else
    struct Impl;
    Impl* m_handle;
#endif
};

class Thread
{
public:
     
    enum Priority
    {
        PriorityIdle,
        PriorityBelowNormal,
        PriorityNormal,
        PriorityAboveNormal,
        PriorityTimeCritical
    };

    Thread();
    virtual ~Thread();
     
    virtual void run() = 0;

     
    bool start(int unused, int priority);
     
    bool join();

private:
    struct Data
    {
#if defined(_WIN32)
        HANDLE handle;
        DWORD id;
#else
        pthread_t handle;
        unsigned long id;
#endif
        bool running;
    };

#if defined(_WIN32)
    static DWORD WINAPI threadProc(void* thread);
#else
    static void* threadProc(void* thread);
#endif

    Data* m_data;
};

 
 
 

 
 
void memoryError(bool continuable, const char* message);

 
 
 

 
 
class MemoryPool
{
public:
    MemoryPool();
    ~MemoryPool();

    void init(int elementSize, int chunkSize);
     
     
    void* alloc(unsigned int size, int* chainIndex);
    void free(void* element);

    int m_numAllocs;              
    int m_elementSize;
    int m_chunkSize;
    MemoryPool* m_next;           
    MemoryPool* m_prev;
    char* m_memory;               
    void* m_freeList;
    int m_numUsed;
    int m_capacity;
    int m_chainIndex;
    bool m_inFreeList;
    MemoryPool* m_nextFree;       
};

 
struct ChunkPool
{
    enum { kMaxChains = 512 };

    ChunkPool();
    void addToFreeList(MemoryPool* pool);
     
    MemoryPool* getNextFreePool();

    MemoryPool* m_first;
    MemoryPool* m_freeHead;
    MemoryPool* m_chains[kMaxChains];
};

class ChunkPools
{
public:
    static void init();
    static void shutdown();
    static bool isActive();
     
     
    static void* alloc(unsigned int size, int* chainIndex);
    static bool free(void* block, int size, int chainIndex);
     
     
    static void internalAddNewPool(unsigned int size, int chainIndex, MemoryPool* pool);
     
    static char* getStatus(char* buffer);
};

 
 
 

 
struct AllocInfo
{
    void update(int size);

    int numFrames;
    unsigned int* frames;
    unsigned int hash;
    int traceId;
    int peakSize;
    int peakNumAllocs;
    int currentNumAllocs;
    int currentTotalSize;
    int minAllocSize;
    int maxAllocSize;
    int visualFrameAllocs;
    int peakVisualFrameAllocs;
    int lastVisualFrame;
    int physicsFrameAllocs;
    int peakPhysicsFrameAllocs;
    int lastPhysicsFrame;
    AllocInfo* next;
};

unsigned int hashCallstack(const unsigned int* frames, int numFrames);
void initAllocInfoHash(int hashSize);
void resetTraceAllocInfo();
const char* allocInfoNotActive();
void dumpAllocInfo(const char* fileName, bool includeAll, bool release, int traceId);
void clearCurrentAllocInfo();
AllocInfo* findAllocInfo(int depth);
void allocInfoNoOp();
void dumpLeaks(const char* fileName, bool includeAll);
void dumpAllAllocInfo(const char* fileName);
void dumpTraceAllocInfo(const char* fileName, int traceId);
void writeAllocInfoNotActive(const char* fileName);

struct ModuleInfo;
class CallStack
{
public:
    static bool isInitialized();
    static void init();
    static void finish();
     
    static int build(unsigned int* frames, int maxFrames, int skipFrames);
     
     
    static int getLoadedModules(ModuleInfo* modules, int capacity);
};

 
 
 

unsigned int histogramCurrentTotal();
unsigned int histogramPeakTotal();
void histogramDump(const char* fileName);
void histogramResetPeaks();
void histogramPeaksToCurrent();
void histogramResetCurrent();
void histogramResetAll();
void histogramAlloc(unsigned int size);
void histogramFree(unsigned int size);

 
 
 

 
struct TraceIdentifier
{
    TraceIdentifier();

    char name[256];
    int unused;                   
    int peakBytes;
    int peakNumAllocs;
    int numAllocs;
    int bytes;
    int minBlock;
    int maxBlock;
};

 
struct TraceStackEntry
{
    TraceStackEntry();

    int id;
    ThreadId thread;
};

enum
{
    kMaxTraceIdentifiers = 0x800,
    kMaxTraceDepth = 0x80
};

extern TraceIdentifier* g_traceIdentifiers[kMaxTraceIdentifiers];
extern int g_traceIdentifierCount;
extern int g_visualFrame;
extern int g_physicsFrame;
extern TraceStackEntry g_traceStack[kMaxTraceDepth + 1];
extern int g_traceStackTop;

const char* formatNumber(int value, bool restart);
int findTraceIdentifier(const char* name, TraceIdentifier** table, int* count);
void pushMemoryTrace(int& id, const char* name);
void popMemoryTrace(int id);
int traceAlloc(int size);
void traceFree(int idPlusOne, int size);
int compareTraceBytes(const void* a, const void* b);
void resourceAllocate(int& id, const char* name, int size);
void resourceFree(int& id, const char* name, int size);
char* buildTraceReport(TraceIdentifier** table, int count);
const char* traceReport();
const char* resourceReport();
void traceReportToFile(const char* fileName);

 
 
 

struct MemoryNameStats
{
    MemoryNameStats();
    void alloc(int size);
    void free(int size);

    char name[64];
    int unused;                   
    int peakBytes;
    int peakNumAllocs;
    int numAllocs;
    int bytes;
    int minBlock;
    int maxBlock;
};

}  
}  
}  

#endif  
