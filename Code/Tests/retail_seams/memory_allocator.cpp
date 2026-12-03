// [TEMP] [CHOSEN, not recovered] Test-only retail replay access; production linkage is unchanged.
#include "../../BF2/Memory/Memory.cpp"
#include "memory_allocator.h"

namespace retail_seam {
dice::hfe::memory::ThreadId memoryThreadId() { return ::get_current_thread_id(); }
}
