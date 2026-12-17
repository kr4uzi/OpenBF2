/* RECON: partial 33:3673 */ #include <iostream>
#include "HeightmapCluster.h"

namespace dice {
namespace hfe {
namespace world {
unsigned char HeightmapCluster::getMaterialInWorldCoords(float x, float z) const
/* RECON: different 33:30361 */ /* recon:slot_33_30361 */ {
    if (isInsideHeightmapCluster(x, z) == true)
    {
        IHeightmap* heightmap = getHeightmapInWorldCoords(x, z);
        if (heightmap != 0)
            return heightmap->getMaterialInWorldCoords(x, z);
    }
    return 0;
} /* end:slot_33_30361 */
}
}
}

namespace dice {
namespace hfe {
namespace world {
void HeightmapCluster::setUsePhongNormalInterpolation(bool on)
/* recon:slot_33_49689 */ {
    m_usePhongNormalInterpolation = on;

    for (int i = 0; i < m_clusterSize * m_clusterSize; ++i)
    {
        IHeightmap* heightmap = m_heightmaps[i];
        if (heightmap != 0)
            heightmap->setUsePhongNormalInterpolation(on);
    }
} /* end:slot_33_49689 */
}
}
}
namespace dice {
namespace hfe {
namespace world {
bool HeightmapCluster::getUsePhongNormalInterpolation() const
/* recon:slot_33_13401 */ {
    return m_usePhongNormalInterpolation;
} /* end:slot_33_13401 */
}
}
}
