#line 1 "Core/Malloc.h"
 
 
#ifndef CORE_MALLOC_H
#define CORE_MALLOC_H

namespace dice { namespace hfe {
class Malloc
{
public:
    static void* malloc(unsigned int size);
    static void free(void* pointer);
};
} }

#endif
