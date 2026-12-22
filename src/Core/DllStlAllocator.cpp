/* RECON: partial 33:3888 */ #line 1 "Core/DllStlAllocator.cpp"
 
 
#include "DllStlAllocator.h"

namespace dice {
namespace hfe {

 
void* HeapAlloc(unsigned long size)
{
    return new char[size];
}

 
void HeapFree(void* storage)
{
    if (storage)
        delete[] static_cast<char*>(storage);
}

}  
}  
