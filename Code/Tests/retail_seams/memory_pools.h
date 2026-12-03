// [TEMP] [CHOSEN, not recovered] Test-only retail replay access; production linkage is unchanged.
#pragma once
#include "../../BF2/Memory/MemoryInternal.h"
namespace retail_seam {
// Requires an initialized pool table and a block size served by that table.
dice::hfe::memory::ChunkPool* chunkPoolForSize(unsigned int blockSize);
// Returns the previous head so the replay can restore it before teardown.
dice::hfe::memory::MemoryPool* setChunkPoolFreeHead(unsigned int blockSize, dice::hfe::memory::MemoryPool* head);
}
