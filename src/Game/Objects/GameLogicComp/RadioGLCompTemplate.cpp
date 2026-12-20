/* RECON: partial 33:2051 */ #include "../../../IO/Input/Input.h"
#include <iostream>
#include "../RadioGLCompTemplate.h"

#include "RadioGLComp.h"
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
RadioGLCompTemplate::RadioGLCompTemplate()
    : m_refCount(1)
    , m_needsBuild(true)
{
    m_failMessage.assign("");
    m_useMessage.assign("");
    m_destroyedMessage.assign("");
    m_repairedMessage.assign("");
    m_spottedMessage.assign("");
}

RadioGLCompTemplate::~RadioGLCompTemplate()
{
}
/* RECON_SIMILAR 33:56094 -> 33:48525 dice::hfe::world::WeaponHudCompTemplate::createComponent() [14/22] */
IObjectComponent* RadioGLCompTemplate::createComponent()
/* recon:slot_33_56094 */ {
    if (m_needsBuild)
        m_needsBuild = false;
    return new RadioGLComp(this);
} /* end:slot_33_56094 */
/* RECON_SIMILAR 33:66798 -> 33:26915 dice::hfe::world::AbilityHudCompTemplate::makeScript(dice::hfe::io::IStream*) [181/264] */
bool RadioGLCompTemplate::makeScript(io::IStream* stream)
/* recon:slot_33_66798 */ {
    std::ostringstream out;
    if (!m_failMessage.empty()) out << "ObjectTemplate.Radio.failMessage " << m_failMessage << std::endl;
    if (!m_useMessage.empty()) out << "ObjectTemplate.Radio.useMessage " << m_useMessage << std::endl;
    if (!m_destroyedMessage.empty()) out << "ObjectTemplate.Radio.destroyedMessage " << m_destroyedMessage << std::endl;
    if (!m_repairedMessage.empty()) out << "ObjectTemplate.Radio.repairedMessage " << m_repairedMessage << std::endl;
    if (!m_spottedMessage.empty()) out << "ObjectTemplate.Radio.spottedMessage " << m_spottedMessage << std::endl;
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
} /* end:slot_33_66798 */
}
}
}
