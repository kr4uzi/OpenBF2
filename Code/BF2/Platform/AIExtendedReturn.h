// [CHOSEN, not recovered] Native engine/AI return representation for live x87
// results. All images must select the same type, independent of DEDICATED or
// the client's arithmetic precision policy. See docs/macos-port.md.
#pragma once
#include <cfloat>
#if !defined(_MSC_VER) && (LDBL_MANT_DIG != 64 || defined(BF2_TEST_SOFT_EXTENDED))
#include "ExtendedFloat.h"
#endif
namespace bf2x87 {
#if defined(_MSC_VER)
using AIExtendedReturn = float;
#elif LDBL_MANT_DIG == 64 && !defined(BF2_TEST_SOFT_EXTENDED)
using AIExtendedReturn = long double;
#else
using AIExtendedReturn = ExtendedFloat;
#endif
}
