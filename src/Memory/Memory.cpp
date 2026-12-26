/* RECON: partial 33:57 */ #line 1 "Memory/Memory.cpp"
 
 
 
 
 
 
 

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "MemoryInternal.h"
#include "Status.h"

#if !defined(_WIN32)
#  include <pthread.h>
#  if !defined(__linux__) && !defined(__APPLE__)
#    include <sys/syscall.h>
#    include <unistd.h>
#  endif
#endif

namespace {
 
dice::hfe::memory::ThreadId get_current_thread_id()
/* RECON: different 33:67981 */ {
    return dice::hfe::memory::currentThreadId();
}
#if defined(__linux__)
 
void internal_memoryDebugCallback(bool, const char*) { std::abort(); }
#endif
}

namespace dice {
namespace hfe {
namespace memory {

namespace {

 
 
 
union BlockHeader
{
    struct
    {
        unsigned int reserved : 1;
        unsigned int pooled : 1;
        unsigned int size : 15;
        unsigned int chainIndex : 15;
    } pool;
    struct
    {
        unsigned int reserved : 1;
        unsigned int pooled : 1;
        unsigned int size : 30;
    } heap;
    unsigned int raw;
};

#if !defined(__linux__)
 
void defaultErrorCallback(bool continuable, const char* message)
/* RECON: unverified */ {
#  if defined(_WIN32)
    MessageBoxA(0, message, "BF2 Memory Error", MB_CANCELTRYCONTINUE | MB_ICONHAND);
#  else
     
    std::fprintf(stderr, "BF2 Memory Error: %s\n", message);
    std::fflush(stderr);
#  endif
    if (!continuable)
        *static_cast<volatile int*>(0) = 0x7306b;
}
#endif

const char* s_notActive = "no active in final build";
const char* versionString = "Memory.dll Ver:1.01 Date:2005/01/10 - Final";
unsigned int s_maxAllocSize = 0x1000000;

 
 
 
void (*const s_errorCallback)(bool, const char*) =
#if defined(__linux__)
    ::internal_memoryDebugCallback;
#else
    defaultErrorCallback;
#endif

ThreadId s_mainThreadId;
bool s_disabled;
MemoryNameStats s_memoryNames[16];
Mutex s_memoryLock;           

}  

#if !defined(_WIN32)
 
ThreadId currentThreadId()
/* RECON: unverified */ {
#  if defined(__linux__)
    return pthread_self();
#  elif defined(__APPLE__)
     
    ThreadId id = 0;
    pthread_threadid_np(0, &id);
    return id;
#  else
     
    return static_cast<ThreadId>(syscall(SYS_gettid));
#  endif
}
#endif

 
 
#if defined(_WIN32)
}  
}  
}  

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID)
/* RECON: unverified */ {
    using namespace dice::hfe::memory;
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        ChunkPools::init();
        s_mainThreadId = currentThreadId();
        return TRUE;
    case DLL_PROCESS_DETACH:
        ChunkPools::shutdown();
        if (CallStack::isInitialized()) {
            CallStack::finish();
            dumpLeaks(0, false);
        }
        break;
    }
    return TRUE;
}

namespace dice {
namespace hfe {
namespace memory {
#else
namespace {

#if defined(__linux__)
 
 
 
 
 
#else
 
__attribute__((constructor)) void memoryLibraryLoad()
/* RECON: unverified */ {
    ChunkPools::init();
    s_mainThreadId = currentThreadId();
}
 
__attribute__((destructor)) void memoryLibraryUnload()
/* RECON: unverified */ {
    ChunkPools::shutdown();
    if (CallStack::isInitialized()) {
        CallStack::finish();
        dumpLeaks(0, false);
    }
}
#endif  

}  
#endif

 
MemoryNameStats::MemoryNameStats()
/* RECON: unverified */ {
    std::memset(this, 0, sizeof(*this));
}

 
void MemoryNameStats::alloc(int size)
/* RECON: unverified */ {
    ++numAllocs;
    if (size <= 0)
        return;
    bytes += size;
    if (size < minBlock || peakBytes == 0)
        minBlock = size;
    if (size > maxBlock)
        maxBlock = size;
    if (numAllocs > peakNumAllocs)
        peakNumAllocs = numAllocs;
    if (bytes > peakBytes)
        peakBytes = bytes;
}

 
void MemoryNameStats::free(int size)
/* RECON: unverified */ {
    --numAllocs;
    bytes -= size;
}

 
void memoryError(bool continuable, const char* message)
/* RECON: different 33:65328 */ {
    if (!continuable)
        s_disabled = true;
    s_errorCallback(continuable, message);
}

 
void* bf_malloc(unsigned int size, int unused)
/* RECON: different 33:56430 */ {
    (void)unused;
    if (s_disabled)
        return std::malloc(size);

    char message[128];
    if (!(size > 0))
        ++size;
    if (size > s_maxAllocSize) {
        std::sprintf(message, "memory.dll: sanity check: block size %d (%5.2f MB) doesn't seem sane",
                     size, static_cast<double>(size) * (1.0 / 1048576.0));
        memoryError(true, message);
    }

    BlockHeader header;
    header.raw = 0;
    header.pool.reserved = 0;
    const unsigned int blockSize = size + kHeaderSize;
    void* block;
    if (!BF2_MEMORY_PASSTHROUGH && ::get_current_thread_id() == s_mainThreadId) {
        int chainIndex = 0;  
        block = ChunkPools::alloc(blockSize, &chainIndex);
        header.pool.chainIndex = chainIndex;
        header.pool.size = blockSize & 0x7fff;
        header.pool.pooled = 1;
        if (block)
            goto store;
    }
    header.heap.pooled = 0;
    header.heap.size = blockSize;
    block = std::malloc(blockSize);
    if (!block) {
        std::sprintf(message, "memory.dll: all alloc attempts failed for size %d", size);
        memoryError(false, message);
        return 0;
    }

store:
    char* const user = static_cast<char*>(block) + kHeaderSize;
    *reinterpret_cast<unsigned int*>(user - 4) = header.raw;
    return user;
}

 
int getSizeOfAllocation(void* p)
{
    if (!p)
        return 0;
    const BlockHeader* header = reinterpret_cast<const BlockHeader*>(static_cast<char*>(p) - 4);
    if (header->pool.pooled)
        return static_cast<int>(header->pool.size) - static_cast<int>(kHeaderSize);
    return static_cast<int>(header->heap.size) - static_cast<int>(kHeaderSize);
}

 
 
void bf_free(void* p)
/* RECON: different 33:29712 */ {
    if (s_disabled || !p)
        return;

    char* const block = static_cast<char*>(p) - kHeaderSize;
    BlockHeader header;
    header.raw = *reinterpret_cast<unsigned int*>(static_cast<char*>(p) - 4);
    if (header.pool.pooled) {
        char message[128];
        const ThreadId thread = ::get_current_thread_id();
        if (thread != s_mainThreadId) {
             
#if defined(__linux__)
            const ThreadId reportedThread = thread;
#else
            const ThreadId reportedThread = ::get_current_thread_id();
#endif
            std::sprintf(message, "memory.dll: thread %d is deallocating main thread memory",
                         static_cast<int>((std::size_t)reportedThread));
            memoryError(false, message);
        }
        if (ChunkPools::free(block, header.pool.size, header.pool.chainIndex))
            return;
        std::sprintf(message, "memory.dll: ChunkPools::free fails at memory 0x%lx",
                     static_cast<unsigned long>(reinterpret_cast<std::size_t>(block)));
        memoryError(false, message);
    }
    std::free(block);
}

 
unsigned int histogramCurrentUsedMemory()
/* RECON: different 33:15705 */ {
    return histogramCurrentTotal();
}

 
unsigned int histogramPeakUsedMemory()
/* RECON: different 33:38988 */ {
    return histogramPeakTotal();
}

 
void histogramDumpToFile(const char* fileName)
/* RECON: different 33:38587 */ {
    histogramDump(fileName);
}

 
void histogramClearPeaks()
/* RECON: different 33:43368 */ {
    histogramResetPeaks();
}

 
void histogramClearCurrent()
/* RECON: different 33:24122 */ {
    histogramResetCurrent();
}

 
char* getStatus(const char* unused)
/* RECON: different 33:61566 */ {
    (void)unused;
    return const_cast<char*>(versionString);
}

 
void memory_update_modules(const char* unused)
{
    (void)unused;
}

 
void set_all_allocations_to_zero()
{
}

 
const char* dump_allocations_to_file(const char* fileName, int includeAll)
/* RECON: different 33:15319 */ {
    (void)fileName;
    (void)includeAll;
    return s_notActive;
}

 
const char* dump_active_allocations_to_file(const char* fileName)
/* RECON: different 33:33022 */ {
    (void)fileName;
    return s_notActive;
}

 
const char* memoryTraceReport()
{
    char scratch[16];
    (void)&scratch;
    return "use_traceIdentifiers not enabled";
}

 
void memoryTraceReportToFile(const char* fileName)
{
    char scratch[16];
    (void)&scratch;
    (void)fileName;
}

 
void startMemoryTrace(int& id, const char* name)
{
    char scratch[16];
    (void)&scratch;
    (void)id;
    (void)name;
}

 
void endMemoryTrace(int id)
{
    char scratch[16];
    (void)&scratch;
    (void)id;
}

 
void memoryTraceReset()
{
    char scratch[16];
    (void)&scratch;
}

 
void nextVisualFrame()
{
}

 
void nextPhysicFrame()
{
}

 
int addMemoryName(const char* name)
{
    (void)name;
    return 0;
}

 
void resourceTraceAllocate(int& id, const char* name, int size)
/* RECON: different 33:62958 */ {
    resourceAllocate(id, name, size);
}

 
void resourceTraceFree(int& id, const char* name, int size)
/* RECON: different 33:45364 */ {
    resourceFree(id, name, size);
}

 
void get_callstack_debug_str(char* buffer, int size, int depth)
{
    (void)size;
    (void)depth;
    std::strcpy(buffer, "Only available in DEBUG builds");
}

 
void register_err_callback(void (*callback)(bool, const char*))
{
    (void)callback;
}

 
void set_max_alloc_size(unsigned int size)
/* RECON: different 33:23338 */ {
    s_maxAllocSize = size;
}

 
unsigned int get_max_alloc_size()
/* RECON: different 33:56273 */ {
    return s_maxAllocSize;
}

 
void reset_max_alloc_size()
/* RECON: different 33:14684 */ {
    s_maxAllocSize = 0x1000000;
}

 
int get_total_bytes_allocated()
{
    return 0;
}

 
long long get_accumulated_bytes_allocated()
{
    return 0;
}

 
int get_total_allocation_call_count()
{
    return 0;
}

 
int get_accumulated_allocation_call_count()
{
    return 0;
}

}  
}  
}  
