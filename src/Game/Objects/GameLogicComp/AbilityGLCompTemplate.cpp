/* RECON: partial 33:2013 */ #include "../../../IO/Input/Input.h"
#include <iostream>
#include "../AbilityGLCompTemplate.h"

#include "AbilityGLComp.h"
#include "../../../Core/Ids.h"
#include "../../../IO/Stream/IStream.h"
#include <sstream>

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace world {
AbilityGLCompTemplate::AbilityGLCompTemplate()
    : m_refCount(1)
    , m_needsBuild(true)
{
    m_info.hasHealingAbility   = false;
    m_info.hasRepairingAbility = false;
    m_info.hasAmmoAbility      = false;
    m_info.radarRadius         = 0;
}

AbilityGLCompTemplate::~AbilityGLCompTemplate()
{
}
/* RECON_SIMILAR 33:14951 -> 33:61167 dice::hfe::world::HelpHudCompTemplate::createComponent() [14/22] */
IObjectComponent* AbilityGLCompTemplate::createComponent()
/* recon:slot_33_14951 */ {
    if (m_needsBuild)
        m_needsBuild = false;
    return new AbilityGLComp(this);
} /* end:slot_33_14951 */

bool AbilityGLCompTemplate::makeScript(io::IStream* stream)
/* recon:slot_33_65388 */ {
    std::ostringstream out;
    if (m_info.hasHealingAbility) out << "ObjectTemplate.Ability.hasHealingAbility " << m_info.hasHealingAbility << std::endl;
    if (m_info.hasRepairingAbility) out << "ObjectTemplate.Ability.hasRepairingAbility " << m_info.hasRepairingAbility << std::endl;
    if (m_info.hasAmmoAbility) out << "ObjectTemplate.Ability.hasAmmoAbility " << m_info.hasAmmoAbility << std::endl;
    if (m_info.radarRadius) out << "ObjectTemplate.Ability.radarRadius " << m_info.radarRadius << std::endl;
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
} /* end:slot_33_65388 */
}
}
}
