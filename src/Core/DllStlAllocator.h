#line 1 "Core/DllStlAllocator.h"
 
#ifndef CORE_DLLSTLALLOCATOR_H
#define CORE_DLLSTLALLOCATOR_H

namespace dice {
namespace hfe {

 
void* HeapAlloc(unsigned long size);
 
void HeapFree(void* storage);

}  
}  

#endif
