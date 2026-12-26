/* RECON: partial 33:3906 */ #line 1 "Core/Malloc.cpp"
 
#include "Malloc.h"
namespace dice { namespace hfe { namespace memory {
void* bf_malloc(unsigned int size, int flags);
void bf_free(void* pointer);
} } }

namespace dice { namespace hfe {

 
 
 
void* Malloc::malloc(unsigned int size)
{
    return memory::bf_malloc(size, 0);
}

void Malloc::free(void* pointer)
{
    memory::bf_free(pointer);
}

} }
