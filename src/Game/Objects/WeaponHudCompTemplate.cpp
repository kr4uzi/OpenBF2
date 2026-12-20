/* RECON: partial 33:2144 */ #include <iostream>
#include "WeaponHudCompTemplate.h"
#include "../../IO/Stream/IStream.h"
#include <sstream>

namespace dice {
namespace hfe {
namespace world {
/* RECON_SIMILAR 33:16980 -> 33:52919 dice::hfe::world::VehicleHudCompTemplate::setShowOnCamMode(int) [53/53] */ void WeaponHudCompTemplate::setShowOnCamMode(int mode)
/* RECON: different 33:16980 */ /* recon:slot_33_16980 */ {
    m_hudInfo.showOnCamModes.clear();
    m_hudInfo.showOnCamModes.push_back(mode);
} /* end:slot_33_16980 */
}
}
}
namespace dice {
namespace hfe {
namespace world {
void WeaponHudCompTemplate::addShowOnCamMode(int mode) /* recon:slot_33_47136 */ { m_hudInfo.showOnCamModes.push_back(mode); } /* end:slot_33_47136 */
}
}
}
namespace dice {
namespace hfe {
namespace world {
/* RECON_SIMILAR 33:43249 -> 33:42721 dice::hfe::world::VehicleHudCompTemplate::getShowOnCamMode(int) [24/24] */ bool WeaponHudCompTemplate::getShowOnCamMode(int mode)
/* recon:slot_33_43249 */ {
    for (int i = 0; i < static_cast<int>(m_hudInfo.showOnCamModes.size()); ++i)
    {
        if (m_hudInfo.showOnCamModes[i] == mode)
            return true;
    }
    return false;
} /* end:slot_33_43249 */
}
}
}
namespace dice {
namespace hfe {
namespace world {
bool WeaponHudCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:28296 */ /* recon:slot_33_28296 */ {
    std::ostringstream out;
    if (!m_hudIcons.weaponIcon.empty())
        out << "ObjectTemplate.weaponHud.weaponIcon " << m_hudIcons.weaponIcon << std::endl;
    if (!m_hudIcons.altWeaponIcon.empty())
        out << "ObjectTemplate.weaponHud.altWeaponIcon " << m_hudIcons.altWeaponIcon << std::endl;
    if (!m_hudIcons.selectIcon.empty())
        out << "ObjectTemplate.weaponHud.selectIcon " << m_hudIcons.selectIcon << std::endl;
    if (!m_hudIcons.specialAbilityIcon.empty())
        out << "ObjectTemplate.weaponHud.specialAbilityIcon " << m_hudIcons.specialAbilityIcon << std::endl;
    if (!m_hudIcons.crosshairIcon.empty())
        out << "ObjectTemplate.weaponHud.crosshairIcon " << m_hudIcons.crosshairIcon << std::endl;
    if (m_hudInfo.crosshairIconSize != 32)
        out << "ObjectTemplate.weaponHud.crosshairIconSize " << m_hudInfo.crosshairIconSize << std::endl;
    if (!m_hudIcons.altCrosshairIcon.empty())
        out << "ObjectTemplate.weaponHud.altCrosshairIcon " << m_hudIcons.altCrosshairIcon << std::endl;
    if (m_hudInfo.hudName != " ")
        out << "ObjectTemplate.weaponHud.hudName \"" << m_hudInfo.hudSid << "\"" << std::endl;
    if (m_hudInfo.guiIndex != 5)
        out << "ObjectTemplate.weaponHud.guiIndex " << m_hudInfo.guiIndex << std::endl;
    if (m_hudInfo.altGuiIndex != -1)
        out << "ObjectTemplate.weaponHud.altGuiIndex " << m_hudInfo.altGuiIndex << std::endl;
    if (m_hudInfo.deviationFactor != 10)
        out << "ObjectTemplate.weaponHud.deviationFactor " << m_hudInfo.deviationFactor << std::endl;
    if (m_hudInfo.maxVisualDeviation != 1000)
        out << "ObjectTemplate.weaponHud.maxVisualDeviation " << m_hudInfo.maxVisualDeviation << std::endl;
    if (m_hudInfo.minVisualDeviation != 0)
        out << "ObjectTemplate.weaponHud.minVisualDeviation " << m_hudInfo.minVisualDeviation << std::endl;
    if (!m_hudInfo.hasMag)
        out << "ObjectTemplate.weaponHud.hasMag " << m_hudInfo.hasMag << std::endl;
    if (!m_hudInfo.hasFireRate)
        out << "ObjectTemplate.weaponHud.hasFireRate " << m_hudInfo.hasFireRate << std::endl;
    if (m_hudInfo.hasRangeFinder)
        out << "ObjectTemplate.weaponHud.hasRangeFinder " << m_hudInfo.hasRangeFinder << std::endl;
    if (m_hudInfo.switchGuiOnCamera)
        out << "ObjectTemplate.weaponHud.switchGuiOnCamera " << m_hudInfo.switchGuiOnCamera << std::endl;

    const int firstCameraMode = m_hudInfo.showOnCamModes.front();
    if (firstCameraMode != 1)
        out << "ObjectTemplate.weaponHud.showOnCamMode " << firstCameraMode << std::endl;
    for (std::size_t i = 1; i < m_hudInfo.showOnCamModes.size(); ++i)
        out << "ObjectTemplate.weaponHud.addShowOnCamMode " << m_hudInfo.showOnCamModes[i] << std::endl;

    if (m_hudInfo.enableMouse)
        out << "ObjectTemplate.weaponHud.enableMouse " << m_hudInfo.enableMouse << std::endl;
    if (!m_hudInfo.showAmmo)
        out << "ObjectTemplate.weaponHud.showAmmo " << m_hudInfo.showAmmo << std::endl;
    if (!m_hudInfo.showClips)
        out << "ObjectTemplate.weaponHud.showClips " << m_hudInfo.showClips << std::endl;
    if (!m_hudInfo.showInfo)
        out << "ObjectTemplate.weaponHud.showInfo " << m_hudInfo.showInfo << std::endl;
    if (m_hudInfo.disableOnSprint)
        out << "ObjectTemplate.weaponHud.disableOnSprint " << m_hudInfo.disableOnSprint << std::endl;
    if (m_hudInfo.displaySelectOnActivation)
        out << "ObjectTemplate.weaponHud.displaySelectOnActivation "
            << m_hudInfo.displaySelectOnActivation << std::endl;
    if (m_hudInfo.enablePostProcessingOnGuiIndex != -1)
        out << "ObjectTemplate.weaponHud.enablePostProcessingOnGuiIndex "
            << m_hudInfo.enablePostProcessingOnGuiIndex << std::endl;
    if (!m_hudInfo.firstLockSound.empty())
        out << "ObjectTemplate.weaponHud.firstLockSound " << m_hudInfo.firstLockSound << std::endl;
    if (!m_hudInfo.secondLockSound.empty())
        out << "ObjectTemplate.weaponHud.secondLockSound " << m_hudInfo.secondLockSound << std::endl;
    if (!m_hudInfo.overheatSound.empty())
        out << "ObjectTemplate.weaponHud.overheatSound " << m_hudInfo.overheatSound << std::endl;

    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
} /* end:slot_33_28296 */
}
}
}
