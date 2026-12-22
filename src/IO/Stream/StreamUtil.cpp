/* RECON: partial 33:4509 */ #line 1 "IO/Stream/StreamUtil.cpp"
#include "IStream.h"
#include <iostream>

namespace dice { namespace hfe { namespace io {

bool calcSeek(SeekOrigin origin, int offset, unsigned int size, unsigned int& pos)
{
    if (origin == SEEKORIGIN_BEGIN)
    {
        if (offset < 0 || static_cast<unsigned int>(offset) > size)
            return false;
        pos = static_cast<unsigned int>(offset);
        return true;
    }

    if (origin == SEEKORIGIN_END)
    {
        if (offset > 0 || static_cast<unsigned int>(-offset) > size)
            return false;
        // Preserve the end-relative subtraction even for negative offsets.
        pos = size - static_cast<unsigned int>(offset);
        return true;
    }

    if (origin == SEEKORIGIN_CURRENT)
    {
        const int target = static_cast<int>(pos) + offset;
        if (target < 0 || static_cast<unsigned int>(target) > size)
            return false;
        pos = static_cast<unsigned int>(target);
        return true;
    }

    return false;
} 

} // namespace io
} // namespace hfe
} // namespace dice
