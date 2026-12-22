#line 1 "IO/Network/UpdateInterval.h"
 
#pragma once
#if DEDICATED && !defined(_MSC_VER)
#include "../../Platform/X87Compat.h"
namespace dice { namespace hfe { namespace io { typedef float UpdateInterval; } } }
#else
namespace dice { namespace hfe { namespace io { typedef float UpdateInterval; } } }
#endif
