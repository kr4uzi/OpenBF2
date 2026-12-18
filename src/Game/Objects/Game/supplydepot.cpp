/* RECON: partial 33:1630 */ #include <iostream>
#include "SupplyDepot.h"
#include <sstream>

namespace dice {
namespace hfe {
namespace world {
void SupplyDepotTemplate::setHealth(int amount, float rate, float regeneration)
/* RECON: different 33:61646 */ /* recon:slot_33_61646 */ {
    m_healRate = rate;
    m_inverseHealRate = 1.0f / rate;
    m_initialHealth = static_cast<float>(amount);
    m_maxHealth = static_cast<float>(amount);
    m_healthRegeneration = regeneration;
} /* end:slot_33_61646 */
}
}
}
namespace dice {
namespace hfe {
namespace world {
bool SupplyDepotTemplate::hasAmmoType(int type)
/* recon:slot_33_54270 */ {
    for (std::size_t i = 0; i < m_ammoTypes.size(); ++i)
        if (m_ammoTypes[i] == type) return true;
    return false;
} /* end:slot_33_54270 */
}
}
}
namespace dice {
namespace hfe {
namespace world {
bool SupplyDepotTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:65777 */ /* recon:slot_33_65777 */ {
    if (!SimpleObjectTemplate::makeScript(stream)) return false;
    std::ostringstream script;
    if (m_radius != 2.0f) script << "ObjectTemplate.radius " << m_radius << std::endl;
    if (m_team) script << "ObjectTemplate.team " << m_team << std::endl;
    if (!m_workOnSoldiers) script << "ObjectTemplate.workOnSoldiers " << m_workOnSoldiers << std::endl;
    if (m_workOnVehicles) script << "ObjectTemplate.workOnVehicles " << m_workOnVehicles << std::endl;
    for (std::size_t i = 0; i < m_ammoTypes.size(); ++i)
        script << "ObjectTemplate.addAmmoType " << m_ammoTypes[i] << ' ' << m_initialAmmo[i]
               << ' ' << m_ammoRate[i] << ' ' << m_ammoRegeneration[i] << std::endl;
    for (std::size_t i = 0; i < m_vehicleNames.size(); ++i)
        script << "ObjectTemplate.addVehicleType " << m_vehicleNames[i] << ' ' << m_initialRepair[i]
               << ' ' << m_repairRate[i] << ' ' << m_repairRegeneration[i] << std::endl;
    script << "ObjectTemplate.setHealth " << m_initialHealth << ' ' << m_healRate
           << ' ' << m_healthRegeneration << std::endl;
    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
} /* end:slot_33_65777 */
}
}
}
