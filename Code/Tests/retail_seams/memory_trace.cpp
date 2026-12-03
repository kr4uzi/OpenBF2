// [TEMP] [CHOSEN, not recovered] Test-only retail replay access; production linkage is unchanged.
#include "../../BF2/Memory/MemoryTrace.cpp"
#include "memory_trace.h"

namespace retail_seam {
dice::hfe::memory::ThreadId memoryTraceThreadId() { return ::get_current_thread_id(); }
}
