#include "IStream.h"
#include <iostream>

namespace dice { namespace hfe { namespace io {

bool calcSeek(SeekOrigin origin, int offset, unsigned int size, unsigned int& pos)
/* recon:slot_33_28427 */ {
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
} /* end:slot_33_28427 */

} // namespace io
} // namespace hfe
} // namespace dice
