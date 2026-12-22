/* RECON: partial */ #line 1 "AI/AIDLL/AI/AIUtils/checkPointer.h"
 
#ifndef AI_AIDLL_AI_AIUTILS_CHECKPOINTER_H       
#define AI_AIDLL_AI_AIUTILS_CHECKPOINTER_H

#include "../../../../Core/Debug.h"

namespace dice {
namespace hfe {
namespace ai {

template <class T>
inline T* checkPointer(T* p)
/* RECON: unverified */ {
    if (!p)
        Debug(DebugTypeError, __FILE__, __LINE__, "") << "AI::Allocation failed";

    return p;
}

}  
}  
}  

#endif  
