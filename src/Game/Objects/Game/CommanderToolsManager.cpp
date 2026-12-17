/* RECON: partial 33:769 */ #include <iostream>
#include "CommanderToolsManager.h"

namespace dice {
namespace hfe {
namespace world {
bool CommanderToolState::getUAVIsReady() const
/* RECON: different 33:23830 */ /* recon:slot_33_23830 */ {
    return m_uavCount != 0 && m_uavArmor > 0.0f && m_uavReloadTime <= 0.0f;
} /* end:slot_33_23830 */
}
}
}
namespace dice {
namespace hfe {
namespace world {
bool CommanderToolState::getScanIsReady() const
/* RECON: different 33:40058 */ /* recon:slot_33_40058 */ {
    return m_satelliteCount != 0 && m_satelliteArmor > 0.0f && m_scanReloadTime <= 0.0f;
} /* end:slot_33_40058 */
}
}
}
namespace dice {
namespace hfe {
namespace world {
bool CommanderToolState::getUAVActive(Vec3* position) const
/* recon:slot_33_15368 */ {
    if (!(m_uavActiveTime > 0.0f))
        return false;
    float x = m_uavPosition.x;
    float y = m_uavPosition.y;
    float z = m_uavPosition.z;
    position->x = x;
    position->y = y;
    position->z = z;
    return true;
} /* end:slot_33_15368 */
}
}
}
namespace dice {
namespace hfe {
namespace world {
bool CommanderToolState::getScanActive() const
/* recon:slot_33_57086 */ {
    return m_scanActiveTime > 0.0f;
} /* end:slot_33_57086 */
}
}
}
