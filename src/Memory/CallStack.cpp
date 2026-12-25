/* RECON: partial 33:51 */ #line 1 "Memory/CallStack.cpp"
 
 
 
 
 

#include "MemoryInternal.h"

namespace dice {
namespace hfe {
namespace memory {

}
}
}

namespace {
bool initialized;
dice::hfe::memory::Mutex callStackMutex;

}  

namespace dice {
namespace hfe {
namespace memory {

 
bool CallStack::isInitialized()
/* RECON: unverified 33:65987 */ {
    return initialized;
}

 
void CallStack::init()
{
}

 
void CallStack::finish()
{
}

 
int CallStack::build(unsigned int* frames, int maxFrames, int skipFrames)
/* RECON: unverified */ {
    (void)frames;
    (void)maxFrames;
    (void)skipFrames;
    return 0;
}

 
 
int CallStack::getLoadedModules(ModuleInfo*, int)
{
    return 0;
}

}  
}  
}  
