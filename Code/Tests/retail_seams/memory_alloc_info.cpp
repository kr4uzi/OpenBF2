// [TEMP] [CHOSEN, not recovered] Test-only retail replay access; production linkage is unchanged.
#include "../../BF2/Memory/AllocInfo.cpp"
#include "memory_alloc_info.h"

namespace retail_seam {
dice::hfe::memory::ThreadId allocInfoThreadId() { return ::get_current_thread_id(); }
}
