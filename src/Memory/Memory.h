#line 1 "Memory/Memory.h"
 
 
 
 
 
 
 
 
 
 
 
 

#ifndef BF2_MEMORY_MEMORY_H
#define BF2_MEMORY_MEMORY_H

#if defined(_WIN32)
#  if defined(BF2_MEMORY_BUILD)
#    define BF2_MEMORY_API __declspec(dllexport)
#  else
#    define BF2_MEMORY_API __declspec(dllimport)
#  endif
#else
 
#  define BF2_MEMORY_API __attribute__((visibility("default")))
#endif

namespace dice {
namespace hfe {
namespace memory {

 
 
 
 
BF2_MEMORY_API void* bf_malloc(unsigned int size, int unused);
 
 
BF2_MEMORY_API void bf_free(void* p);
 
BF2_MEMORY_API int getSizeOfAllocation(void* p);

 
BF2_MEMORY_API void set_max_alloc_size(unsigned int size);
BF2_MEMORY_API unsigned int get_max_alloc_size();
 
BF2_MEMORY_API void reset_max_alloc_size();

 
BF2_MEMORY_API void register_err_callback(void (*callback)(bool continuable, const char* message));

 
BF2_MEMORY_API char* getStatus(const char* unused);
BF2_MEMORY_API int get_total_bytes_allocated();
BF2_MEMORY_API long long get_accumulated_bytes_allocated();
BF2_MEMORY_API int get_total_allocation_call_count();
BF2_MEMORY_API int get_accumulated_allocation_call_count();
BF2_MEMORY_API void get_callstack_debug_str(char* buffer, int size, int depth);

 
 
BF2_MEMORY_API unsigned int histogramCurrentUsedMemory();
BF2_MEMORY_API unsigned int histogramPeakUsedMemory();
BF2_MEMORY_API void histogramDumpToFile(const char* fileName);
BF2_MEMORY_API void histogramClearPeaks();
BF2_MEMORY_API void histogramClearCurrent();

 
BF2_MEMORY_API int addMemoryName(const char* name);
BF2_MEMORY_API void startMemoryTrace(int& id, const char* name);
BF2_MEMORY_API void endMemoryTrace(int id);
BF2_MEMORY_API void memoryTraceReset();
BF2_MEMORY_API const char* memoryTraceReport();
BF2_MEMORY_API void memoryTraceReportToFile(const char* fileName);
BF2_MEMORY_API void nextVisualFrame();
BF2_MEMORY_API void nextPhysicFrame();
BF2_MEMORY_API const char* dump_allocations_to_file(const char* fileName, int includeAll);
BF2_MEMORY_API const char* dump_active_allocations_to_file(const char* fileName);
BF2_MEMORY_API void memory_update_modules(const char* unused);
BF2_MEMORY_API void set_all_allocations_to_zero();

 
 
BF2_MEMORY_API void resourceTraceAllocate(int& id, const char* name, int size);
BF2_MEMORY_API void resourceTraceFree(int& id, const char* name, int size);

}  
}  
}  

#endif  
