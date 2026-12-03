// [TEMP] [CHOSEN, not recovered] Test-only retail replay access; production linkage is unchanged.
#include "../../BF2/Memory/ChunkPools.cpp"
#include "memory_pools.h"

namespace retail_seam {
dice::hfe::memory::ChunkPool* chunkPoolForSize(unsigned int blockSize)
{ return dice::hfe::memory::s_poolBySize[blockSize]; }
dice::hfe::memory::MemoryPool* setChunkPoolFreeHead(unsigned int blockSize, dice::hfe::memory::MemoryPool* head)
{
    dice::hfe::memory::ChunkPool* pool = chunkPoolForSize(blockSize);
    dice::hfe::memory::MemoryPool* previous = pool->m_freeHead;
    pool->m_freeHead = head;
    return previous;
}
}
