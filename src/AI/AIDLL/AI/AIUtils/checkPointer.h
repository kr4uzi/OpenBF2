/* RECON: partial */ #line 1 "AI/AIDLL/AI/AIUtils/checkPointer.h"
 
#ifndef AI_AIDLL_AI_AIUTILS_CHECKPOINTER_H       
#define AI_AIDLL_AI_AIUTILS_CHECKPOINTER_H

#include "../../../../Core/Debug.h"

namespace dice {
namespace hfe {
namespace ai {

/**
 * checkPointer
 *
 * Reports a failed allocation and passes the pointer through unchanged,
 * so that it can be wrapped directly around a new expression:
 *
 *     Foo* foo = checkPointer(new Foo);
 *
 * The pointer is returned even when it is null. The caller is not
 * protected from using it; the report only records that the AI ran
 * out of memory.
 *
 * Parameters
 *     p    the pointer to check, usually the result of operator new
 *
 * Returns
 *     p
 *
 * Notes
 *     The AI library is built without exception handling, so a failed
 *     allocation cannot be reported by unwinding the stack. The check
 *     writes an error through Debug instead.
 *
 *     The file and line passed to Debug are those of this header, not
 *     those of the caller.
 *
 *     The function is a template so that the static type of the pointer
 *     is preserved and no cast is needed at the call site.
 *
 *
 */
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
