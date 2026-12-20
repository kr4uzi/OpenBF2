/* RECON: partial 33:3683 */ #include "HeightmapClusterEditable.h"
#include "../Core/Debug.h"
#include "../Core/Random.h"
#include "HeightmapEditable.h"

namespace dice { namespace hfe { namespace world { int HeightmapClusterEditable::getUsedGridSize() const
/* recon:slot_33_66993 */ {
    int used = 0;
    const int half = m_clusterSize / 2;
    for (int z = -(m_clusterSize / 2); z <= half; ++z)
    {
        for (int x = -half; x <= half; ++x)
        {
            if (getHeightmapInSector(x, z))
            {
                if (used < std::abs(x))
                    used = std::abs(x);
                if (used < std::abs(z))
                    used = std::abs(z);
            }
        }
    }
    return 2 * used + 1;
} /* end:slot_33_66993 */ } } }
