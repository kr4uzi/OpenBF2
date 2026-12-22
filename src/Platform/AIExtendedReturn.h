#line 1 "Platform/AIExtendedReturn.h"
 
 
 
 
 
#pragma once
#include <cfloat>
#if !defined(_MSC_VER) && (LDBL_MANT_DIG != 64 || defined(BF2_TEST_SOFT_EXTENDED))
#include "ExtendedFloat.h"
#endif
namespace bf2x87 {
 
 
 
 


 
#if defined(_MSC_VER)
typedef float AIExtendedReturn;
#elif LDBL_MANT_DIG == 64 && !defined(BF2_TEST_SOFT_EXTENDED)
typedef long double AIExtendedReturn;
#else
typedef ExtendedFloat AIExtendedReturn;
#endif
}
