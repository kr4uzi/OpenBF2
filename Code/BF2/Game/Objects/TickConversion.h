#ifndef BF2_OBJECTS_TICKCONVERSION_H
#define BF2_OBJECTS_TICKCONVERSION_H
#include "../../Platform/X87Compat.h"
namespace dice { namespace hfe { namespace world { namespace tick_conversion {
// ELF AmmoCompTemplate::setReloadTime 0x08258456..0x0825846D and
// the other cited CVTTSS2SI callers store the product before truncation.
inline int stored(float seconds)
{
#if DEDICATED && !defined(_MSC_VER)
    return bf2x87::toIntTruncate(bf2x87::wide(bf2x87::store(
        bf2x87::mul(bf2x87::wide(seconds),bf2x87::wide(30)))));
#else
    return static_cast<int>(seconds * 30.0f);
#endif
}
// ELF LPFireCompTemplate::setRadioMessageDelay 0x08267046..0x0826706A
// and the other cited FISTPLL callers truncate the live product to int64,
// then store its low word. There is no intervening binary32 store.
inline int unspilled(float seconds)
{
#if DEDICATED && !defined(_MSC_VER)
    return bf2x87::lowWord(bf2x87::toInt64Truncate(
        bf2x87::mul(bf2x87::wide(seconds),bf2x87::wide(30))));
#else
    return static_cast<int>(seconds * 30.0f);
#endif
}
} } } }
#endif
