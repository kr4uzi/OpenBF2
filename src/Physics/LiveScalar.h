#line 1 "Physics/LiveScalar.h"
 
 
 
#pragma once
#if DEDICATED && !defined(_MSC_VER)
#include "../Platform/X87Compat.h"
#endif
namespace dice { namespace hfe { namespace world {
#if DEDICATED && !defined(_MSC_VER)
typedef float LiveScalar;
#else
typedef float LiveScalar;
#endif
} } }
